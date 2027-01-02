from datetime import datetime, timezone
import json
from pathlib import Path

TRANSCRIPT_LIMIT = 1024 * 1024


def timestamp():
    return datetime.now(timezone.utc).isoformat()


class TranscriptLimitError(Exception):
    pass


class Evidence:
    def __init__(self, directory):
        self.directory = Path(directory)
        self.directory.mkdir(parents=True, exist_ok=False)
        self.path = self.directory / "uart.jsonl"
        self.stream = self.path.open("xb")
        self.size = 0

    def record(self, direction, payload):
        record = {"timestamp": timestamp(), "direction": direction, "hex": payload.hex()}
        encoded = (json.dumps(record, sort_keys=True) + "\n").encode("utf-8")
        if self.size + len(encoded) >= TRANSCRIPT_LIMIT:
            raise TranscriptLimitError("Transcript size limit reached")
        self.stream.write(encoded)
        self.stream.flush()
        self.size += len(encoded)

    def finish(self, summary):
        self.stream.close()
        summary["transcript"] = str(self.path.resolve())
        with (self.directory / "summary.json").open("x", encoding="utf-8") as destination:
            json.dump(summary, destination, indent=2, sort_keys=True, allow_nan=False)
            destination.write("\n")

    def close(self):
        self.stream.close()