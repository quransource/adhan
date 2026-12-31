import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { CalculationMethod, prayerTimes, prayerTimesAt } from "@quransource/adhan";

const rows = readFileSync(new URL("../../test-fixtures/instant-dates.csv", import.meta.url), "utf8")
  .trimEnd().split(/\r?\n/u).slice(1);

for (const row of rows) {
  const [name, lat, lon, timeZone, instant, date] = row.split(",");
  const configuration = {
    latitude: Number(lat), longitude: Number(lon), timeZone, method: "karachi",
  };
  test(`resolves the prayer location's local day for ${name}`, () => {
    assert.deepEqual(prayerTimesAt(configuration, new Date(instant)), {
      date, times: prayerTimes({ ...configuration, date }),
    });
  });
}

const location = { latitude: 24.86, longitude: 67, timeZone: "Asia/Karachi" };
const at = new Date("2027-01-01T00:00:00Z");

test("applies independent editable parameters to instant lookups", () => {
  const parameters = CalculationMethod.Karachi();
  parameters.adjustments.fajr = 3;
  const adjusted = prayerTimesAt({ ...location, parameters }, at);
  const reference = prayerTimesAt({ ...location, method: "karachi" }, at);
  assert.equal(adjusted.times.fajr - reference.times.fajr, 180000);
  assert.equal(adjusted.times.sunrise.getTime(), reference.times.sunrise.getTime());
  assert.throws(() => prayerTimesAt({ ...location, parameters: null }, at), RangeError);
  assert.throws(() => prayerTimesAt({ ...location, parameters: {} }, at), RangeError);
});

test("rejects invalid instants, unknown zones, and dates outside the supported year range", () => {
  const configuration = { ...location, method: "karachi" };
  assert.throws(() => prayerTimesAt(configuration, new Date(NaN)), RangeError);
  assert.throws(() => prayerTimesAt(configuration, new Date("+010000-01-01T00:00:00Z")), RangeError);
  assert.throws(() => prayerTimesAt({ ...configuration, timeZone: "+05:00" }, at), RangeError);
  assert.throws(() => prayerTimesAt({ ...configuration, timeZone: "Unknown/City" }, at), RangeError);
});
