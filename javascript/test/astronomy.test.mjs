import assert from "node:assert/strict";
import test from "node:test";
import { moonPhase, moonTimes, nextMoonQuarter, skyPosition, sunTimes } from "@quransource/adhan/astronomy";

test("returns ordered twilight, sunrise, transit, and sunset on a 23-hour local date", () => {
  const events = Object.values(sunTimes({
    latitude: 40.7128, longitude: -74.006, date: "2026-03-08", timeZone: "America/New_York",
  }));
  const start = new Date("2026-03-08T05:00:00Z");
  const end = new Date("2026-03-09T04:00:00Z");
  assert.ok(events.every((event, index) =>
    event instanceof Date && event >= start && event < end && (index === 0 || event > events[index - 1])));
});

test("returns null for polar sunrise and sunset while still finding the transit", () => {
  const result = sunTimes({
    latitude: 78.2232, longitude: 15.6267, date: "2026-06-21", timeZone: "Arctic/Longyearbyen",
  });
  assert.equal(result.sunrise, null);
  assert.equal(result.sunset, null);
  assert.equal(result.civilDawn, null);
  assert.ok(result.solarNoon instanceof Date);
});

test("lunar rise and set use the requested day near the International Date Line", () => {
  const events = Object.values(moonTimes({
    latitude: -21.1368, longitude: -175.2011, date: "2027-01-01", timeZone: "Pacific/Tongatapu",
  }));
  const start = new Date("2026-12-31T11:00:00Z");
  const end = new Date("2027-01-01T11:00:00Z");
  assert.ok(events.some(event => event instanceof Date));
  assert.ok(events.every(event => event === null || event >= start && event < end));
});

test("matches the published March 2026 full moon within two minutes", () => {
  // US Naval Observatory: https://aa.usno.navy.mil/calculated/moon/phases?year=2026
  const event = nextMoonQuarter(new Date("2026-03-01T00:00:00Z"));
  assert.equal(event.phase, "fullMoon");
  assert.ok(Math.abs(event.time - new Date("2026-03-03T11:38:00Z")) <= 120_000);
  const phase = moonPhase(event.time);
  assert.ok(Math.abs(phase.angleDegrees - 180) < 0.01);
  assert.ok(phase.illuminatedFraction > 0.99 && phase.illuminatedFraction <= 1);
});

test("places the equinox Sun high above the equator at local noon", () => {
  const location = { latitude: 0, longitude: 0 };
  const at = new Date("2026-03-20T12:00:00Z");
  const sun = skyPosition("sun", at, location);
  const moon = skyPosition("moon", at, location);
  assert.ok(sun.altitudeDegrees > 87);
  assert.ok(moon.altitudeDegrees < sun.altitudeDegrees);
  assert.ok(sun.azimuthDegrees >= 0 && sun.azimuthDegrees < 360);
  assert.throws(() => skyPosition("sun", new Date(NaN), location), RangeError);
  assert.throws(() => skyPosition("sun", at, { ...location, elevationMeters: Infinity }), RangeError);
  assert.throws(() => sunTimes({ ...location, date: "2011-12-30", timeZone: "Pacific/Apia" }), RangeError);
});
