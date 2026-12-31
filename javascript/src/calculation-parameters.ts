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

type PresetSettings = readonly [number, number, number?, number?, Partial<PrayerAdjustments>?];
const presets = {
  MuslimWorldLeague: [18, 17, 0, 0, { dhuhr: 1 }],
  Egyptian: [19.5, 17.5, 0, 0, { dhuhr: 1 }],
  Karachi: [18, 18, 0, 0, { dhuhr: 1 }],
  UmmAlQura: [18.5, 0, 90],
  Dubai: [18.2, 18.2, 0, 0, { sunrise: -3, dhuhr: 3, asr: 3, maghrib: 3 }],
  MoonsightingCommittee: [18, 18, 0, 0, { dhuhr: 5, maghrib: 3 }],
  NorthAmerica: [15, 15, 0, 0, { dhuhr: 1 }],
  Kuwait: [18, 17.5],
  Qatar: [18, 0, 90],
  Singapore: [20, 18, 0, 0, { dhuhr: 1 }],
  Tehran: [17.7, 14, 0, 4.5],
  Turkey: [18, 17, 0, 0, { sunrise: -7, dhuhr: 5, asr: 4, maghrib: 7 }],
  Other: [0, 0],
} satisfies Record<string, PresetSettings>;

function parametersFor(method: Preset): CalculationParameters {
  const [fajr, isha, interval, maghrib, offsets]: PresetSettings = presets[method];
  const parameters = new CalculationParameters(method, fajr, isha, interval, maghrib);
  Object.assign(parameters.methodAdjustments, offsets);
  if (method === "Singapore") parameters.rounding = Rounding.Up;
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
