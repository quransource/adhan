# Get each prayer and voluntary window

The examples below use Karachi on 1 January 2027. The inputs are latitude and longitude in decimal degrees, local date, IANA time zone, calculation method, and Asr madhab. Each package guide explains installation. Replace these inputs with the prayer location's values. All returned times are absolute instants; format them in the location's time zone for a local clock. [Input and output types](data-contracts.md)

The timetable provides Fajr, sunrise, Dhuhr, Asr, Maghrib and Isha. Ishraq and Duha (also called Chasht) are obtained from the **observances** function, along with Awwabin, Tahajjud and preferred Tahajjud. A window has a `start` inclusive and an `end` exclusive. Ishraq and windows may be absent; check before reading them. Defaults place Ishraq 20 minutes after sunrise and the end of Duha 10 minutes before solar noon. The night windows belong to the night after the requested date. [Detailed timing conventions](voluntary-prayers.md)

## JavaScript and TypeScript

```js
import { prayerTimes, prayerObservances, currentPrayer, nextPrayer } from "@quransource/adhan";

const options = {
  latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
  timeZone: "Asia/Karachi", method: "karachi", madhab: "hanafi",
};
const times = prayerTimes(options); // DailyPrayerTimes: six Date values
const windows = prayerObservances(options, {
  minutesAfterSunrise: 20, minutesBeforeSolarNoon: 10,
}); // PrayerObservances
console.log(times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha);
console.log(windows.ishraq, windows.duha?.start, windows.duha?.end);
console.log(windows.awwabinAfterMaghrib, windows.tahajjud, windows.preferredTahajjud);
console.log(currentPrayer(times, new Date()), nextPrayer(times, new Date())); // event or null
```

`prayerTimes` takes a `PrayerTimeOptions` object. `prayerObservances` takes the same object and an optional buffer object. The lookup functions take a timetable and a `Date`; an event has `prayer` and `time`. [JavaScript guide](../javascript/README.md)

## Swift

```swift
import Foundation
import QuranSourceAdhan

let times = try prayerTimes(latitude: 24.8607, longitude: 67.0011,
    date: "2027-01-01", timeZone: "Asia/Karachi", method: .karachi, madhab: .hanafi)
let windows = try prayerObservances(latitude: 24.8607, longitude: 67.0011,
    date: "2027-01-01", timeZone: "Asia/Karachi", method: .karachi, madhab: .hanafi,
    options: PrayerObservanceOptions(minutesAfterSunrise: 20, minutesBeforeSolarNoon: 10))
print(times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha)
if let ishraq = windows.ishraq { print(ishraq) }
if let duha = windows.duha { print(duha.start, duha.end) }
print(windows.awwabinAfterMaghrib as Any, windows.tahajjud as Any, windows.preferredTahajjud as Any)
print(times.currentPrayer(at: Date()) as Any, times.nextPrayer(at: Date()) as Any)
```

The functions return `DailyPrayerTimes` and `PrayerObservances` and can throw. The optional lookups contain a `PrayerEvent` with `prayer` and `time`. [Swift guide](../swift/README.md)

## Java

```java
import com.quransource.adhan.Adhan;
import java.time.Instant;

var times = Adhan.prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    Adhan.Method.KARACHI, Adhan.Madhab.HANAFI);
var windows = Adhan.prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    Adhan.Method.KARACHI, Adhan.Madhab.HANAFI);
System.out.println(times.fajr() + " " + times.sunrise() + " " + times.dhuhr() + " "
    + times.asr() + " " + times.maghrib() + " " + times.isha());
windows.ishraq().ifPresent(System.out::println);
windows.duha().ifPresent(w -> System.out.println(w.start() + " " + w.end()));
System.out.println(windows.awwabinAfterMaghrib());
System.out.println(windows.tahajjud() + " " + windows.preferredTahajjud());
System.out.println(times.currentPrayer(Instant.now()) + " " + times.nextPrayer(Instant.now()));
```

Both calls take coordinates, date, zone, method and madhab. The results are `DailyPrayerTimes` and `PrayerObservances`; their times are `Instant`. Windows and lookups are `Optional`. For custom buffers use the overload taking `CalculationParameters` and `new PrayerObservanceOptions(after, before)`. [Java guide](../jvm/java/README.md)

## Kotlin/JVM

```kotlin
import com.quransource.adhan.kotlin.*
import java.time.Instant

val times = prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    PrayerCalculationMethod.KARACHI, PrayerMadhab.HANAFI)
val windows = prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    PrayerCalculationMethod.KARACHI, PrayerMadhab.HANAFI)
println(listOf(times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha))
windows.ishraq().ifPresent { println(it) }
windows.duha().ifPresent { println("${it.start()} ${it.end()}") }
println(windows.awwabinAfterMaghrib())
println("${windows.tahajjud()} ${windows.preferredTahajjud()}")
println("${times.currentPrayer(Instant.now())} ${times.nextPrayer(Instant.now())}")
```

