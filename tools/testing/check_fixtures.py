"""Validate the checked-in CSV fixtures without package-specific dependencies."""

import csv
from pathlib import Path

FIXTURES = Path(__file__).resolve().parents[2] / "test-fixtures"
COLUMNS = {
    "calendar-ranges.csv": "name latitude longitude timeZone startDate endDate expectedCount",
    "horizon-elevation.csv": "name latitude longitude date timeZone method sunriseMeters sunsetMeters fajr sunrise dhuhr asr sunset maghrib isha",
    "instant-dates.csv": "name latitude longitude timeZone instant date",
    "moon-quarters.csv": "name afterMillis phase timeMillis",
    "observances.csv": "name latitude longitude timeZone date followingDate minutesAfterSunrise minutesBeforeSolarNoon sunrise solarNoon sunset duhaAvailable tahajjudAvailable",
    "prayer-lookups.csv": "name anchor offsetMillis current next",
    "prayer-times.csv": "name latitude longitude date timeZone method madhab fajr sunrise dhuhr asr maghrib isha",
    "preset-timetables.csv": "name latitude longitude date timeZone method madhab fajr sunrise dhuhr asr maghrib isha",
    "solar-reference.csv": "name latitude longitude timeZone date sunrise solarNoon sunset",
}


def check(condition, context):
    if not condition:
        raise ValueError(context)


def load(file, columns):
    with file.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream, strict=True)
        check(reader.fieldnames == columns.split(), f"{file.name}: unexpected columns")
        rows = list(reader)
    check(bool(rows), f"{file.name}: expected at least one case")
    seen = set()
    for index, row in enumerate(rows, start=2):
        check(None not in row and all(row.values()), f"{file.name}:{index}: missing or extra values")
        key = (row["name"], row["date"]) if file.name == "solar-reference.csv" else row["name"]
        check(key not in seen, f"{file.name}:{index}: duplicate case {key}")
        seen.add(key)
    return rows


def check_lookup_cases(rows):
    anchors = ["fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"]
    # Use independent, evenly spaced reference events to check the relative boundary expectations.
    times = {name: index * 60_000 for index, name in enumerate(anchors)}
    prayers = [name for name in anchors if name != "sunrise"]
    cases = set()
    for row in rows:
        anchor, offset = row["anchor"], int(row["offsetMillis"])
        at = times[anchor] + offset
        # Whole-day offsets exercise times beyond both ends of the supplied timetable.
        current = next((name for name in reversed(prayers) if times[name] <= at), "none")
        following = next((name for name in prayers if times[name] > at), "none")
        check((row["current"], row["next"]) == (current, following), f"{row['name']}: unexpected prayer lookup")
        cases.add((anchor, offset))
    check(all((anchor, offset) in cases for anchor in anchors for offset in (-1, 0, 1)),
          "prayer-lookups.csv: each timetable event needs before, exact, and after cases")


def check_quarter_cases(rows):
    phases = {"newMoon", "firstQuarter", "fullMoon", "lastQuarter"}
    check({row["phase"] for row in rows} == phases, "moon-quarters.csv: expected all four phases")
    for row in rows:
        check(int(row["afterMillis"]) < int(row["timeMillis"]), f"{row['name']}: the quarter must follow the search start")


def main():
    check({file.name for file in FIXTURES.glob("*.csv")} == set(COLUMNS), "Update the fixture schemas when adding or removing a CSV")
    fixtures = {name: load(FIXTURES / name, columns) for name, columns in COLUMNS.items()}
    check_lookup_cases(fixtures["prayer-lookups.csv"])
    check_quarter_cases(fixtures["moon-quarters.csv"])
    for row in fixtures["observances.csv"]:
        check(all(row[key] in ("0", "1") for key in ("duhaAvailable", "tahajjudAvailable")),
              f"{row['name']}: expected 0 or 1 for window availability")
    print(f"Validated {sum(map(len, fixtures.values()))} cases across {len(fixtures)} fixture files.")


if __name__ == "__main__":
    main()
