"""Package a staged install tree with file paths relative to its root."""

import argparse
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("archive", type=Path)
    parser.add_argument("paths", nargs="*", type=Path, help="paths under root to include (defaults to the entire tree)")
    args = parser.parse_args()
    root = args.root.resolve()
    archive = args.archive.resolve()
    if archive.is_relative_to(root):
        parser.error("the archive must be outside the source tree")

    files = set()
    for relative in args.paths or [Path(".")]:
        path = (root / relative).resolve()
        if not path.is_relative_to(root) or not path.exists():
            parser.error(f"missing path or path outside source tree: {relative}")
        files.update(item for item in ([path] if path.is_file() else path.rglob("*")) if item.is_file())
    if not files:
        parser.error("the source tree has no files")

    archive.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(archive, "w", compression=ZIP_DEFLATED, compresslevel=9) as output:
        for file in sorted(files):
            if not file.resolve().is_relative_to(root):
                parser.error(f"symlink points outside source tree: {file}")
            output.write(file, file.relative_to(root))


if __name__ == "__main__":
    main()
