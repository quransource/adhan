# Voluntary prayer windows

Use `prayerObservances` or `prayer_observances` for Ishraq, Duha, evening Awwabin, and Tahajjud. The result covers the requested **local calendar date and the night after that date’s sunset**. To show the Tahajjud window for an early-morning date, request the preceding evening’s date.

Use `solarMarkers` or `solar_markers` when you only need sunrise, solar noon, and sunset. These use minute rounding and the configured horizon, with a level horizon by default. The calculation excludes method and user prayer offsets. Sunset can differ from calculated Maghrib, and solar noon can differ from calculated Dhuhr. For observer-specific solar events and twilight, use the [JavaScript astronomy API](../javascript/README.md#astronomy).

If you configure height above either horizon, observance windows use the corresponding sunrise and sunset. [Height above the horizon](api.md#height-above-the-horizon)

## Returned times

| Result | Calculation |
| --- | --- |
| Ishraq | The opening of the Duha window, 20 minutes after sunrise by default. |
| Duha, also called Chasht | From the Ishraq opening to 10 minutes before solar noon by default. Both buffers are configurable whole minutes. |
| Evening Awwabin | From Maghrib until Isha, bounded by sunset and the following Fajr when prayer times are manually adjusted. |
| Tahajjud window | After the calculated Isha, with the start kept at or after sunset, until the following Fajr. |
| Preferred Tahajjud window | From the later of Isha and the start of the last third of the night, until the following Fajr. |
| Middle and last third of the night | Divide the interval from **solar sunset** to the following Fajr into halves and thirds. |

The morning buffers are timetable defaults. Different communities use different buffers and astronomical conventions. The evening Awwabin field follows the usage for voluntary prayer between Maghrib and Isha. Sahih Muslim also uses Awwabin for the more meritorious time of Duha. The Tahajjud window describes the prayer’s timing. Whether a person has slept is outside the calculation. [Darul Ifta Deoband on Ishraq](https://islamqa.org/hanafi/darulifta-deoband/27034/) · [Ishraq, Chasht, and Awwabin](https://seekersguidance.org/answers/hanafi-fiqh/ishraq-chasht-awwabin-prayers/) · [Sahih Muslim on Duha](https://sunnah.com/muslim:748a) · [Sahih al-Bukhari on the last third of the night](https://sunnah.com/bukhari:1145)

If the morning buffers meet or overlap, both Ishraq and Duha are absent. If Isha falls at or after the following Fajr, both Tahajjud windows are absent. The night markers still use the elapsed time from sunset to Fajr, including on nights when the local clock changes. [Shared test cases](../test-fixtures/observances.csv)

## JavaScript example

```js
import { prayerObservances } from "@quransource/adhan";

const windows = prayerObservances({
  latitude: 24.8607,
  longitude: 67.0011,
  date: "2027-01-01",
  timeZone: "Asia/Karachi",
  method: "karachi",
}, {
  minutesAfterSunrise: 20,
  minutesBeforeSolarNoon: 10,
});

console.log(windows.ishraq);
console.log(windows.preferredTahajjud?.start);
```

## Package entry points

| Platform | Solar markers | Voluntary prayer windows |
| --- | --- | --- |
| JavaScript | `solarMarkers(options)` | `prayerObservances(options, windows)` |
| Swift | `solarMarkers(latitude:longitude:date:timeZone:)` | `prayerObservances(latitude:longitude:date:timeZone:method:madhab:options:)` and the editable-parameters overload |
| Java | `Adhan.solarMarkers(...)` | `Adhan.prayerObservances(...)` with a method or editable parameters |
| Kotlin/JVM | `solarMarkers(...)` | `prayerObservances(...)` with a method or editable parameters |
| Rust | `solar_markers(...)` | `prayer_observances(...)` or `prayer_observances_with_parameters(...)` |
| Python | `calculator.solar_markers(day)` | `calculator.prayer_observances(day)` |
| PHP | `$calculator->solarMarkers($date)` | `$calculator->prayerObservances($date, $after, $before)` |
| C# / .NET | `calculator.SolarMarkers(date)` | `calculator.PrayerObservances(date)` |
| C | `qsa_solar_markers(...)` | `qsa_prayer_observances(...)` |
| C++ | `calculator.solar_markers(date)` | `calculator.prayer_observances(date)` |
| Objective-C | `solarMarkersForDate:error:` | `prayerObservancesForDate:minutesAfterSunrise:minutesBeforeSolarNoon:error:` |

The JavaScript result exposes `sunrise`, `solarNoon`, and `sunset` directly. Other packages group those three values in `solar`. In C, Ishraq is the Duha window’s start when it is available. Each window has an inclusive start and exclusive end. An empty window is absent, including when the Duha buffers overlap. A missing solar timetable or following Fajr returns the package’s usual calculation error. A valid window may cross midnight or a daylight-saving transition.

The existing Sunnah-times API continues to divide the interval from **calculated Maghrib** to the following Fajr. The observances API uses solar sunset so a Maghrib adjustment does not shift the reported night fractions.
