# API reference

QuranSource Adhan calculates five prayer times and sunrise as absolute instants. A timetable contains Fajr, sunrise, Dhuhr, Asr, Maghrib, and Isha in chronological order. Display those instants in the prayer location’s time zone.

For input formats, result fields, language-specific types, and links to exact signatures, see [Inputs and results](data-contracts.md).

See [prayer examples for every language](prayer-examples.md) for daily times, Ishraq, Duha, and night windows.

## Calculate a timetable

Choose the input that matches what your application already has.

| Input | Operation | Result |
| --- | --- | --- |
| A location’s calendar date | Calculate by date | Six prayer and sunrise instants |
| An absolute instant, such as the current time | Calculate by instant | The location’s calendar date and the six instants |

Both operations take latitude and longitude in decimal degrees, an IANA time zone, and a method or editable parameters. Latitude ranges from −90° to 90°, and longitude from −180° to 180°. Date strings use `YYYY-MM-DD` with years 0100 through 9999. Invalid dates and dates skipped by a time-zone change fail. A valid location can also have a day without a complete timetable.

For example, `2026-12-31T20:00:00Z` belongs to `2027-01-01` in `Asia/Karachi`. Use the instant API when building a “today” view for that location.

| Platform | By date | By instant | Date in the result |
| --- | --- | --- | --- |
| [JavaScript](../javascript/README.md) | `prayerTimes(options)` | `prayerTimesAt(configuration, at)` | ISO date string |
| [Swift](../swift/README.md) | `prayerTimes(latitude:longitude:date:timeZone:method:madhab:)` | `prayerTimesAt(_:latitude:longitude:timeZone:method:madhab:)` | ISO date string |
| [Java](../jvm/java/README.md) | `Adhan.prayerTimes(latitude, longitude, date, zone, method, madhab)` | `Adhan.prayerTimesAt(instant, latitude, longitude, zone, method, madhab)` | `LocalDate` |
| [Kotlin/JVM](../jvm/kotlin/README.md) | `prayerTimes(latitude, longitude, date, timeZone, method, madhab)` | `prayerTimesAt(instant, latitude, longitude, timeZone, method, madhab)` | `LocalDate` |
| [Rust](../rust/README.md) | `prayer_times(latitude, longitude, date, zone, method, madhab)` | `prayer_times_at(instant, latitude, longitude, zone, method, madhab)` | `chrono::NaiveDate` |
| [Python](../python/README.md) | `calculator.prayer_times(date)` | `calculator.prayer_times_at(instant)` | `datetime.date` |
| [PHP](../php/README.md) | `$calculator->prayerTimes($date)` | `$calculator->prayerTimesAt($at)` | ISO date string |
| [.NET](../dotnet/README.md) | `calculator.PrayerTimes(date)` | `calculator.PrayerTimesAt(instant)` | `DateOnly` |
| [C](../c/README.md) | `qsa_prayer_times(location, date, &out)` | `qsa_prayer_times_at(location, millis, &out)` | `qsa_date` |
| [C++](../cpp/README.md) | `calculator.prayer_times(date)` | `calculator.prayer_times_at(instant)` | `std::chrono::year_month_day` |
| [Objective-C](../objective-c/README.md) | `prayerTimesForDate:error:` | `prayerTimesAtInstant:error:` | ISO date string |

## Calculation settings

The named methods available on every platform are Muslim World League, Egyptian, Karachi, Umm al-Qura, Dubai, Moonsighting Committee, North America, Kuwait, Qatar, Singapore, Tehran, and Turkey.

Named presets supply twilight angles, adjustments, and fixed intervals where applicable. Hanafi is the default wherever the Asr convention can be omitted. Choose Shafi for the earlier one-shadow calculation.

| Platform | How to choose Shafi |
| --- | --- |
| JavaScript and TypeScript | Pass `madhab: "shafi"` or set editable `parameters.madhab = Madhab.Shafi`. |
| Swift | Pass `madhab: .shafi` or set it on `PrayerCalculationParameters`. |
| Java | Pass `Adhan.Madhab.SHAFI` to the overload or set it on `CalculationParameters`. |
| Kotlin/JVM | Pass `madhab = PrayerMadhab.SHAFI` or set it on the calculation parameters. |
| Rust | Pass `Madhab::Shafi` explicitly or set it on the calculation parameters. `Madhab::default()` returns Hanafi. |
| Python | Pass `madhab=Madhab.SHAFI` to `Calculator`. |
| PHP | Pass `madhab: Madhab::Shafi` to `Calculator`. |
| C# / .NET | Pass `madhab: Madhab.Shafi` to `Calculator`. |
| C++ | Pass `madhab::shafi` to `calculator`. |
| C | Set the required `qsa_location.madhab` field to `QSA_SHAFI`. |
| Objective-C | Pass the required `madhab:QSAMadhabShafi` argument to the initializer. |

