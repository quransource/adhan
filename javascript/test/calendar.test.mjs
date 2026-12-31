import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { prayerCalendar, prayerTimes } from "@quransource/adhan";

const rows = readFileSync(new URL("../../test-fixtures/calendar-ranges.csv", import.meta.url), "utf8")
  .trimEnd().split(/\r?\n/u).slice(1);

for (const row of rows) {
  const [name, latitude, longitude, timeZone, startDate, endDate, count] = row.split(",");
  test(`returns every day in the ${name} calendar range`, () => {
    const options = {
      latitude: Number(latitude), longitude: Number(longitude), timeZone, date: startDate, method: "karachi",
    };
    const entries = [...prayerCalendar(options, endDate)];
    assert.equal(entries.length, Number(count));
    assert.equal(entries[0].date, startDate);
    assert.equal(entries.at(-1).date, endDate);
    assert.equal(new Set(entries.map(entry => entry.date)).size, entries.length);
    for (const { date, times } of entries) {
      assert.deepEqual(times, prayerTimes({ ...options, date }));
    }
  });
}

test("reports a skipped civil date rather than returning a shorter calendar", () => {
  const options = { latitude: -13.8333, longitude: -171.75, timeZone: "Pacific/Apia", date: "2011-12-30", method: "karachi" };
  assert.throws(() => [...prayerCalendar(options, "2011-12-31")], RangeError);
});
