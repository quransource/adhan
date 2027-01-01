# QuranSource Adhan for PHP

`quransource/adhan` uses the shared C library through PHP FFI. It requires 64-bit PHP 8.2 or later with the FFI extension, Composer 2, and a copy of the native library built for your PHP process's operating system and architecture.

## Install

The PHP package requires a separately installed native library. From the repository root, build and stage it with CMake 3.22 or later and a C11 compiler.

```sh
cmake -S c -B c/build-php -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_TESTING=OFF -DQSA_BUILD_CPP=OFF -DQSA_BUILD_OBJC=OFF
cmake --build c/build-php --config Release
cmake --install c/build-php --config Release --prefix artifacts/php-native
```

Install the package in your app with `composer require quransource/adhan`. Composer installs the PHP bindings; it does not install the native library or enable PHP FFI. Set `QURANSOURCE_ADHAN_LIBRARY` as described below.

To use a checkout directly, add the path repository and dependency to your app's `composer.json` instead. Replace `/path/to/adhan` with the absolute path to the checkout and use forward slashes in the JSON path.

```json
{
  "repositories": [{
    "type": "path",
    "url": "/path/to/adhan/php",
    "options": {
      "symlink": false,
      "versions": {"quransource/adhan": "0.1.0"}
    }
  }],
  "require": {"quransource/adhan": "^0.1"}
}
```

Run `composer install` for a new app or `composer update quransource/adhan` if your app already has a lockfile. Set `QURANSOURCE_ADHAN_LIBRARY` in the PHP process environment to the full path of the installed library.

| Platform | Path under `artifacts/php-native` |
| --- | --- |
| Linux | `lib/libquransource_adhan_native.so` |
| macOS | `lib/libquransource_adhan_native.dylib` |
| Windows | `bin/quransource_adhan_native.dll` |

If the variable is omitted, PHP uses the operating system's normal library lookup for that filename. Run CLI examples with `php -d ffi.enable=true example.php`. For a web process, configure `ffi.enable=true` in its PHP configuration. Use the library built from this checkout or a trusted installation of the same native ABI. [PHP FFI configuration](https://www.php.net/manual/en/ffi.configuration.php)

## Calculate prayer times

```php
<?php

require __DIR__ . '/vendor/autoload.php';

use QuranSource\Adhan\Calculator;
use QuranSource\Adhan\Method;

$zone = 'Asia/Karachi';
$adhan = new Calculator(24.8607, 67.0011, $zone, Method::Karachi);
$times = $adhan->prayerTimes('2027-01-01');

echo $times->fajr->setTimezone(new DateTimeZone($zone))->format('H:i'); // 05:55

foreach (['fajr', 'sunrise', 'dhuhr', 'asr', 'maghrib', 'isha'] as $name) {
    echo $name . ': ' . $times->$name->setTimezone(new DateTimeZone($zone))->format('H:i') . PHP_EOL;
}

$today = $adhan->prayerTimesAt(new DateTimeImmutable());
$calendar = $adhan->prayerCalendar('2027-01-01', '2027-01-07');
$next = $today->times->nextPrayer(new DateTimeImmutable());
```

Dates are `YYYY-MM-DD` strings in the calculator's IANA time zone. Instant inputs accept `DateTimeInterface`, including mutable and immutable PHP dates. Results containing an instant use UTC `DateTimeImmutable` with millisecond precision. Instant and calendar entries supply the local date as a string and the timetable as `times`.

| Operation | PHP API |
| --- | --- |
| Timetable by local date or instant | `$adhan->prayerTimes($date)`, `$adhan->prayerTimesAt($at)` |
| Inclusive calendar | `$adhan->prayerCalendar($first, $last)` |
| Current and next obligatory prayer | `$times->currentPrayer($at)`, `$times->nextPrayer($at)` |
| Named time, including sunrise | `$times->timeForPrayer(Prayer::Sunrise)` |
| Sunnah night from Maghrib to following Fajr | `$times->sunnahTimes($following)`, with the following day's timetable |
| Clockwise Qibla bearing from true north | `$adhan->qiblaDirection()` |
| Sunrise, solar noon, and sunset without prayer adjustments | `$adhan->solarMarkers($date)` |
| Voluntary prayer windows | `$adhan->prayerObservances($date, minutesAfterSunrise: 20, minutesBeforeSolarNoon: 10)` |

Current and next return a `PrayerEvent` with `prayer` and `time`, or `null`. At an exact prayer instant, current returns that prayer and next advances. The observances result contains `solar`, `ishraq`, `duha`, `awwabinAfterMaghrib`, `tahajjud`, `preferredTahajjud`, `middleOfTheNight`, `lastThirdOfTheNight`, and `followingFajr`. An absent window or Ishraq time is `null`. Calculation failures throw `CalculationError` with a `Status` enum in `$error->status`. Library-loading and ABI errors throw `RuntimeException`. [Shared API reference](../docs/api.md) · [Voluntary prayer guide](../docs/voluntary-prayers.md)

