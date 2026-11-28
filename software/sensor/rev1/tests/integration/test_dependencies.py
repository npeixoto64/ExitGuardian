import hashlib
from pathlib import Path
import unittest


class DependencyTests(unittest.TestCase):
    def test_SWR010_pinned_inputs(self):
        root = Path(__file__).resolve().parents[2]
        expected = {
            "src/unity.c": "b90e735a54cf3b3765ab6caa955d11a1488ee73d9c6152cdc98576c2d17cb871",
            "src/unity.h": "9db174d3c2c6424fd35c0980c5941d124c5ebb0f48e8172f997a2aa9554b64ea",
            "src/unity_internals.h": "fcd8b3f6b412ac0ab599547eb8a30b6d7f3f0af77aab31f7a1822a2a8fc9a2b2",
            "LICENSE.txt": "907d9e859c6433703c0c183de3ddeaaf4baf3d517382f8f368b2c190fd2581d1",
        }
        for filename, digest in expected.items():
            with self.subTest(filename=filename):
                self.assertEqual(digest, hashlib.sha256(
                    (root / "third_party/unity" / filename).read_bytes()).hexdigest())
        self.assertEqual("pyserial==3.5", (root / "tests/validation/requirements.txt").read_text().strip())


if __name__ == "__main__":
    unittest.main(verbosity=2)