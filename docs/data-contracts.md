# Inputs and results

This guide describes the values shared by the packages. Names use `camelCase` below; consult the linked declarations for each language's spelling, overloads, defaults, and exact types. The [API reference](api.md) maps the operations to each package, and each [package guide](../README.md#install-a-package) shows how to install and call it.

## Common inputs

| Value | Format and meaning |
| --- | --- |
| Latitude, longitude | Finite decimal degrees; north and east are positive. Latitude is −90 through 90, longitude −180 through 180. |
| Civil date | Gregorian date in the location's time zone; string APIs require `YYYY-MM-DD`, years 0100–9999. A date skipped by a time-zone transition is invalid. Some packages accept native date types instead. |
| Time zone | IANA identifier, for example `Asia/Karachi`, not a UTC offset. It determines the local date and daylight-saving transitions. |
| Instant | An absolute point in time, not a local wall-clock string. For native C this is signed Unix milliseconds; use the language's instant type elsewhere. |
| Method and madhab | A named calculation preset and the Asr shadow convention. See [calculation settings](api.md#calculation-settings) for defaults and custom parameters. |
| Date range | Start and end civil dates, both inclusive. The end must not precede the start. |
| Observer elevation | For astronomy, meters above sea level. This is distinct from height above the eastern and western horizons used for prayer calculations. |
| Adjustments | Per-event offsets in minutes. Preset adjustments are applied before rounding; caller adjustments are applied afterward. |

The date and time zone describe the prayer location, which can differ from the device's location. Format an output instant in that zone for display. Do not assume the output date in UTC is the same as the local date.

## Result shapes

These are semantic field names, not JSON schemas: native result objects, enum values, optionals, and date objects are not necessarily directly JSON serializable. Field capitalization and the spelling of multiword names differ by language.

| Result | Fields and meaning |
| --- | --- |
| Timetable | `fajr`, `sunrise`, `dhuhr`, `asr`, `maghrib`, `isha`: six absolute instants. Sunrise is not an obligatory prayer, but is available in the timetable and named-event lookup. |
| Dated timetable | `date`: the location's civil date; `times`: its timetable. Returned for instant-based calculations and calendar entries. |
| Prayer event | `prayer`: one of the five obligatory prayers; `time`: its instant. Current includes an exact match, while next is strictly later; either can be absent. |
| Night times | `middleOfTheNight`, `lastThirdOfTheNight`: instants dividing the interval from calculated Maghrib to the following day's Fajr. |
| Solar markers | `sunrise`, `solarNoon`, `sunset`: instants calculated without method or prayer adjustments. |
| Prayer window | `start`, `end`: absolute instants; start is inclusive and end exclusive. A window can be absent. |
| Observances | Solar markers, Ishraq, Duha, Awwabin after Maghrib, Tahajjud, preferred Tahajjud, middle and last third of the night, and following Fajr. Ishraq is the Duha start when that window exists. The night markers use solar sunset, unlike night times above. See [voluntary prayer windows](voluntary-prayers.md). |
| Qibla direction | A number in degrees clockwise from true north, not magnetic north. |
| Sun times | Astronomical, nautical and civil dawn; sunrise; solar noon; sunset; civil, nautical and astronomical dusk. Each event is an instant or absent. |
| Moon times | Moonrise and moonset: the first event of each kind in the local date, or absent. |
| Sky position | Altitude and azimuth in degrees; altitude includes atmospheric refraction and azimuth is clockwise from true north. |
| Moon phase | Geocentric phase angle in degrees and illuminated fraction from 0 to 1. |
| Moon quarter | Quarter name (new moon, first quarter, full moon, last quarter) and its absolute instant. |

In JavaScript, observance solar marker fields are directly on the result; other packages group them under `solar`. In C, `qsa_window.available` and `qsa_sky_event.available` indicate whether their associated time values exist. Only read those time fields when available. Missing lookups, absent sky events, and unavailable windows have different representations across languages; check the declarations below and the [error reference](api.md#errors).

## Instant and date types

| Package | Returned instant | Dated result date | Missing value |
| --- | --- | --- | --- |
| JavaScript / TypeScript | `Date` | `string` (`YYYY-MM-DD`) | `null` |
| Swift | `Foundation.Date` | `String` | Optional (`nil`) |
| Java / Kotlin | `java.time.Instant` | `java.time.LocalDate` | `Optional` for prayer lookup; see result declarations for other optional fields |
| Rust | `chrono::DateTime<Utc>` | `chrono::NaiveDate` | `Option` |
| Python | timezone-aware UTC `datetime` | `datetime.date` | `None` |
| PHP | UTC `DateTimeImmutable` | `string` (`YYYY-MM-DD`) | `null` |
| .NET | `DateTimeOffset` | `DateOnly` | nullable value |
| C | `int64_t` Unix milliseconds | `qsa_date` | status or availability flag, depending on operation |
| C++ | `std::chrono` time point | `std::chrono::year_month_day` | `std::optional` |
| Objective-C | `NSDate` | `NSString` (`YYYY-MM-DD`) | `nil`, with `NSError` for failures |

For wire formats, explicitly serialize instants as ISO 8601 strings with `Z` or an offset, and serialize a civil date separately as `YYYY-MM-DD`. Convert those strings back to the destination package's native types before calling it. Never interpret Unix milliseconds as seconds.

## Exact signatures and field names

The public declarations below are the authoritative reference for argument order, overloads, field names, enum members, and return types. Package guides include runnable starting examples; the source links cover the complete surface, including astronomy and settings.

| Package | Prayer and settings declarations | Astronomy declarations |
| --- | --- | --- |
| JavaScript / TypeScript | [types](../javascript/src/types.ts), [functions](../javascript/src/index.ts), [settings](../javascript/src/calculation-parameters.ts), [observances](../javascript/src/observances.ts) | [astronomy](../javascript/src/astronomy.ts) |
| Swift | [timetables](../swift/Sources/QuranSourceAdhan/PrayerTimes.swift), [types](../swift/Sources/QuranSourceAdhan/PrayerTimeTypes.swift), [settings](../swift/Sources/QuranSourceAdhan/PrayerCalculationParameters.swift), [schedule](../swift/Sources/QuranSourceAdhan/Schedule.swift), [calendar](../swift/Sources/QuranSourceAdhan/PrayerCalendar.swift), [observances](../swift/Sources/QuranSourceAdhan/PrayerObservances.swift) | [astronomy](../swift/Sources/QuranSourceAdhan/Astronomy.swift) |
| Java | [Adhan](../jvm/java/src/main/java/com/quransource/adhan/Adhan.java), [result and settings types](../jvm/java/src/main/java/com/quransource/adhan/) | [Sky](../jvm/java/src/main/java/com/quransource/adhan/Sky.java) |
| Kotlin/JVM | [façade](../jvm/kotlin/src/main/kotlin/com/quransource/adhan/kotlin/Adhan.kt), [shared Java result types](../jvm/java/src/main/java/com/quransource/adhan/) | [Sky façade](../jvm/kotlin/src/main/kotlin/com/quransource/adhan/kotlin/Sky.kt) |
| Rust | [timetables and types](../rust/src/lib.rs), [settings](../rust/src/calculation.rs), [schedule](../rust/src/schedule.rs), [calendar](../rust/src/calendar.rs), [observances](../rust/src/observances.rs) | [astronomy](../rust/src/astronomy.rs) |
| Python | [calculator, settings and result types](../python/src/quransource_adhan/__init__.py) | [astronomy](../python/src/quransource_adhan/astronomy.py) |
| PHP | [calculator](../php/src/Calculator.php), [results](../php/src/PrayerTimes.php), [settings](../php/src/Options.php) | [astronomy](../php/src/Astronomy.php) |
| .NET | [calculator and results](../dotnet/src/QuranSource.Adhan/Calculator.cs), [settings](../dotnet/src/QuranSource.Adhan/CalculationParameters.cs) | [astronomy](../dotnet/src/QuranSource.Adhan/Astronomy.cs) |
| C | [public header](../c/include/quransource_adhan.h) | [public header](../c/include/quransource_adhan.h) |
| C++ | [prayer header](../cpp/include/quransource_adhan.hpp) | [astronomy header](../cpp/include/quransource_astronomy.hpp) |
| Objective-C | [prayer header](../objective-c/include/QSAAdhan.h) | [astronomy header](../objective-c/include/QSAAstronomy.h) |

For C, caller-owned input and output buffers must remain valid and non-overlapping during a call. Check the returned `qsa_status` before reading outputs. Calendar calls first query the required count with a null output and zero capacity, then fill caller-allocated storage; the size query validates dates but does not calculate all entries. The header specifies exceptions to the output-on-success rule.
