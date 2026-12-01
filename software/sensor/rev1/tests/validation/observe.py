"""Stimulus/observation evidence harness for SVT-002..007.

It never sends RUN, never invents a target PASS reply and never opens a UART for a
production image. Results come from operator/instrument measurements judged against the
approved criteria in cases.json plus, for the validation image only, a passive UART capture.
"""

import argparse
from dataclasses import asdict, dataclass
import hashlib
import importlib.metadata
import json
import math
from pathlib import Path
import platform
import re
import sys
import time
import uuid

if __package__:
    from .evidence import Evidence, TranscriptLimitError, timestamp
    from .image import BUILD_DIRECTORIES, ImageIdentityError, resolve_identity
    from .protocol import MAX_LINE_BYTES
else:
    from evidence import Evidence, TranscriptLimitError, timestamp
    from image import BUILD_DIRECTORIES, ImageIdentityError, resolve_identity
    from protocol import MAX_LINE_BYTES

ROOT = Path(__file__).resolve().parents[2]
EXIT_CODES = {"PASS": 0, "FAIL": 1, "NOT RUN": 2, "BLOCKED": 4}
PRECEDENCE = ("FAIL", "BLOCKED", "NOT RUN", "PASS")
CHUNK_LIMIT = 64
LOG_LINE = re.compile(r"LOG:TX:([0-9A-F]{10}):EVENT=(REED_OPEN|REED_CLOSED|SINGLE_PRESS|DOUBLE_PRESS|LONG_PRESS)")
COMMANDS = {0: "STATUS", 1: "PAIR", 2: "UNPAIR"}
REEDS = {1: "OPEN", 2: "CLOSED"}
CAUSE_FIELDS = {
    "REED_OPEN": ("STATUS", "OPEN"), "REED_CLOSED": ("STATUS", "CLOSED"),
    "SINGLE_PRESS": ("STATUS", None), "DOUBLE_PRESS": ("PAIR", None), "LONG_PRESS": ("UNPAIR", None),
}


@dataclass(frozen=True)
class Config:
    test_id: str = "SVT-003"
    image: str | None = None
    measurements: str | None = None
    port: str | None = None
    baud: int | None = None
    capture_seconds: float | None = None


def parse_log_line(line):
    try:
        match = LOG_LINE.fullmatch(line.decode("ascii"))
    except UnicodeDecodeError:
        return None
    if match is None:
        return None
    payload = bytes.fromhex(match.group(1))
    command = COMMANDS.get(payload[4] >> 6)
    reed = REEDS.get((payload[4] >> 4) & 3)
    cause = match.group(2)
    expected_command, expected_reed = CAUSE_FIELDS[cause]
    valid = (command is not None and reed is not None and command == expected_command and
             (expected_reed is None or reed == expected_reed))
    return {"payload": match.group(1), "cause": cause, "id": match.group(1)[:8], "command": command,
            "reed": reed, "battery": payload[4] & 15, "valid": valid}


class LineCollector:
    def __init__(self):
        self.buffer = bytearray()
        self.discarding = False
        self.overlong = 0

    def feed(self, chunk):
        lines = []
        for value in chunk:
            if value == 10:
                line, discarded = bytes(self.buffer), self.discarding
                self.buffer.clear()
                self.discarding = False
                if not discarded:
                    lines.append(line[:-1] if line.endswith(b"\r") else line)
            elif not self.discarding:
                if len(self.buffer) == MAX_LINE_BYTES:
                    self.buffer.clear()
                    self.discarding = True
                    self.overlong += 1
                else:
                    self.buffer.append(value)
        return lines


def capture(transport, clock, seconds, evidence):
    """Passive fixed-deadline capture: nothing is ever written and traffic never extends it."""
    deadline = clock() + seconds
    collector = LineCollector()
    result = {"events": [], "test_lines": [], "other_lines": 0, "bytes": 0, "failure": None}
    transport.clear()
    while deadline - clock() > 0:
        try:
            chunk = transport.read(deadline - clock())
        except OSError as error:
            result["failure"] = f"Transport read failed: {error}"
            break
        if len(chunk) > CHUNK_LIMIT:
            result["failure"] = "Transport exceeded receive chunk limit"
            break
        if not chunk:
            continue
        try:
            evidence.record("RX", chunk)
        except TranscriptLimitError as error:
            result["failure"] = str(error)
            break
        result["bytes"] += len(chunk)
        for line in collector.feed(chunk):
            event = parse_log_line(line)
            if event is not None:
                result["events"].append(event)
            elif line.startswith(b"TEST:"):
                result["test_lines"].append(line.decode("ascii", "replace")[:MAX_LINE_BYTES])
            else:
                result["other_lines"] += 1
    result["overlong_lines"] = collector.overlong
    return result


