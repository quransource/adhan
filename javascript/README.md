# @quransource/adhan

Calculate Islamic prayer times for a location’s local date and time zone. This is a JavaScript ES module with built-in TypeScript declarations. Use Node.js 22 or later for Node projects.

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

The result has six JavaScript `Date` values for `fajr`, `sunrise`, `dhuhr`, `asr`, `maghrib`, and `isha`. Pass the prayer location’s IANA time zone when formatting them.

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

Use `solarMarkers(options)` for unadjusted sunrise, solar noon, and sunset. Call `prayerObservances(options, buffers)` for Ishraq, Duha, evening Awwabin, and Tahajjud. See the [voluntary prayer guide](../docs/voluntary-prayers.md) for timing conventions and buffer options.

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

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
