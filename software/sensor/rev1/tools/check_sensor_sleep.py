"""IT-014/ANA-004 sleep and composition assembly inspection; no target execution."""

import re

from check_sensor_board import instructions

SLEEP = "_platform_sensor_sleep"
RELEASE_STEP = ["platform_inputs_snapshot", "radio_poll", "sensor_poll", "radio_start",
                "radio_activity", "sensor_timed", "platform_sensor_sleep"]
DEBUG_STEP = RELEASE_STEP[:4]


def _functions(code):
    names = re.findall(r"^(_\w+):$", code, re.MULTILINE)
    bodies = re.split(r"^_\w+:$", code, flags=re.MULTILINE)[1:]
    return dict(zip(names, bodies))


def _check_release_sleep(code, functions):
    if functions["_stm8_interrupt_lock"].split() != ["push", "cc", "sim", "pop", "a", "ret"]:
        raise ValueError("Interrupt lock must save CC then mask interrupts")
    if functions["_stm8_interrupt_restore"].split() != ["push", "a", "pop", "cc", "ret"]:
        raise ValueError("Interrupt restore must write the saved CC")
    sleep = functions[SLEEP]
    if sleep.count("\nwfi") != 1 or sleep.count("\nhalt") != 1 or re.search(r"\b(rim|sim)\b", sleep):
        raise ValueError("Sleep must contain one wfi, one halt and no direct interrupt-mask instruction")
    first_compare = sleep.index("cpw x, ") if "cpw x, " in sleep else len(sleep)
    if not sleep.index("call _stm8_interrupt_lock") < first_compare:
        raise ValueError("Staleness is checked before interrupts are masked")
    for token in ("ldw x, _captured+8", "ldw x, _captured+15", "ldw x, _captured+18",
                  "ldw x, _captured+20", "ldw x, #(_captured+0)",
                  "ldw x, #0x0002\ncall _EXTI_GetITStatus", "ldw x, #0x0004\ncall _EXTI_GetITStatus",
                  "ldw x, #0x0008\ncall _EXTI_GetITStatus"):
        if token not in sleep:
            raise ValueError("Sleep staleness check missing: " + token)
    if sleep.count("call _EXTI_GetITStatus") != 3:
        raise ValueError("Sleep must check exactly the three EXTI pending flags")
    if "ld a, (0x01, sp)\ncall _stm8_interrupt_restore\nwfi\n" not in sleep:
        raise ValueError("Wait path must restore interrupts immediately before wfi")
    if "call _stm8_events_pause\nhalt\nld a, (0x01, sp)\ncall _stm8_interrupt_restore\n" not in sleep:
        raise ValueError("Halt path must stop the tick and halt with interrupts still masked")
    if not re.search(r"ld a, \(0x01, sp\)\ncall _stm8_interrupt_restore\nclr a\n", sleep):
        raise ValueError("Stale path must restore interrupts and refuse to sleep")
    if sleep.index("call _stm8_events_pause") < sleep.index("call _EXTI_GetITStatus"):
        raise ValueError("Tick is stopped before the pending-flag check")
    return {"outcome": "PASS", "wait": "restore then wfi (<= 1 tick race window)",
            "halt": "masked check, tick stop, halt, restore",
            "scope": "generated instruction inspection; wake and current NOT RUN"}


def check_sleep(assembly, profile="Release"):
    code = instructions(assembly)
    functions = _functions(code)
    if profile == "Release":
        return _check_release_sleep(code, functions)
    if profile != "Debug":
        raise ValueError("Unknown profile")
    if SLEEP in functions or re.search(r"^(?:wfi|halt)$", code, re.MULTILINE):
        raise ValueError("Validation image must not contain the sleep adapter or wfi/halt")
    return {"outcome": "PASS", "sleep_adapter": "absent",
            "scope": "generated instruction inspection; validation image never sleeps"}


