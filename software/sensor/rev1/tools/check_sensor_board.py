"""IT-014/INS-008 GPIO/SPI assembly inspection; no target execution."""

import re


def instructions(text):
    return "\n".join(" ".join(line.split()) for line in text.splitlines()
                     if line.strip() and not line.lstrip().startswith(";"))


def check_board(assembly, gpio_source, profile, map_text):
    code = instructions(assembly)
    matches = re.findall(r"push #0x([0-9a-f]+)\nld a, #0x([0-9a-f]+)\n"
                         r"ldw x, #0x([0-9a-f]+)\ncall _GPIO_Init", code)
    actual = [(int(port, 16), int(mask, 16), int(mode, 16))
              for mode, mask, port in matches]
    expected = [(0x5005, 0x10, 0xd0), (0x5005, 0x01, 0xc0),
                (0x5005, 0x0e, 0), (0x500a, 0x13, 0), (0x500f, 1, 0),
                (0x5000, 4, 0), (0x5000, 8, 0x40)]
    if profile == "Release":
        expected.append((0x500a, 0x60, 0xc0))
        if re.search(r"\b_(?:USART_\w+|platform_uart_\w+)\b", map_text):
            raise ValueError("Production probe links UART")
        if "push #0x00\nld a, #0x05\ncall _CLK_PeripheralClockConfig" not in code:
            raise ValueError("Production USART1 clock is not disabled")
    elif profile != "Debug":
        raise ValueError("Unknown profile")
    expected.extend([(0x5005, 0x60, 0xe0), (0x5005, 0x80, 0)])
    if actual != expected or code.count("call _GPIO_Init") != len(expected):
        raise ValueError("GPIO mode/mask/order mismatch")
    spi = "\n".join(["push #0x07", "push #0x02", "push #0x00", "push #0x00",
                     "push #0x00", "push #0x04", "push #0x18", "clr a",
                     "ldw x, #0x5200", "call _SPI_Init"])
    if spi not in code or code.count("call _SPI_Init") != 1:
        raise ValueError("SPI1 is not MSB/mode0/master/HSI-div16/software-NSS")
    if "clr a\nldw x, #0x0187\ncall _SYSCFG_REMAPPinConfig" not in code:
        raise ValueError("SPI1 remap is not disabled")
    gpio = gpio_source.split("void GPIO_Init(", 1)[1].split("void GPIO_ExternalPullUpConfig", 1)[0]
    output = gpio.index("GPIOx->DDR |= GPIO_Pin;")
    if not (gpio.index("GPIOx->ODR |= GPIO_Pin;") < output and
            gpio.index("GPIOx->ODR &= (uint8_t)(~(GPIO_Pin));") < output):
        raise ValueError("Vendor GPIO output preload ordering changed")
    return {"outcome": "PASS", "profile": profile,
            "gpio_calls": actual, "spi_hz_nominal": 1000000,
            "scope": "generated setup and vendor preload inspection; physical pins NOT RUN"}


def check_negatives(assembly, gpio_source, profile, map_text):
    mutations = [assembly.replace("push\t#0x00\n\tld\ta, #0x0e", "push\t#0xc0\n\tld\ta, #0x0e", 1),
                 assembly.replace("ld\ta, #0x04\n\tldw\tx, #0x5000", "ld\ta, #0x07\n\tldw\tx, #0x5000", 1),
                 assembly.replace("push\t#0x18", "push\t#0x10", 1)]
    for changed in mutations:
        if changed == assembly:
            raise ValueError("Board inspection negative did not mutate generated code")
        try:
            check_board(changed, gpio_source, profile, map_text)
        except ValueError:
            continue
        raise ValueError("Board inspection accepted unsafe generated code")
    if profile == "Release":
        try:
            check_board(assembly, gpio_source, profile, map_text + "\n_platform_uart_init\n")
        except ValueError:
            return 4
        raise ValueError("Board inspection accepted production UART linkage")
    return 3


def check_events(assembly, map_text, memory):
    code = instructions(assembly)
    names = re.findall(r"^(_\w+):$", code, re.MULTILINE)
    bodies = re.split(r"^_\w+:$", code, flags=re.MULTILINE)[1:]
    functions = dict(zip(names, bodies))
    vectors = {}
    for irq, name in ((9, "sensor_gdo_isr"), (10, "sensor_reed_isr"),
                      (11, "sensor_button_isr"), (25, "sensor_tick_isr")):
        match = re.search(r"\b([0-9A-F]{8})\s+_" + name + r"\s", map_text)
        if match is None:
            raise ValueError("Missing ISR symbol: " + name)
        address = 0x8008 + 4 * irq
        encoded = bytes(memory.get(address + offset, 0) for offset in range(4))
        target = int(match[1], 16)
        if encoded != bytes([0x82]) + target.to_bytes(3, "big"):
            raise ValueError("Wrong linked interrupt vector: " + name)
        body = functions.get("_" + name, "")
        if "iret" not in body or re.search(r"\b(?:ret|rim|halt|wfi)\b", body):
            raise ValueError("Unexpected ISR return or interrupt control: " + name)
        calls = re.findall(r"(?:call|jp) (_\w+)", body)
        expected = ["_TIM4_ClearITPendingBit"] if irq == 25 else [
            "_stm8_events_resume", "_capture_" + {9: "gdo", 10: "reed", 11: "button"}[irq]]
        if calls != expected:
            raise ValueError("Unexpected ISR work: " + name)
        vectors[name] = {"irq": irq, "vector": address, "target": target}
    if functions["_stm8_interrupt_lock"].strip() != "push cc\nsim\npop a\nret":
        raise ValueError("Interrupt lock instructions changed")
    if functions["_stm8_interrupt_restore"].strip() != "push a\npop cc\nret":
        raise ValueError("Interrupt mask restore instructions changed")
    for name in ("_platform_inputs_snapshot", "_platform_inputs_rearm"):
        body = functions[name]
        if not (body.index("call _stm8_interrupt_lock") < body.index("call ___memcpy") <
                body.index("jp _stm8_interrupt_restore")) or "push #0x17" not in body:
            raise ValueError("Snapshot copy is not enclosed by interrupt protection")
    init = functions["_stm8_events_init"]
    for pin in (2, 4, 6):
        if f"push #0x03\nld a, #0x{pin:02x}\ncall _EXTI_SetPinSensitivity" not in init:
            raise ValueError("Missing both-edge input sensitivity")
    if "push #0x00\nld a, #0x01\ncall _EXTI_SetHalfPortSelection" not in init:
        raise ValueError("PB1 not configured for pin EXTI")
    if "push #0x7c\nld a, #0x07\ncall _TIM4_TimeBaseInit" not in init:
        raise ValueError("TIM4 is not configured for 1 ms ticks")
    resume = functions["_stm8_events_resume"]
    if not (resume.index("call _CLK_SYSCLKDivConfig") < resume.index("call _TIM4_SetCounter") <
            resume.index("jp _TIM4_Cmd")):
        raise ValueError("Wake clock restoration does not precede timer restart")
    return {"outcome": "PASS", "vectors": vectors, "snapshot_bytes": 23,
            "scope": "linked vectors, ISR calls, critical sections and timer setup; no physical execution"}