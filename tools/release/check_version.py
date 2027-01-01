"""Check that a GitHub release tag matches all package versions."""

import argparse
import json
from pathlib import Path
import re
import tomllib
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]


def load_json(path):
    return json.loads((ROOT / path).read_text(encoding="utf-8"))


def load_toml(path):
    with (ROOT / path).open("rb") as file:
        return tomllib.load(file)


def version_match(path, pattern):
    match = re.search(pattern, (ROOT / path).read_text(encoding="utf-8"), re.MULTILINE)
    if not match:
        raise ValueError(f"Could not find a version in {path}.")
    return match[1]


def versions():
    npm_lock = load_json("javascript/package-lock.json")
    rust_packages = load_toml("rust/Cargo.lock")["package"]
    crate = next(package for package in rust_packages if package["name"] == "quransource-adhan")
    return {
        "javascript/package.json": load_json("javascript/package.json")["version"],
        "javascript/package-lock.json": npm_lock["version"],
        "javascript/package-lock.json (root package)": npm_lock["packages"][""]["version"],
        "rust/Cargo.toml": load_toml("rust/Cargo.toml")["package"]["version"],
        "rust/Cargo.lock": crate["version"],
        "python/pyproject.toml": load_toml("python/pyproject.toml")["project"]["version"],
        "jvm/build.gradle.kts": version_match("jvm/build.gradle.kts", r'^\s*version\s*=\s*"([^"]+)"'),
        "c/CMakeLists.txt": version_match("c/CMakeLists.txt", r"^project\(QuranSourceAdhan VERSION ([^ ]+)"),
        "dotnet/src/QuranSource.Adhan/QuranSource.Adhan.csproj": ET.parse(
            ROOT / "dotnet/src/QuranSource.Adhan/QuranSource.Adhan.csproj"
        ).findtext("./PropertyGroup/Version"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    tag = parser.parse_args().tag
    if not re.fullmatch(r"v(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)", tag):
        parser.error("expected a stable tag in the form vMAJOR.MINOR.PATCH")
    version = tag[1:]
    mismatches = [f"{name}: {value}" for name, value in versions().items() if value != version]
    if mismatches:
        parser.exit(1, f"Expected all package versions to be {version}:\n" + "\n".join(mismatches) + "\n")
    print(version)


if __name__ == "__main__":
    main()
