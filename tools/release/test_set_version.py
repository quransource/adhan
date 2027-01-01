"""Regression tests for coordinated release version updates."""

import shutil
import sys
import tempfile
import unittest
from pathlib import Path

SOURCE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(SOURCE / "tools/release"))
import check_version  # noqa: E402
import set_version  # noqa: E402

FILES = (
    "javascript/package.json", "javascript/package-lock.json", "rust/Cargo.toml", "rust/Cargo.lock",
    "python/pyproject.toml", "jvm/build.gradle.kts", "c/CMakeLists.txt",
    "dotnet/src/QuranSource.Adhan/QuranSource.Adhan.csproj",
)


class SetVersionTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.root = Path(self.directory.name)
        for relative in FILES:
            destination = self.root / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(SOURCE / relative, destination)
        self.original_roots = check_version.ROOT, set_version.ROOT
        check_version.ROOT = set_version.ROOT = self.root

    def tearDown(self):
        check_version.ROOT, set_version.ROOT = self.original_roots
        self.directory.cleanup()

    def test_all_declared_versions_change_together(self):
        set_version.set_version("42.7.19")
        self.assertEqual(set(check_version.versions().values()), {"42.7.19"})

    def test_rejects_mismatched_input_versions(self):
        package = self.root / "python/pyproject.toml"
        current = check_version.versions()["python/pyproject.toml"]
        package.write_text(package.read_text().replace(f'version = "{current}"', 'version = "999.999.999"', 1))
        with self.assertRaisesRegex(ValueError, "do not match"):
            set_version.set_version("42.7.19")


if __name__ == "__main__":
    unittest.main()