def check_main(main_assembly, step_assembly, profile):
    main = _functions(instructions(main_assembly))["_main"]
    step = _functions(instructions(step_assembly))["_sensor_app_step"]
    calls = re.findall(r"call _(\w+)", main)
    if calls[:3] != ["platform_sensor_init", "platform_inputs_snapshot", "identity_boot"] or \
            calls[3] != "sensor_app_init" or main.count("\nrim") != 1:
        raise ValueError("Main init order must be board, snapshot, identity, app, interrupts")
    if main.index("\nrim") < main.index("call _sensor_app_init"):
        raise ValueError("Interrupts enabled before the app state exists")
    stepped = re.findall(r"call _(\w+)", step)
    if profile == "Release":
        if stepped != RELEASE_STEP or "cp a, #0x02\njreq" not in step:
            raise ValueError("App step order or spin-activity sleep guard changed")
        if "ld a, #0x01\nldw x, #(_app+0)\ncall _sensor_app_step\njra" not in main:
            raise ValueError("Production loop must allow sleep")
        if re.search(r"call _(?:platform_uart|validation|controller)", main):
            raise ValueError("Production main references UART or smoke code")
    elif profile == "Debug":
        if stepped != DEBUG_STEP:
            raise ValueError("Validation app step must not contain the sleep path")
        loop = "clr a\nldw x, #(_app+0)\ncall _sensor_app_step\ntnz a\njreq"
        if loop not in main:
            raise ValueError("Validation loop must not sleep (UART is polled)")
        order = [main.index(token) for token in ("call _sensor_app_step", "call _validation_log_emit",
                                                 "call _controller_step", "call _validation_service_poll")]
        if order != sorted(order) or "call _validation_log_emit\ntnz a\njrne" not in main:
            raise ValueError("Diagnostic must follow a started packet and failure must stop the loop")
        if main.index("\nrim") > main.index("call _platform_uart_init"):
            raise ValueError("Interrupts must be enabled before UART initialisation")
    else:
        raise ValueError("Unknown profile")
    return {"outcome": "PASS", "profile": profile,
            "sleeps": profile == "Release", "scope": "generated main/step call-order inspection"}


def check_negatives(assembly, main_assembly, step_assembly, profile):
    def tail(pattern, replacement):
        head, marker, rest = assembly.partition("_platform_sensor_sleep:")
        return head + marker + re.sub(pattern, replacement, rest, count=1, flags=re.MULTILINE)

    def line(pattern, replacement, text):
        return re.sub(pattern, replacement, text, count=1, flags=re.MULTILINE)

    if profile == "Release":
        mutations = [("sleep", tail(r"^\s*wfi\s*$", "\tnop")),
                     ("sleep", tail(r"^\s*halt\s*$", "\tcall\t_stm8_interrupt_restore\n\thalt")),
                     ("sleep", tail(r"call\s+_EXTI_GetITStatus", "nop")),
                     ("sleep", tail(r"_captured\+15", "_captured+16")),
                     ("sleep", tail(r"call\s+_stm8_interrupt_lock", "nop")),
                     ("sleep", tail(r"^\s*wfi\s*$", "\trim\n\twfi")),
                     ("sleep", assembly.replace("push\ta\n\tpop\tcc", "push\ta\n\tpop\ta", 1)),
                     ("main", line(r"^\s*rim\s*$", "\tnop", main_assembly)),
                     ("main", main_assembly.replace("ld\ta, #0x01\n\tldw\tx, #(_app+0)",
                                                    "clr\ta\n\tldw\tx, #(_app+0)", 1)),
                     ("step", re.sub(r"cp\s+a, #0x02", "cp\ta, #0x03", step_assembly, count=1))]
    else:
        mutations = [("sleep", assembly + "\n\twfi\n"),
                     ("sleep", assembly + "\n\thalt\n"),
                     ("sleep", assembly + "\n_platform_sensor_sleep:\n\tret\n"),
                     ("main", line(r"^\s*rim\s*$", "\tnop", main_assembly)),
                     ("main", main_assembly.replace("clr\ta\n\tldw\tx, #(_app+0)",
                                                    "ld\ta, #0x01\n\tldw\tx, #(_app+0)", 1)),
                     ("main", re.sub(r"call\s+_validation_log_emit", "nop", main_assembly, count=1)),
                     ("main", re.sub(r"call\s+_controller_step", "call\t_validation_service_poll",
                                     main_assembly, count=1)),
                     ("step", re.sub(r"call\s+_radio_start", "call\t_radio_start\n\tcall\t_platform_sensor_sleep",
                                     step_assembly, count=1))]
    for kind, changed in mutations:
        original = {"sleep": assembly, "main": main_assembly, "step": step_assembly}[kind]
        if changed == original:
            raise ValueError("Sleep inspection negative did not mutate generated code")
        try:
            if kind == "sleep":
                check_sleep(changed, profile)
            else:
                check_main(changed if kind == "main" else main_assembly,
                           changed if kind == "step" else step_assembly, profile)
        except ValueError:
            continue
        raise ValueError("Sleep/composition inspection accepted an invalid " + kind)
    return len(mutations)
