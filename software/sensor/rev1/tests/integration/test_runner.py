from contextlib import redirect_stderr, redirect_stdout
from hashlib import sha256
from io import StringIO
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import time
import unittest
from unittest.mock import patch

from tests.support.serial_fake import Clock, Transport, write_image
from tests.validation.evidence import Evidence
from tests.validation.runner import Config, main, run


class RunnerCase(unittest.TestCase):
    def setUp(self):
        self.temporary = TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.clock = Clock()
        self.image = str(self.make_image("Debug"))
        self.config = Config(port="fake", baud=9600, image=self.image)

    def make_image(self, profile, name=None, **options):
        return write_image(self.root / (name or profile.lower()), profile, **options)

    def invoke(self, transport, **kwargs):
        result = run(self.config, self.root / "run", transport_factory=lambda config: transport,
                     clock=self.clock, command=["host-test"], **kwargs)
        summary = json.loads((self.root / "run/summary.json").read_text())
        print("SIMULATED SUMMARY: " + json.dumps(summary, sort_keys=True))
        print("SIMULATED UART: " + (self.root / "run/uart.jsonl").read_text())
        print(f"TRANSPORT CALLS: {transport.calls}")
        return result, summary


class CompositionTests(RunnerCase):
    def test_SWR005_SWR006_fresh_matching_pass(self):
        transport = Transport(self.clock, [(0.01, b"LOG:noise\n"),
                                          (0.01, b"TEST:SVT-002:PASS\n"),
                                          (0.01, b"TEST:SVT-001:PA"), (0.01, b"SS\n")])
        result, summary = self.invoke(transport)
        self.assertEqual(0, result)
        self.assertEqual("PASS", summary["outcome"])
        self.assertEqual("simulated", summary["mode"])
        self.assertEqual("clear", transport.calls[0])
        self.assertEqual(("write", b"RUN:SVT-001\n", 5), transport.calls[1])
        self.assertEqual(1, sum(isinstance(call, tuple) and call[0] == "write"
                    for call in transport.calls))
        self.assertTrue(transport.closed)
        self.assertGreaterEqual(sum(isinstance(call, tuple) and call[0] == "read"
                                    for call in transport.calls), 4)

    def test_SWR031_event_logs_never_satisfy_or_block_a_result(self):
        log = b"LOG:TX:123456782C:EVENT=REED_CLOSED\n"
        transport = Transport(self.clock, [(0.01, log), (0.01, b"TEST:SVT-002:PASS\n"),
                                          (0.01, log[:14]), (0.01, log[14:]),
                                          (0.01, b"TEST:SVT-001:PASS:LOG\n"),
                                          (0.01, b"TEST:SVT-001:PASS\n")])
        result, summary = self.invoke(transport)
        self.assertEqual((0, "PASS"), (result, summary["outcome"]))
        silent = Transport(self.clock, [(0.5, log)] * 12)
        self.config = Config(port="fake", baud=9600, image=self.image)
        result = run(self.config, self.root / "logs-only", transport_factory=lambda c: silent,
                     clock=self.clock)
        self.assertEqual(1, result)
        self.assertIn("Timeout", json.loads((self.root / "logs-only/summary.json").read_text())["reason"])

    def test_SWR006_matching_failure(self):
        result, summary = self.invoke(Transport(self.clock, [(0.01, b"TEST:SVT-001:FAIL:detail\n")]))
        self.assertEqual(1, result)
        self.assertEqual("detail", summary["reason"])


class TransportFailureTests(RunnerCase):
    def test_SWR007_real_clock_deadline(self):
        for payload in (b"", b"LOG:noise\n"):
            class LiveTransport:
                def __init__(self):
                    self.next_record = 0.0

                def clear(self):
                    pass

                def write(self, data, remaining):
                    return len(data)

                def read(self, remaining):
                    now = time.monotonic()
                    if now >= self.next_record:
                        self.next_record = now + 0.001
                        return payload
                    return b""

                def close(self):
                    pass

            output = self.root / ("noise" if payload else "silence")
            start = time.monotonic()
            result = run(Config(port="fake", baud=9600, timeout=0.1, image=self.image),
                         output, transport_factory=lambda config: LiveTransport())
            elapsed = time.monotonic() - start
            self.assertEqual(1, result)
            self.assertLessEqual(elapsed, 1.1)
            summary = json.loads((output / "summary.json").read_text())
            self.assertIn("Timeout", summary["reason"])
            print(f"IT-006 {output.name}: elapsed={elapsed:.6f}s")

    def test_SWR007_transport_loss_and_short_write(self):
        for operation in ("write", "read", "short"):
            with self.subTest(operation=operation):
                transport = Transport(self.clock)
                if operation == "short":
                    transport.short_write = True
                else:
                    setattr(transport, operation + "_error", OSError("Disconnected"))
                result = run(self.config, self.root / operation,
                             transport_factory=lambda config: transport, clock=self.clock)
                self.assertEqual(1, result)
                self.assertTrue(transport.closed)