Editable settings expose twilight angles, minute offsets, a fixed Isha interval, rounding, and polar fallback. The default high-latitude rule limits Fajr and Isha using half the night from sunset to the following sunrise. The Moonsighting Committee preset uses its seasonal twilight convention. The separate astronomy API has observer settings for its sky events.

| Platform | Create editable settings | Pass custom settings |
| --- | --- | --- |
| JavaScript | `CalculationMethod.Karachi()` or `new CalculationParameters(...)` | Use `parameters` in the configuration |
| Swift | `PrayerCalculationMethod.karachi.parameters()` | Use the `parameters:` overload |
| Java | `Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI)` | `Adhan.prayerTimesWithParameters(...)` or the instant overload |
| Kotlin/JVM | `PrayerCalculationMethod.KARACHI.parameters(PrayerMadhab.SHAFI)` | Use the `parameters` overload |
| Rust | `Method::Karachi.parameters(Madhab::Shafi)` or `CalculationParameters::new(18.0, 17.0)` | `prayer_times_with_parameters` and the corresponding instant, calendar, and observances helpers |
| Python | `CalculationParameters.for_method(Method.KARACHI)` or `CalculationParameters(18, 17)` | `Calculator(..., parameters=settings)` |
| PHP | `CalculationParameters::forMethod(Method::Karachi)` or `new CalculationParameters(18, 17)` | Pass `parameters: $settings` to `Calculator` |
| .NET | `CalculationParameters.ForMethod(Method.Karachi)` or `new CalculationParameters(18, 17)` | Pass the settings to the `Calculator` constructor |
| C | `qsa_parameters_for_method`, with `QSA_CUSTOM` for a blank preset | Use the `qsa_*_with_parameters` functions |
| C++ | `parameters_for_method(method::karachi)` or `custom_parameters(18, 17)` | Pass the settings to the `calculator` constructor |
| Objective-C | `qsa_parameters_for_method`, with `QSA_CUSTOM` for a blank preset | Use `initWithLatitude:longitude:timeZone:parameters:` |

Preset offsets are applied before rounding. Caller offsets are applied once after rounding, in minutes, with whole-second timetable precision. Consecutive timetable events, including sunrise, must be at least five minutes apart. If a rounded preset timetable is unavailable, the selected polar strategy may try another latitude or date. If a caller offset makes the selected timetable invalid, the operation returns the usual unavailable error. If set, `ishaInterval` measures minutes from Maghrib. High-latitude rules use half the night, one seventh, or the twilight angle divided by 60. Select nearest latitude or nearest date for polar fallback. The rule recommendation uses one seventh of the night beyond 48° in either hemisphere. The night-portions helper returns the configured fractions in Fajr, Isha order. Select nearest minute, round up, or retain seconds for rounding. General, red, or white twilight applies to the Moonsighting Committee preset.

### Height above the horizon

Supply the observer’s height above the eastern and western horizons in meters. Use equal heights for an elevated observer with the same horizon on both sides. Zero gives the standard horizon. Negative heights are treated as zero. Use zero when the surrounding horizon is level with the observer, including on a plateau.

The eastern height can advance sunrise and the western height can delay sunset and sunset-based Maghrib. Fixed-interval Isha follows calculated Maghrib before per-prayer offsets. The twilight angles themselves stay fixed, including an angle-based Maghrib when its crossing is usable. Fajr and Isha can move when the calculation uses a sunrise- or sunset-based limit. The same horizon applies to local-date and instant calculations, calendars, and the solar markers in voluntary prayer windows. The astronomy observer’s elevation is a separate setting.

