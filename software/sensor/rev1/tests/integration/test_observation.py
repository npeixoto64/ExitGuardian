from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
import json
import time
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tests.support.serial_fake import Clock, Transport, write_image
from tests.validation import observe
from tests.validation.evidence import Evidence, TranscriptLimitError
from tests.validation.observe import Config, parse_log_line, run
from tests.validation import runner

CASES = json.loads((Path(observe.__file__).with_name("cases.json")).read_text())
OBSERVATION_CASES = ["SVT-002", "SVT-003", "SVT-004", "SVT-005", "SVT-006", "SVT-007"]
LOG_CLOSED = b"LOG:TX:123456782C:EVENT=REED_CLOSED\n"
LOG_SINGLE = b"LOG:TX:123456782C:EVENT=SINGLE_PRESS\n"
EXPECTED = [{"cause": "REED_CLOSED", "payload": "123456782C"},
            {"cause": "SINGLE_PRESS", "payload": "123456782C"}]


class LogParserTests(unittest.TestCase):
    def test_SWR031_valid_lines_decode_all_five_causes(self):
        for cause, command, reed in (("REED_OPEN", "STATUS", "OPEN"), ("REED_CLOSED", "STATUS", "CLOSED"),
                                     ("SINGLE_PRESS", "STATUS", None), ("DOUBLE_PRESS", "PAIR", None),
                                     ("LONG_PRESS", "UNPAIR", None)):
            payload = {"STATUS": 0x00, "PAIR": 0x40, "UNPAIR": 0x80}[command]
            payload |= {"OPEN": 0x10, "CLOSED": 0x20, None: 0x20}[reed] | 0x0C
            line = f"LOG:TX:12345678{payload:02X}:EVENT={cause}".encode()
            event = parse_log_line(line)
            self.assertTrue(event["valid"], line)
            self.assertEqual((cause, command), (event["cause"], event["command"]))
            self.assertEqual(12, event["battery"])

    def test_SWR031_malformed_or_inconsistent_lines_are_rejected_or_invalid(self):
        for line in (b"LOG:TX:123456782c:EVENT=REED_CLOSED", b"LOG:TX:123456782:EVENT=REED_CLOSED",
                     b"LOG:TX:123456782C:EVENT=REED", b"LOG:TX:123456782C:EVENT=REED_CLOSED ",
                     b"LOG:START", b"TEST:SVT-001:PASS", b"LOG:TX:123456782C:EVENT=\xff", b""):
            self.assertIsNone(parse_log_line(line), line)
        self.assertFalse(parse_log_line(b"LOG:TX:123456782C:EVENT=DOUBLE_PRESS")["valid"])
        self.assertFalse(parse_log_line(b"LOG:TX:123456780C:EVENT=REED_OPEN")["valid"])
        self.assertFalse(parse_log_line(b"LOG:TX:12345678EC:EVENT=LONG_PRESS")["valid"])

    def test_SWR006_collector_bounds_lines_and_ignores_crlf(self):
        collector = observe.LineCollector()
        lines = collector.feed(b"LOG:START\r\n" + b"x" * 300 + b"\nTEST:SVT-001:PASS\n")
        self.assertEqual([b"LOG:START", b"TEST:SVT-001:PASS"], lines)
        self.assertEqual(1, collector.overlong)


