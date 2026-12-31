import assert from "node:assert/strict";
import test from "node:test";
import * as adhan from "@quransource/adhan";

const options = {
  latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
  timeZone: "Asia/Karachi",
};

const presets = {
  muslimWorldLeague: "MuslimWorldLeague", egyptian: "Egyptian", karachi: "Karachi",
  ummAlQura: "UmmAlQura", dubai: "Dubai", moonsightingCommittee: "MoonsightingCommittee",
  northAmerica: "NorthAmerica", kuwait: "Kuwait", qatar: "Qatar", singapore: "Singapore",
  tehran: "Tehran", turkey: "Turkey",
};

for (const [method, factory] of Object.entries(presets)) {
  test(`named preset ${method} matches editable parameters`, () => {
    const named = adhan.prayerTimes({ ...options, method });
    const parameters = adhan.CalculationMethod[factory]();
    assert.deepEqual(named, adhan.prayerTimes({ ...options, parameters }));
  });
}

test("uses custom angles and adjustments without mutating the supplied parameters", () => {
  const parameters = new adhan.CalculationParameters("Other", 17, 15);
  parameters.rounding = adhan.Rounding.None;
  const reference = adhan.prayerTimes({ ...options, parameters });
  parameters.adjustments.fajr = 3;
  const adjusted = adhan.prayerTimes({ ...options, parameters });
  assert.equal(adjusted.fajr - reference.fajr, 180_000);
  assert.deepEqual({ ...adjusted, fajr: reference.fajr }, reference);
  assert.equal(parameters.adjustments.fajr, 3);
  assert.throws(() => adhan.prayerTimes({ ...options, parameters, method: "karachi" }), RangeError);
});

test("supports an explicit polar fallback when the selected coordinates have no sunrise", () => {
  const polar = {
    latitude: 78.2232, longitude: 15.6267, date: "2026-06-21", timeZone: "Arctic/Longyearbyen",
  };
  const parameters = adhan.CalculationMethod.MuslimWorldLeague();
  assert.throws(() => adhan.prayerTimes({ ...polar, parameters }), RangeError);
  parameters.polarCircleResolution = adhan.PolarCircleResolution.AqrabBalad;
  assert.ok(adhan.prayerTimes({ ...polar, parameters }).sunrise instanceof Date);
});

test("looks up prayers at boundaries while treating sunrise as a separate event", () => {
  const times = adhan.prayerTimes({ ...options, method: "karachi" });
  assert.equal(adhan.currentPrayer(times, new Date(times.fajr.getTime() - 1)), null);
  assert.deepEqual(adhan.currentPrayer(times, times.fajr), { prayer: "fajr", time: times.fajr });
  assert.equal(adhan.currentPrayer(times, times.sunrise).prayer, "fajr");
  assert.deepEqual(adhan.nextPrayer(times, times.sunrise), { prayer: "dhuhr", time: times.dhuhr });
  assert.equal(adhan.nextPrayer(times, times.isha), null);
  assert.throws(() => adhan.nextPrayer(times, new Date(NaN)), RangeError);
});

test("computes Sunnah times from Maghrib to the following Fajr across a DST transition", () => {
  const beforeChange = {
    latitude: 40.7128, longitude: -74.006, date: "2026-03-07",
    timeZone: "America/New_York", method: "northAmerica",
  };
  const today = adhan.prayerTimes(beforeChange);
  const tomorrow = adhan.prayerTimes({ ...beforeChange, date: "2026-03-08" });
  const result = adhan.sunnahTimes(beforeChange);
  const night = tomorrow.fajr - today.maghrib;
  assert.equal(result.middleOfTheNight - today.maghrib, night / 2);
  assert.equal(result.lastThirdOfTheNight - today.maghrib, night * 2 / 3);
});

test("generates a calendar including leap day and both range endpoints", () => {
  const start = { ...options, date: "2028-02-28", method: "karachi" };
  const calendar = [...adhan.prayerCalendar(start, "2028-03-01")];
  assert.deepEqual(calendar.map(entry => entry.date), ["2028-02-28", "2028-02-29", "2028-03-01"]);
  assert.deepEqual(calendar[1].times, adhan.prayerTimes({ ...start, date: "2028-02-29" }));
  assert.throws(() => [...adhan.prayerCalendar(start, "2028-02-27")], RangeError);
});

test("validates Qibla inputs and returns a true-north bearing", () => {
  assert.ok(Math.abs(adhan.qiblaDirection(40.7128, -74.006) - 58.48) < 0.1);
  assert.throws(() => adhan.qiblaDirection(NaN, 0), RangeError);
});