class PrerequisiteTests(RunnerCase):
    def test_SWR008_missing_settings(self):
        with patch("tests.validation.runner.SerialTransport") as factory:
            result = run(Config(), self.root / "run")
            factory.assert_not_called()
        self.assertEqual(2, result)
        summary = json.loads((self.root / "run/summary.json").read_text())
        self.assertEqual("NOT RUN", summary["outcome"])
        self.assertFalse(summary["started"])

    def test_SWR008_device_unavailable(self):
        for error in (FileNotFoundError("Missing port"), PermissionError("Denied")):
            with self.subTest(error=error):
                def unavailable(config):
                    raise error
                result = run(self.config, self.root / type(error).__name__, transport_factory=unavailable)
                self.assertEqual(2, result)

    def attempt(self, name, config, **kwargs):
        created = []

        def factory(unused):
            created.append(True)
            return Transport(self.clock, [(0.01, b"TEST:SVT-001:PASS\n")])

        result = run(config, self.root / name, transport_factory=factory, clock=self.clock, **kwargs)
        summary = json.loads((self.root / name / "summary.json").read_text())
        return result, summary, created

    def test_SWR008_production_image_is_not_run_before_serial_traffic(self):
        release = str(self.make_image("Release"))
        with patch("tests.validation.runner.SerialTransport") as factory:
            result = run(Config(port="fake", baud=9600, image=release), self.root / "prod-run")
            factory.assert_not_called()
        summary = json.loads((self.root / "prod-run/summary.json").read_text())
        self.assertEqual(2, result)
        self.assertEqual("NOT RUN", summary["outcome"])
        self.assertFalse(summary["started"])
        self.assertIn("no UART", summary["reason"])
        self.assertEqual("Release", summary["firmware_image"]["profile"])
        self.assertFalse(summary["firmware_image"]["uart_enabled"])
        self.assertEqual("", (self.root / "prod-run/uart.jsonl").read_text())

    def test_SWR008_unknown_or_inconsistent_identity_is_not_run(self):
        cases = {
            "metadata-missing": Config(port="fake", baud=9600,
                                       image=str(self.make_image("Debug", "nometa", metadata=False))),
            "empty-image": Config(port="fake", baud=9600,
                                  image=str(self.make_image("Debug", "empty", content=b""))),
            "debug-with-release-map": Config(port="fake", baud=9600, image=str(
                self.make_image("Debug", "dbgmap", map_has_uart=False))),
            "release-with-uart-map": Config(port="fake", baud=9600, image=str(
                self.make_image("Release", "relmap", map_has_uart=True))),
            "absent-image": Config(port="fake", baud=9600, image=str(self.root / "absent.ihx")),
            "not-a-checksum": Config(port="fake", baud=9600, firmware_id="simulated-image"),
            "unmatched-checksum": Config(port="fake", baud=9600, firmware_id="0" * 64),
        }
        for name, config in cases.items():
            with self.subTest(case=name):
                result, summary, created = self.attempt(name, config, image_directories=())
                self.assertEqual(2, result)
                self.assertEqual("NOT RUN", summary["outcome"])
                self.assertFalse(summary["started"])
                self.assertEqual([], created)
                self.assertIsNone(summary["firmware_image"])

    def test_SWR008_checksum_selects_the_built_profile(self):
        release = self.make_image("Release", "built-release")
        debug = self.make_image("Debug", "built-debug")
        directories = (release.parent, debug.parent)
        result, summary, created = self.attempt(
            "by-release", Config(port="fake", baud=9600,
                                 firmware_id=sha256(release.read_bytes()).hexdigest().upper()),
            image_directories=directories)
        self.assertEqual((2, "NOT RUN", []), (result, summary["outcome"], created))
        result, summary, created = self.attempt(
            "by-debug", Config(port="fake", baud=9600,
                               firmware_id=sha256(debug.read_bytes()).hexdigest()),
            image_directories=directories)
        self.assertEqual((0, "PASS", [True]), (result, summary["outcome"], created))
        self.assertEqual("Debug", summary["firmware_image"]["profile"])

    def test_SWR008_no_editor_task_depends_on_flashing(self):
        tasks = json.loads((Path(__file__).resolve().parents[2] / ".vscode/tasks.json").read_text())["tasks"]
        flashing = {task["label"] for task in tasks if "flash.sh" in task.get("command", "")}
        self.assertEqual({"Flash", "Flash Validation"}, flashing)
        for task in tasks:
            self.assertFalse(flashing & set(task.get("dependsOn", [])), task["label"])
        validation = next(task for task in tasks if task["label"] == "Target Validation")
        self.assertNotIn("dependsOn", validation)
        self.assertIn("--image", validation["args"])

    def test_SWR008_cli_invalid_settings(self):
        with self.assertRaises(SystemExit) as result:
            main(["--baud", "invalid"])
        self.assertEqual(3, result.exception.code)
        self.assertEqual(3, run(Config(test_id="unknown"), self.root / "unknown"))
        self.assertEqual(3, run(Config(baud=-1), self.root / "baud"))


