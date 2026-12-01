from collections import deque
import json
from pathlib import Path


def write_image(directory, profile="Debug", *, metadata=True, map_has_uart=None, content=None):
    directory = Path(directory)
    directory.mkdir(parents=True)
    uart = profile == "Debug"
    (directory / "firmware.ihx").write_bytes(
        f":00000001FF {profile}\n".encode() if content is None else content)
    if metadata:
        (directory / "firmware-profile.json").write_text(
            json.dumps({"profile": profile, "uart_enabled": uart}))
    has_uart = uart if map_has_uart is None else map_has_uart
    (directory / "firmware.map").write_text("_platform_uart_init\n" if has_uart else "_main\n")
    return directory / "firmware.ihx"


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class Transport:
    def __init__(self, clock, responses=(), *, repeat=None, write_delay=0.0):
        self.clock = clock
        self.responses = deque(responses)
        self.repeat = repeat
        self.write_delay = write_delay
        self.calls = []
        self.stale = b"TEST:SVT-001:PASS\n"
        self.closed = False
        self.write_error = None
        self.read_error = None
        self.short_write = False

    def clear(self):
        self.calls.append("clear")
        self.stale = b""

    def write(self, payload, remaining):
        self.calls.append(("write", payload, remaining))
        self.clock.now += self.write_delay
        if self.write_error:
            raise self.write_error
        return len(payload) - int(self.short_write)

    def read(self, remaining):
        self.calls.append(("read", remaining))
        if self.read_error:
            raise self.read_error
        if self.stale:
            result, self.stale = self.stale, b""
            return result
        if self.responses:
            delay, payload = self.responses.popleft()
        elif self.repeat is not None:
            delay, payload = self.repeat
        else:
            delay, payload = remaining, b""
        self.clock.now += delay
        return payload

    def close(self):
        self.calls.append("close")
        self.closed = True