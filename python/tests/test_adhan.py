import csv
import math
import re
import unittest
from datetime import date, datetime, timedelta, timezone
from pathlib import Path

from quransource_adhan import (
    CalculationError, Calculator, HorizonElevation, Madhab, Method, Prayer, Status, current_prayer, next_prayer, sunnah_times,
)


FIXTURES = Path(__file__).resolve().parents[2] / "test-fixtures"


class AdhanTests(unittest.TestCase):
    def setUp(self):
        self.calculator = Calculator(24.8607, 67.0011, "Asia/Karachi", Method.KARACHI, Madhab.HANAFI)

    def test_timetable_and_local_date_resolution(self):
        times = self.calculator.prayer_times(date(2027, 1, 1))
        self.assertEqual(times.fajr, datetime(2027, 1, 1, 0, 55, tzinfo=timezone.utc))
        dated = self.calculator.prayer_times_at(datetime(2026, 12, 31, 20, tzinfo=timezone.utc))
        self.assertEqual(dated.date, date(2027, 1, 1))
        self.assertEqual(dated.times, times)
        self.assertEqual(current_prayer(times, times.sunrise).prayer, Prayer.FAJR)
        self.assertEqual(next_prayer(times, times.sunrise).time, times.dhuhr)
        self.assertIsNone(next_prayer(times, times.isha))

    def test_shared_prayer_lookup_boundaries(self):
        times = self.calculator.prayer_times("2027-01-01")
        with (FIXTURES / "prayer-lookups.csv").open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                at = getattr(times, row["anchor"]) + timedelta(milliseconds=int(row["offsetMillis"]))
                for direction, lookup in (("current", current_prayer), ("next", next_prayer)):
                    with self.subTest(case=row["name"], direction=direction):
                        result = lookup(times, at)
                        expected = row[direction]
                        if expected == "none":
                            self.assertIsNone(result)
                        else:
                            self.assertIsNotNone(result)
                            self.assertEqual(result.prayer, Prayer[expected.upper()])
                            self.assertEqual(result.time, getattr(times, expected))

    def test_shared_date_and_calendar_cases(self):
        with (FIXTURES / "instant-dates.csv").open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                with self.subTest(case=row["name"]):
                    calculator = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"])
                    at = datetime.fromisoformat(row["instant"].replace("Z", "+00:00"))
                    result = calculator.prayer_times_at(at)
                    self.assertEqual(result.date.isoformat(), row["date"])
                    self.assertEqual(result.times, calculator.prayer_times(row["date"]))
        with (FIXTURES / "calendar-ranges.csv").open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                with self.subTest(case=row["name"]):
                    calculator = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"])
                    entries = calculator.prayer_calendar(row["startDate"], row["endDate"])
                    self.assertEqual(len(entries), int(row["expectedCount"]))
                    first = date.fromisoformat(row["startDate"])
                    for index, entry in enumerate(entries):
                        self.assertEqual(entry.date, first + timedelta(days=index))
                        self.assertEqual(entry.times, calculator.prayer_times(entry.date))

    def test_shared_voluntary_prayer_windows(self):
        with (FIXTURES / "observances.csv").open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                with self.subTest(case=row["name"]):
                    calculator = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"],
                                            Method.KARACHI)
                    after, before = int(row["minutesAfterSunrise"]), int(row["minutesBeforeSolarNoon"])
                    windows = calculator.prayer_observances(row["date"], minutes_after_sunrise=after,
                                                            minutes_before_solar_noon=before)
                    times = calculator.prayer_times(row["date"])
                    following_fajr = calculator.prayer_times(row["followingDate"]).fajr
                    for actual, event in ((windows.solar.sunrise, "sunrise"), (windows.solar.solar_noon, "solarNoon"),
                                          (windows.solar.sunset, "sunset")):
                        self.assertAlmostEqual(actual.timestamp(), int(row[event]), delta=60, msg=event)
                    self.assertEqual(windows.solar, calculator.solar_markers(row["date"]))
                    if row["duhaAvailable"] == "1":
                        self.assertEqual(windows.ishraq, windows.solar.sunrise + timedelta(minutes=after))
                        self.assertEqual(windows.duha.start, windows.ishraq)
                        self.assertEqual(windows.duha.end, windows.solar.solar_noon - timedelta(minutes=before))
                    else:
                        self.assertIsNone(windows.ishraq)
                        self.assertIsNone(windows.duha)
                    self.assertEqual(windows.awwabin_after_maghrib.start, max(windows.solar.sunset, times.maghrib))
                    self.assertEqual(windows.awwabin_after_maghrib.end, times.isha)
                    self.assertEqual(windows.following_fajr, following_fajr)
                    night = following_fajr - windows.solar.sunset
                    self.assertAlmostEqual((windows.middle_of_the_night - windows.solar.sunset).total_seconds(),
                                           night.total_seconds() / 2, delta=0.001)
                    self.assertAlmostEqual((windows.last_third_of_the_night - windows.solar.sunset).total_seconds(),
                                           night.total_seconds() * 2 / 3, delta=0.001)
                    if row["tahajjudAvailable"] == "1":
                        self.assertEqual(windows.tahajjud.start, times.isha)
                        self.assertEqual(windows.tahajjud.end, following_fajr)
                        preferred_start = max(times.isha, windows.last_third_of_the_night)
                        self.assertEqual(windows.preferred_tahajjud.start, preferred_start)
                        self.assertEqual(windows.preferred_tahajjud.end, following_fajr)
                    else:
                        self.assertIsNone(windows.tahajjud)
                        self.assertIsNone(windows.preferred_tahajjud)

    def test_defaults_to_hanafi_and_allows_shafi(self):
        default = Calculator(24.8607, 67.0011, "Asia/Karachi", Method.KARACHI)
        shafi = Calculator(24.8607, 67.0011, "Asia/Karachi", Method.KARACHI, Madhab.SHAFI)
        day = date(2027, 1, 1)
        self.assertEqual(default.prayer_times(day), self.calculator.prayer_times(day))
        self.assertLess(shafi.prayer_times(day).asr, default.prayer_times(day).asr)

    def test_inclusive_calendar(self):
        entries = self.calculator.prayer_calendar("2028-02-28", "2028-03-01")
        self.assertEqual([entry.date.day for entry in entries], [28, 29, 1])
        for entry in entries:
            self.assertEqual(entry.times, self.calculator.prayer_times(entry.date))

    def test_voluntary_prayers_and_qibla(self):
        windows = self.calculator.prayer_observances("2027-01-01")
        self.assertEqual(windows.ishraq, windows.solar.sunrise + timedelta(minutes=20))
        self.assertEqual(windows.tahajjud.end, self.calculator.prayer_times("2027-01-02").fajr)
        self.assertEqual(windows, self.calculator.prayer_observances(date(2027, 1, 1)))
        self.assertLess(sunnah_times(self.calculator.prayer_times("2027-01-01"),
                                    self.calculator.prayer_times("2027-01-02")).last_third_of_the_night,
                        windows.following_fajr)
        self.assertTrue(math.isclose(Calculator(40.7128, -74.006, "UTC").qibla_direction(), 58.48, abs_tol=0.1))

    def test_reference_timetables(self):
        for name, tolerance in (("prayer-times.csv", 60), ("preset-timetables.csv", 0)):
            with (FIXTURES / name).open(encoding="utf-8", newline="") as file:
                for row in csv.DictReader(file):
                    with self.subTest(fixture=name, case=row["name"]):
                        method = Method[re.sub(r"([A-Z])", r"_\1", row["method"]).upper()]
                        calculator = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"],
                                                method, Madhab[row["madhab"].upper()])
                        times = calculator.prayer_times(row["date"])
                        for event in ("fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"):
                            actual = getattr(times, event).timestamp()
                            self.assertAlmostEqual(actual, int(row[event]), delta=tolerance, msg=event)

    def test_horizon_fixtures(self):
        with (FIXTURES / "horizon-elevation.csv").open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                with self.subTest(case=row["name"]):
                    elevation = HorizonElevation(float(row["sunriseMeters"]), float(row["sunsetMeters"]))
                    method = Method[re.sub(r"(?<!^)([A-Z])", r"_\1", row["method"]).upper()]
                    calculator = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"], method,
                                            elevation_from_horizon=elevation)
                    day = row["date"]
                    times = calculator.prayer_times(day)
                    solar = calculator.solar_markers(day)
                    for event in ("fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"):
                        self.assertEqual(getattr(times, event).timestamp(), int(row[event]), event)
                    self.assertEqual(solar.sunset.timestamp(), int(row["sunset"]))
                    self.assertEqual(calculator.prayer_times_at(times.dhuhr).times, times)
                    self.assertEqual(calculator.prayer_calendar(day, day)[0].times, times)
                    self.assertEqual(calculator.prayer_observances(day).solar, solar)

    def test_reference_solar_precision(self):
        with (FIXTURES / "solar-reference.csv").open(encoding="utf-8", newline="") as file:
            rows = list(csv.DictReader(file))
        self.assertEqual(len(rows), 48)
        for row in rows:
            with self.subTest(row["name"], date=row["date"]):
                solar = Calculator(float(row["latitude"]), float(row["longitude"]), row["timeZone"]).solar_markers(row["date"])
                for name, actual in zip(("sunrise", "solarNoon", "sunset"), (solar.sunrise, solar.solar_noon, solar.sunset)):
                    self.assertLessEqual(abs(actual.timestamp() - int(row[name])), 60)

    def test_invalid_input_and_unavailable_sunrise(self):
        failures = [
            (Status.INVALID_DATE, lambda: self.calculator.prayer_times("2027-02-29")),
            (Status.INVALID_TIME_ZONE, lambda: Calculator(0, 0, "Invalid").prayer_times("2027-01-01")),
            (Status.INVALID_DATE, lambda: self.calculator.prayer_times_at(datetime(2027, 1, 1))),
            (Status.INVALID_ARGUMENT, lambda: self.calculator.prayer_times("2027-01-01\0extra")),
            (Status.INVALID_ARGUMENT, lambda: self.calculator.prayer_observances("2027-01-01", minutes_after_sunrise=-1)),
            (Status.UNAVAILABLE, lambda: Calculator(78, 15, "Arctic/Longyearbyen").solar_markers("2026-06-21")),
        ]
        for status, call in failures:
            with self.subTest(status=status), self.assertRaises(CalculationError) as error:
                call()
            self.assertEqual(error.exception.status, status)
