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

    def test_SWR005_registration_has_one_label_a_timeout_and_every_planned_id(self):
        result = self.command("ctest", "--test-dir", str(BUILD), "--show-only=json-v1")
        self.assertEqual(0, result.returncode)
        tests = json.loads(result.stdout)["tests"]
        names = [test["name"] for test in tests]
        self.assertEqual(len(names), len(set(names)))
        for test in tests:
            properties = {item["name"]: item["value"] for item in test["properties"]}
            suites = set(properties["LABELS"]) & {"unit", "integration"}
            self.assertEqual(1, len(suites), test["name"])
            self.assertEqual(test["name"].startswith("UT-"), "unit" in suites, test["name"])
            self.assertTrue(0 < properties["TIMEOUT"] <= 30, test["name"])
        planned = ([f"UT-{number:03d}" for number in range(1, 14)] +
                   [f"IT-{number:03d}" for number in (3, 4, 5, 6, 7, 8, 10, 13, 16)])
        for identifier in planned:
            self.assertTrue(any(name == identifier or name.startswith(identifier + "-")
                                for name in names), identifier)

    def test_SWR005_every_host_test_source_is_registered(self):
        registration = (ROOT / "tests/CMakeLists.txt").read_text()
        explicit_only = {"test_stm8_archive.py"}
        for folder in ("unit", "integration"):
            for path in sorted((ROOT / "tests" / folder).glob("test_*")):
                if path.suffix in (".c", ".py") and path.name not in explicit_only:
                    self.assertIn(f"{folder}/{path.name}", registration, path.name)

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