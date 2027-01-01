# QuranSource Adhan for Objective-C

This Foundation wrapper builds with ARC on macOS. Use the [native build instructions](../c/README.md) with `QSA_BUILD_OBJC=ON`. Consumers can use `find_package(QuranSourceAdhan CONFIG REQUIRED COMPONENTS objc)` and link `QuranSourceAdhan::objc`.

```objc
#import <QSAAdhan.h>

QSACalculator *app = [[QSACalculator alloc]
    initWithLatitude:24.8607 longitude:67.0011 timeZone:@"Asia/Karachi"
             method:QSAMethodKarachi madhab:QSAMadhabHanafi];
NSError *error = nil;
QSAPrayerTimes *times = [app prayerTimesForDate:@"2027-01-01" error:&error];
if (times) {
    NSLog(@"Fajr: %@", times.fajr);
} else {
    NSLog(@"%@", error.localizedDescription);
}
```

The initializer takes an explicit Asr convention. Pass `QSAMadhabHanafi` for Hanafi or `QSAMadhabShafi` for Shafi.

Results represent absolute instants as `NSDate` values. Use `prayerTimesAtInstant:error:` for the location's calendar date at an instant. Inclusive calendars, solar markers, Qibla bearing, Sunnah night times, and voluntary prayer windows share the same core. A missing prayer lookup returns `nil` with no error. Calculation errors use `QSAAdhanErrorDomain`.

## Astronomy and calculation settings

Use `QSAAstronomy.h` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
