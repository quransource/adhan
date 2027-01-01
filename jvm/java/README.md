# QuranSource Adhan for Java

Requires JDK 17. From the `jvm/` directory, run `./gradlew :java:test :java:assemble`. To install the package into your local Maven repository, run `./gradlew :java:publishToMavenLocal` and use `com.quransource:adhan-java:0.1.0`.

See the [JVM installation instructions](../../README.md#java-and-kotlinjvm) for adding the local package to your app.

```java
import com.quransource.adhan.Adhan;
import java.time.ZoneId;

var times = Adhan.prayerTimes(
    24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    Adhan.Method.KARACHI, Adhan.Madhab.HANAFI
);
System.out.println(times.fajr().atZone(ZoneId.of("Asia/Karachi")));
```

The result contains six `Instant` values. The overload without a madhab uses Hanafi. Pass `Adhan.Madhab.SHAFI` to select Shafi. Invalid inputs throw `IllegalArgumentException`. An unavailable timetable throws `IllegalStateException`.

Use `Adhan.prayerTimesAt(instant, latitude, longitude, zone, method, madhab)` for an instant such as `Instant.now()`. The `DatedPrayerTimes` record includes the prayer location’s `LocalDate`.

`Adhan.Method.values()` lists the 12 presets. Build editable settings with `method.parameters(madhab)`, then call `Adhan.prayerTimesWithParameters`.

Use `Adhan.qiblaDirection` for the true-north bearing and `Adhan.sunnahTimes(today, followingDay)` for the night intervals. A timetable’s `currentPrayer(instant)` and `nextPrayer(instant)` each return an `Optional<PrayerEvent>`.

Use `Adhan.prayerCalendar(latitude, longitude, startDate, endDate, zone, method, madhab)` for an inclusive range of local dates. The returned list contains one `DatedPrayerTimes` per day.

Use `Adhan.solarMarkers` and `Adhan.prayerObservances` for [solar reference times and voluntary prayer windows](../../docs/voluntary-prayers.md).

## Astronomy and calculation settings

Use `com.quransource.adhan.Sky` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../../docs/api.md#astronomy)

See the [calculation settings reference](../../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../../docs/prayer-examples.md).
