import { horizonElevations } from "./calculation-parameters.js";
import { Temporal } from "@js-temporal/polyfill";
import { calendarDate, followingLocalDate, localNoon, validateCoordinates } from "./location.js";
import { epochDay, millisecondsPerDay, SolarDay } from "./solar-calculation.js";
import { prayerTimes } from "./prayer-times.js";
import type {
  PrayerObservanceOptions, PrayerObservances, PrayerTimeOptions, PrayerWindow,
  SolarMarkers, SolarMarkerOptions,
} from "./types.js";

/** Sunrise, solar transit, and sunset without prayer-method offsets. */
export function solarMarkers(options: SolarMarkerOptions): SolarMarkers {
  const { latitude, longitude, date, timeZone } = options;
  validateCoordinates(latitude, longitude);
  const elevation = horizonElevations(options.elevationFromHorizon);
  const day = calendarDate(date);
  localNoon(day, timeZone);
  for (const offset of [0, -1, 1]) {
    const seed = day.add({ days: offset });
    const epoch = epochDay(seed.year, seed.month, seed.day);
    const solar = new SolarDay(epoch, latitude, longitude, elevation);
    const time = (minute: number) => new Date(epoch * millisecondsPerDay + Math.round(minute) * 60000);
    const [sunrise, solarNoon, sunset] = [solar.sunrise, solar.noon, solar.sunset].map(time);
    if (!(sunrise < solarNoon && solarNoon < sunset)) continue;
    const localDate = Temporal.Instant.fromEpochMilliseconds(solarNoon.getTime())
      .toZonedDateTimeISO(timeZone).toPlainDate();
    if (localDate.equals(day)) return { sunrise, solarNoon, sunset };
  }
  throw new RangeError("Solar markers could not be calculated for this date and location.");
}

/** Calculate voluntary prayer windows for the day and the night that follows it. */
export function prayerObservances(
  options: PrayerTimeOptions,
  { minutesAfterSunrise = 20, minutesBeforeSolarNoon = 10 }: PrayerObservanceOptions = {},
): PrayerObservances {
  if (![minutesAfterSunrise, minutesBeforeSolarNoon].every(
    value => Number.isSafeInteger(value) && value >= 0,
  )) {
    throw new RangeError("Prayer window offsets must be nonnegative whole minutes.");
  }
  const { maghrib, isha } = prayerTimes(options);
  const solar = solarMarkers({ ...options, elevationFromHorizon: options.parameters?.elevationFromHorizon });
  const { fajr } = prayerTimes({ ...options, date: followingLocalDate(options.date, options.timeZone) });

  const sunset = solar.sunset.getTime();
  const dawn = fajr.getTime();
  const night = dawn - sunset;
  if (night <= 0) {
    throw new RangeError("The following Fajr must occur after sunset.");
  }

  const lastThird = sunset + (2 * night) / 3;
  const duha = window(
    solar.sunrise.getTime() + minutesAfterSunrise * 60_000,
    solar.solarNoon.getTime() - minutesBeforeSolarNoon * 60_000,
  );
  const afterIsha = Math.max(sunset, isha.getTime());
  const tahajjud = window(afterIsha, dawn);
  return {
    ...solar,
    ishraq: duha?.start ?? null,
    duha,
    awwabinAfterMaghrib: window(Math.max(sunset, maghrib.getTime()), Math.min(isha.getTime(), dawn)),
    tahajjud,
    preferredTahajjud: window(Math.max(afterIsha, lastThird), dawn),
    middleOfTheNight: new Date(sunset + night / 2),
    lastThirdOfTheNight: new Date(lastThird),
    followingFajr: fajr,
  };
}

function window(start: number, end: number): PrayerWindow | null {
  return start < end ? { start: new Date(start), end: new Date(end) } : null;
}
