import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest


ROOT = Path(__file__).resolve().parents[2]
BUILD = Path(sys.argv.pop(1))


class DiscoveryTests(unittest.TestCase):
    def command(self, *args):
        result = subprocess.run(args, text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=30)
        print(f"COMMAND: {list(args)}\nEXIT: {result.returncode}\n{result.stdout}")
        return result

    def test_SWR004_SWR005_selection_and_failures(self):
        selections = {}
        for suite, prefix in (("unit", "UT-"), ("integration", "IT-")):
            result = self.command("ctest", "--test-dir", str(BUILD), "-L", suite, "--show-only=json-v1")
            self.assertEqual(0, result.returncode)
            names = {test["name"] for test in json.loads(result.stdout)["tests"]}
            self.assertTrue(names)
            self.assertTrue(all(name.startswith(prefix) for name in names))
            selections[suite] = names
        self.assertFalse(selections["unit"] & selections["integration"])
        with TemporaryDirectory() as temporary:
            self.assertEqual(0, self.command("cmake", "-S", str(ROOT / "tests/support/failure"),
                                             "-B", temporary, "-G", "Ninja", f"-DROOT={ROOT}",
                                             "-DCMAKE_C_COMPILER=gcc").returncode)
            self.assertEqual(0, self.command("cmake", "--build", temporary).returncode)
            for suite in ("unit", "integration"):
                result = self.command("ctest", "--test-dir", temporary, "-L", suite,
                                      "--output-on-failure", "--no-tests=error")
                self.assertNotEqual(0, result.returncode)
                self.assertIn("Expected 99 Was 1", result.stdout)
            result = self.command("ctest", "--test-dir", temporary, "-L", "absent",
                                  "--no-tests=error")
            self.assertNotEqual(0, result.returncode)
            self.assertIn("No tests were found", result.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)