# @quransource/adhan

Calculate Islamic prayer times for a location’s local date and time zone. This is a JavaScript ES module with built-in TypeScript declarations. Use Node.js 22 or later for Node projects.

## What you can calculate

| Result | What it gives you |
| --- | --- |
| Fajr | The beginning of the dawn prayer time, calculated using the selected method. |
| Sunrise | The time of sunrise; included as a reference between Fajr and Dhuhr, not as one of the five prayers. |
| Dhuhr | The midday prayer time, based on solar noon and the selected settings. |
| Asr | The afternoon prayer time, using the Hanafi or Shafi shadow-length convention. |
| Maghrib | The sunset prayer time, including the selected method's settings and adjustments. |
| Isha | The night prayer time, calculated from a twilight angle or a fixed interval according to the method. |

The package also calculates Ishraq, Duha (Chasht), evening Awwabin, and Tahajjud windows; the middle and last third of the night; the current and next prayer; a date range of timetables; Qibla direction; and Sun and Moon events. See the examples below for the inputs, returned values, and timing conventions.

## Install

From your application directory, install the package from npm.

```sh
npm install @quransource/adhan
```

To test a checkout before publication, build and install its archive instead:

```sh
cd javascript
npm ci
npm pack
npm install /path/to/adhan/javascript/quransource-adhan-0.1.0.tgz
```

## Usage

```js
import { prayerTimes } from "@quransource/adhan";

const times = prayerTimes({
  latitude: 24.8607,
  longitude: 67.0011,
  date: "2027-01-01",
  timeZone: "Asia/Karachi",
  method: "karachi",
  madhab: "hanafi",
});

const formatter = new Intl.DateTimeFormat("en-PK", {
  timeZone: "Asia/Karachi",
  hour: "numeric",
  minute: "2-digit",
});

console.log(formatter.format(times.fajr));
```

The result has six JavaScript `Date` values for `fajr`, `sunrise`, `dhuhr`, `asr`, `maghrib`, and `isha`. Each represents an absolute instant. Pass the prayer location’s IANA time zone when formatting them; for example:

```js
for (const [name, time] of Object.entries(times)) {
  console.log(`${name}: ${formatter.format(time)}`);
}
```

The Asr calculation defaults to `hanafi`. Pass `madhab: "shafi"` to select Shafi. Use a date in `YYYY-MM-DD` format. Invalid inputs and unavailable timetables throw `RangeError`.

### Calculate for an instant

Use `prayerTimesAt` when you already have an instant. For example, this selects the calendar date in Karachi even when the application runs in a different time zone.

```js
import { prayerTimesAt } from "@quransource/adhan";

const { date, times } = prayerTimesAt({
  latitude: 24.8607,
  longitude: 67.0011,
  timeZone: "Asia/Karachi",
  method: "karachi",
}, new Date("2026-12-31T20:00:00Z"));

console.log(date); // 2027-01-01
```

## Calculation methods and custom settings

The named methods are `muslimWorldLeague`, `egyptian`, `karachi`, `ummAlQura`, `dubai`, `moonsightingCommittee`, `northAmerica`, `kuwait`, `qatar`, `singapore`, `tehran`, and `turkey`.

To edit a preset, create its parameters and pass them as the `parameters` option in place of `method` and `madhab`.

```js
import { CalculationMethod, Madhab, Rounding, prayerTimes } from "@quransource/adhan";

const parameters = CalculationMethod.Karachi();
parameters.madhab = Madhab.Hanafi;
parameters.adjustments.fajr = 2;
parameters.rounding = Rounding.None;

const times = prayerTimes({
  latitude: 24.8607,
  longitude: 67.0011,
  date: "2027-01-01",
  timeZone: "Asia/Karachi",
  parameters,
});
```

Use `CalculationParameters` for custom Fajr and Isha angles, a fixed Isha interval, and a custom Maghrib angle. The main entry point also exports `HighLatitudeRule`, `PolarCircleResolution`, `Shafaq`, and the lower-level `PrayerTimes`, `Qibla`, and `SunnahTimes` APIs. The lower-level date arguments follow the host calendar.

## Prayer utilities

| Function | Result |
| --- | --- |
| `qiblaDirection(latitude, longitude)` | Initial bearing in degrees clockwise from true north |
| `currentPrayer(times, at)` | Most recent prayer in the supplied timetable, or `null` before Fajr |
| `nextPrayer(times, at)` | Next prayer in the supplied timetable, or `null` from Isha onward |
| `sunnahTimes(options)` | Middle of the night and beginning of the last third, measured from Maghrib to the following Fajr |
| `prayerCalendar(options, endDate)` | Iterator of `{ date, times }` entries, inclusive from `options.date` to `endDate` |

The current and next prayer lookups exclude sunrise. For a lookup across midnight, calculate the neighboring timetable as well.

At a prayer's exact time, `currentPrayer` returns that prayer and `nextPrayer` advances to the next prayer. Both functions use the supplied timetable and return `{ prayer, time }` or `null`.

