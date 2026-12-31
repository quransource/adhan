import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { solarMarkers } from "@quransource/adhan";

const rows = readFileSync(new URL("../../test-fixtures/solar-reference.csv", import.meta.url), "utf8")
  .trimEnd().split(/\r?\n/u).slice(1);

for (const row of rows) {
  const [location, latitude, longitude, timeZone, date, ...reference] = row.split(",");
  test(`solar markers agree with the independent model for ${location} on ${date}`, () => {
    const times = solarMarkers({ latitude: Number(latitude), longitude: Number(longitude), timeZone, date });
    for (const [index, event] of ["sunrise", "solarNoon", "sunset"].entries()) {
      const drift = Math.abs(times[event].getTime() / 1000 - Number(reference[index]));
      assert.ok(drift <= 60, `${event} differs by ${drift} seconds`);
    }
    assert.ok(times.sunrise < times.solarNoon && times.solarNoon < times.sunset);
  });
}
