import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import test from "node:test";
import { prayerTimes } from "../dist/index.js";

const examples = [
  { latitude: 24.8607, longitude: 67.0011, date: "2027-01-01", timeZone: "Asia/Karachi" },
  { latitude: 40.7128, longitude: -74.0060, date: "2026-03-08", timeZone: "America/New_York" },
  { latitude: -21.1368, longitude: -175.2011, date: "2027-01-01", timeZone: "Pacific/Tongatapu" },
];

for (const [file, tolerance] of [["prayer-times.csv", 60], ["preset-timetables.csv", 0]]) {
  const fixture = readFileSync(new URL(`../../test-fixtures/${file}`, import.meta.url), "utf8");
  for (const row of fixture.trimEnd().split("\n").slice(1)) {
    const [name, latitude, longitude, date, timeZone, method, madhab, ...expected] = row.split(",");
    test(`${file}: ${name}`, () => {
      const times = prayerTimes({
        latitude: Number(latitude), longitude: Number(longitude), date, timeZone, method, madhab,
      });
      const formatter = new Intl.DateTimeFormat("en", {
        timeZone, year: "numeric", month: "2-digit", day: "2-digit",
      });
      const parts = formatter.formatToParts(times.dhuhr);
      const [year, month, day] = ["year", "month", "day"]
        .map(type => parts.find(part => part.type === type).value);
      assert.equal(`${year}-${month}-${day}`, date);
      const ordered = Object.values(times).map(time => time.getTime() / 1000);
      for (const [index, instant] of ordered.entries()) {
        const difference = Math.abs(instant - Number(expected[index]));
        assert.ok(difference <= tolerance, `${Object.keys(times)[index]} differs by ${difference} seconds`);
      }
      assert.ok(ordered.every((time, index) => index === 0 || ordered[index - 1] < time));
    });
  }
}

test("calculates the same instants across ordinary host time zones", () => {
  const script = `import { prayerTimes } from './dist/index.js';
    console.log(JSON.stringify(prayerTimes(${JSON.stringify({ ...examples[1], method: "karachi" })})));`;
  const run = TZ => execFileSync(process.execPath, ["--input-type=module", "-e", script], {
    env: { ...process.env, TZ }, encoding: "utf8",
  });
  assert.equal(run("UTC"), run("America/New_York"));
  assert.equal(run("UTC"), run("Pacific/Tongatapu"));
});

test("rejects invalid and skipped dates", () => {
  for (const date of ["2027-02-29", "2027-2-28", "2011-12-30", "0099-12-31",
    "2026-04-31", "2026-00-01", "2026-01-00", "2026-01-01T12:00:00", ""]) {
    assert.throws(() => prayerTimes({
      latitude: -13.8333, longitude: -171.75, date,
      timeZone: "Pacific/Apia", method: "muslimWorldLeague",
    }), RangeError);
  }
});

const valid = { ...examples[0], method: "karachi" };
for (const patch of [
  { latitude: 90.1 }, { latitude: -90.1 }, { latitude: NaN }, { latitude: Infinity },
  { longitude: 181 }, { longitude: -181 }, { longitude: -Infinity },
  { timeZone: "Mars/Olympus" }, { timeZone: "+05:00" }, { timeZone: "" },
  { method: "constructor" }, { method: undefined }, { madhab: "unknown" },
]) {
  test(`rejects invalid input ${JSON.stringify(patch, (_, value) =>
    typeof value === "number" && !Number.isFinite(value) ? String(value) : value)}`, () => {
    assert.throws(() => prayerTimes({ ...valid, ...patch }), RangeError);
  });
}

test("defaults to Hanafi and changes only Asr when Shafi is selected", () => {
  const defaultTimes = prayerTimes(valid);
  const hanafi = prayerTimes({ ...valid, madhab: "hanafi" });
  const shafi = prayerTimes({ ...valid, madhab: "shafi" });
  assert.deepEqual(defaultTimes, hanafi);
  assert.ok(hanafi.asr > shafi.asr);
  assert.deepEqual({ ...hanafi, asr: shafi.asr }, shafi);
});

test("reports unavailable schedules during polar day and polar night", () => {
  for (const date of ["2026-06-21", "2026-12-21"]) {
    assert.throws(() => prayerTimes({
      latitude: 78.2232, longitude: 15.6267, date,
      timeZone: "Arctic/Longyearbyen", method: "muslimWorldLeague",
    }), /could not be calculated/);
  }
});
