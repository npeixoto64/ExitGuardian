import binascii
import subprocess
import sys
import unittest


EXECUTABLE = sys.argv.pop(1)


class IdentityOracleTests(unittest.TestCase):
    def test_SWR023_crc_matches_independent_oracle(self):
        baseline = bytes(range(12))
        vectors = [b"", b"123456789", bytes(12), bytes([255] * 12), baseline,
                   bytes.fromhex("a501ff807f0055aa32106789")]
        for index in range(12):
            changed = bytearray(baseline)
            changed[index] ^= 0x80
            vectors.append(bytes(changed))
        for vector in vectors:
            with self.subTest(uid=vector.hex()):
                result = subprocess.check_output([EXECUTABLE, vector.hex()], text=True, timeout=5)
                self.assertEqual(binascii.crc32(vector), int(result.strip(), 16))


if __name__ == "__main__":
    unittest.main(verbosity=2)