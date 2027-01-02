import argparse
from dataclasses import asdict, dataclass
import json
import math
from pathlib import Path
import platform
import sys
import time
import uuid

if __package__:
    from .evidence import Evidence, TranscriptLimitError, timestamp
    from .image import BUILD_DIRECTORIES, ImageIdentityError, resolve_identity
    from .protocol import ResponseParser
else:
    from evidence import Evidence, TranscriptLimitError, timestamp
    from image import BUILD_DIRECTORIES, ImageIdentityError, resolve_identity
    from protocol import ResponseParser


@dataclass(frozen=True)
class Config:
    test_id: str = "SVT-001"
    port: str | None = None
    baud: int | None = None
    timeout: float = 5.0
    firmware_id: str | None = None
    image: str | None = None


class SerialTransport:
    def __init__(self, config):
        import serial
        self.serial = serial.Serial(
            port=config.port, baudrate=config.baud, bytesize=serial.EIGHTBITS,
            parity=serial.PARITY_NONE, stopbits=serial.STOPBITS_ONE,
            timeout=config.timeout, write_timeout=config.timeout,
            xonxoff=False, rtscts=False, dsrdtr=False, exclusive=True,
        )

    def clear(self):
        self.serial.reset_input_buffer()

    def write(self, payload, remaining):
        self.serial.write_timeout = remaining
        return self.serial.write(payload)

    def read(self, remaining):
        self.serial.timeout = remaining
        return self.serial.read(min(max(self.serial.in_waiting, 1), 64))

    def close(self):
        self.serial.close()


def execute_attempt(config, transport, evidence, clock):
    parser = ResponseParser(config.test_id)
    deadline = clock() + config.timeout
    request = f"RUN:{config.test_id}\n".encode("ascii")
    remaining = deadline - clock()
    if remaining <= 0:
        return "FAIL", "Timeout before write"
    try:
        written = transport.write(request, remaining)
    except OSError as error:
        return "FAIL", f"Transport write failed: {error}"
    if written != len(request):
        return "FAIL", "Incomplete request write"
    evidence.record("TX", request)
    while True:
        remaining = deadline - clock()
        if remaining <= 0:
            return "FAIL", "Timeout awaiting response"
        try:
            chunk = transport.read(remaining)
        except OSError as error:
            return "FAIL", f"Transport read failed: {error}"
        if clock() >= deadline:
            return "FAIL", "Timeout awaiting response"
        if len(chunk) > 64:
            return "FAIL", "Transport exceeded receive chunk limit"
        if chunk:
            evidence.record("RX", chunk)
            result = parser.feed(chunk)
            if result is not None:
                if clock() >= deadline:
                    return "FAIL", "Timeout evaluating response"
                return result


def run(config, output, *, transport_factory=None, clock=time.monotonic,
        evidence_factory=Evidence, command=None, image_directories=BUILD_DIRECTORIES):
    started_at = timestamp()
    start = clock()
    evidence = None
    transport = None
    started = False
    try:
        if not math.isfinite(config.timeout) or config.timeout <= 0:
            raise ValueError("Timeout must be positive and finite")
        if config.baud is not None and config.baud <= 0:
            raise ValueError("Baud must be positive")
        cases = json.loads(Path(__file__).with_name("cases.json").read_text(encoding="utf-8"))
        if config.test_id not in cases:
            raise ValueError("Unknown test ID")
        if cases[config.test_id].get("mode") != "smoke":
            raise ValueError("No RUN command exists for this case; use observe.py")
        ResponseParser(config.test_id)
        evidence = evidence_factory(output)
        outcome, reason = "NOT RUN", "Missing port, baud, or compatible firmware identifier"
        identity = None
        ready = False
        if config.image or config.firmware_id:
            try:
                identity = resolve_identity(config.image, config.firmware_id, image_directories)
            except ImageIdentityError as error:
                reason = f"Firmware image identity unavailable: {error}"
            else:
                if not identity.uart_enabled:
                    reason = f"{identity.profile} (production) image has no UART; use the Debug validation image"
                else:
                    ready = bool(config.port and config.baud)
        if ready:
            try:
                transport = (transport_factory or SerialTransport)(config)
                transport.clear()
            except (OSError, ImportError) as error:
                reason = f"Serial prerequisite unavailable: {error}"
            else:
                started = True
                try:
                    outcome, reason = execute_attempt(config, transport, evidence, clock)
                except TranscriptLimitError as error:
                    outcome, reason = "FAIL", str(error)
            finally:
                if transport is not None:
                    try:
                        transport.close()
                    except OSError as error:
                        outcome = "FAIL" if started else "NOT RUN"
                        reason = f"Transport close failed: {error}"
                    transport = None
        exit_code = {"PASS": 0, "FAIL": 1, "NOT RUN": 2}[outcome]
        summary = {
            "test_id": config.test_id,
            "requirements": cases[config.test_id]["requirements"],
            "mode": "simulated" if transport_factory is not None else "real",
            "outcome": outcome, "reason": reason, "exit_code": exit_code,
            "started": started, "started_at": started_at, "finished_at": timestamp(),
            "elapsed_seconds": clock() - start,
            "configuration": asdict(config),
            "serial_settings": {"baud": config.baud, "data_bits": 8, "parity": "N",
                                "stop_bits": 1, "flow_control": "none", "port": config.port},
            "firmware_id": identity.sha256 if identity else config.firmware_id,
            "firmware_image": asdict(identity) if identity else None,
            "environment": {"python": platform.python_version(), "platform": platform.platform()},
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


class ArgumentParser(argparse.ArgumentParser):
    def error(self, message):
        self.print_usage(sys.stderr)
        self.exit(3, f"Runner error: {message}\n")


def main(argv=None):
    parser = ArgumentParser(description="Explicit UART validation of compatible STM8 test firmware")
    parser.add_argument("--test-id", default="SVT-001")
    parser.add_argument("--port")
    parser.add_argument("--baud", type=int)
    parser.add_argument("--timeout", type=float, default=5.0)
    parser.add_argument("--firmware-id")
    parser.add_argument("--image", help="Flashed firmware.ihx; its profile is read from build metadata")
    parser.add_argument("--output", type=Path, default=Path("build/evidence") / str(uuid.uuid4()))
    args = parser.parse_args(argv)
    config = Config(args.test_id, args.port, args.baud, args.timeout, args.firmware_id, args.image)
    return run(config, args.output, command=sys.argv if argv is None else argv)


if __name__ == "__main__":
    raise SystemExit(main())