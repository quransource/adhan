import { CalculationParameters, Coordinates, Madhab, PolarCircleResolution, Rounding, Shafaq, horizonElevations } from "./calculation-parameters.js";
import type { PrayerAdjustments } from "./calculation-parameters.js";
import { validateCoordinates } from "./location.js";
import { bearing, epochDay, millisecondsPerDay, minutesPerDay, SolarDay } from "./solar-calculation.js";

const names = ["fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"] as const;
type PrayerKey = keyof PrayerAdjustments;
export const Prayer = {
  None: "none", Fajr: "fajr", Sunrise: "sunrise", Dhuhr: "dhuhr",
  Asr: "asr", Maghrib: "maghrib", Isha: "isha",
} as const;
type PrayerValue = typeof Prayer[keyof typeof Prayer];

const dawn = [75, 28.65, 19.44, 32.74, 48.1];
const dusk = {
  [Shafaq.General]: [75, 25.6, 2.05, -9.21, 6.14],
  [Shafaq.Ahmer]: [62, 17.4, -7.16, 5.12, 19.44],
  [Shafaq.Abyad]: [75, 25.6, 7.16, 36.84, 81.84],
};

function seasonalMinutes(day: number, latitude: number, coefficients: readonly number[]): number {
  const year = new Date(day * millisecondsPerDay).getUTCFullYear();
  const month = latitude >= 0 ? 12 : 6;
  const nominal = epochDay(year, month, 21);
  const solstice = nominal <= day ? nominal : epochDay(year - 1, month, 21);
  const days = Math.min(day - solstice, 364);
  const boundaries = [0, 91, 137, 183, 229, 275, 365];
  const points = [1, 2, 3, 4, 3, 2, 1];
  const segment = boundaries.findIndex(value => value > days) - 1;
  const progress = (days - boundaries[segment]) / (boundaries[segment + 1] - boundaries[segment]);
  const start = coefficients[points[segment]];
  const end = coefficients[points[segment + 1]];
  return coefficients[0] + Math.abs(latitude) / 55 * (start + (end - start) * progress);
}

const minimumGap = 300_000;

function ordered(times: ReturnType<typeof candidate>): boolean {
  return names.every((name, index) => Number.isFinite(times[name].getTime())
    && (index === 0 || times[name].getTime() - times[names[index - 1]].getTime() >= minimumGap));
}

function candidate(
  day: number, seasonalDay: number, latitude: number, longitude: number,
  elevation: ReturnType<typeof horizonElevations>, parameters: CalculationParameters,
) {
  const solar = new SolarDay(day, latitude, longitude, elevation);
  const tomorrow = new SolarDay(day + 1, latitude, longitude, elevation);
  const { sunrise, sunset, noon: dhuhr } = solar;
  const night = tomorrow.sunrise + minutesPerDay - sunset;
  let fajr = NaN, maghrib = NaN, isha = NaN;
  const asr = solar.asr(parameters.madhab === Madhab.Hanafi ? 2 : 1);
  if (Number.isFinite(sunrise + sunset) && night > 0) {
    const portions = parameters.nightPortions();
    const seasonal = parameters.method === "MoonsightingCommittee";
    const safeFajr = sunrise - (seasonal ? seasonalMinutes(seasonalDay, latitude, dawn) : night * portions.fajr);
    const safeIsha = sunset + (seasonal ? seasonalMinutes(seasonalDay, latitude, dusk[parameters.shafaq]) : night * portions.isha);
    const seventh = seasonal && Math.abs(latitude) >= 55;
    const dawnTime = seventh ? sunrise - night / 7 : solar.twilight(parameters.fajrAngle, -1);
    const duskTime = seventh ? sunset + night / 7 : solar.twilight(parameters.ishaAngle, 1);
    fajr = sunrise - dawnTime >= 5 ? Math.max(dawnTime, safeFajr) : safeFajr;
    maghrib = sunset;
    const twilight = parameters.maghribAngle > 0 ? solar.twilight(parameters.maghribAngle, 1) : NaN;
    if (parameters.ishaInterval > 0) {
      if (twilight > sunset) maghrib = twilight;
      isha = maghrib + parameters.ishaInterval;
    } else {
      isha = duskTime - sunset >= 5 ? Math.min(duskTime, safeIsha) : safeIsha;
      if (twilight > sunset && twilight < isha) maghrib = twilight;
    }
  }

  // Represent substitute dates as offsets from the requested day's UTC midnight.
  const time = (minutes: number, prayer?: PrayerKey) => {
    if (prayer) minutes += parameters.methodAdjustments[prayer];
    if (parameters.rounding === Rounding.Up) minutes = Math.ceil(minutes);
    if (parameters.rounding === Rounding.Nearest) minutes = Math.round(minutes);
    return new Date(seasonalDay * millisecondsPerDay + Math.floor(minutes * 60) * 1000);
  };
  return {
    fajr: time(fajr, "fajr"), sunrise: time(sunrise, "sunrise"), dhuhr: time(dhuhr, "dhuhr"),
    asr: time(asr, "asr"), sunset: time(sunset), maghrib: time(maghrib, "maghrib"), isha: time(isha, "isha"),
  };
}

