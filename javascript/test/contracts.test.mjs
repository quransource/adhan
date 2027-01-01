import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { currentPrayer, nextPrayer, prayerTimes } from "@quransource/adhan";
import { moonPhase, nextMoonQuarter } from "@quransource/adhan/astronomy";

function rows(file) {
  return readFileSync(new URL(`../../test-fixtures/${file}`, import.meta.url), "utf8")
    .trimEnd().split(/\r?\n/).slice(1).map(line => line.split(","));
}

const times = prayerTimes({
  latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
  timeZone: "Asia/Karachi", method: "karachi",
});
for (const [name, anchor, offset, current, next] of rows("prayer-lookups.csv")) {
  test(`prayer lookup: ${name}`, () => {
    const at = new Date(times[anchor].getTime() + Number(offset));
    const expected = prayer => prayer === "none" ? null : { prayer, time: times[prayer] };
    assert.deepEqual(currentPrayer(times, at), expected(current));
    assert.deepEqual(nextPrayer(times, at), expected(next));
  });
}

for (const [name, afterMillis, phase, expectedMillis] of rows("moon-quarters.csv")) {
  test(`next lunar quarter: ${name}`, () => {
    const after = new Date(Number(afterMillis));
    const event = nextMoonQuarter(after);
    assert.equal(event.phase, phase);
    assert.ok(event.time > after);
    assert.ok(Math.abs(event.time.getTime() - Number(expectedMillis)) <= 2000);
    const light = moonPhase(event.time).illuminatedFraction;
    if (phase === "newMoon") assert.ok(light < 0.01);
    else if (phase === "fullMoon") assert.ok(light > 0.99);
    else assert.ok(light > 0.48 && light < 0.52);
  });
}
