import {
  CalculationMethod, CalculationParameters, currentPrayer, nextPrayer, prayerCalendar,
  prayerObservances, prayerTimes, prayerTimesAt, qiblaDirection, solarMarkers, sunnahTimes,
} from "@quransource/adhan";
import type {
  DailyPrayerTimes, DatedPrayerTimes, NightPrayerTimes, PrayerCalculationMethod, PrayerEvent,
  PrayerLocation, PrayerMadhab, PrayerName, PrayerObservanceOptions, PrayerObservances,
  PrayerTimeConfiguration, PrayerTimeOptions, PrayerWindow, SolarMarkers, SolarMarkerOptions,
} from "@quransource/adhan";
import { astronomyEngine, moonPhase, moonTimes, nextMoonQuarter, skyPosition, sunTimes } from "@quransource/adhan/astronomy";
import type {
  MoonPhase, MoonQuarter, MoonQuarterName, MoonTimes, ObserverLocation, SkyBody, SkyDate, SkyPosition, SunTimes,
} from "@quransource/adhan/astronomy";

const location: PrayerLocation = { latitude: 24.86, longitude: 67, timeZone: "Asia/Karachi" };
const observer: ObserverLocation = { ...location, elevationMeters: 10 };
const date = "2027-01-01";
const at = new Date("2027-01-01T00:00:00Z");
const method: PrayerCalculationMethod = "karachi";
const madhab: PrayerMadhab = "hanafi";
const configuration: PrayerTimeConfiguration = { ...location, method, madhab };
const options: PrayerTimeOptions = { ...configuration, date };
const parameters: CalculationParameters = CalculationMethod.Karachi();
parameters.adjustments.fajr = 2;

const times: DailyPrayerTimes = prayerTimes(options);
const adjusted: DailyPrayerTimes = prayerTimes({ ...location, date, parameters });
const dated: DatedPrayerTimes = prayerTimesAt(configuration, at);
const calendar: IterableIterator<DatedPrayerTimes> = prayerCalendar(options, date);
const night: NightPrayerTimes = sunnahTimes(options);
const current: PrayerEvent | null = currentPrayer(times, at);
const next: PrayerEvent | null = nextPrayer(times, at);
const prayer: PrayerName | undefined = next?.prayer;
const bearing: number = qiblaDirection(location.latitude, location.longitude);
const solarOptions: SolarMarkerOptions = { ...location, date };
const solarMarkersResult: SolarMarkers = solarMarkers(solarOptions);
const buffers: PrayerObservanceOptions = { minutesAfterSunrise: 20 };
const observances: PrayerObservances = prayerObservances(options, buffers);
const duha: PrayerWindow | null = observances.duha;

const skyDate: SkyDate = { ...observer, timeZone: location.timeZone, date };
const solar: SunTimes = sunTimes(skyDate);
const lunar: MoonTimes = moonTimes(skyDate);
const body: SkyBody = "moon";
const position: SkyPosition = skyPosition(body, at, observer);
const phase: MoonPhase = moonPhase(at);
const quarter: MoonQuarter = nextMoonQuarter(at);
const quarterName: MoonQuarterName = quarter.phase;
const rawAngle: number = astronomyEngine.MoonPhase(at);

// @ts-expect-error An explicit calendar date is required here.
prayerTimes(configuration);
// @ts-expect-error A preset and custom parameters are mutually exclusive.
prayerTimes({ ...options, parameters });
// @ts-expect-error The instant API expects a Date.
prayerTimesAt(configuration, date);
// @ts-expect-error Unsupported preset.
prayerTimes({ ...options, method: "automatic" });
// @ts-expect-error Timetable fields are read-only.
times.fajr = at;
// @ts-expect-error Sunrise is an event in the timetable but is outside the five prayers.
const sunrise: PrayerName = "sunrise";
// @ts-expect-error A solar event can be absent.
const rise: Date = solar.sunrise;
// @ts-expect-error skyPosition accepts the Sun or Moon only.
skyPosition("mars", at, observer);
// @ts-expect-error The daily astronomy functions require the observer's time zone.
moonTimes({ ...observer, date });
// @ts-expect-error Voluntary prayer windows can be absent.
const requiredDuha: PrayerWindow = observances.duha;
// @ts-expect-error Offsets use numeric minutes.
prayerObservances(options, { minutesAfterSunrise: "20" });
