"""IT-014/ANA-004 ADC assembly inspection; no target execution."""

import re

from check_sensor_board import instructions


def check_debug_battery(assembly, map_text):
    code = instructions(assembly)
    if re.search(r"\b_ADC_\w+\b", map_text):
        raise ValueError("Debug must not link the ADC driver")
    calls = re.findall(r"call (_\w+)", code)
    if calls != ["_platform_battery_cancel", "_platform_battery_cancel"]:
        raise ValueError("Debug battery adapter must not call hardware")
    if "ldw y, #0x0687\nldw (x), y" not in code:
        raise ValueError("Debug battery must return fixed sample 1671 (packet level 12)")
    return {"outcome": "PASS", "mode": "fixed", "sample": 1671,
            "packet_level": 12, "scope": "synthetic 3.0 V packet level; no ADC measurement"}


def check_debug_negatives(assembly, map_text):
    cases = [(assembly.replace("#0x0687", "#0x0686"), map_text),
             (assembly.replace("call\t_platform_battery_cancel", "call\t_ADC_Init", 1), map_text),
             (assembly, map_text + "\n_ADC_Init\n")]
    for changed, changed_map in cases:
        if changed == assembly and changed_map == map_text:
            raise ValueError("Debug battery negative did not mutate input")
        try:
            check_debug_battery(changed, changed_map)
        except ValueError:
            continue
        raise ValueError("Debug battery inspection accepted an invalid adapter")
    return len(cases)


def check_battery(assembly):
    code = instructions(assembly)
    names = re.findall(r"^(_\w+):$", code, re.MULTILINE)
    bodies = re.split(r"^_\w+:$", code, flags=re.MULTILINE)[1:]
    functions = dict(zip(names, bodies))
    start = functions["_platform_battery_start"]
    cancel = functions["_platform_battery_cancel"]
    poll = functions["_platform_battery_poll"]
    expected = ["GPIO_ReadOutputDataBit", "GPIO_ReadOutputDataBit",
                "CLK_PeripheralClockConfig", "ADC_DeInit", "ADC_Init",
                "ADC_SamplingTimeConfig", "ADC_Cmd", "ADC_DMACmd", "ADC_ChannelCmd",
                "ADC_VrefintCmd"]
    if re.findall(r"call _(\w+)", start) != expected:
        raise ValueError("ADC setup must enable ADON before channel selection")
    blocks = [
        "ld a, #0x01\nldw x, #0x5005\ncall _GPIO_ReadOutputDataBit",
        "ld a, #0x10\nldw x, #0x5005\ncall _GPIO_ReadOutputDataBit",
        "push #0x01\nld a, #0x10\ncall _CLK_PeripheralClockConfig",
        "push #0x80\npush #0x00\nclr a\nldw x, #0x5340\ncall _ADC_Init",
        "push #0x06\nld a, #0x01\nldw x, #0x5340\ncall _ADC_SamplingTimeConfig",
        "ld a, #0x01\nldw x, #0x5340\ncall _ADC_Cmd",
        "clr a\nldw x, #0x5340\ncall _ADC_DMACmd",
        "push #0x01\npush #0x10\npush #0x00\nldw x, #0x5340\ncall _ADC_ChannelCmd",
        "ld a, #0x01\ncall _ADC_VrefintCmd",
    ]
    if any(block not in start for block in blocks):
        raise ValueError("ADC pin, clock, resolution, sampling or VREFINT setup mismatch")
    if not (start.index("ldw _started+0, y") < start.index("call _ADC_DeInit")):
        raise ValueError("ADC preparation is outside the measurement deadline")
    cleanup = ["clr a\nldw x, #0x5340\ncall _ADC_Cmd",
               "clr a\ncall _ADC_VrefintCmd",
               "push #0x00\nld a, #0x10\ncall _CLK_PeripheralClockConfig",
               "clr _phase+0"]
    if any(block not in cancel for block in cleanup):
        raise ValueError("ADC cleanup does not disable converter, reference and clock")
    if [cancel.index(block) for block in cleanup] != sorted(cancel.index(block) for block in cleanup):
        raise ValueError("ADC clock disabled before peripheral cleanup")
    for token in ("subw y, _started+2", "sbc a, _started+1", "sbc a, _started+0",
                  "ldw x, #0x000a", "cpw x, #0x000a", "cpw x, #0x0005",
                  "cpw y, #0x0fff", "call _ADC_GetFlagStatus",
                  "call _ADC_GetConversionValue", "call _ADC_SoftwareStartConv"):
        if token not in poll:
            raise ValueError("ADC deadline, startup, result or range check missing: " + token)
    if re.search(r"\b(?:_started|_phase)\+\d+,", poll.replace("mov _phase+0, #0x02", "")):
        raise ValueError("ADC poll unexpectedly changes its deadline or phase")
    if poll.count("call _platform_battery_cancel") != 3:
        raise ValueError("ADC failure/completion cleanup paths changed")
    return {"outcome": "PASS", "adc_hz_nominal": 8000000,
            "sample_cycles": 192, "startup_ticks": 5, "deadline_ms": 10,
            "scope": "generated setup/cleanup/deadline inspection; physical ADC NOT RUN"}


def check_negatives(assembly):
    enable = "ld\ta, #0x01\n\tldw\tx, #0x5340\n\tcall\t_ADC_Cmd"
    mutations = [assembly.replace(enable, enable.replace("_ADC_Cmd", "_ADC_ChannelCmd"), 1),
                 assembly.replace("push\t#0x80", "push\t#0x00", 1),
                 assembly.replace("push\t#0x06", "push\t#0x00", 1),
                 assembly.replace("call\t_ADC_VrefintCmd", "call\t_ADC_Cmd", 1),
                 assembly.replace("#0x0005", "#0x0003", 1),
                 assembly.replace("call\t_ADC_DMACmd", "call\t_ADC_Cmd", 1)]
    for changed in mutations:
        if changed == assembly:
            raise ValueError("ADC inspection negative did not mutate generated code")
        try:
            check_battery(changed)
        except ValueError:
            continue
        raise ValueError("ADC inspection accepted an invalid setup")
    return len(mutations)