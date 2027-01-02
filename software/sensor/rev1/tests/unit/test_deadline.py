from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tests.support.serial_fake import Clock, Transport, write_image
from tests.validation.evidence import Evidence, TRANSCRIPT_LIMIT, TranscriptLimitError
from tests.validation.runner import Config, run


class DeadlineTests(unittest.TestCase):
    def attempt(self, transport, timeout=5.0):
        with TemporaryDirectory() as directory:
            image = write_image(Path(directory) / "image")
            return run(Config(port="fake", baud=9600, image=str(image), timeout=timeout),
                       Path(directory) / "run", transport_factory=lambda config: transport,
                       clock=transport.clock)

    def test_SWR007_silence_and_irrelevant_input_do_not_extend_deadline(self):
        for repeat in (None, (0.1, b"LOG:noise\n"), (0.1, b"x" * 64)):
            with self.subTest(repeat=repeat):
                clock = Clock()
                transport = Transport(clock, repeat=repeat)
                self.assertEqual(1, self.attempt(transport))
                self.assertLessEqual(clock.now, 5.1)
                self.assertTrue(transport.closed)

    def test_SWR007_response_boundary(self):
        for delay, expected in ((4.99, 0), (5.0, 1), (5.01, 1)):
            with self.subTest(delay=delay):
                transport = Transport(Clock(), [(delay, b"TEST:SVT-001:PASS\n")])
                self.assertEqual(expected, self.attempt(transport))

    def test_SWR007_write_consumes_deadline(self):
        transport = Transport(Clock(), [(0, b"TEST:SVT-001:PASS\n")], write_delay=5)
        self.assertEqual(1, self.attempt(transport))
        self.assertFalse(any(isinstance(call, tuple) and call[0] == "read" for call in transport.calls))

    def test_SWR007_invalid_timeout_rejected_before_hardware(self):
        for timeout in (0, -1, float("nan"), float("inf")):
            with self.subTest(timeout=timeout):
                transport = Transport(Clock())
                self.assertEqual(3, self.attempt(transport, timeout))
                self.assertEqual([], transport.calls)

    def test_SWR007_transcript_cap(self):
        with patch("tests.validation.evidence.TRANSCRIPT_LIMIT", 240):
            transport = Transport(Clock(), repeat=(0.01, b"LOG:noise\n"))
            self.assertEqual(1, self.attempt(transport))
            self.assertLess(transport.clock.now, 5)

    def test_SWR007_actual_one_mebibyte_cap(self):
        self.assertEqual(1024 * 1024, TRANSCRIPT_LIMIT)
        with TemporaryDirectory() as directory:
            evidence = Evidence(Path(directory) / "run")
            try:
                with self.assertRaises(TranscriptLimitError):
                    for count in range(TRANSCRIPT_LIMIT // 64):
                        evidence.record("RX", b"x" * 64)
                self.assertLess(evidence.size, TRANSCRIPT_LIMIT)
                self.assertGreater(evidence.size, TRANSCRIPT_LIMIT - 512)
                self.assertEqual(evidence.size, evidence.path.stat().st_size)
            finally:
                evidence.close()


if __name__ == "__main__":
    unittest.main(verbosity=2)