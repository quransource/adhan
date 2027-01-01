import type { CalculationParameters, ElevationFromHorizon } from "./calculation-parameters.js";

/** The supported prayer calculation presets. */
export type PrayerCalculationMethod =
  | "muslimWorldLeague"
  | "egyptian"
  | "karachi"
  | "ummAlQura"
  | "dubai"
  | "moonsightingCommittee"
  | "northAmerica"
  | "kuwait"
  | "qatar"
  | "singapore"
  | "tehran"
  | "turkey";

/** The shadow-length convention used to calculate Asr. */
export type PrayerMadhab = "shafi" | "hanafi";

export type PrayerLocation = {
  /** Latitude in decimal degrees, positive north. */
  latitude: number;
  /** Longitude in decimal degrees, positive east. */
  longitude: number;
  /** IANA time zone for the prayer location, such as Asia/Karachi. */
  timeZone: string;
};

/** A prayer location and either a named method or editable calculation parameters. */
export type PrayerTimeConfiguration = PrayerLocation & (
  | { method: PrayerCalculationMethod; madhab?: PrayerMadhab; parameters?: never }
  | { parameters: CalculationParameters; method?: never; madhab?: never }
);

export type PrayerTimeOptions = PrayerTimeConfiguration & {
  /** Gregorian calendar date at the prayer location, in YYYY-MM-DD format. */
  date: string;
};

/** Five prayer times and sunrise as absolute instants. */
export type DailyPrayerTimes = Readonly<{
  fajr: Date;
  sunrise: Date;
  dhuhr: Date;
  asr: Date;
  maghrib: Date;
  isha: Date;
}>;

/** A timetable paired with its civil date at the prayer location. */
export type DatedPrayerTimes = Readonly<{ date: string; times: DailyPrayerTimes }>;

export type PrayerName = Exclude<keyof DailyPrayerTimes, "sunrise">;

export type PrayerEvent = Readonly<{ prayer: PrayerName; time: Date }>;

export type NightPrayerTimes = Readonly<{
  middleOfTheNight: Date;
  lastThirdOfTheNight: Date;
}>;

/** Solar reference times on the location's civil date. */
export type SolarMarkerOptions = PrayerLocation & Pick<PrayerTimeOptions, "date"> & {
  elevationFromHorizon?: ElevationFromHorizon;
};

export type SolarMarkers = Readonly<{ sunrise: Date; solarNoon: Date; sunset: Date }>;

/** A time interval with an inclusive start and exclusive end. */
export type PrayerWindow = Readonly<{ start: Date; end: Date }>;

export type PrayerObservanceOptions = Readonly<{
  /** Whole minutes after sunrise. Defaults to 20. */
  minutesAfterSunrise?: number;
  /** Whole minutes before solar noon. Defaults to 10. */
  minutesBeforeSolarNoon?: number;
}>;

/** Solar markers and voluntary prayer windows for the date and ensuing night. */
export type PrayerObservances = SolarMarkers & NightPrayerTimes & Readonly<{
  ishraq: Date | null;
  duha: PrayerWindow | null;
  awwabinAfterMaghrib: PrayerWindow | null;
  tahajjud: PrayerWindow | null;
  preferredTahajjud: PrayerWindow | null;
  followingFajr: Date;
}>;