The façade accepts the same location, date, method and madhab as Java. Results use Java `Instant` and `Optional`; the optional observance options control the two minute buffers. [Kotlin guide](../jvm/kotlin/README.md)

## Rust

```rust
use quransource_adhan::{prayer_times, prayer_observances, Madhab, Method, PrayerObservanceOptions};

let times = prayer_times(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    Method::Karachi, Madhab::Hanafi)?;
let windows = prayer_observances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
    Method::Karachi, Madhab::Hanafi, PrayerObservanceOptions::default())?;
println!("{} {} {} {} {} {}", times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha);
if let Some(ishraq) = windows.ishraq { println!("{ishraq}"); }
if let Some(duha) = windows.duha { println!("{} {}", duha.start, duha.end); }
println!("{:?} {:?} {:?}", windows.awwabin_after_maghrib, windows.tahajjud, windows.preferred_tahajjud);
```

Place this in a function returning a compatible `Result`. Both functions return `Result`; times are `DateTime<Utc>` and absent windows use `Option`. Supply `PrayerObservanceOptions` with minute buffers to change the defaults. Timetable methods `current_prayer(at)` and `next_prayer(at)` accept a UTC instant and return `Option<PrayerEvent>`. [Rust guide](../rust/README.md)

## Python

```python
from datetime import datetime, timezone
from quransource_adhan import Calculator, Method, Madhab, current_prayer, next_prayer

app = Calculator(24.8607, 67.0011, "Asia/Karachi", Method.KARACHI, Madhab.HANAFI)
times = app.prayer_times("2027-01-01")
windows = app.prayer_observances("2027-01-01", minutes_after_sunrise=20, minutes_before_solar_noon=10)
print(times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha)
print(windows.ishraq)
if windows.duha is not None:
    print(windows.duha.start, windows.duha.end)
print(windows.awwabin_after_maghrib, windows.tahajjud, windows.preferred_tahajjud)
now = datetime.now(timezone.utc)
print(current_prayer(times, now), next_prayer(times, now))
```

`Calculator` takes coordinates, zone, method and madhab. Date operations accept a `date` or ISO date string; lookups require an aware `datetime`. Results use UTC-aware `datetime`; an absent event or window is `None`. [Python guide](../python/README.md)

## PHP

```php
<?php
require __DIR__ . '/vendor/autoload.php';
use QuranSource\Adhan\Calculator;
use QuranSource\Adhan\Method;

$app = new Calculator(24.8607, 67.0011, 'Asia/Karachi', Method::Karachi);
$times = $app->prayerTimes('2027-01-01');
$windows = $app->prayerObservances('2027-01-01', 20, 10);
foreach ([$times->fajr, $times->sunrise, $times->dhuhr, $times->asr, $times->maghrib, $times->isha] as $time) {
    echo $time->format(DATE_ATOM), PHP_EOL;
}
if ($windows->ishraq !== null) echo $windows->ishraq->format(DATE_ATOM), PHP_EOL;
if ($windows->duha !== null) echo $windows->duha->start->format(DATE_ATOM), ' ', $windows->duha->end->format(DATE_ATOM), PHP_EOL;
var_dump($windows->awwabinAfterMaghrib, $windows->tahajjud, $windows->preferredTahajjud);
var_dump($times->currentPrayer(new DateTimeImmutable()), $times->nextPrayer(new DateTimeImmutable()));
```

The calculator takes coordinates, zone and optional method/madhab. `prayerObservances` takes a date and optional whole-minute buffers. Instants are UTC `DateTimeImmutable`; absent results are `null`. [PHP guide](../php/README.md)

## C# / .NET

```csharp
using QuranSource.Adhan;

var app = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Hanafi);
var date = new DateOnly(2027, 1, 1);
var times = app.PrayerTimes(date);
var windows = app.PrayerObservances(date, 20, 10);
Console.WriteLine($"{times.Fajr:O} {times.Sunrise:O} {times.Dhuhr:O} {times.Asr:O} {times.Maghrib:O} {times.Isha:O}");
if (windows.Ishraq is { } ishraq) Console.WriteLine(ishraq.ToString("O"));
if (windows.Duha is { } duha) Console.WriteLine($"{duha.Start:O} {duha.End:O}");
Console.WriteLine($"{windows.AwwabinAfterMaghrib} {windows.Tahajjud} {windows.PreferredTahajjud}");
Console.WriteLine($"{Calculator.CurrentPrayer(times, DateTimeOffset.UtcNow)} {Calculator.NextPrayer(times, DateTimeOffset.UtcNow)}");
```

