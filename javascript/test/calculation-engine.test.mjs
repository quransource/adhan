import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { CalculationMethod, HighLatitudeRule, PolarCircleResolution, Rounding, prayerObservances, prayerTimes, solarMarkers } from "../dist/index.js";
import { astronomyEngine, sunTimes } from "../dist/astronomy.js";

const { Body, Equator, Observer, SearchAltitude } = astronomyEngine;
const cases = [
  [24.8607, 67.0011, "Asia/Karachi", "2027-01-01"],
  [40.7128, -74.006, "America/New_York", "2026-03-08"],
  [-33.8688, 151.2093, "Australia/Sydney", "2026-10-04"],
  [-21.1368, -175.2011, "Pacific/Tongatapu", "2027-01-01"],
];
for (const [latitude, longitude, timeZone, date] of cases) {
  test(`matches independent twilight and Asr altitude crossings for ${timeZone}`, () => {
    const location = { latitude, longitude, timeZone, date };
    const observer = new Observer(latitude, longitude, 0);
    const sun = sunTimes(location);
    const declination = Equator(Body.Sun, sun.solarNoon, observer, true, true).dec;
    const radians = Math.PI / 180;
    const noonShadow = Math.tan(Math.abs(latitude - declination) * radians);
    for (const [madhab, shadow] of [["shafi", 1], ["hanafi", 2]]) {
      const parameters = CalculationMethod.Karachi();
      parameters.madhab = madhab;
      parameters.rounding = Rounding.None;
      const result = prayerTimes({ ...location, parameters });
      const asrAltitude = Math.atan(1 / (noonShadow + shadow)) / radians;
      const asr = SearchAltitude(Body.Sun, observer, -1, sun.solarNoon, 0.5, asrAltitude);
      assert.ok(asr);
      assert.ok(Math.abs(result.asr - asr.date) < 60000);
      assert.ok(Math.abs(result.fajr - sun.astronomicalDawn) < 60000);
      assert.ok(Math.abs(result.isha - sun.astronomicalDusk) < 60000);
    }
  });
}

const polar = { latitude: 69.6492, longitude: 18.9553, timeZone: "Europe/Oslo" };

test("uses tomorrow’s sunrise even if tomorrow has no sunset", () => {
  const location = { ...polar, date: "2026-05-17" };
  const { sunrise, solarNoon, sunset } = solarMarkers(location);
  assert.ok(sunrise < solarNoon && solarNoon < sunset);
  assert.deepEqual(prayerTimes({ ...location, method: "karachi" }).maghrib, sunset);
  assert.throws(() => prayerTimes({ ...location, date: "2026-05-18", method: "karachi" }), RangeError);
});

test("nearest-date and nearest-latitude polar fallback independently produce ordered events", () => {
  const location = { ...polar, date: "2026-06-21" };
  const parameters = CalculationMethod.Karachi();
  assert.throws(() => prayerTimes({ ...location, parameters }), RangeError);
  parameters.polarCircleResolution = PolarCircleResolution.AqrabBalad;
  const nearestLatitude = prayerTimes({ ...location, parameters });
  parameters.polarCircleResolution = PolarCircleResolution.AqrabYaum;
  const nearestDate = prayerTimes({ ...location, parameters });
  for (const { fajr, sunrise, dhuhr, asr, maghrib, isha } of [nearestLatitude, nearestDate]) {
    assert.ok(fajr < sunrise && sunrise < dhuhr && dhuhr < asr && asr < maghrib && maghrib < isha);
  }
  assert.notEqual(nearestLatitude.maghrib.getTime(), nearestDate.maghrib.getTime());
});

test("a seventh-of-night rule narrows twilight at high latitude", () => {
  const location = { latitude: 59.3293, longitude: 18.0686, timeZone: "Europe/Stockholm", date: "2026-06-21" };
  const parameters = CalculationMethod.Karachi();
  const middle = prayerTimes({ ...location, parameters });
  parameters.highLatitudeRule = HighLatitudeRule.SeventhOfTheNight;
  const seventh = prayerTimes({ ...location, parameters });
  assert.ok(seventh.fajr > middle.fajr);
  assert.ok(seventh.isha < middle.isha);
});

test("custom angle Maghrib anchors interval-based Isha", () => {
  const [latitude, longitude, timeZone, date] = cases[0];
  const parameters = CalculationMethod.Tehran();
  parameters.ishaInterval = 90;
  const location = { latitude, longitude, date, timeZone };
  const times = prayerTimes({ ...location, parameters });
  assert.ok(times.maghrib > solarMarkers(location).sunset);
  assert.equal(times.isha - times.maghrib, 90 * 60000);
});

test("checks the horizon fixtures through the timetable and solar-marker APIs", () => {
  const fixture = readFileSync(new URL("../../test-fixtures/horizon-elevation.csv", import.meta.url), "utf8");
  for (const row of fixture.trimEnd().split("\n").slice(1)) {
    const [name, lat, lon, date, timeZone, method, sunrise, sunset, ...expected] = row.split(",");
    const parameters = CalculationMethod[method]();
    parameters.elevationFromHorizon = { sunrise: Number(sunrise), sunset: Number(sunset) };
    const options = { latitude: Number(lat), longitude: Number(lon), date, timeZone, parameters };
    const times = prayerTimes(options);
    const markers = solarMarkers({ ...options, elevationFromHorizon: parameters.elevationFromHorizon });
    const events = [times.fajr, times.sunrise, times.dhuhr, times.asr, markers.sunset, times.maghrib, times.isha];
    assert.deepEqual(events.map(value => value.getTime() / 1000), expected.map(Number), name);
    assert.equal(prayerObservances(options).sunset.getTime(), markers.sunset.getTime(), name);
  }
});

test("applies custom offsets after rounding and rejects a gap below five minutes without polar substitution", () => {
  const parameters = CalculationMethod.Karachi();
  parameters.polarCircleResolution = PolarCircleResolution.AqrabBalad;
  const options = { ...polar, date: "2026-06-21", parameters };
  const baseline = prayerTimes(options);
  const gap = (baseline.sunrise - baseline.fajr) / 60_000;
  parameters.adjustments.fajr = gap - 5;
  assert.equal(prayerTimes(options).fajr.getTime(), baseline.sunrise.getTime() - 300_000);
  parameters.adjustments.fajr += 0.5;
  assert.throws(() => prayerTimes(options), RangeError);
  parameters.adjustments.fajr = -0.5;
  assert.equal(prayerTimes(options).fajr.getTime(), baseline.fajr.getTime() - 30_000);
});