function resolveDay(day: number, { latitude, longitude }: Coordinates, parameters: CalculationParameters) {
  const elevation = horizonElevations(parameters.elevationFromHorizon);
  const calculate = (seed: number, lat: number) => candidate(seed, day, lat, longitude, elevation, parameters);
  const direct = calculate(day, latitude);
  if (ordered(direct)) return direct;
  if (parameters.polarCircleResolution === PolarCircleResolution.AqrabBalad) {
    for (let nearby = Math.abs(latitude); nearby > 0;) {
      nearby = Math.max(0, nearby - 0.5);
      const result = calculate(day, Math.sign(latitude) * nearby);
      if (ordered(result)) return result;
    }
  } else if (parameters.polarCircleResolution === PolarCircleResolution.AqrabYaum) {
    for (let offset = 1; offset <= 183; offset++) {
      for (const seed of [day + offset, day - offset]) {
        const result = calculate(seed, latitude);
        if (ordered(result)) return result;
      }
    }
  }
  return undefined;
}

export function calculateTimetable(day: number, coordinates: Coordinates, parameters: CalculationParameters) {
  const validAngles = [parameters.fajrAngle, parameters.ishaAngle, parameters.maghribAngle]
    .every(angle => angle >= 0 && angle <= 90);
  const validInterval = Number.isFinite(parameters.ishaInterval) && parameters.ishaInterval >= 0;
  const times = Number.isFinite(day) && validAngles && validInterval ? resolveDay(day, coordinates, parameters) : undefined;
  if (times) {
    for (const name of names) {
      const seconds = Math.floor(parameters.adjustments[name] * 60);
      times[name] = new Date(times[name].getTime() + seconds * 1000);
    }
    if (ordered(times)) return times;
  }
  const invalid = () => new Date(NaN);
  return {
    fajr: invalid(), sunrise: invalid(), dhuhr: invalid(), asr: invalid(),
    sunset: invalid(), maghrib: invalid(), isha: invalid(),
  };
}

function legacySeed(coordinates: Coordinates, date: Date): number {
  const day = epochDay(date.getFullYear(), date.getMonth() + 1, date.getDate());
  const { latitude, longitude, utcOffset } = coordinates;
  if (utcOffset === undefined || !Number.isFinite(day)) return day;
  if (!Number.isFinite(utcOffset) || utcOffset < -12 || utcOffset > 14) {
    throw new RangeError("UTC offset must be between -12 and +14 hours.");
  }
  const noon = day * minutesPerDay + 720 - utcOffset * 60;
  let closest = day;
  let distance = Infinity;
  for (const seed of [day, day - 1, day + 1]) {
    const transit = seed * minutesPerDay + new SolarDay(seed, latitude, longitude).noon;
    const difference = Math.abs(noon - transit);
    if (difference < distance) {
      closest = seed;
      distance = difference;
    }
  }
  return closest;
}

/** Initial bearing to the Kaaba clockwise from true north, in degrees. */
export function Qibla(coordinates: Coordinates): number {
  validateCoordinates(coordinates.latitude, coordinates.longitude);
  return bearing(coordinates.latitude, coordinates.longitude);
}

/** Low-level timetable for the local date represented by a JavaScript Date. */
export class PrayerTimes {
  readonly fajr: Date;
  readonly sunrise: Date;
  readonly dhuhr: Date;
  readonly asr: Date;
  readonly sunset: Date;
  readonly maghrib: Date;
  readonly isha: Date;

  constructor(public coordinates: Coordinates, public date: Date, public calculationParameters: CalculationParameters) {
    validateCoordinates(coordinates.latitude, coordinates.longitude);
    const day = legacySeed(coordinates, date);
    ({ fajr: this.fajr, sunrise: this.sunrise, dhuhr: this.dhuhr, asr: this.asr,
      sunset: this.sunset, maghrib: this.maghrib, isha: this.isha } =
      calculateTimetable(day, coordinates, calculationParameters));
  }

  get isValid(): boolean {
    return ordered(this);
  }

  /** Returns a named prayer or sunrise instant, or null for Prayer.None. */
  timeForPrayer(prayer: PrayerValue): Date | null {
    return prayer === Prayer.None ? null : this[prayer];
  }

  /** Returns the last named event at or before the instant, including sunrise. */
  currentPrayer(date = new Date()): PrayerValue {
    return [...names].reverse().find(name => this[name] <= date) ?? Prayer.None;
  }

  /** Returns the first named event strictly after the instant, including sunrise. */
  nextPrayer(date = new Date()): PrayerValue {
    return names.find(name => this[name] > date) ?? Prayer.None;
  }
}

/** Divides the interval from Maghrib to the following Fajr for a low-level timetable. */
export class SunnahTimes {
  readonly middleOfTheNight: Date;
  readonly lastThirdOfTheNight: Date;

  constructor(times: PrayerTimes) {
    const { date, coordinates, calculationParameters, maghrib } = times;
    const tomorrow = legacySeed(coordinates, date) + 1;
    const { fajr } = calculateTimetable(tomorrow, coordinates, calculationParameters);
    const start = maghrib.getTime();
    const night = times.isValid && fajr.getTime() > start ? fajr.getTime() - start : NaN;
    this.middleOfTheNight = new Date(start + night / 2);
    this.lastThirdOfTheNight = new Date(start + night * 2 / 3);
  }

  get isValid(): boolean {
    return Number.isFinite(this.middleOfTheNight.getTime()) && Number.isFinite(this.lastThirdOfTheNight.getTime());
  }
}
