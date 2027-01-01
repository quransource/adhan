<!-- BEGIN PHP PACKAGE GUIDE -->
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

Current and next return a `PrayerEvent` with `prayer` and `time`, or `null`. At an exact prayer instant, current returns that prayer and next advances. The observances result contains `solar`, `ishraq`, `duha`, `awwabinAfterMaghrib`, `tahajjud`, `preferredTahajjud`, `middleOfTheNight`, `lastThirdOfTheNight`, and `followingFajr`. An absent window or Ishraq time is `null`. Calculation failures throw `CalculationError` with a `Status` enum in `$error->status`. Library-loading and ABI errors throw `RuntimeException`. [Shared API reference](docs/api.md) · [Voluntary prayer guide](docs/voluntary-prayers.md)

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

`Method::MuslimWorldLeague` and `Madhab::Hanafi` are the defaults. The location's time zone determines the local date; timetable values are UTC instants. See the [calculation settings reference](docs/api.md#calculation-settings) for preset settings and adjustments.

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

Use `new CalculationParameters(18, 17)` for custom Fajr and Isha angles. `adjustments` and `methodAdjustments` add together in minutes. Other settings include `maghribAngle`, `ishaInterval` in minutes, `highLatitudeRule`, `polarCircleResolution`, `rounding`, and `shafaq`. When `parameters` is supplied, its method and Madhab govern those calculations. Each call reads the current settings values. `HighLatitudeRule::recommended($latitude)` recommends a rule, and `$settings->nightPortions()` returns the fractions keyed by `fajr` and `isha`. [Preset and settings reference](docs/api.md#calculation-settings)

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

Sun events include `astronomicalDawn`, `nauticalDawn`, `civilDawn`, `sunrise`, `solarNoon`, `sunset`, and the three corresponding dusk times. Moon events are `moonrise` and `moonset`. Unavailable events are `null`. A sky position has `altitudeDegrees` and `azimuthDegrees`. Moon phase returns `angleDegrees` and `illuminatedFraction`. The next quarter returns a `MoonQuarterName` in `phase` and the instant in `time`. [Astronomy reference](docs/api.md#astronomy)

## Test

Stage the C library using the build commands above, then run the suite from the repository root. This example uses the Linux filename. Use your platform's filename from the installation table.

```sh
composer --working-dir=php install
export QURANSOURCE_ADHAN_LIBRARY="$PWD/artifacts/php-native/lib/libquransource_adhan_native.so"
composer --working-dir=php test
php php/tools/generate-ffi.php --check
```

When updating the C ABI header, regenerate the FFI declarations with `php php/tools/generate-ffi.php`.

Use the [horizon elevation reference](docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](docs/prayer-examples.md).

<!-- END PHP PACKAGE GUIDE -->

# QuranSource Adhan

QuranSource Adhan is an MIT-licensed library for calculating Islamic prayer times. Give it coordinates, a local calendar date, a time zone, and a calculation method. It returns Fajr, sunrise, Dhuhr, Asr, Maghrib, and Isha as absolute times you can display in the location’s time zone.

The C library, Swift, Rust, and the native bindings share a C solar solver. Kotlin delegates to Java. The Java and TypeScript solvers use the same preset definitions and reference cases.

## Choose your package

Choose your language below. JavaScript is available on npm, Python on PyPI, PHP on Packagist, and Swift from the public GitHub repository. The other installation commands use a local checkout and its artifacts.

| Platform | Package | Install |
| --- | --- | --- |
| JavaScript and TypeScript | `@quransource/adhan` | [npm](#javascript-and-typescript) |
| Swift | `QuranSourceAdhan` | [Xcode and SwiftPM](#swift) |
| Java | `com.quransource:adhan-java` | [Local Maven repository](#java-and-kotlinjvm) |
| Kotlin/JVM | `com.quransource:adhan-kotlin` | [Local Maven repository](#java-and-kotlinjvm) |
| Rust | `quransource-adhan` | [Cargo path dependency](#rust) |
| Python | `quransource-adhan` | [pip](#python) |
| PHP | `quransource/adhan` | [Composer](#php) |
| C# / .NET | `QuranSource.Adhan` | [Local NuGet feed](#c-and-net) |
| C | `QuranSourceAdhan::c` | [CMake](#c-c-and-objective-c) |
| C++ | `QuranSourceAdhan::cpp` | [CMake](#c-c-and-objective-c) |
| Objective-C | `QuranSourceAdhan::objc` | [CMake on macOS](#c-c-and-objective-c) |

The npm package runs as JavaScript ES modules and includes type definitions for TypeScript projects.

The timetable includes Fajr, sunrise, Dhuhr, Asr, Maghrib, and Isha. It also provides Ishraq, Duha, evening Awwabin, and Tahajjud windows, night markers, current and next prayer lookup, prayer calendars, Qibla direction, and Sun and Moon events. See the [JavaScript guide](javascript/README.md#what-you-can-calculate) for timing conventions and examples.

## Get the source

Clone the repository once. Each package lives in its own directory in this checkout.

```sh
git clone https://github.com/quransource/adhan.git
cd adhan
```

## Install a package

Run build commands from the `adhan` checkout unless a step specifies your app directory. Replace `/path/to/adhan` with the absolute path to your checkout.

### JavaScript and TypeScript

Use Node.js 22 or later. From your app directory, install the package from npm:

```sh
npm install @quransource/adhan
```

Your JavaScript or TypeScript code can now import from `@quransource/adhan`. [JavaScript and TypeScript guide](javascript/README.md)

### Swift

With Swift 6 or later, open your app in Xcode and select **File → Add Package Dependencies**. Enter `https://github.com/quransource/adhan.git`, choose the version requirement starting at `0.1.0`, and add the `QuranSourceAdhan` product to your target.

In a SwiftPM app, add this entry to the manifest’s package `dependencies` array:

```swift
.package(url: "https://github.com/quransource/adhan.git", from: "0.1.0"),
```

Add this entry to your app target’s `dependencies` array.

```swift
.product(name: "QuranSourceAdhan", package: "adhan"),
```

Use `import QuranSourceAdhan` in your Swift code. [Swift guide](swift/README.md)

### Java and Kotlin/JVM

With JDK 17, open the `jvm/` directory and publish the JVM libraries to your local Maven repository. On Windows, use `gradlew.bat` in place of `./gradlew`.

```sh
cd jvm
./gradlew :java:publishToMavenLocal :kotlin:publishToMavenLocal
```

In your Gradle app, add `mavenLocal()` to the repositories that resolve dependencies, alongside `mavenCentral()`. If your project centralizes repositories in `settings.gradle.kts`, add it to `dependencyResolutionManagement.repositories` there. Add the line for your language to the app’s `dependencies` block.

```kotlin
// Java
implementation("com.quransource:adhan-java:0.1.0")
// Kotlin/JVM
implementation("com.quransource:adhan-kotlin:0.1.0")
```

The Kotlin package brings in the Java library. Maven apps can use the same group, artifact, and version from the local Maven repository. [Java guide](jvm/java/README.md) · [Kotlin/JVM guide](jvm/kotlin/README.md)

### Rust

With Rust 1.88 or later and a C compiler, add this dependency to your app’s `Cargo.toml`. This example assumes sibling directories.

```toml
[dependencies]
quransource-adhan = { path = "../adhan/rust" }
```

Use `quransource_adhan` in Rust imports. [Rust guide](rust/README.md)

### Python

Use Python 3.10 or later. In your app’s active Python environment, run:

```sh
python -m pip install quransource-adhan
```

Prebuilt wheels are available for Linux, macOS, and Windows on the architectures listed in the [Python guide](python/README.md). Use `from quransource_adhan import Calculator` in your app.

### PHP

Use 64-bit PHP 8.2 or later with FFI and Composer 2. Install the PHP package in your app:

```sh
composer require quransource/adhan
```

The PHP package also requires a separately installed native library. [Build and install the C library](php/README.md#install), then set `QURANSOURCE_ADHAN_LIBRARY` to the installed library’s absolute path.

Load your app’s `vendor/autoload.php` and use `QuranSource\Adhan\Calculator`. For a CLI script, run `php -d ffi.enable=true example.php`. [PHP guide](php/README.md)

### C# and .NET

Use the .NET 8 SDK or later, CMake 3.22 or later, and a C11 compiler. Build the NuGet package from the checkout root.

```sh
dotnet pack dotnet/src/QuranSource.Adhan --configuration Release --output ./artifacts/nuget
```

From the directory containing your app’s `.csproj`, install it from the local feed.

```sh
dotnet add package QuranSource.Adhan --version 0.1.0 --source "/path/to/adhan/artifacts/nuget"
```

The package includes the native library for the operating system and architecture used to build it. [C# and .NET guide](dotnet/README.md)

### C, C++, and Objective-C

Use CMake 3.22 or later and a C11 compiler for C. The optional wrappers also require a C++20 compiler or the macOS Objective-C toolchain. The default build includes C++20 and builds the Objective-C wrapper on macOS. For a C-only build, add `-DQSA_BUILD_CPP=OFF -DQSA_BUILD_OBJC=OFF` to the configure command.

```sh
cmake -S c -B artifacts/build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build artifacts/build/native --config Release
cmake --install artifacts/build/native --config Release --prefix "/path/to/adhan/artifacts/install/native"
```

Set `CMAKE_PREFIX_PATH` to the install directory when configuring your app. In your app’s `CMakeLists.txt`, use the component and target for your language. This example assumes your executable target is called `my_app`.

```cmake
find_package(QuranSourceAdhan CONFIG REQUIRED COMPONENTS c)
target_link_libraries(my_app PRIVATE QuranSourceAdhan::c)
```

| Language | Component | Target |
| --- | --- | --- |
| C | `c` | `QuranSourceAdhan::c` |
| C++ | `cpp` | `QuranSourceAdhan::cpp` |
| Objective-C on macOS | `objc` | `QuranSourceAdhan::objc` |

On Windows, put the installed DLL beside your executable or on its runtime search path. [C guide](c/README.md) · [C++ guide](cpp/README.md) · [Objective-C guide](objective-c/README.md)

## Features

See the [API reference](docs/api.md) for inputs, outputs, date handling, and platform differences.

| Feature | Availability |
| --- | --- |
| Daily prayer times, Qibla bearing, current and next prayer, and Sunnah night times | All packages |
| Named methods | 12 presets across all packages |
| Editable calculation parameters, including separate heights above the sunrise and sunset horizons | [All packages](docs/api.md#height-above-the-horizon) |
| Calculate the prayer location's timetable from an absolute instant | All packages |
| Sunrise, solar noon, sunset, Ishraq, Duha, evening Awwabin, and Tahajjud windows | [Voluntary prayer guide](docs/voluntary-prayers.md) for all packages |
| Prayer calendars over an inclusive date range | All packages |
| Sunrise, sunset, solar transit, three kinds of twilight, Moon rise and set, phases, illumination, and sky positions | [Astronomy APIs by package](docs/api.md#astronomy) |

## JavaScript example

After [installing the npm package](#javascript-and-typescript), calculate Fajr for Karachi and display it on Karachi’s clock.

```js
import { prayerTimes } from "@quransource/adhan";

const timeZone = "Asia/Karachi";
const times = prayerTimes({
  latitude: 24.8607,
  longitude: 67.0011,
  date: "2027-01-01",
  timeZone,
  method: "karachi",
  madhab: "hanafi",
});

const clock = new Intl.DateTimeFormat("en-GB", {
  timeZone,
  hour: "2-digit",
  minute: "2-digit",
});

console.log(clock.format(times.fajr)); // 05:55
```

## Calculation options

- **Date and time zone.** Use the date at the prayer location in `YYYY-MM-DD` format and an IANA time zone such as `Asia/Karachi` or `America/New_York`. Use that same time zone when displaying the result.
- **Coordinates.** Latitude and longitude are decimal degrees. North and east are positive. Latitude must be between −90° and 90° and longitude between −180° and 180°.
- **Calculation methods.** Choose a regional preset such as Karachi, Muslim World League, North America, or Umm al-Qura. See the package guide for names and custom calculation options.
- **Asr.** Hanafi is the default when the convention can be omitted. It uses two object lengths beyond the noon shadow. Select Shafi for one object length beyond the noon shadow. Rust’s named prayer functions, C, and Objective-C take an explicit convention. [Asr options by language](docs/api.md#calculation-settings)
- **High latitudes.** The default middle-of-the-night rule limits Fajr and Isha when twilight is unusually long. Without a complete timetable, the daily prayer API returns an error. Every package exposes optional polar fallback in its editable settings.

These are calculated prayer times. A mosque’s congregation schedule depends on its local timetable.

## Repository layout

| Path | Contents |
| --- | --- |
| [javascript/](javascript) · [jvm/](jvm) | npm package and shared Java/Kotlin Gradle build |
| [swift/](swift) · [rust/](rust) · [c/](c) | Swift and Rust packages, C library and ABI, and the [shared C solver](rust/engine) |
| [cpp/](cpp) · [objective-c/](objective-c) | C++ and Apple Foundation interfaces |
| [python/](python) · [php/](php) · [dotnet/](dotnet) | Wheel, Composer, and NuGet bindings |
| [test-fixtures/](test-fixtures) · [tools/](tools) | Shared reference data, preset generator, and fixture checks |
| [docs/](docs) · [.github/workflows/](.github/workflows) | API and development guides, and CI |

`Package.swift` is at the repository root. Package tests live alongside their package’s source. The [development guide](docs/development.md) describes toolchain requirements, build directories, and installed-package tests.

## Run the tests

Run these from the repository root.

| Package | Test |
| --- | --- |
| JavaScript and TypeScript | `npm --prefix javascript ci`, then `npm --prefix javascript test` |
| Swift | `swift test` |
| Java and Kotlin/JVM | `./jvm/gradlew -p jvm :java:test :kotlin:test` |
| Rust | `cargo test --locked --manifest-path rust/Cargo.toml` |
| C, C++, and Objective-C | [Configure, build, and run with CTest](docs/development.md#c-c-and-objective-c) |
| Python | [Build and install a wheel](docs/development.md#python), then `python -m unittest discover -s python/tests` |
| PHP | [Build the C library and run Composer tests](docs/development.md#php) |
| .NET | `dotnet run --configuration Release --project dotnet/tests/QuranSource.Adhan.Tests` |

The [shared fixtures](test-fixtures/README.md) cover all 12 presets, the International Date Line, DST, leap days, horizon elevation, exact prayer lookup boundaries, and lunar quarter searches. The [test workflow](.github/workflows/test.yml) also checks installed packages.

## Releases

Download versioned packages from [GitHub Releases](https://github.com/quransource/adhan/releases). The [release guide](docs/releases.md) explains the available assets, checksums, and maintainer workflow.

## Contributing

Contributions are welcome. Follow the [contributor guide](CONTRIBUTING.md), run the affected suites, and open a pull request with the change and test results. For a timetable issue, include coordinates, local date, IANA time zone, method, Asr convention, and the expected and actual UTC instants.

## License

QuranSource Adhan is licensed under the [MIT License](LICENSE).
