import re

MAX_LINE_BYTES = 256
TEST_ID = re.compile(r"[A-Za-z0-9-]+", re.ASCII)


class ResponseParser:
    def __init__(self, test_id):
        if TEST_ID.fullmatch(test_id) is None:
            raise ValueError("Invalid test ID")
        self.test_id = test_id
        self.buffer = bytearray()
        self.discarding = False

    def feed(self, chunk):
        for value in chunk:
            if value == 10:
                line = bytes(self.buffer)
                self.buffer.clear()
                discarded = self.discarding
                self.discarding = False
                if discarded:
                    continue
                if line.endswith(b"\r"):
                    line = line[:-1]
                result = self._parse(line)
                if result is not None:
                    return result
            elif not self.discarding:
                if len(self.buffer) == MAX_LINE_BYTES:
                    self.buffer.clear()
                    self.discarding = True
                else:
                    self.buffer.append(value)
        return None

    def _parse(self, line):
        if any(value < 32 or value > 126 for value in line):
            return None
        prefix = f"TEST:{self.test_id}:".encode("ascii")
        if not line.startswith(prefix):
            return None
        record = line[len(prefix):]
        if record == b"PASS":
            return "PASS", ""
        if record.startswith(b"FAIL:") and len(record) > 5:
            return "FAIL", record[5:].decode("ascii")
        return None