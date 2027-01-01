import csv
import math
import re
import unittest
from datetime import date, datetime, timedelta, timezone
from pathlib import Path

from quransource_adhan import (
    CalculationError, Calculator, Madhab, Method, Prayer, Status, current_prayer, next_prayer, sunnah_times,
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
        self.assertEqual(windows.witr.end, self.calculator.prayer_times("2027-01-02").fajr)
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
