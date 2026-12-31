import { Temporal } from "@js-temporal/polyfill";
import { Coordinates } from "./calculation-parameters.js";
import { Qibla } from "./prayer-calculation.js";
import { calendarDate, followingLocalDate, validateCoordinates, validateInstant } from "./location.js";
import { prayerTimes } from "./prayer-times.js";
import type {
  DailyPrayerTimes, DatedPrayerTimes, NightPrayerTimes, PrayerEvent, PrayerName, PrayerTimeOptions,
} from "./types.js";

const prayers: readonly PrayerName[] = ["fajr", "dhuhr", "asr", "maghrib", "isha"];

/** The initial Qibla bearing, clockwise from true north in degrees. */
export function qiblaDirection(latitude: number, longitude: number): number {
  validateCoordinates(latitude, longitude);
  return Qibla(new Coordinates(latitude, longitude));
}

/** The most recent prayer in this timetable, including an exact match. */
export function currentPrayer(times: DailyPrayerTimes, at = new Date()): PrayerEvent | null {
  validateInstant(at);
  for (let index = prayers.length - 1; index >= 0; index--) {
    const prayer = prayers[index];
    if (times[prayer] <= at) {
      return { prayer, time: times[prayer] };
    }
  }
  return null;
}

/** The first prayer strictly after the instant in this timetable. */
export function nextPrayer(times: DailyPrayerTimes, at = new Date()): PrayerEvent | null {
  validateInstant(at);
  const prayer = prayers.find(name => times[name] > at);
  return prayer === undefined ? null : { prayer, time: times[prayer] };
}

/** Divide the night from today's Maghrib to the following local day's Fajr. */
export function sunnahTimes(options: PrayerTimeOptions): NightPrayerTimes {
  const { maghrib } = prayerTimes(options);
  const { fajr } = prayerTimes({ ...options, date: followingLocalDate(options.date, options.timeZone) });
  const night = fajr.getTime() - maghrib.getTime();
  if (night <= 0) {
    throw new RangeError("The following Fajr must occur after Maghrib.");
  }
  return {
    middleOfTheNight: new Date(maghrib.getTime() + night / 2),
    lastThirdOfTheNight: new Date(maghrib.getTime() + 2 * night / 3),
  };
}

/** Walk the requested range of local dates, including both endpoints. */
export function* prayerCalendar(
  options: PrayerTimeOptions,
  endDate: string,
): IterableIterator<DatedPrayerTimes> {
  const end = calendarDate(endDate);
  const first = calendarDate(options.date);
  if (Temporal.PlainDate.compare(first, end) > 0) {
    throw new RangeError("The last date must be on or after the first date.");
  }
  for (let day = first; Temporal.PlainDate.compare(day, end) <= 0; day = day.add({ days: 1 })) {
    const date = day.toString();
    yield { date, times: prayerTimes({ ...options, date }) };
  }
}