def source_digest(root=ROOT):
    digest = hashlib.sha256()
    count = 0
    paths = [root / "CMakeLists.txt", root / "CMakePresets.json"]
    for folder in ("src", "include", "cmake"):
        paths.extend(sorted(path for path in (root / folder).rglob("*") if path.is_file()))
    for path in paths:
        if path.is_file():
            digest.update(str(path.relative_to(root)).encode() + b"\0" + path.read_bytes() + b"\0")
            count += 1
    return {"sha256": digest.hexdigest(), "files": count}


def tool_versions():
    versions = {"python": platform.python_version(), "platform": platform.platform()}
    try:
        versions["pyserial"] = importlib.metadata.version("pyserial")
    except importlib.metadata.PackageNotFoundError:
        versions["pyserial"] = None
    return versions


def load_measurements(path):
    path = Path(path)
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict) or not isinstance(data.get("checks"), dict):
        raise ValueError("Measurements must be an object with a checks object")
    equipment = data.get("equipment", [])
    if not isinstance(equipment, list) or not all(isinstance(item, dict) and item.get("name") for item in equipment):
        raise ValueError("equipment must be a list of objects with a name")
    return data, path.parent


def raw_evidence(entry, base):
    files = entry.get("raw_files")
    if not isinstance(files, list) or not files or not all(isinstance(name, str) and name for name in files):
        raise ValueError("raw_files must list the captured evidence")
    records = []
    for name in files:
        path = (base / name).resolve()
        if base.resolve() not in path.parents or not path.is_file():
            raise ValueError(f"raw file missing or outside the evidence folder: {name}")
        records.append({"file": name, "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
    return records


def number(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool) and math.isfinite(value)


def criterion_missing(check):
    kind = check["kind"]
    if kind == "range":
        return not (number(check.get("min")) and number(check.get("max")))
    if kind in ("flag", "count"):
        return "expected" not in check or check["expected"] is None
    return False


def judge(check, value, unit):
    kind = check["kind"]
    if kind == "range":
        if not number(value) or unit != check["unit"]:
            raise ValueError(f"value must be a number in {check['unit']}")
        ok = check["min"] <= value <= check["max"]
        return ok, f"{value} {unit} outside {check['min']}..{check['max']} {unit}" if not ok else ""
    if kind == "flag":
        if not isinstance(value, bool):
            raise ValueError("value must be true or false")
        return value == check["expected"], f"observed {value}, expected {check['expected']}"
    if kind == "count":
        if not isinstance(value, int) or isinstance(value, bool) or value < 0:
            raise ValueError("value must be a non-negative integer")
        return value == check["expected"], f"observed {value}, expected {check['expected']}"
    if kind == "sequence":
        if (not isinstance(value, dict) or not isinstance(value.get("expected"), list) or
                not value["expected"] or not isinstance(value.get("observed"), list)):
            raise ValueError("value needs a non-empty expected list and an observed list")
        return value["expected"] == value["observed"], "observed sequence differs from expected"
    if kind == "report":
        if not number(value) or unit != check["unit"]:
            raise ValueError(f"value must be a number in {check['unit']}")
        return True, ""
    raise ValueError("unknown check kind")


def evaluate_check(check, entry, base, equipment, log):
    outcome = {"id": check["id"], "kind": check["kind"], "criterion": {
        key: check[key] for key in ("min", "max", "expected", "unit") if key in check}}
    if criterion_missing(check):
        return {**outcome, "outcome": "BLOCKED", "reason": "no approved criterion"}
    if check["kind"] == "log":
        return {**outcome, **evaluate_log(entry, log)}
    if entry is None:
        return {**outcome, "outcome": "NOT RUN", "reason": "measurement not provided"}
    if not isinstance(entry, dict):
        return {**outcome, "outcome": "NOT RUN", "reason": "invalid or incomplete evidence: entry must be an object"}
    try:
        if not isinstance(entry.get("instrument"), str) or not entry["instrument"]:
            raise ValueError("instrument missing")
        if entry["instrument"].lower() != "inspection" and entry["instrument"].lower() not in equipment:
            raise ValueError("instrument is not in the declared equipment list")
        if not isinstance(entry.get("calibration"), str) or not entry["calibration"]:
            raise ValueError("calibration reference missing")
        if not isinstance(entry.get("captured_at"), str) or not entry["captured_at"]:
            raise ValueError("captured_at missing")
        for name in check.get("needs_conditions", []):
            if not (isinstance(entry.get("conditions"), dict) and entry["conditions"].get(name) not in (None, "")):
                raise ValueError(f"condition not recorded: {name}")
        outcome["raw_files"] = raw_evidence(entry, base)
        ok, reason = judge(check, entry.get("value"), entry.get("unit"))
    except ValueError as error:
        return {**outcome, "outcome": "NOT RUN", "reason": f"invalid or incomplete evidence: {error}"}
    outcome.update({"value": entry["value"], "instrument": entry["instrument"]})
    return {**outcome, "outcome": "PASS" if ok else "FAIL", "reason": "" if ok else reason}


def evaluate_log(entry, log):
    if log is None:
        return {"outcome": "NOT RUN", "reason": "no serial capture of the validation image"}
    if log["failure"]:
        return {"outcome": "FAIL", "reason": log["failure"]}
    expected = entry.get("value", {}).get("expected") if isinstance(entry, dict) and isinstance(entry.get("value"), dict) else None
    if not isinstance(expected, list) or not expected:
        return {"outcome": "NOT RUN", "reason": "expected LOG sequence not provided"}
    if not all(event["valid"] for event in log["events"]):
        return {"outcome": "FAIL", "reason": "a LOG line had inconsistent payload fields"}
    observed = [{"cause": event["cause"], "payload": event["payload"]} for event in log["events"]]
    if observed != expected:
        return {"outcome": "FAIL", "reason": "captured LOG sequence differs from expected", "observed": observed}
    return {"outcome": "PASS", "reason": "", "observed": observed}


def aggregate(results):
    for name in PRECEDENCE:
        if any(item["outcome"] == name for item in results):
            return name
    return "NOT RUN"


def run(config, output, *, transport_factory=None, clock=time.monotonic, evidence_factory=Evidence,
        command=None, image_directories=BUILD_DIRECTORIES, root=ROOT):
    started_at = timestamp()
    evidence = None
    transport = None
    try:
        cases = json.loads(Path(__file__).with_name("cases.json").read_text(encoding="utf-8"))
        case = cases.get(config.test_id)
        if case is None or case.get("mode") != "observation":
            raise ValueError("Not an observation case; SVT-001 uses runner.py")
        limit = case["capture_seconds"]
        seconds = limit if config.capture_seconds is None else config.capture_seconds
        if not math.isfinite(seconds) or not 0 < seconds <= limit:
            raise ValueError(f"Capture time must be positive and at most {limit} s")
        if config.baud is not None and (config.baud <= 0 or not config.port):
            raise ValueError("Baud needs a port and must be positive")
        if config.port and not config.baud:
            raise ValueError("A port needs an explicit baud")
        identity, reason = None, ""
        try:
            identity = resolve_identity(config.image, None, image_directories)
        except ImageIdentityError as error:
            reason = f"Firmware image identity unavailable: {error}"
        if identity is None and not reason:
            reason = "Firmware image not provided"
        if identity is not None and identity.profile not in case["profiles"]:
            reason = f"{config.test_id} needs a {'/'.join(case['profiles'])} image, not {identity.profile}"
        serial_wanted = bool(config.port)
        if serial_wanted and (identity is None or identity.profile != "Debug" or case["uart"] != "log-when-debug"):
            raise ValueError("Serial capture is only allowed for a Debug image on a log-capable case; "
                             "production images have no UART and must stay silent")
        measurements, base = {"checks": {}, "equipment": []}, Path(".")
        if config.measurements:
            measurements, base = load_measurements(config.measurements)
        equipment = {item["name"].lower() for item in measurements.get("equipment", [])}
        evidence = evidence_factory(output)
        log, started, failure = None, False, None
        if serial_wanted and not reason:
            try:
                transport = (transport_factory or default_transport)(config)
            except (OSError, ImportError) as error:
                failure = f"Serial prerequisite unavailable: {error}"
            else:
                started = True
                try:
                    log = capture(transport, clock, seconds, evidence)
                except TranscriptLimitError as error:
                    log = {"events": [], "test_lines": [], "other_lines": 0, "bytes": 0, "failure": str(error)}
        checks = []
        if not reason:
            for check in case["checks"]:
                if "applies" in check and identity.profile not in check["applies"]:
                    continue
                entry = measurements["checks"].get(check["id"])
                checks.append(evaluate_check(check, entry, base, equipment, log))
            if log is not None:
                bad = bool(log["test_lines"])
                checks.append({"id": "no_test_responses", "kind": "flag", "outcome": "FAIL" if bad else "PASS",
                               "reason": "target sent a TEST response to a passive capture" if bad else ""})
                if log["failure"]:
                    checks.append({"id": "capture_completed", "kind": "flag", "outcome": "FAIL",
                                   "reason": log["failure"]})
            outcome = aggregate(checks)
            reason = "; ".join(f"{item['id']}: {item['reason']}" for item in checks
                               if item["outcome"] != "PASS") or ""
        else:
            outcome = "NOT RUN"
        if failure:
            reason = (reason + "; " if reason else "") + failure
        exit_code = EXIT_CODES[outcome]
        summary = {
            "test_id": config.test_id, "requirements": case["requirements"], "mode": "observation",
            "outcome": outcome, "reason": reason, "exit_code": exit_code, "started": started,
            "started_at": started_at, "finished_at": timestamp(), "configuration": asdict(config),
            "firmware_image": asdict(identity) if identity else None,
            "source": source_digest(root), "tool_versions": tool_versions(),
            "serial_settings": {"port": config.port, "baud": config.baud, "data_bits": 8, "parity": "N",
                                "stop_bits": 1, "flow_control": "none", "write": "never"},
            "capture_seconds": seconds, "equipment": measurements.get("equipment", []),
            "stimuli": measurements.get("stimuli", []), "checks": checks,
            "log_events": log["events"] if log else None,
            "command": command if command is not None else sys.argv,
        }
        evidence.finish(summary)
        print(f"{config.test_id}: {outcome}" + (f": {reason}" if reason else ""),
              file=sys.stdout if exit_code == 0 else sys.stderr)
        return exit_code
    except (OSError, ValueError, TypeError, KeyError) as error:
        print(f"Runner error: {error}", file=sys.stderr)
        return 3
    finally:
        if transport is not None:
            try:
                transport.close()
            except OSError as error:
                print(f"Transport cleanup error: {error}", file=sys.stderr)
        if evidence is not None:
            try:
                evidence.close()
            except OSError as error:
                print(f"Evidence cleanup error: {error}", file=sys.stderr)


def default_transport(config):
    if __package__:
        from .runner import SerialTransport
    else:
        from runner import SerialTransport
    return SerialTransport(type("Settings", (), {"port": config.port, "baud": config.baud, "timeout": 0.1})())


class ArgumentParser(argparse.ArgumentParser):
    def error(self, message):
        self.print_usage(sys.stderr)
        self.exit(3, f"Runner error: {message}\n")


def main(argv=None):
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--test-id", required=True)
    parser.add_argument("--image", help="Flashed firmware.ihx; profile comes from its build metadata")
    parser.add_argument("--measurements", help="JSON of instrument measurements and raw evidence files")
    parser.add_argument("--port", help="Passive capture port, Debug image only")
    parser.add_argument("--baud", type=int)
    parser.add_argument("--capture-seconds", type=float)
    parser.add_argument("--output", type=Path, default=Path("build/evidence") / str(uuid.uuid4()))
    args = parser.parse_args(argv)
    config = Config(args.test_id, args.image, args.measurements, args.port, args.baud, args.capture_seconds)
    return run(config, args.output, command=sys.argv if argv is None else argv)


if __name__ == "__main__":
    raise SystemExit(main())
