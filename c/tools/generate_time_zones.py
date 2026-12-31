#!/usr/bin/env python3
"""Generate C tables from a release of the IANA time-zone database."""
import argparse
import re
import struct
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory


SOURCES = (
    "africa", "antarctica", "asia", "australasia", "europe", "northamerica",
    "southamerica", "etcetera", "backward",
)
NAME = r"(?:[A-Za-z]+|<[^>]+>)"
TIME = r"[+-]?\d+(?::\d+(?::\d+)?)?"
FOOTER = re.compile(
    rf"{NAME}(?P<standard>{TIME})(?:{NAME}(?P<daylight>{TIME})?,"
    r"(?P<start>[^,]+),(?P<end>[^,]+))?"
)


def read_header(data, position):
    magic, version, *counts = struct.unpack_from(">4sc15x6I", data, position)
    if magic != b"TZif":
        raise ValueError("Expected a TZif file")
    return version, counts


def read_zone(path):
    data = path.read_bytes()
    version, (utc, standard, leap, count, types, text) = read_header(data, 0)
    width, header = 4, 0
    if version in (b"2", b"3", b"4"):
        header = 44 + count * 5 + types * 6 + text + leap * 8 + standard + utc
        _, (utc, standard, leap, count, types, text) = read_header(data, header)
        width = 8
    position = header + 44
    instants = struct.unpack_from(f">{count}{'q' if width == 8 else 'i'}", data, position)
    position += count * width
    indices = data[position:position + count]
    position += count
    offsets = [struct.unpack_from(">i", data, position + i * 6)[0] for i in range(types)]
    end = position + types * 6 + text + leap * (width + 4) + standard + utc
    footer = data[end:].strip(b"\n").decode("ascii")
    transitions = tuple((instant, offsets[index]) for instant, index in zip(instants, indices))
    return offsets[0], transitions, footer


def seconds(value):
    hours, minutes, secs = (*map(int, value.lstrip("+-").split(":")), 0, 0)[:3]
    return (-1 if value.startswith("-") else 1) * (hours * 3600 + minutes * 60 + secs)


def rule(value):
    day, separator, clock = value.partition("/")
    at = seconds(clock) if separator else 7200
    if day.startswith("M"):
        return 1, *map(int, day[1:].split(".")), at
    if day.startswith("J"):
        return 2, int(day[1:]), 0, 0, at
    return 3, int(day), 0, 0, at


def future(footer):
    if not footer:
        return None
    match = FOOTER.fullmatch(footer)
    if match is None:
        raise ValueError(f"Unsupported TZif footer: {footer!r}")
    standard = -seconds(match["standard"])
    if match["start"] is None:
        return standard, standard, (0,) * 5, (0,) * 5
    daylight = -seconds(match["daylight"]) if match["daylight"] else standard + 3600
    return standard, daylight, rule(match["start"]), rule(match["end"])


def generate(directory, version):
    zones = {}
    names = []
    for path in sorted(directory.rglob("*")):
        if not path.is_file():
            continue
        zone = read_zone(path)
        index = zones.setdefault(zone, len(zones))
        names.append((path.relative_to(directory).as_posix(), index))
    yield f"/* Generated from IANA tzdb {version} by c/tools/generate_time_zones.py. */"
    yield "static const qsa_transition transitions[] = {"
    for _, changes, _ in zones:
        for instant, offset in changes:
            yield f"    {{ {instant}LL, {offset} }},"
    yield "};\nstatic const struct qsa_zone zones[] = {"
    start = 0
    for initial, changes, footer in zones:
        recurring = future(footer)
        if recurring is None:
            yield f"    {{ {start}, {len(changes)}, {initial}, false, 0, 0, {{0}}, {{0}} }},"
        else:
            standard, daylight, begin, end = recurring
            begin = ", ".join(map(str, begin))
            end = ", ".join(map(str, end))
            yield (f"    {{ {start}, {len(changes)}, {initial}, true, {standard}, {daylight}, "
                   f"{{ {begin} }}, {{ {end} }} }},")
        start += len(changes)
    yield "};\nstatic const qsa_zone_name names[] = {"
    for name, index in sorted(names):
        yield f'    {{ "{name}", {index} }},'
    yield "};"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tzdata", type=Path, help="extracted IANA tzdata source directory")
    parser.add_argument("output", type=Path)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    with TemporaryDirectory() as compiled:
        subprocess.run(
            ["zic", "-b", "fat", "-d", compiled, *(str(args.tzdata / name) for name in SOURCES)],
            check=True,
        )
        args.output.write_text("\n".join(generate(Path(compiled), args.version)) + "\n", encoding="ascii")


if __name__ == "__main__":
    main()
