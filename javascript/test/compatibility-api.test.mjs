import assert from "node:assert/strict";
import test from "node:test";
import {
  CalculationMethod, Coordinates, HighLatitudeRule, Prayer, PrayerTimes, Qibla, SunnahTimes,
} from "../dist/index.js";

test("the low-level timetable exposes sunrise lookup and consecutive night fractions", () => {
  const coordinates = new Coordinates(24.8607, 67.0011);
  const settings = CalculationMethod.Karachi();
  const timetable = new PrayerTimes(coordinates, new Date(2027, 0, 1), settings);
  const following = new PrayerTimes(coordinates, new Date(2027, 0, 2), settings);
  assert.equal(timetable.timeForPrayer(Prayer.Sunrise), timetable.sunrise);
  assert.equal(timetable.timeForPrayer(Prayer.None), null);
  assert.equal(timetable.currentPrayer(timetable.sunrise), Prayer.Sunrise);
  assert.equal(timetable.nextPrayer(timetable.sunrise), Prayer.Dhuhr);
  assert.equal(timetable.nextPrayer(timetable.isha), Prayer.None);
  const night = new SunnahTimes(timetable);
  const span = following.fajr.getTime() - timetable.maghrib.getTime();
  assert.equal(night.middleOfTheNight.getTime(), timetable.maghrib.getTime() + span / 2);
  assert.equal(night.lastThirdOfTheNight.getTime(), Math.trunc(timetable.maghrib.getTime() + span * 2 / 3));
});

test("bearing and high-latitude compatibility helpers retain their units", () => {
  assert.ok(Math.abs(Qibla(new Coordinates(40.7128, -74.006)) - 58.48) < 0.1);
  assert.equal(HighLatitudeRule.recommended(new Coordinates(-60, 15)), HighLatitudeRule.SeventhOfTheNight);
  const settings = CalculationMethod.Karachi();
  assert.deepEqual(settings.nightPortions(), { fajr: 0.5, isha: 0.5 });
  settings.highLatitudeRule = HighLatitudeRule.TwilightAngle;
  assert.deepEqual(settings.nightPortions(), { fajr: 0.3, isha: 0.3 });
});

test("uses the supplied offset to select the legacy solar day near the Date Line", () => {
  const settings = CalculationMethod.Karachi();
  const date = new Date(2027, 0, 1);
  const times = new PrayerTimes(new Coordinates(-21.1368, -175.2011, 13), date, settings);
  assert.ok(times.isValid);
  assert.equal(times.dhuhr.toISOString(), "2026-12-31T23:45:00.000Z");
  assert.ok(new SunnahTimes(times).isValid);
  settings.adjustments.fajr = 1440;
  const invalid = new PrayerTimes(new Coordinates(-21.1368, -175.2011, 13), date, settings);
  assert.equal(invalid.isValid, false);
  assert.equal(invalid.nextPrayer(date), Prayer.None);
  assert.equal(new SunnahTimes(invalid).isValid, false);
});
