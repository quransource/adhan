"""Set the coordinated package version without rewriting unrelated metadata."""

import argparse
import json
from pathlib import Path
import re

from check_version import versions

ROOT = Path(__file__).resolve().parents[2]


def replace_once(path, pattern, replacement):
    file = ROOT / path
    text = file.read_text(encoding="utf-8")
    result, count = re.subn(pattern, replacement, text, count=1, flags=re.MULTILINE)
    if count != 1:
        raise ValueError(f"Could not update version in {path}")
    file.write_text(result, encoding="utf-8")


def set_version(version):
    if not re.fullmatch(r"(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)", version):
        raise ValueError("Expected a stable version in MAJOR.MINOR.PATCH format")
    current = versions()
    if len(set(current.values())) != 1:
        raise ValueError("Current package versions do not match")

    for name in ("javascript/package.json", "javascript/package-lock.json"):
        path = ROOT / name
        data = json.loads(path.read_text(encoding="utf-8"))
        data["version"] = version
        if name.endswith("package-lock.json"):
            data["packages"][""]["version"] = version
        path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    for path, pattern in (
        ("rust/Cargo.toml", r'(?m)^(version\s*=\s*")[^"]+("\s*)$'),
        ("rust/Cargo.lock", r'(?m)(^name = "quransource-adhan"\nversion = ")[^"]+("\s*)$'),
        ("python/pyproject.toml", r'(?m)^(version\s*=\s*")[^"]+("\s*)$'),
        ("jvm/build.gradle.kts", r'(?m)^(\s*version\s*=\s*")[^"]+("\s*)$'),
        ("c/CMakeLists.txt", r'(?m)^(project\(QuranSourceAdhan VERSION )[^ ]+( LANGUAGES C\)\s*)$'),
        ("dotnet/src/QuranSource.Adhan/QuranSource.Adhan.csproj", r'(?m)^(\s*<Version>)[^<]+(</Version>\s*)$'),
    ):
        replace_once(path, pattern, lambda match: match[1] + version + match[2])
    if any(value != version for value in versions().values()):
        raise ValueError("Updated package versions do not match")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version")
    set_version(parser.parse_args().version)