class ObservationCase(unittest.TestCase):
    def setUp(self):
        self.temporary = TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.clock = Clock()
        self.debug = str(write_image(self.root / "debug-image", "Debug"))
        self.release = str(write_image(self.root / "release-image", "Release"))
        self.sets = 0

    def measurements(self, test_id, profile="Debug", expected=None, overrides=None, omit=()):
        self.sets += 1
        folder = self.root / f"m{self.sets}"
        folder.mkdir()
        checks = {}
        for check in CASES[test_id]["checks"]:
            if check["id"] in omit or ("applies" in check and profile not in check["applies"]):
                continue
            kind = check["kind"]
            if kind == "log":
                checks[check["id"]] = {"value": {"expected": EXPECTED if expected is None else expected}}
                continue
            value = {"range": lambda: (check["min"] + check["max"]) / 2, "flag": lambda: check["expected"],
                     "count": lambda: check["expected"], "report": lambda: 1.5,
                     "sequence": lambda: {"expected": ["a", "b"], "observed": ["a", "b"]}}[kind]()
            entry = {"value": value, "unit": check.get("unit"), "instrument": "analyzer-1",
                     "calibration": "CAL-2026-01", "captured_at": "2026-12-01T12:00:00Z",
                     "raw_files": [check["id"] + ".csv"]}
            (folder / (check["id"] + ".csv")).write_text("t,v\n0,1\n")
            if "needs_conditions" in check:
                entry["conditions"] = {name: "recorded" for name in check["needs_conditions"]}
            checks[check["id"]] = entry
        for key, change in (overrides or {}).items():
            checks[key].update(change)
        path = folder / "measurements.json"
        path.write_text(json.dumps({"equipment": [{"name": "analyzer-1", "model": "fixture"}],
                                    "stimuli": [{"action": "contact toggle"}], "checks": checks}))
        return str(path)

    def go(self, config, name, transport=None, **kwargs):
        factory = (lambda unused: transport) if transport is not None else None
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            result = run(config, self.root / name, transport_factory=factory, clock=self.clock,
                         command=["host-test"], **kwargs)
        summary_path = self.root / name / "summary.json"
        return result, (json.loads(summary_path.read_text()) if summary_path.exists() else None)

    def debug_config(self, test_id="SVT-003", measurements=None, **kwargs):
        return Config(test_id, self.debug, measurements or self.measurements(test_id),
                      port="fake", baud=115200, capture_seconds=kwargs.pop("capture_seconds", 1.0), **kwargs)

    def logs(self, *lines):
        return Transport(self.clock, [(0.1, line) for line in lines])


class CompositionTests(ObservationCase):
    def test_SWR031_debug_capture_and_measurements_pass_without_any_write(self):
        transport = self.logs(LOG_CLOSED, LOG_SINGLE)
        result, summary = self.go(self.debug_config(), "pass", transport)
        self.assertEqual((0, "PASS"), (result, summary["outcome"]))
        self.assertEqual(2, len(summary["log_events"]))
        self.assertFalse(any(isinstance(call, tuple) and call[0] == "write" for call in transport.calls))
        self.assertEqual("clear", transport.calls[0])
        self.assertTrue(all(item["outcome"] == "PASS" for item in summary["checks"]))

    def test_SWR031_every_observation_case_passes_with_complete_evidence(self):
        for test_id in OBSERVATION_CASES:
            profiles = CASES[test_id]["profiles"]
            for profile in profiles:
                image = self.debug if profile == "Debug" else self.release
                config = Config(test_id, image, self.measurements(test_id, profile))
                transport = None
                if profile == "Debug" and CASES[test_id]["uart"] == "log-when-debug":
                    config = Config(test_id, image, config.measurements, "fake", 115200, 1.0)
                    transport = self.logs(LOG_CLOSED, LOG_SINGLE)
                result, summary = self.go(config, f"{test_id}-{profile}", transport)
                self.assertEqual((0, "PASS"), (result, summary["outcome"]), (test_id, profile, summary["reason"]))

    def test_SWR031_log_mismatch_test_lines_and_invalid_payloads_fail(self):
        cases = {
            "wrong-order": ([LOG_SINGLE, LOG_CLOSED], "differs"),
            "missing": ([LOG_CLOSED], "differs"),
            "extra-test-line": ([LOG_CLOSED, b"TEST:SVT-003:PASS\n", LOG_SINGLE], "TEST response"),
            "inconsistent": ([LOG_CLOSED, b"LOG:TX:123456782C:EVENT=DOUBLE_PRESS\n"], "inconsistent"),
        }
        for name, (lines, text) in cases.items():
            with self.subTest(case=name):
                result, summary = self.go(self.debug_config(), name, self.logs(*lines))
                self.assertEqual((1, "FAIL"), (result, summary["outcome"]))
                self.assertIn(text, summary["reason"])

    def test_SWR021_a_stale_smoke_pass_is_never_accepted(self):
        transport = self.logs(LOG_CLOSED, LOG_SINGLE)
        self.assertEqual(b"TEST:SVT-001:PASS\n", transport.stale)
        result, summary = self.go(self.debug_config(), "stale", transport)
        self.assertEqual(0, result)
        self.assertEqual("", transport.stale.decode())

    def test_SWR009_fail_takes_precedence_over_not_run(self):
        measured = self.measurements("SVT-002", "Release", omit=("uart_silent",),
                                     overrides={"startup_led_ms": {"value": 1010}})
        result, summary = self.go(Config("SVT-002", self.release, measured), "mixed")
        self.assertEqual((1, "FAIL"), (result, summary["outcome"]))
        outcomes = {item["id"]: item["outcome"] for item in summary["checks"]}
        self.assertEqual(("FAIL", "NOT RUN"), (outcomes["startup_led_ms"], outcomes["uart_silent"]))


