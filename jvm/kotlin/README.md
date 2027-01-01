# QuranSource Adhan for Kotlin/JVM

Requires JDK 17. From the `jvm/` directory, run `./gradlew :kotlin:test :kotlin:assemble`. To install both JVM packages into your local Maven repository, run `./gradlew :java:publishToMavenLocal :kotlin:publishToMavenLocal` and use `com.quransource:adhan-kotlin:0.1.0`.

See the [JVM installation instructions](../../README.md#java-and-kotlinjvm) for adding the local package to your app.

```kotlin
import com.quransource.adhan.kotlin.PrayerCalculationMethod
import com.quransource.adhan.kotlin.PrayerMadhab
import com.quransource.adhan.kotlin.prayerTimes
import java.time.ZoneId

val times = prayerTimes(
    latitude = 24.8607,
    longitude = 67.0011,
    date = "2027-01-01",
    timeZone = "Asia/Karachi",
    method = PrayerCalculationMethod.KARACHI,
    madhab = PrayerMadhab.HANAFI,
)
println(times.fajr.atZone(ZoneId.of("Asia/Karachi")))
```

The Kotlin package uses the Java calculation and validation code. The result contains six `java.time.Instant` values, and the madhab defaults to Hanafi. Pass `madhab = PrayerMadhab.SHAFI` to select Shafi.

Use `prayerTimesAt` with a `java.time.Instant` to get the prayer location’s `LocalDate` and its timetable as `DatedPrayerTimes`.

Choose one of the 12 presets in `PrayerCalculationMethod`. Call `method.parameters(madhab)` for editable settings, then pass them to the `prayerTimes` overload that accepts `parameters`. Use `qiblaDirection` for the true-north bearing and `sunnahTimes(today, followingDay)` for the night intervals. Each timetable provides `currentPrayer(instant)` and `nextPrayer(instant)`.

Use `prayerCalendar(latitude, longitude, startDate, endDate, timeZone, method)` for an inclusive range of local dates. Supply `madhab` or editable parameters as needed.

Use `solarMarkers` and `prayerObservances` for [solar reference times and voluntary prayer windows](../../docs/voluntary-prayers.md).

## Astronomy and calculation settings

Use `com.quransource.adhan.kotlin` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../../docs/api.md#astronomy)

See the [calculation settings reference](../../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../../docs/prayer-examples.md).