| Package | Configure the horizon |
| --- | --- |
| JavaScript and TypeScript | Set `parameters.elevationFromHorizon` to meters or `{ sunrise, sunset }`. Pass `elevationFromHorizon` directly to `solarMarkers`. |
| Swift | Set `parameters.elevationFromHorizon = HorizonElevation(sunriseMeters: 0, sunsetMeters: 450)`. Pass the same value to the `solarMarkers` overload. |
| Java and Kotlin/JVM | Set `parameters.elevationFromHorizon` to `CalculationParameters.HorizonElevation` in Java or `HorizonElevation` in Kotlin. The `solarMarkers` overload takes the same value. |
| Rust | Set `parameters.elevation_from_horizon` to `HorizonElevation { sunrise_meters: 0.0, sunset_meters: 450.0 }`. Use `solar_markers_with_elevation` for solar markers alone. |
| C | Use `qsa_horizon_elevation` with the `qsa_*_with_elevation` functions. |
| C++ | Pass `horizon_elevation` after the calculator’s editable parameters or after its method and Madhab. |
| Objective-C | Use a calculator initializer with `elevationFromHorizon:` and supply a `qsa_horizon_elevation`. |
| Python | Pass `elevation_from_horizon=HorizonElevation(0, 450)` to `Calculator`. |
| PHP | Pass `elevationFromHorizon: new HorizonElevation(0, 450)` to `Calculator`. |
| .NET | Pass `new HorizonElevation(0, 450)` after the calculator’s editable parameters or before its optional method and Madhab. |

### Preset adjustments

All 12 named methods are available on every platform. Use custom parameters to define your own method. Dubai applies a one-minute Asr offset. Use an explicit Isha adjustment if your local Umm al-Qura timetable uses a different Ramadan interval.

QuranSource’s defaults are Hanafi where optional, half-night twilight limits, and unresolved polar fallback. Use the location’s recommended high-latitude rule, Shafi, and nearest-latitude fallback when those are appropriate. The cross-platform API uses an IANA time zone for date resolution and returns errors for unavailable timetables. The JavaScript compatibility classes also provide `isValid`, and legacy `Coordinates` accepts an optional UTC offset in hours. This offset is intended for callers supplying a local calendar date without an IANA time zone.

## Prayer tools

- **Time for prayer** looks up a named event in a calculated timetable. Sunrise is also available as the timetable’s sunrise field.
- **Current prayer** returns the latest of the five prayers at or before the given instant. Before Fajr it returns no result.
- **Next prayer** returns the first of the five prayers strictly after the instant. From Isha onward it returns no result for that timetable. Consult the following timetable for a countdown that continues after Isha.
- **Sunnah night times** divide the interval from Maghrib to the following local day’s Fajr. The last third begins two thirds of the way through that interval. The JavaScript helper calculates both timetables from its settings. Other platforms accept consecutive timetables.
- **Qibla direction** returns the initial bearing in degrees clockwise from true north. A compass app handles magnetic declination separately.

Current and next prayer lookups exclude sunrise. They return `null` in JavaScript and PHP, `nil` in Swift, an empty `Optional` in Java and Kotlin, and `None` in Rust when the timetable contains no matching prayer.

In PHP, use `PrayerTimes::timeForPrayer`, `currentPrayer`, `nextPrayer`, and `sunnahTimes` on the timetable. Use `Calculator::qiblaDirection` for the location. Returned instants are UTC `DateTimeImmutable` values with millisecond precision.

## Prayer calendars

Every package supports a calendar over an inclusive range of local dates. Each entry includes the civil date and its timetable. A single-day range returns one timetable. A reversed range, a civil date skipped by a time-zone change, or an unavailable timetable returns an error.

| Platform | API | Result |
| --- | --- | --- |
| JavaScript | `prayerCalendar(options, endDate)` starting at `options.date` | Lazy iterator of `DatedPrayerTimes` |
| Swift | `prayerCalendar(latitude:longitude:startDate:endDate:timeZone:method:madhab:)` | Array of `DatedPrayerTimes` |
| Java | `Adhan.prayerCalendar(latitude, longitude, startDate, endDate, zone, method, madhab)` | List of `DatedPrayerTimes` |
| Kotlin/JVM | `prayerCalendar(latitude, longitude, startDate, endDate, timeZone, method, madhab)` | List of `DatedPrayerTimes` |
| Rust | `prayer_calendar(latitude, longitude, startDate, endDate, zone, method, madhab)` | Result containing a vector of `DatedPrayerTimes` |
| Python | `calculator.prayer_calendar(first, last)` | List of `DatedPrayerTimes` |
| PHP | `$calculator->prayerCalendar($first, $last)` | List of `DatedPrayerTimes` |
| .NET | `calculator.PrayerCalendar(first, last)` | Read-only list of `DatedPrayerTimes` |
| C | `qsa_prayer_calendar(location, first, last, out, capacity, &required)` | Caller-owned array of `qsa_dated_timetable` |
| C++ | `calculator.prayer_calendar(first, last)` | Vector of `dated_timetable` |
| Objective-C | `prayerCalendarFrom:through:error:` | Array of `QSADatedPrayerTimes` |

JavaScript reports a calculation failure when iteration reaches that date. The other packages calculate the range before returning.