The date is `DateOnly`; timetable values are UTC `DateTimeOffset`. Observance buffers are whole minutes. Windows and lookup results are nullable values. [C# guide](../dotnet/README.md)

## C

```c
#include <quransource_adhan.h>
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    qsa_location location = {24.8607, 67.0011, "Asia/Karachi", QSA_KARACHI, QSA_HANAFI};
    qsa_timetable times;
    qsa_observances windows;
    qsa_status status = qsa_prayer_times(location, "2027-01-01", &times);
    if (status != QSA_OK) { fprintf(stderr, "%s\n", qsa_status_message(status)); return 1; }
    status = qsa_prayer_observances(location, "2027-01-01", 20, 10, &windows);
    if (status != QSA_OK) { fprintf(stderr, "%s\n", qsa_status_message(status)); return 1; }
    printf("%" PRId64 " %" PRId64 " %" PRId64 " %" PRId64 " %" PRId64 " %" PRId64 "\n",
           times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha);
    if (windows.duha.available)
        printf("Ishraq/Duha start: %" PRId64 "; Duha end: %" PRId64 "\n", windows.duha.start, windows.duha.end);
    if (windows.tahajjud.available)
        printf("Tahajjud: %" PRId64 " to %" PRId64 "\n", windows.tahajjud.start, windows.tahajjud.end);
    return 0;
}
```

Both functions return `qsa_status` and write to caller-owned output on success. `qsa_prayer_observances` takes the location, ISO date, two minute buffers and output pointer. Each time is signed Unix milliseconds. Check `available` on `duha`, `awwabin_after_maghrib`, `tahajjud` and `preferred_tahajjud` before reading a window. Ishraq is `duha.start`. `qsa_prayer_lookup` accepts a timetable pointer, instant, `QSA_CURRENT_PRAYER` or `QSA_NEXT_PRAYER`, and an output event pointer; no match returns `QSA_NO_PRAYER`. [C guide](../c/README.md)

## C++

```cpp
#include <quransource_adhan.hpp>
#include <iostream>

int main() {
    using namespace quransource::adhan;
    calculator app(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::hanafi);
    auto times = app.prayer_times("2027-01-01");
    auto windows = app.prayer_observances("2027-01-01", 20, 10);
    auto millis = [](instant value) { return value.time_since_epoch().count(); };
    std::cout << millis(times.fajr) << ' ' << millis(times.sunrise) << ' ' << millis(times.dhuhr)
              << ' ' << millis(times.asr) << ' ' << millis(times.maghrib) << ' ' << millis(times.isha) << '\n';
    if (auto ishraq = windows.ishraq()) std::cout << millis(*ishraq) << '\n';
    if (windows.duha) std::cout << millis(windows.duha->start) << ' ' << millis(windows.duha->end) << '\n';
}
```

The calculator takes coordinates, zone, method and madhab. `prayer_observances` takes a date and optional minute buffers. Windows including `awwabin_after_maghrib`, `tahajjud` and `preferred_tahajjud` are `std::optional`; `ishraq()` returns an optional instant. `current_prayer(times, instant)` and `next_prayer(times, instant)` return optional events. Instants use millisecond `std::chrono` time points. [C++ guide](../cpp/README.md)

## Objective-C

```objc
#import <Foundation/Foundation.h>
#import <QSAAdhan.h>

QSACalculator *app = [[QSACalculator alloc] initWithLatitude:24.8607 longitude:67.0011
    timeZone:@"Asia/Karachi" method:QSAMethodKarachi madhab:QSAMadhabHanafi];
NSError *error = nil;
QSAPrayerTimes *times = [app prayerTimesForDate:@"2027-01-01" error:&error];
if (!times) { NSLog(@"%@", error); return; }
QSAPrayerObservances *windows = [app prayerObservancesForDate:@"2027-01-01"
    minutesAfterSunrise:20 minutesBeforeSolarNoon:10 error:&error];
if (!windows) { NSLog(@"%@", error); return; }
NSLog(@"%@ %@ %@ %@ %@ %@", times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha);
if (windows.ishraq) NSLog(@"Ishraq: %@", windows.ishraq);
if (windows.duha) NSLog(@"Duha: %@ to %@", windows.duha.start, windows.duha.end);
NSLog(@"%@ %@ %@", windows.awwabinAfterMaghrib, windows.tahajjud, windows.preferredTahajjud);
```

Place this code inside a `void` function. The initializer takes coordinates, zone, method and madhab. Both calculations take a date string and error pointer; observances also takes the two minute buffers. Results contain `NSDate` instants and nullable windows. `currentPrayerIn:at:error:` and `nextPrayerIn:at:error:` take a timetable and `NSDate` and return an event or `nil`; check `NSError` to distinguish failure. [Objective-C guide](../objective-c/README.md)
