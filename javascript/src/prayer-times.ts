import { Temporal } from "@js-temporal/polyfill";
import { CalculationMethod, Coordinates } from "./calculation-parameters.js";
import type { CalculationParameters } from "./calculation-parameters.js";
import { calculateTimetable } from "./prayer-calculation.js";
import { epochDay } from "./solar-calculation.js";
import { calendarDate, localCalendarDate, localNoon, validateCoordinates } from "./location.js";
import type {
  DailyPrayerTimes, DatedPrayerTimes, PrayerCalculationMethod, PrayerTimeConfiguration, PrayerTimeOptions,
} from "./types.js";

const methods = {
  muslimWorldLeague: CalculationMethod.MuslimWorldLeague,
  egyptian: CalculationMethod.Egyptian,
  karachi: CalculationMethod.Karachi,
  ummAlQura: CalculationMethod.UmmAlQura,
  dubai: CalculationMethod.Dubai,
  moonsightingCommittee: CalculationMethod.MoonsightingCommittee,
  northAmerica: CalculationMethod.NorthAmerica,
  kuwait: CalculationMethod.Kuwait,
  qatar: CalculationMethod.Qatar,
  singapore: CalculationMethod.Singapore,
  tehran: CalculationMethod.Tehran,
  turkey: CalculationMethod.Turkey,
} satisfies Record<PrayerCalculationMethod, typeof CalculationMethod.Karachi>;

/** Calculate prayer times as absolute instants for a location's calendar date. */
export function prayerTimes(options: PrayerTimeOptions): DailyPrayerTimes {
  const { latitude, longitude, date, timeZone } = options;
  validateCoordinates(latitude, longitude);
  const day = calendarDate(date);
  localNoon(day, timeZone);
  const parameters = calculationParameters(options);
  const coordinates = new Coordinates(latitude, longitude);

  // A location's civil date can differ from its solar calculation date
  // near the International Date Line. Identify the day by its Dhuhr.
  for (const offset of [0, -1, 1]) {
    const seed = day.add({ days: offset });
    const { fajr, sunrise, dhuhr, asr, maghrib, isha } =
      calculateTimetable(epochDay(seed.year, seed.month, seed.day), coordinates, parameters);
    const ordered = [fajr, sunrise, dhuhr, asr, maghrib, isha].map(time => time.getTime());
    if (!ordered.every((time, index) =>
      Number.isFinite(time) && (index === 0 || ordered[index - 1] < time))) {
      continue;
    }
    const localDhuhr = Temporal.Instant.fromEpochMilliseconds(dhuhr.getTime())
      .toZonedDateTimeISO(timeZone);
    if (localDhuhr.toPlainDate().equals(day)) {
      return { fajr, sunrise, dhuhr, asr, maghrib, isha };
    }
  }
  throw new RangeError("Prayer times could not be calculated for this date and location.");
}

/** Resolve an instant to the prayer location's civil date and calculate its timetable. */
export function prayerTimesAt(configuration: PrayerTimeConfiguration, at: Date): DatedPrayerTimes {
  const date = localCalendarDate(at, configuration.timeZone);
  return { date, times: prayerTimes({ ...configuration, date }) };
}

function calculationParameters({ method, madhab, parameters }: PrayerTimeOptions): CalculationParameters {
  if (parameters !== undefined) {
    if (parameters === null || typeof parameters.nightPortions !== "function" ||
        method !== undefined || madhab !== undefined) {
      throw new RangeError("Provide calculation parameters or a named method with an optional madhab.");
    }
    return parameters;
  }
  if (method === undefined || !Object.hasOwn(methods, method)) {
    throw new RangeError("Unknown prayer calculation method.");
  }
  if (madhab !== undefined && madhab !== "shafi" && madhab !== "hanafi") {
    throw new RangeError("Madhab must be shafi or hanafi.");
  }
  const preset = methods[method]();
  if (madhab !== undefined) preset.madhab = madhab;
  return preset;
}