## Choose a calculation method

Pass one of these `Method` values when creating a `Calculator`:

| PHP value | Calculation method |
| --- | --- |
| `Method::MuslimWorldLeague` | Muslim World League |
| `Method::Egyptian` | Egyptian General Authority of Survey |
| `Method::Karachi` | University of Islamic Sciences, Karachi |
| `Method::UmmAlQura` | Umm al-Qura University, Makkah |
| `Method::Dubai` | Dubai |
| `Method::MoonsightingCommittee` | Moonsighting Committee Worldwide |
| `Method::NorthAmerica` | Islamic Society of North America |
| `Method::Kuwait` | Kuwait |
| `Method::Qatar` | Qatar |
| `Method::Singapore` | Singapore |
| `Method::Tehran` | Institute of Geophysics, University of Tehran |
| `Method::Turkey` | Turkey |

For example, select the Karachi method and Shafi Asr calculation:

```php
use QuranSource\Adhan\Calculator;
use QuranSource\Adhan\Madhab;
use QuranSource\Adhan\Method;

$adhan = new Calculator(
    latitude: 24.8607,
    longitude: 67.0011,
    timeZone: 'Asia/Karachi',
    method: Method::Karachi,
    madhab: Madhab::Shafi,
);
$times = $adhan->prayerTimes('2027-01-01');
```

`Method::MuslimWorldLeague` and `Madhab::Hanafi` are the defaults. The location's time zone determines the local date; timetable values are UTC instants. See the [calculation settings reference](../docs/api.md#calculation-settings) for preset settings and adjustments.

## Edit settings

The defaults are `Method::MuslimWorldLeague` and `Madhab::Hanafi`. Pass `madhab: Madhab::Shafi` for Shafi, or supply editable parameters for the timetable, calendar, and observances operations.

```php
use QuranSource\Adhan\CalculationParameters;
use QuranSource\Adhan\Calculator;
use QuranSource\Adhan\Madhab;
use QuranSource\Adhan\Method;

$settings = CalculationParameters::forMethod(Method::Karachi, Madhab::Shafi);
$settings->adjustments->fajr = 3;
$adhan = new Calculator(24.8607, 67.0011, 'Asia/Karachi', parameters: $settings);
```

Use `new CalculationParameters(18, 17)` for custom Fajr and Isha angles. `adjustments` and `methodAdjustments` add together in minutes. Other settings include `maghribAngle`, `ishaInterval` in minutes, `highLatitudeRule`, `polarCircleResolution`, `rounding`, and `shafaq`. When `parameters` is supplied, its method and Madhab govern those calculations. Each call reads the current settings values. `HighLatitudeRule::recommended($latitude)` recommends a rule, and `$settings->nightPortions()` returns the fractions keyed by `fajr` and `isha`. [Preset and settings reference](../docs/api.md#calculation-settings)

## Astronomy

```php
use QuranSource\Adhan\Astronomy;
use QuranSource\Adhan\SkyBody;
use QuranSource\Adhan\SkyObserver;

$observer = new SkyObserver(24.8607, 67.0011, elevationMeters: 10);
$at = new DateTimeImmutable('2027-01-01T12:00:00Z');

$sun = Astronomy::sunTimes($observer, '2027-01-01', 'Asia/Karachi');
$moon = Astronomy::moonTimes($observer, '2027-01-01', 'Asia/Karachi');
$position = Astronomy::skyPosition(SkyBody::Moon, $at, $observer);
$phase = Astronomy::moonPhase($at);
$quarter = Astronomy::nextMoonQuarter($at);
```

Sun events include `astronomicalDawn`, `nauticalDawn`, `civilDawn`, `sunrise`, `solarNoon`, `sunset`, and the three corresponding dusk times. Moon events are `moonrise` and `moonset`. Unavailable events are `null`. A sky position has `altitudeDegrees` and `azimuthDegrees`. Moon phase returns `angleDegrees` and `illuminatedFraction`. The next quarter returns a `MoonQuarterName` in `phase` and the instant in `time`. [Astronomy reference](../docs/api.md#astronomy)

## Test

Stage the C library using the build commands above, then run the suite from the repository root. This example uses the Linux filename. Use your platform's filename from the installation table.

```sh
composer --working-dir=php install
export QURANSOURCE_ADHAN_LIBRARY="$PWD/artifacts/php-native/lib/libquransource_adhan_native.so"
composer --working-dir=php test
php php/tools/generate-ffi.php --check
```

When updating the C ABI header, regenerate the FFI declarations with `php php/tools/generate-ffi.php`.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