```js
import { currentPrayer, nextPrayer, prayerCalendar, prayerTimes, qiblaDirection } from "@quransource/adhan";

const location = {
  latitude: 24.8607, longitude: 67.0011,
  date: "2027-01-01", timeZone: "Asia/Karachi", method: "karachi",
};
const today = prayerTimes(location);
console.log(currentPrayer(today, new Date()));
console.log(nextPrayer(today, new Date()));
console.log(qiblaDirection(location.latitude, location.longitude)); // degrees clockwise from north
for (const { date, times } of prayerCalendar(location, "2027-01-07")) {
  console.log(date, times.fajr);
}
```

## Voluntary prayers and night times

`prayerObservances(options, buffers)` returns solar reference times and these observances for the requested local date and the night after it:

| Field | Meaning |
| --- | --- |
| `ishraq` | Opening time of Duha; 20 minutes after sunrise by default. |
| `duha` | Window from Ishraq until 10 minutes before solar noon by default; also called Chasht. |
| `awwabinAfterMaghrib` | Evening voluntary prayer window between Maghrib and Isha, bounded by sunset and the following Fajr. |
| `tahajjud` | Window after Isha, starting no earlier than sunset, until the following Fajr. |
| `preferredTahajjud` | Window from the later of Isha or the start of the last third of the night, until the following Fajr. |
| `middleOfTheNight`, `lastThirdOfTheNight` | Markers dividing the interval from solar sunset to the following Fajr. |
| `sunrise`, `solarNoon`, `sunset`, `followingFajr` | The solar reference times and next day's Fajr used for the windows. |

Using the `location` from the previous example:

```js
import { prayerObservances, sunnahTimes } from "@quransource/adhan";

const windows = prayerObservances(location, {
  minutesAfterSunrise: 20,
  minutesBeforeSolarNoon: 10,
});
console.log(windows.ishraq);                   // Date or null
console.log(windows.duha?.start, windows.duha?.end);
console.log(windows.awwabinAfterMaghrib);
console.log(windows.tahajjud, windows.preferredTahajjud);
console.log(windows.lastThirdOfTheNight, windows.followingFajr);

const night = sunnahTimes(location);
console.log(night.middleOfTheNight, night.lastThirdOfTheNight);
```

Windows have an inclusive `start` and exclusive `end`; an unavailable or empty window is `null`. Ishraq is `null` when the Duha window is empty. A missing solar timetable or following Fajr throws `RangeError`. To show Tahajjud for an early morning, calculate the preceding evening's date. `sunnahTimes` uses calculated Maghrib to the following Fajr, while `prayerObservances` uses solar sunset for its night markers. Use `solarMarkers(options)` for unadjusted sunrise, solar noon, and sunset. The [voluntary prayer guide](https://github.com/quransource/adhan/blob/main/docs/voluntary-prayers.md) describes the conventions and configurable buffers.

## Astronomy

Import astronomy tools from `@quransource/adhan/astronomy`. These calculate sky events for the observer and requested local date. Prayer method adjustments apply to prayer timetables.

```js
import { moonPhase, moonTimes, sunTimes } from "@quransource/adhan/astronomy";

const skyDate = {
  latitude: 24.8607,
  longitude: 67.0011,
  elevationMeters: 8,
  date: "2027-01-01",
  timeZone: "Asia/Karachi",
};

const { sunrise, solarNoon, sunset } = sunTimes(skyDate);
const { moonrise, moonset } = moonTimes(skyDate);
const { illuminatedFraction } = moonPhase(new Date());
```

- `sunTimes` includes civil, nautical, and astronomical dawn and dusk.
- `moonTimes` reports the first Moon rise and set inside the local date.
- `skyPosition("sun" | "moon", instant, observer)` returns altitude and azimuth in degrees.
- `moonPhase(instant)` returns the phase angle and illuminated fraction. `nextMoonQuarter(instant)` returns the next principal phase and its time.
- Events absent within the requested local date return `null`. This includes missing sunrise or sunset in polar regions.
- The `astronomyEngine` namespace exposes the underlying ephemeris, including planetary positions and eclipse searches.

## TypeScript

Use the same function imports in TypeScript. Import the input and output types when you need to annotate application state, function arguments, or return values.

| Entry point | Public types |
| --- | --- |
| `@quransource/adhan` | `PrayerLocation`, `PrayerTimeConfiguration`, `PrayerTimeOptions`, `DailyPrayerTimes`, `DatedPrayerTimes`, `PrayerCalculationMethod`, `PrayerMadhab`, `PrayerName`, `PrayerEvent`, `NightPrayerTimes` |
| `@quransource/adhan/astronomy` | `ObserverLocation`, `SkyDate`, `SunTimes`, `MoonTimes`, `SkyBody`, `SkyPosition`, `MoonPhase`, `MoonQuarterName`, `MoonQuarter` |
| `@quransource/adhan` solar and voluntary prayer tools | `SolarMarkerOptions`, `SolarMarkers`, `PrayerWindow`, `PrayerObservanceOptions`, `PrayerObservances` |

`npm test` checks the built types with both NodeNext and Bundler module resolution.

## Historical time zones

For historical dates around a full-day offset change in the host time zone, run calculations on a host configured for UTC.

## License

[MIT](LICENSE)

Use the [horizon elevation reference](https://github.com/quransource/adhan/blob/main/docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](https://github.com/quransource/adhan/blob/main/docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](https://github.com/quransource/adhan/blob/main/docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](https://github.com/quransource/adhan/blob/main/docs/prayer-examples.md).