class TransportFailureTests(ObservationCase):
    def test_SWR007_capture_deadline_is_fixed_and_not_renewed_by_log_traffic(self):
        transport = Transport(self.clock, repeat=(0.0625, LOG_CLOSED))
        measured = self.measurements("SVT-003", expected=[{"cause": "REED_CLOSED", "payload": "123456782C"}] * 16)
        result, summary = self.go(self.debug_config(measurements=measured), "traffic", transport)
        self.assertEqual(1.0, self.clock.now)
        self.assertEqual(16, len(summary["log_events"]))
        self.assertEqual((0, "PASS"), (result, summary["outcome"]))

    def test_SWR007_real_clock_capture_ends_on_time_under_continuous_traffic(self):
        class Live:
            def __init__(self):
                self.next_record = 0.0

            def clear(self):
                pass

            def read(self, remaining):
                now = time.monotonic()
                if now >= self.next_record:
                    self.next_record = now + 0.001
                    return LOG_CLOSED
                return b""

            def close(self):
                pass

        config = self.debug_config(capture_seconds=0.1)
        start = time.monotonic()
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            run(config, self.root / "live", transport_factory=lambda unused: Live())
        self.assertLessEqual(time.monotonic() - start, 1.1)

    def test_SWR007_transport_loss_oversized_chunk_and_transcript_cap_fail(self):
        broken = Transport(self.clock)
        broken.read_error = OSError("Disconnected")
        oversized = Transport(self.clock, [(0.01, b"x" * 65)])

        class Capped(Evidence):
            def record(self, direction, payload):
                raise TranscriptLimitError("Transcript size limit reached")

        for name, transport, factory in (("loss", broken, Evidence), ("chunk", oversized, Evidence),
                                         ("cap", self.logs(LOG_CLOSED), Capped)):
            with self.subTest(case=name):
                result, summary = self.go(self.debug_config(), name, transport, evidence_factory=factory)
                self.assertEqual((1, "FAIL"), (result, summary["outcome"]))
                self.assertTrue(transport.closed)

    def test_SWR007_unopenable_port_is_not_run_not_fail(self):
        def unavailable(config):
            raise PermissionError("Denied")
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            result = run(self.debug_config(), self.root / "denied", transport_factory=unavailable)
        summary = json.loads((self.root / "denied/summary.json").read_text())
        self.assertEqual(("NOT RUN", False), (summary["outcome"], summary["started"]))
        self.assertEqual(2, result)


