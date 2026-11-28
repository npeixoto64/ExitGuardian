from collections import deque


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