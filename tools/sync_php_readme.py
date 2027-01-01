"""Show the PHP package guide first in the repository README used by Packagist."""

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
START = "<!-- BEGIN PHP PACKAGE GUIDE -->"
END = "<!-- END PHP PACKAGE GUIDE -->"


def render(readme: str) -> str:
    guide = (ROOT / "php/README.md").read_text(encoding="utf-8")
    guide = guide.replace("](../docs/", "](docs/")
    block = f"{START}\n{guide.rstrip()}\n\n{END}\n\n"
    if START in readme or END in readme:
        if readme.count(START) != 1 or readme.count(END) != 1 or readme.index(START) != 0:
            raise ValueError("Invalid PHP guide markers in README.md")
        readme = readme[readme.index(END) + len(END):].lstrip("\n")
    return block + readme


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    path = ROOT / "README.md"
    original = path.read_text(encoding="utf-8")
    result = render(original)
    if args.check:
        if original != result:
            print("README.md PHP guide is out of date; run python3 tools/sync_php_readme.py", file=sys.stderr)
            return 1
    elif original != result:
        path.write_text(result, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