class PrerequisiteTests(ObservationCase):
    def test_SWR008_missing_or_unidentifiable_image_is_not_run_before_serial(self):
        cases = {
            "no-image": Config("SVT-002"),
            "absent": Config("SVT-002", str(self.root / "absent.ihx")),
            "no-metadata": Config("SVT-002", str(write_image(self.root / "bare", "Release", metadata=False))),
        }
        for name, config in cases.items():
            with self.subTest(case=name):
                result, summary = self.go(config, name)
                self.assertEqual((2, "NOT RUN", False), (result, summary["outcome"], summary["started"]))
                self.assertEqual([], summary["checks"])

    def test_SWR030_profile_rules_are_enforced_before_any_capture(self):
        for test_id, image, text in (("SVT-002", self.debug, "Release"), ("SVT-005", self.debug, "Release"),
                                     ("SVT-006", self.debug, "Release")):
            with self.subTest(case=test_id):
                result, summary = self.go(Config(test_id, image), f"profile-{test_id}")
                self.assertEqual((2, "NOT RUN"), (result, summary["outcome"]))
                self.assertIn(text, summary["reason"])

    def test_SWR030_production_images_never_open_a_serial_port(self):
        for test_id in OBSERVATION_CASES:
            with self.subTest(case=test_id):
                created = []
                config = Config(test_id, self.release, None, "fake", 115200, 1.0)
                with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
                    result = run(config, self.root / f"prod-{test_id}",
                                 transport_factory=lambda unused: created.append(1))
                self.assertEqual(3, result)
                self.assertEqual([], created)
                self.assertFalse((self.root / f"prod-{test_id}").exists())

    def test_SWR008_absent_log_cases_reject_a_port_even_for_debug(self):
        with patch("tests.validation.observe.default_transport") as factory:
            for test_id in ("SVT-002", "SVT-005", "SVT-006"):
                with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
                    result = run(Config(test_id, self.debug, None, "fake", 115200, 1.0), self.root / f"abs-{test_id}")
                self.assertEqual(3, result)
            factory.assert_not_called()

    def test_SWR008_no_measurements_means_every_check_is_not_run(self):
        result, summary = self.go(Config("SVT-004", self.release), "none")
        self.assertEqual((2, "NOT RUN"), (result, summary["outcome"]))
        self.assertTrue(all(item["outcome"] == "NOT RUN" for item in summary["checks"]))

    def test_SWR008_debug_log_check_is_not_run_without_a_capture(self):
        result, summary = self.go(Config("SVT-003", self.debug, self.measurements("SVT-003")), "nocapture")
        self.assertEqual((2, "NOT RUN"), (result, summary["outcome"]))
        self.assertIn("no serial capture", summary["reason"])

    def test_SWR008_missing_approved_criterion_is_blocked(self):
        check = {"id": "future_limit", "kind": "range", "min": None, "max": 1, "unit": "x"}
        outcome = observe.evaluate_check(check, {"value": 0.5}, Path("."), set(), None)
        self.assertEqual("BLOCKED", outcome["outcome"])
        self.assertEqual("BLOCKED", observe.aggregate([{"outcome": "PASS"}, outcome, {"outcome": "NOT RUN"}]))

    def test_SWR008_bad_arguments_are_runner_errors(self):
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            self.assertEqual(3, run(Config("SVT-001", self.debug), self.root / "smoke"))
            self.assertEqual(3, run(Config("SVT-999", self.debug), self.root / "unknown"))
            self.assertEqual(3, run(Config("SVT-003", self.debug, capture_seconds=11.0), self.root / "long"))
            self.assertEqual(3, run(Config("SVT-003", self.debug, capture_seconds=float("nan")), self.root / "nan"))
            self.assertEqual(3, run(Config("SVT-003", self.debug, port="fake"), self.root / "nobaud"))
            self.assertEqual(3, run(Config("SVT-003", self.debug, "missing.json"), self.root / "nofile"))

    def test_SWR006_the_smoke_runner_never_sends_run_for_observation_cases(self):
        for test_id in OBSERVATION_CASES:
            with self.subTest(case=test_id):
                created = []
                with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
                    result = runner.run(runner.Config(test_id, "fake", 115200, image=self.debug),
                                        self.root / f"smoke-{test_id}",
                                        transport_factory=lambda config: created.append(1))
                self.assertEqual(3, result)
                self.assertEqual([], created)


