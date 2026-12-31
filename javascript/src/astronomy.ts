import {
  Body, Equator, Horizon, Illumination, MoonPhase as moonPhaseAngle, Observer, SearchAltitude,
  SearchHourAngle, SearchMoonQuarter, SearchRiseSet,
} from "astronomy-engine";
import type { AstroTime } from "astronomy-engine";
import { calendarDate, localNoon, validateCoordinates, validateInstant } from "./location.js";

export * as astronomyEngine from "astronomy-engine";

export type ObserverLocation = {
  latitude: number;
  longitude: number;
  /** Observer height above sea level, in meters. Defaults to zero. */
  elevationMeters?: number;
};

export type SkyDate = ObserverLocation & { date: string; timeZone: string };

export type SunTimes = Readonly<{
  astronomicalDawn: Date | null;
  nauticalDawn: Date | null;
  civilDawn: Date | null;
  sunrise: Date | null;
  solarNoon: Date | null;
  sunset: Date | null;
  civilDusk: Date | null;
  nauticalDusk: Date | null;
  astronomicalDusk: Date | null;
}>;

export type MoonTimes = Readonly<{ moonrise: Date | null; moonset: Date | null }>;

export type SkyBody = "sun" | "moon";

export type SkyPosition = Readonly<{ altitudeDegrees: number; azimuthDegrees: number }>;

export type MoonPhase = Readonly<{ angleDegrees: number; illuminatedFraction: number }>;

const quarters = ["newMoon", "firstQuarter", "fullMoon", "lastQuarter"] as const;

export type MoonQuarterName = typeof quarters[number];

export type MoonQuarter = Readonly<{ phase: MoonQuarterName; time: Date }>;

/** Solar events that occur within the requested local civil date. */
export function sunTimes(options: SkyDate): SunTimes {
  const { observer, start, end, days } = observingWindow(options);
  const twilight = (altitude: number, direction: 1 | -1) => withinDate(
    SearchAltitude(Body.Sun, observer, direction, start, days, altitude), end,
  );
  const riseOrSet = (direction: 1 | -1) => withinDate(
    SearchRiseSet(Body.Sun, observer, direction, start, days), end,
  );
  return {
    astronomicalDawn: twilight(-18, 1),
    nauticalDawn: twilight(-12, 1),
    civilDawn: twilight(-6, 1),
    sunrise: riseOrSet(1),
    solarNoon: withinDate(SearchHourAngle(Body.Sun, observer, 0, start).time, end),
    sunset: riseOrSet(-1),
    civilDusk: twilight(-6, -1),
    nauticalDusk: twilight(-12, -1),
    astronomicalDusk: twilight(-18, -1),
  };
}

/** The first lunar rise and set within the requested local civil date. */
export function moonTimes(options: SkyDate): MoonTimes {
  const { observer, start, end, days } = observingWindow(options);
  return {
    moonrise: withinDate(SearchRiseSet(Body.Moon, observer, 1, start, days), end),
    moonset: withinDate(SearchRiseSet(Body.Moon, observer, -1, start, days), end),
  };
}

/** Apparent altitude above the horizon and azimuth clockwise from true north. */
export function skyPosition(body: SkyBody, at: Date, location: ObserverLocation): SkyPosition {
  validateInstant(at);
  if (body !== "sun" && body !== "moon") {
    throw new RangeError("Choose the sun or moon.");
  }
  const observer = makeObserver(location);
  const equatorial = Equator(body === "sun" ? Body.Sun : Body.Moon, at, observer, true, true);
  const { altitude, azimuth } = Horizon(at, observer, equatorial.ra, equatorial.dec, "normal");
  return { altitudeDegrees: altitude, azimuthDegrees: azimuth };
}

/** Geocentric phase angle in degrees and the Moon's illuminated fraction (0–1). */
export function moonPhase(at: Date): MoonPhase {
  validateInstant(at);
  return { angleDegrees: moonPhaseAngle(at), illuminatedFraction: Illumination(Body.Moon, at).phase_fraction };
}

/** The next new moon, first quarter, full moon, or last quarter. */
export function nextMoonQuarter(after: Date): MoonQuarter {
  validateInstant(after);
  const { quarter, time } = SearchMoonQuarter(after);
  return { phase: quarters[quarter], time: time.date };
}

function makeObserver({ latitude, longitude, elevationMeters = 0 }: ObserverLocation): Observer {
  validateCoordinates(latitude, longitude);
  if (!Number.isFinite(elevationMeters)) {
    throw new RangeError("Observer elevation must be finite.");
  }
  return new Observer(latitude, longitude, elevationMeters);
}

function observingWindow(options: SkyDate) {
  const noon = localNoon(calendarDate(options.date), options.timeZone);
  const start = new Date(noon.startOfDay().epochMilliseconds);
  const end = new Date(noon.add({ days: 1 }).startOfDay().epochMilliseconds);
  return { observer: makeObserver(options), start, end, days: (end.getTime() - start.getTime()) / 86_400_000 };
}

function withinDate(event: AstroTime | null, end: Date): Date | null {
  return event !== null && event.date < end ? event.date : null;
}