class EvidenceTests(RunnerCase):
    def test_SWR009_failure_and_not_run_metadata(self):
        for outcome, config, expected in (("FAIL", self.config, 1), ("NOT RUN", Config(), 2)):
            output = self.root / outcome
            transport = Transport(self.clock, [(0.01, b"TEST:SVT-001:FAIL:detail\n")])
            result = run(config, output, transport_factory=lambda config: transport, clock=self.clock)
            summary = json.loads((output / "summary.json").read_text())
            self.assertEqual(expected, result)
            self.assertEqual(outcome, summary["outcome"])
            self.assertTrue(summary["reason"])
            self.assertEqual("simulated", summary["mode"])
            for field in ("test_id", "requirements", "command", "configuration", "environment",
                          "firmware_id", "serial_settings", "started_at", "finished_at",
                          "elapsed_seconds", "transcript"):
                self.assertIn(field, summary)
            if outcome == "NOT RUN":
                self.assertIsNone(summary["firmware_id"])
                self.assertIsNone(summary["serial_settings"]["port"])
                self.assertEqual([], transport.calls)
            print("SIMULATED SUMMARY: " + json.dumps(summary, sort_keys=True))

    def test_SWR009_metadata_and_transcript(self):
        result, summary = self.invoke(Transport(self.clock, [(0.1, b"TEST:SVT-001:PASS\n")]))
        self.assertEqual(0, result)
        for field in ("test_id", "requirements", "command", "configuration", "environment",
                      "outcome", "reason", "mode", "firmware_id", "serial_settings",
                      "started_at", "finished_at", "elapsed_seconds", "transcript"):
            self.assertIn(field, summary)
        self.assertEqual(["SWR-006", "SWR-009", "SWR-011"], summary["requirements"])
        self.assertEqual(sha256(Path(self.image).read_bytes()).hexdigest(), summary["firmware_id"])
        self.assertEqual("Debug", summary["firmware_image"]["profile"])
        self.assertTrue(summary["firmware_image"]["uart_enabled"])
        records = [json.loads(line) for line in Path(summary["transcript"]).read_text().splitlines()]
        self.assertEqual(["TX", "RX"], [record["direction"] for record in records])
        self.assertTrue(all(record["timestamp"] for record in records))
        self.assertEqual(b"RUN:SVT-001\n", bytes.fromhex(records[0]["hex"]))

    def test_SWR009_evidence_errors_never_pass(self):
        for operation in ("open", "record", "finish"):
            with self.subTest(operation=operation):
                transport = Transport(self.clock, [(0.01, b"TEST:SVT-001:PASS\n")])
                class BrokenEvidence(Evidence):
                    def __init__(self, directory):
                        if operation == "open":
                            raise OSError("Output unavailable")
                        super().__init__(directory)

                    def record(self, direction, payload):
                        if operation == "record":
                            raise OSError("Disk write failed")
                        super().record(direction, payload)

                    def finish(self, summary):
                        if operation == "finish":
                            raise OSError("Summary failed")
                        super().finish(summary)
                diagnostics = StringIO()
                with redirect_stderr(diagnostics), redirect_stdout(StringIO()):
                    result = run(self.config, self.root / operation, transport_factory=lambda config: transport,
                                 clock=self.clock, evidence_factory=BrokenEvidence)
                self.assertEqual(3, result)
                self.assertIn("Runner error", diagnostics.getvalue())

    def test_SWR009_does_not_overwrite_evidence(self):
        self.invoke(Transport(self.clock, [(0.1, b"TEST:SVT-001:PASS\n")]))
        original = (self.root / "run/summary.json").read_bytes()
        self.assertEqual(3, run(self.config, self.root / "run"))
        self.assertEqual(original, (self.root / "run/summary.json").read_bytes())


if __name__ == "__main__":
    unittest.main(verbosity=2)