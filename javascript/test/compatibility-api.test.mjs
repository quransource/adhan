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
