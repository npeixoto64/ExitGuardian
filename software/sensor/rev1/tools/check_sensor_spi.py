"""IT-014/ANA-005 SPI adapter assembly inspection; no target execution."""

import re

from check_sensor_board import instructions

SPI_INIT = "\n".join(["push #0x07", "push #0x02", "push #0x00", "push #0x00",
                      "push #0x00", "push #0x04", "push #0x18", "clr a",
                      "ldw x, #0x5200", "call _SPI_Init"])


def _functions(code):
    names = re.findall(r"^(_\w+):$", code, re.MULTILINE)
    bodies = re.split(r"^_\w+:$", code, flags=re.MULTILINE)[1:]
    return dict(zip(names, bodies))


def _forward_only(name, body):
    lines = body.splitlines()
    labels = {line[:-1]: index for index, line in enumerate(lines) if re.fullmatch(r"\d+\$:", line)}
    for index, line in enumerate(lines):
        match = re.fullmatch(r"j\w+ (\d+\$)", line)
        if match and labels.get(match.group(1), index + 1) <= index:
            raise ValueError("SPI " + name + " contains a backward branch")


def check_spi(assembly):
    code = instructions(assembly)
    functions = _functions(code)
    cancel = functions["_platform_spi_cancel"]
    start = functions["_platform_spi_start"]
    poll = functions["_platform_spi_poll"]
    allowed = {"SPI_Cmd", "SPI_ReceiveData", "SPI_SendData", "SPI_DeInit", "SPI_Init",
               "platform_spi_cancel"}
    if not set(re.findall(r"call _(\w+)", code)) <= allowed:
        raise ValueError("SPI adapter calls outside SPI driver (CSn/GPIO/interrupts belong elsewhere)")
    for name, body in (("cancel", cancel), ("start", start), ("poll", poll)):
        _forward_only(name, body)
    order = ["clr a\nldw x, #0x5200\ncall _SPI_Cmd", "call _SPI_ReceiveData",
             "ld a, 0x5203", "call _SPI_DeInit", SPI_INIT, "clr _transfer_length+0",
             "ldw _transmit_buffer+0, x", "ldw _receive_buffer+0, x"]
    if any(token not in cancel for token in order):
        raise ValueError("SPI abort cleanup is incomplete")
    positions = [cancel.index(token) for token in order]
    if positions != sorted(positions):
        raise ValueError("SPI abort must disable, read DR then SR, reset/reinitialize and release buffers")
    if cancel.count("call _SPI_Cmd") != 1 or "ld a, #0x01" in cancel.split("call _SPI_Init")[0]:
        raise ValueError("SPI abort must leave the peripheral disabled")
    for token in ("bcp a, #0xf1", "bcp a, #0x02", "cp a, #0x30", "tnz _transfer_length+0",
                  "ld a, #0x01\nldw x, #0x5200\ncall _SPI_Cmd"):
        if token not in start:
            raise ValueError("SPI start status/capacity/ownership check missing: " + token)
    if not (start.index("ldw _started+2, x") < start.index("call _SPI_Cmd") <
            start.index("call _SPI_SendData")) or start.count("call _SPI_SendData") != 1:
        raise ValueError("SPI deadline must start before the first byte is clocked")
    for token in ("subw y, _started+2", "sbc a, _started+1", "sbc a, _started+0",
                  "ldw x, #0x000a", "cpw x, #0x000a", "bcp a, #0x70",
                  "and a, #0x82\ncp a, #0x02"):
        if token not in poll:
            raise ValueError("SPI deadline, fault or completion check missing: " + token)
    if poll.count("ld a, 0x5203") != 1:
        raise ValueError("SPI poll must use one status snapshot")
    if re.search(r"_started\+\d+,", poll):
        raise ValueError("SPI poll changes its deadline")
    counts = {name: poll.count("call _" + name)
              for name in ("SPI_ReceiveData", "SPI_SendData", "platform_spi_cancel")}
    if counts != {"SPI_ReceiveData": 1, "SPI_SendData": 1, "platform_spi_cancel": 1}:
        raise ValueError("SPI poll must move one byte per call and share one abort path")
    return {"outcome": "PASS", "transfer_deadline_ms": 10, "capacity_bytes": 48,
            "fault_mask": "0x70 (CRCERR|MODF|OVR)", "start_mask": "0xf1 (BSY|OVR|MODF|CRCERR|RXNE)",
            "abort": "disable, DR then SR, DeInit/Init, buffers released",
            "scope": "generated control-flow/register inspection; physical SPI and radio NOT RUN"}


def check_negatives(assembly):
    def mutate(pattern, replacement):
        return re.sub(pattern, replacement, assembly, count=1)

    mutations = [mutate(r"bcp\s+a, #0xf1", "bcp\ta, #0xf0"),
                 mutate(r"bcp\s+a, #0x70", "bcp\ta, #0x30"),
                 mutate(r"and\s+a, #0x82", "and\ta, #0x80"),
                 mutate(r"ldw\s+x, #0x000a", "ldw\tx, #0x0064"),
                 mutate(r"call\s+_SPI_DeInit", "call\t_SPI_Cmd"),
                 mutate(r"push\s+#0x18", "push\t#0x10"),
                 mutate(r"call\s+_SPI_ReceiveData", "call\t_GPIO_SetBits"),
                 mutate(r"call\s+_platform_spi_cancel",
                        "00001$:\n\tcall\t_platform_spi_cancel\n\tjra\t00001$")]
    for changed in mutations:
        if changed == assembly:
            raise ValueError("SPI inspection negative did not mutate generated code")
        try:
            check_spi(changed)
        except ValueError:
            continue
        raise ValueError("SPI inspection accepted an invalid adapter")
    return len(mutations)
