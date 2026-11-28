import unittest

from tests.validation.protocol import MAX_LINE_BYTES, ResponseParser


class ProtocolTests(unittest.TestCase):
    def test_SWR006_complete_matching_records(self):
        for ending in (b"\n", b"\r\n"):
            with self.subTest(ending=ending):
                parser = ResponseParser("SVT-001")
                self.assertIsNone(parser.feed(b"TEST:SVT-001:PA"))
                self.assertEqual(("PASS", ""), parser.feed(b"SS" + ending))
                self.assertEqual(("FAIL", "error:detail"), parser.feed(
                    b"TEST:SVT-001:FAIL:error:detail" + ending))

    def test_SWR006_rejects_unrelated_or_malformed_records(self):
        for record in (b"", b"LOG:TEST:SVT-001:PASS", b"TEST:SVT-002:PASS",
                       b"TEST:SVT-001:FAIL:", b"TEST:SVT-001:PASS:extra",
                       b"TEST:SVT-001:PASS\xff", b"TEST:SVT-001:FAIL:\x00",
                       b"TEST:SVT-001:PASS\r\r", b"TEST:SVT-001:pass"):
            with self.subTest(record=record):
                self.assertIsNone(ResponseParser("SVT-001").feed(record + b"\n"))

    def test_SWR006_oversized_record_recovers_at_newline(self):
        parser = ResponseParser("SVT-001")
        self.assertIsNone(parser.feed(b"x" * (MAX_LINE_BYTES + 1)))
        self.assertLessEqual(len(parser.buffer), MAX_LINE_BYTES)
        self.assertIsNone(parser.feed(b"TEST:SVT-001:PASS\n"))
        self.assertEqual(("PASS", ""), parser.feed(b"TEST:SVT-001:PASS\n"))
        prefix = b"TEST:SVT-001:FAIL:"
        reason = b"x" * (MAX_LINE_BYTES - len(prefix))
        self.assertEqual(("FAIL", reason.decode()), parser.feed(prefix + reason + b"\n"))
        self.assertIsNone(parser.feed(prefix + reason + b"x\n"))

    def test_SWR006_invalid_id(self):
        for test_id in ("", "SVT:001", "SVT-001\n", "SVT_001"):
            with self.subTest(test_id=test_id), self.assertRaises(ValueError):
                ResponseParser(test_id)


if __name__ == "__main__":
    unittest.main(verbosity=2)