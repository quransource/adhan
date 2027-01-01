# QuranSource Adhan

QuranSource Adhan is an MIT-licensed library for calculating Islamic prayer times. Give it coordinates, a local calendar date, a time zone, and a calculation method. It returns Fajr, sunrise, Dhuhr, Asr, Maghrib, and Isha as absolute times you can display in the location’s time zone.

The prayer calculation code lives in this repository. The C, Swift, and Rust packages share a solar solver written in C. Java and Kotlin share a JVM implementation, and the npm package implements the equations in TypeScript.

## Choose your package

Choose your language below. The installation commands build from a local checkout and use the project’s package names and local artifacts.

| Platform | Package | Install |
| --- | --- | --- |
| JavaScript and TypeScript | `@quransource/adhan` | [npm archive](#javascript-and-typescript) |
| Swift | `QuranSourceAdhan` | [Xcode and SwiftPM](#swift) |
| Java | `com.quransource:adhan-java` | [Local Maven repository](#java-and-kotlinjvm) |
| Kotlin/JVM | `com.quransource:adhan-kotlin` | [Local Maven repository](#java-and-kotlinjvm) |
| Rust | `quransource-adhan` | [Cargo path dependency](#rust) |
| Python | `quransource-adhan` | [pip](#python) |
| PHP | `quransource/adhan` | [Composer path repository](#php) |
| C# / .NET | `QuranSource.Adhan` | [Local NuGet feed](#c-and-net) |
| C | `QuranSourceAdhan::c` | [CMake](#c-c-and-objective-c) |
| C++ | `QuranSourceAdhan::cpp` | [CMake](#c-c-and-objective-c) |
| Objective-C | `QuranSourceAdhan::objc` | [CMake on macOS](#c-c-and-objective-c) |

The npm package runs as JavaScript ES modules and includes type definitions for TypeScript projects.

## Get the source

Clone the repository once. Each package lives in its own directory in this checkout.

```sh
git clone https://github.com/quransource/adhan.git
cd adhan
```

To update an existing checkout of the main repository, save or commit any local work first, then run these commands from the checkout. If you installed a package from an archive or a local registry, rebuild and reinstall it after pulling to use the new code.

```sh
git switch main
git pull --ff-only origin main
```

## Install a package

Run build commands from the `adhan` checkout unless a step specifies your app directory. Replace `/path/to/adhan` with the absolute path to your checkout.

### JavaScript and TypeScript

Use Node.js 22 or later. Build the npm archive in the checkout.

```sh
cd javascript
npm ci
npm pack
```

From your app directory, install the archive. Use the filename printed by `npm pack` if the version has changed.

```sh
npm install "/path/to/adhan/javascript/quransource-adhan-0.1.0.tgz"
```

Your JavaScript or TypeScript code can now import from `@quransource/adhan`. [JavaScript and TypeScript guide](javascript/README.md)

### Swift

With Swift 6 or later, open your app in Xcode and select **File → Add Package Dependencies → Add Local**. Select the checkout root containing `Package.swift` and add the `QuranSourceAdhan` product to your target.

In a SwiftPM app, add this entry to the manifest’s package `dependencies` array. This example assumes the app and the `adhan` checkout are sibling directories.

```swift
.package(name: "QuranSourceAdhan", path: "../adhan"),
```

Add this entry to your app target’s `dependencies` array.

```swift
.product(name: "QuranSourceAdhan", package: "QuranSourceAdhan"),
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

Use Python 3.10 or later, CMake 3.22 or later, and a C11 compiler. In your app’s active Python environment, run:

```sh
python -m pip install "/path/to/adhan/python"
```

Pip builds and installs a wheel for your platform. Use `from quransource_adhan import Calculator` in your app. [Python guide](python/README.md)

### PHP

Use 64-bit PHP 8.2 or later with FFI and Composer 2. Build the shared C library, then add `/path/to/adhan/php` as a Composer path repository in your app and require `quransource/adhan`. [PHP installation and examples](php/README.md)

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
cmake -S c -B c/build -DCMAKE_BUILD_TYPE=Release
cmake --build c/build --config Release
cmake --install c/build --config Release --prefix "/path/to/adhan/artifacts/native"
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
| Editable calculation parameters | All packages |
| Calculate the prayer location's timetable from an absolute instant | All packages |
| Sunrise, solar noon, sunset, Ishraq, Duha, evening Awwabin, Tahajjud, and Witr windows | [Voluntary prayer guide](docs/voluntary-prayers.md) for all packages |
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
| [swift](swift) | Swift library and tests, with the SwiftPM manifest at the repository root |
| [javascript](javascript) | npm package source, declarations build, and tests |
| [jvm](jvm) | One Gradle build with [Java](jvm/java) and [Kotlin/JVM](jvm/kotlin) packages |
| [rust](rust) | Cargo library and integration tests |
| [c](c) | C11 prayer library, bundled time-zone data, tests, and CMake build |
| [cpp](cpp) · [objective-c](objective-c) | C++ and macOS Foundation wrappers |
| [python](python) · [php](php) · [dotnet](dotnet) | Python wheel, PHP/Composer package, and .NET/NuGet package |
| [test-fixtures](test-fixtures) | Shared regression timetables |
| [docs](docs) | API reference, voluntary prayer guide, and architecture diagrams |
| [AGENTS.md](AGENTS.md) | Contributor guide and verification commands |

## Development

Run these commands from the repository root.

| Package | Requirements | Test commands |
| --- | --- | --- |
| JavaScript | Node.js 22 or later | `npm --prefix javascript ci` then `npm --prefix javascript test` |
| Swift | Swift 6 or later | `swift test` |
| Java and Kotlin | JDK 17 | `./jvm/gradlew -p jvm :java:test :kotlin:test` |
| Rust | Rust 1.88 or later and a C compiler | `cargo test --locked --manifest-path rust/Cargo.toml` |
| C, C++, and Objective-C | CMake 3.22+ and target platform compilers | `cmake -S c -B c/build`, `cmake --build c/build`, `ctest --test-dir c/build` |
| Python | Python 3.10+, CMake 3.22+, and a C11 compiler | [Build and install the wheel](python/README.md), then `python -m unittest discover -s python/tests` |
| PHP | 64-bit PHP 8.2+, FFI, Composer 2, CMake 3.22+, and a C11 compiler | [Build the C library and run the PHP suite](php/README.md#test) |
| C# / .NET | .NET 8 SDK, CMake 3.22+, and a C11 compiler | `dotnet run --project dotnet/tests/QuranSource.Adhan.Tests` |

The [shared timetable fixtures](test-fixtures/prayer-times.csv) cover Karachi, Muslim World League, and North America, plus both Asr conventions, leap day, daylight-saving transitions, high latitudes, and both sides of the International Date Line. Separate [instant-to-date fixtures](test-fixtures/instant-dates.csv) check local date resolution. Each package also tests its supported presets. For a calculation issue, include the coordinates, date, time zone, method, and Asr convention.

The precision suites also compare 48 solar-date cases with a separate astronomy model. See the [architecture and test guide](docs/architecture.md) for the calculation flow and CI checks.

## Contributing

1. **Fork and clone.** Click **Fork** on GitHub. Replace `YOUR_GITHUB_USERNAME` below with your GitHub username. The remote named `origin` points to your fork, and `upstream` points to the main project.

   ```sh
   git clone https://github.com/YOUR_GITHUB_USERNAME/adhan.git
   cd adhan
   git remote add upstream https://github.com/quransource/adhan.git
   ```

2. **Pull the latest changes and create a branch.** Do this from your fork checkout before starting a new change.

   ```sh
   git switch main
   git pull --ff-only upstream main
   git switch -c improve-prayer-docs
   ```

3. **Make and test your change.** Run the [tests for the packages you changed](#development). For a calculation change, add a regression case with the inputs and expected result. [Contributor guide](AGENTS.md)
4. **Commit and push.** This example stages `README.md`. Stage the files you actually changed and use a commit message that describes your change.

   ```sh
   git status --short
   git add README.md
   git commit -m "Clarify package installation"
   git push -u origin improve-prayer-docs
   ```

5. **Open a pull request.** On GitHub, open a PR from your fork’s branch to `quransource/adhan:main`. Explain what changed and list the tests you ran. Check the results in the PR’s **Checks** tab. [GitHub Actions workflow](.github/workflows/test.yml)

When reporting a timetable issue, include the coordinates, civil date, IANA time zone, calculation method, Asr convention, and expected and actual times.

## License

QuranSource Adhan is licensed under the [MIT License](LICENSE).
