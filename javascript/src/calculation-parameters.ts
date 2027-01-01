import { namedPresets } from "./method-presets.js";

type Value<T> = T[keyof T];
const adjustments = () => ({ fajr: 0, sunrise: 0, dhuhr: 0, asr: 0, maghrib: 0, isha: 0 });
export type PrayerAdjustments = ReturnType<typeof adjustments>;

export const Madhab = { Shafi: "shafi", Hanafi: "hanafi" } as const;
export const Rounding = { Nearest: "nearest", Up: "up", None: "none" } as const;
export const Shafaq = { General: "general", Ahmer: "ahmer", Abyad: "abyad" } as const;
export const PolarCircleResolution = {
  Unresolved: "Unresolved", AqrabBalad: "AqrabBalad", AqrabYaum: "AqrabYaum",
} as const;
export const HighLatitudeRule = {
  MiddleOfTheNight: "middleofthenight", SeventhOfTheNight: "seventhofthenight",
  TwilightAngle: "twilightangle",
  recommended({ latitude }: Coordinates) {
    return Math.abs(latitude) > 48 ? HighLatitudeRule.SeventhOfTheNight : HighLatitudeRule.MiddleOfTheNight;
  },
} as const;

/** Coordinates in decimal degrees. North and east are positive. */
export class Coordinates {
  constructor(public latitude: number, public longitude: number) {}
}

type Preset = keyof typeof presets;

/** Editable angles in degrees, offsets in minutes, and prayer calculation rules. */
export class CalculationParameters {
  madhab: Value<typeof Madhab> = Madhab.Hanafi;
  rounding: Value<typeof Rounding> = Rounding.Nearest;
  shafaq: Value<typeof Shafaq> = Shafaq.General;
  polarCircleResolution: Value<typeof PolarCircleResolution> = PolarCircleResolution.Unresolved;
  highLatitudeRule: Exclude<Value<typeof HighLatitudeRule>, typeof HighLatitudeRule.recommended>
    = HighLatitudeRule.MiddleOfTheNight;
  adjustments = adjustments();
  methodAdjustments = adjustments();

  constructor(
    public method: Preset | null, public fajrAngle = 0, public ishaAngle = 0,
    public ishaInterval = 0, public maghribAngle = 0,
  ) {}

  /** Fractions of the night used to limit Fajr and Isha. */
  nightPortions(): { fajr: number; isha: number } {
    switch (this.highLatitudeRule) {
      case HighLatitudeRule.MiddleOfTheNight: return { fajr: 0.5, isha: 0.5 };
      case HighLatitudeRule.SeventhOfTheNight: return { fajr: 1 / 7, isha: 1 / 7 };
      case HighLatitudeRule.TwilightAngle: return { fajr: this.fajrAngle / 60, isha: this.ishaAngle / 60 };
      default: throw new RangeError("Unknown high-latitude rule.");
    }
  }
}

type PresetSettings = {
  fajrAngle: number;
  ishaAngle: number;
  ishaInterval?: number;
  maghribAngle?: number;
  offsets?: Partial<PrayerAdjustments>;
  rounding?: Value<typeof Rounding>;
};
const presets = { ...namedPresets, Other: { fajrAngle: 0, ishaAngle: 0 } } satisfies
  Record<string, PresetSettings>;

function parametersFor(method: Preset): CalculationParameters {
  const { fajrAngle, ishaAngle, ishaInterval, maghribAngle, offsets, rounding }: PresetSettings = presets[method];
  const parameters = new CalculationParameters(method, fajrAngle, ishaAngle, ishaInterval, maghribAngle);
  Object.assign(parameters.methodAdjustments, offsets);
  parameters.rounding = rounding ?? Rounding.Nearest;
  return parameters;
}

/** Factories that return independent editable copies of named calculation presets. */
export const CalculationMethod = {
  MuslimWorldLeague: () => parametersFor("MuslimWorldLeague"),
  Egyptian: () => parametersFor("Egyptian"),
  Karachi: () => parametersFor("Karachi"),
  UmmAlQura: () => parametersFor("UmmAlQura"),
  Dubai: () => parametersFor("Dubai"),
  MoonsightingCommittee: () => parametersFor("MoonsightingCommittee"),
  NorthAmerica: () => parametersFor("NorthAmerica"),
  Kuwait: () => parametersFor("Kuwait"),
  Qatar: () => parametersFor("Qatar"),
  Singapore: () => parametersFor("Singapore"),
  Tehran: () => parametersFor("Tehran"),
  Turkey: () => parametersFor("Turkey"),
  Other: () => parametersFor("Other"),
};