class EvidenceTests(ObservationCase):
    def release_run(self, name, **changes):
        measured = self.measurements("SVT-002", "Release", **changes)
        return self.go(Config("SVT-002", self.release, measured), name)

    def test_SWR009_summary_records_identity_tools_equipment_and_raw_hashes(self):
        result, summary = self.release_run("complete")
        self.assertEqual(0, result)
        for field in ("test_id", "requirements", "outcome", "reason", "started_at", "finished_at",
                      "configuration", "firmware_image", "source", "tool_versions", "serial_settings",
                      "equipment", "stimuli", "checks", "command", "transcript"):
            self.assertIn(field, summary)
        self.assertEqual("Release", summary["firmware_image"]["profile"])
        self.assertEqual(64, len(summary["source"]["sha256"]))
        self.assertEqual("never", summary["serial_settings"]["write"])
        raw = summary["checks"][0]["raw_files"][0]
        self.assertEqual(64, len(raw["sha256"]))
        self.assertIn("SWR-018", summary["requirements"])

    def test_SWR009_missing_or_invalid_evidence_never_passes(self):
        cases = {
            "no-raw": {"startup_led_ms": {"raw_files": []}},
            "absent-raw": {"startup_led_ms": {"raw_files": ["nothing.csv"]}},
            "traversal": {"startup_led_ms": {"raw_files": ["../measurements.json"]}},
            "no-instrument": {"startup_led_ms": {"instrument": ""}},
            "undeclared-instrument": {"startup_led_ms": {"instrument": "mystery"}},
            "no-calibration": {"startup_led_ms": {"calibration": ""}},
            "wrong-unit": {"startup_led_ms": {"unit": "s"}},
            "not-a-number": {"startup_led_ms": {"value": "1000"}},
            "bad-flag": {"csn_inactive_before_spi": {"value": "yes"}},
            "bad-count": {"startup_packets": {"value": -1}},
        }
        for name, overrides in cases.items():
            with self.subTest(case=name):
                result, summary = self.release_run(name, overrides=overrides)
                self.assertEqual((2, "NOT RUN"), (result, summary["outcome"]))

    def test_SWR026_rf_power_needs_conditions_and_obeys_half_a_decibel(self):
        def power(value=0.0, conditions=True):
            measured = self.measurements("SVT-004", "Release", overrides={
                "rf_power_dbm": {"value": value, **({} if conditions else {"conditions": {}})}})
            return self.go(Config("SVT-004", self.release, measured), f"power-{value}-{conditions}")
        self.assertEqual("PASS", power(0.5)[1]["outcome"])
        self.assertEqual("PASS", power(-0.5)[1]["outcome"])
        self.assertEqual("FAIL", power(0.6)[1]["outcome"])
        self.assertEqual("FAIL", power(1.0)[1]["outcome"])
        self.assertEqual("NOT RUN", power(0.0, conditions=False)[1]["outcome"])

    def test_SWR028_approved_timing_and_frequency_limits_are_inclusive(self):
        for test_id, check, good, bad in (("SVT-002", "startup_led_ms", (999, 1001), (998.9, 1001.1)),
                                          ("SVT-006", "message_led_ms", (199, 201), (198, 202)),
                                          ("SVT-004", "carrier_mhz", (868.0, 869.0), (867.9, 869.1)),
                                          ("SVT-007", "shutdown_ms", (0, 101), (101.5,))):
            for value in good + bad:
                measured = self.measurements(test_id, "Release", overrides={check: {"value": value}})
                _, summary = self.go(Config(test_id, self.release, measured), f"{check}-{value}")
                item = next(entry for entry in summary["checks"] if entry["id"] == check)
                self.assertEqual("PASS" if value in good else "FAIL", item["outcome"], (check, value))

    def test_SWR009_evidence_write_failures_and_existing_output_never_pass(self):
        class Broken(Evidence):
            def finish(self, summary):
                raise OSError("Summary failed")

        measured = self.measurements("SVT-002", "Release")
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            self.assertEqual(3, run(Config("SVT-002", self.release, measured), self.root / "broken",
                                    evidence_factory=Broken))
            self.assertEqual(0, run(Config("SVT-002", self.release, measured), self.root / "once"))
            original = (self.root / "once/summary.json").read_bytes()
            self.assertEqual(3, run(Config("SVT-002", self.release, measured), self.root / "once"))
        self.assertEqual(original, (self.root / "once/summary.json").read_bytes())

    def test_SWR009_nan_in_stimuli_is_an_evidence_error(self):
        path = Path(self.measurements("SVT-002", "Release"))
        document = json.loads(path.read_text())
        document["stimuli"] = [{"level": float("nan")}]
        path.write_text(json.dumps(document))
        with redirect_stdout(StringIO()), redirect_stderr(StringIO()):
            self.assertEqual(3, run(Config("SVT-002", self.release, str(path)), self.root / "nan"))


class ProfileTests(unittest.TestCase):
    def test_SWR030_catalog_keeps_production_silent_and_adc_release_only(self):
        for test_id in OBSERVATION_CASES:
            case = CASES[test_id]
            self.assertEqual("observation", case["mode"])
            self.assertTrue(case["checks"] and case["profiles"] and set(case["profiles"]) <= {"Release", "Debug"})
            self.assertTrue(0 < case["capture_seconds"] <= 40)
            self.assertNotIn("RUN:", json.dumps(case))
            if "Release" in case["profiles"]:
                self.assertIn(case["uart"], ("absent", "log-when-debug"))
            for check in case["checks"]:
                if check["kind"] == "log":
                    self.assertEqual(["Debug"], check["applies"])
        self.assertEqual(["Release"], CASES["SVT-005"]["profiles"])
        self.assertEqual(["Release"], CASES["SVT-006"]["profiles"])
        self.assertEqual("smoke", CASES["SVT-001"]["mode"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
