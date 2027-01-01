import csv
import re
import unittest
from datetime import date, datetime, timedelta, timezone
from pathlib import Path

from quransource_adhan import Calculator, CalculationError, CalculationParameters, HighLatitudeRule, Method, Prayer
from quransource_adhan.astronomy import (
    MoonQuarterName, SkyBody, SkyObserver, moon_phase, moon_times, next_moon_quarter, sky_position, sun_times,
)


class AstronomyTests(unittest.TestCase):
    def test_matches_javascript_astronomy(self):
        observer = SkyObserver(24.8607, 67.0011)
        day, zone = date(2027, 1, 1), "Asia/Karachi"
        at = datetime(2027, 1, 1, 12, tzinfo=timezone.utc)
        sun = sun_times(observer, day, zone)
        self.assertAlmostEqual(sun.sunrise.timestamp(), 1798769796.439, delta=2)
        moon = moon_times(observer, day, zone)
        self.assertAlmostEqual(moon.moonrise.timestamp(), 1798749211.813, delta=2)
        self.assertAlmostEqual(sky_position(SkyBody.MOON, at, observer).altitude_degrees, -52.83878, delta=0.03)
        self.assertAlmostEqual(moon_phase(at).illuminated_fraction, 0.33021, delta=0.001)
        quarter = next_moon_quarter(at)
        self.assertEqual(quarter.phase, MoonQuarterName.NEW_MOON)
        self.assertAlmostEqual(quarter.time.timestamp(), 1799353505.910, delta=2)
        self.assertIsNone(sun_times(SkyObserver(78.22, 15.64), "2027-06-21", "Arctic/Longyearbyen").sunrise)
        with self.assertRaises(CalculationError):
            moon_times(observer, "2011-12-30", "Pacific/Apia")

    def test_shared_lunar_quarter_references(self):
        fixture = Path(__file__).resolve().parents[2] / "test-fixtures" / "moon-quarters.csv"
        epoch = datetime(1970, 1, 1, tzinfo=timezone.utc)
        with fixture.open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                with self.subTest(case=row["name"]):
                    after = epoch + timedelta(milliseconds=int(row["afterMillis"]))
                    expected = epoch + timedelta(milliseconds=int(row["timeMillis"]))
                    phase = re.sub(r"([A-Z])", r"_\1", row["phase"]).upper()
                    actual = next_moon_quarter(after)
                    self.assertEqual(actual.phase, MoonQuarterName[phase])
                    self.assertGreater(actual.time, after)
                    self.assertLessEqual(abs(actual.time - expected), timedelta(seconds=2))

    def test_editable_settings_through_every_schedule_entry_point(self):
        location = (24.8607, 67.0011, "Asia/Karachi")
        day = date(2027, 1, 1)
        settings = CalculationParameters.for_method(Method.KARACHI)
        settings.adjustments.fajr = 3
        calculator = Calculator(*location, parameters=settings)
        times = calculator.prayer_times(day)
        self.assertEqual(times.fajr.minute, 58)
        self.assertEqual(times.time_for_prayer(Prayer.SUNRISE), times.sunrise)
        self.assertEqual(HighLatitudeRule.recommended(-60), HighLatitudeRule.SEVENTH_OF_NIGHT)
        self.assertEqual(settings.night_portions(), (0.5, 0.5))
        self.assertEqual(calculator.prayer_times_at(times.dhuhr).times, times)
        self.assertEqual(calculator.prayer_calendar(day, day)[0].times, times)
        self.assertEqual(calculator.prayer_observances(day).following_fajr, calculator.prayer_times("2027-01-02").fajr)
