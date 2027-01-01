import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import test from "node:test";
import { CalculationMethod, prayerObservances, prayerTimes, solarMarkers } from "@quransource/adhan";
import { sunTimes } from "@quransource/adhan/astronomy";

const rows = readFileSync(new URL("../../test-fixtures/observances.csv", import.meta.url), "utf8")
  .trimEnd().split(/\r?\n/u).slice(1);

for (const row of rows) {
  const [name, latitude, longitude, timeZone, date, followingDate, after, before, sunrise, noon, sunset,
    duhaAvailable, tahajjudAvailable] = row.split(",");
  const options = { latitude: Number(latitude), longitude: Number(longitude), date, timeZone, method: "karachi" };
  test(`calculates solar markers and voluntary prayer windows for ${name}`, () => {
    const solar = solarMarkers(options);
    const result = prayerObservances(options, { minutesAfterSunrise: Number(after), minutesBeforeSolarNoon: Number(before) });
    const today = prayerTimes(options);
    const tomorrow = prayerTimes({ ...options, date: followingDate });
    for (const [key, expected] of [["sunrise", sunrise], ["solarNoon", noon], ["sunset", sunset]]) {
      assert.ok(Math.abs(solar[key].getTime() / 1000 - Number(expected)) <= 60, key);
      assert.deepEqual(result[key], solar[key], key);
    }
    if (duhaAvailable === "1") {
      assert.equal(result.ishraq - solar.sunrise, Number(after) * 60_000);
      assert.deepEqual(result.duha.start, result.ishraq);
      assert.equal(solar.solarNoon - result.duha.end, Number(before) * 60_000);
    } else {
      assert.equal(result.ishraq, null);
      assert.equal(result.duha, null);
    }
    assert.deepEqual(result.awwabinAfterMaghrib, { start: today.maghrib, end: today.isha });
    assert.deepEqual(result.tahajjud, tahajjudAvailable === "1" ? { start: today.isha, end: tomorrow.fajr } : null);
    assert.deepEqual(result.followingFajr, tomorrow.fajr);
    const night = tomorrow.fajr - solar.sunset;
    assert.equal(result.middleOfTheNight.getTime(), Math.trunc(solar.sunset.getTime() + night / 2));
    assert.equal(result.lastThirdOfTheNight.getTime(), Math.trunc(solar.sunset.getTime() + night * 2 / 3));
    if (tahajjudAvailable === "1") {
      assert.deepEqual(result.preferredTahajjud.end, tomorrow.fajr);
      assert.equal(result.preferredTahajjud.start.getTime(), Math.max(today.isha, result.lastThirdOfTheNight));
    } else {
      assert.equal(result.preferredTahajjud, null);
    }
  });
}

const karachi = { latitude: 24.8607, longitude: 67.0011, date: "2027-01-01", timeZone: "Asia/Karachi" };
const settings = { ...karachi, method: "karachi" };

test("keeps astronomical sunset separate from adjusted Maghrib and starts preferred Tahajjud after Isha", () => {
  const parameters = CalculationMethod.Karachi();
  parameters.adjustments.maghrib = 5;
  parameters.adjustments.sunrise = 7;
  parameters.adjustments.isha = 480;
  const options = { ...karachi, parameters };
  const times = prayerTimes(options);
  const result = prayerObservances(options);
  assert.equal(times.maghrib - result.sunset, 5 * 60_000);
  assert.equal(times.sunrise - result.sunrise, 7 * 60_000);
  assert.deepEqual(result.awwabinAfterMaghrib.start, times.maghrib);
  assert.deepEqual(result.preferredTahajjud.start, times.isha);
  assert.ok(result.lastThirdOfTheNight < result.preferredTahajjud.start);
  assert.deepEqual(result.lastThirdOfTheNight, prayerObservances(settings).lastThirdOfTheNight);

  parameters.adjustments.isha = 700;
  const delayed = prayerObservances(options);
  assert.equal(delayed.tahajjud, null);
  assert.equal(delayed.preferredTahajjud, null);
  assert.deepEqual(delayed.awwabinAfterMaghrib.end, delayed.followingFajr);
});

test("compares unadjusted solar markers with the independent astronomy API", () => {
  const calculated = solarMarkers(karachi);
  const astronomy = sunTimes(karachi);
  for (const key of ["sunrise", "solarNoon", "sunset"]) {
    assert.ok(astronomy[key] instanceof Date);
    assert.ok(Math.abs(calculated[key] - astronomy[key]) <= 120_000, key);
  }
});

test("rejects invalid buffers, preserves zero, and returns no Duha when buffers overlap", () => {
  for (const minutesAfterSunrise of [-1, 0.5, Infinity, NaN]) {
    assert.throws(() => prayerObservances(settings, { minutesAfterSunrise }), RangeError);
  }
  assert.throws(() => prayerObservances(settings, { minutesBeforeSolarNoon: -1 }), RangeError);
  const zero = prayerObservances(settings, { minutesAfterSunrise: 0, minutesBeforeSolarNoon: 0 });
  assert.deepEqual(zero.ishraq, zero.sunrise);
  assert.deepEqual(zero.duha.end, zero.solarNoon);
  const short = prayerObservances(settings, { minutesAfterSunrise: 600 });
  assert.equal(short.ishraq, null);
  assert.equal(short.duha, null);
  assert.ok(short.tahajjud);
});

test("uses the next existing local date for Fajr after a full-day time-zone jump", () => {
  const options = { latitude: -13.8333, longitude: -171.75, date: "2011-12-29", timeZone: "Pacific/Apia", method: "karachi" };
  const code = `import { prayerObservances } from "@quransource/adhan";
    console.log(prayerObservances(${JSON.stringify(options)}).followingFajr.toISOString());`;
  const output = execFileSync(process.execPath, ["--input-type=module", "-e", code], {
    env: { ...process.env, TZ: "UTC" }, encoding: "utf8",
  });
  assert.equal(output.trim(), "2011-12-30T15:42:00.000Z");
});

test("reports unavailable prayer windows during polar day", () => {
  const polar = { latitude: 78.2232, longitude: 15.6267, date: "2026-06-21", timeZone: "Arctic/Longyearbyen" };
  assert.throws(() => solarMarkers(polar), RangeError);
  assert.throws(() => prayerObservances({ ...polar, method: "karachi" }), RangeError);
});