The [voluntary prayer guide](voluntary-prayers.md) covers Ishraq, Duha, evening Awwabin, and Tahajjud. Use its solar marker API for sunrise, solar transit, and sunset without prayer-method offsets.

## Errors

| Platform | Invalid input or unavailable calculation |
| --- | --- |
| JavaScript | `RangeError` from the package’s calculation helpers |
| Swift | `PrayerTimeError` with cases for coordinates, date, time zone, and an unavailable timetable |
| Java and Kotlin | `IllegalArgumentException` for invalid input and `IllegalStateException` for an unavailable timetable |
| Rust | `Err(PrayerTimeError)` with variants for coordinates, date, time zone, and an unavailable timetable |
| Python | `CalculationError` with a `Status` |
| PHP | `CalculationError` with a `Status` |
| .NET | `CalculationException` with a `Status` |
| C | `qsa_status`, with a readable message from `qsa_status_message` |
| C++ | `calculation_error` with a `qsa_status` |
| Objective-C | `NSError` in the `QSAAdhanErrorDomain` domain |

## Astronomy

All packages expose these five operations. The observer uses latitude and longitude in decimal degrees and elevation in meters above sea level. Daily searches use the observer's IANA time zone and include events from local start of day up to the following start of day, including DST-shortened or DST-extended dates. An event outside the date or absent at polar latitudes is returned as a missing value. Solar transit can still be present when sunrise and sunset are absent.

| Operation | Inputs | Result |
| --- | --- | --- |
| Sun times | Observer, civil date, IANA time zone | Sunrise, transit, sunset, and the dawn and dusk crossings at −6°, −12°, and −18° |
| Moon times | Observer, civil date, IANA time zone | First lunar rise and set within the date |
| Sky position | Sun or Moon, absolute instant, observer | Refraction-corrected altitude and azimuth clockwise from true north, in degrees |
| Moon phase | Absolute instant | Geocentric phase angle in degrees and illuminated fraction from zero to one |
| Next Moon quarter | Absolute instant to start the search from | New moon, first quarter, full moon, or last quarter, with its absolute instant |

| Package | Entry point | Operation names in table order |
| --- | --- | --- |
| JavaScript and TypeScript | `@quransource/adhan/astronomy` | `sunTimes`, `moonTimes`, `skyPosition`, `moonPhase`, `nextMoonQuarter` |
| Swift | `import QuranSourceAdhan` | `sunTimes`, `moonTimes`, `skyPosition`, `moonPhase`, `nextMoonQuarter` |
| Java | `com.quransource.adhan.Sky` | `sunTimes`, `moonTimes`, `skyPosition`, `moonPhase`, `nextMoonQuarter` |
| Kotlin/JVM | `com.quransource.adhan.kotlin` | `sunTimes`, `moonTimes`, `skyPosition`, `moonPhase`, `nextMoonQuarter` |
| Rust | `quransource_adhan::astronomy` | `sun_times`, `moon_times`, `sky_position`, `moon_phase`, `next_moon_quarter` |
| Python | `quransource_adhan.astronomy` | `sun_times`, `moon_times`, `sky_position`, `moon_phase`, `next_moon_quarter` |
| PHP | `QuranSource\Adhan\Astronomy` | `sunTimes`, `moonTimes`, `skyPosition`, `moonPhase`, `nextMoonQuarter` |
| .NET | `QuranSource.Adhan.Sky` | `SunTimes`, `MoonTimes`, `SkyPosition`, `MoonPhase`, `NextMoonQuarter` |
| C | `quransource_adhan.h` | `qsa_sun_times`, `qsa_moon_times`, `qsa_sky_position`, `qsa_moon_phase`, `qsa_next_moon_quarter` |
| C++ | `quransource_astronomy.hpp` | `sun_times`, `moon_times`, `sky_position`, `moon_phase`, `next_moon_quarter` |
| Objective-C | `QSAAstronomy.h`, class `QSAAstronomy` | `sunTimesForDate:timeZone:observer:error:`, `moonTimesForDate:timeZone:observer:error:`, `skyPositionForBody:at:observer:error:`, `moonPhaseAt:error:`, `nextMoonQuarterAfter:error:` |

The shared operations use Astronomy Engine 2.1.19 across languages. JavaScript also exposes its underlying `astronomyEngine` namespace and the legacy `PrayerTimes`, `Qibla`, and `SunnahTimes` exports. These retain their JavaScript-specific signatures. For example, the legacy timetable's lookup includes sunrise as a named event, while the cross-platform current and next prayer helpers use the five obligatory prayers. [Astronomy Engine release](https://github.com/cosinekitty/astronomy/releases/tag/v2.1.19)
