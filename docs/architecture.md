# Repository architecture

Choose the folder for the language you want to work in. Swift Package Manager uses the root `Package.swift`. The Gradle wrapper and both JVM modules are under `jvm/`.

```mermaid
flowchart TD
    Repo["QuranSource Adhan"]
    Repo --> JS["javascript/ · npm package"]
    Repo --> Swift["swift/ · Swift library and tests"]
    Repo --> JVM["jvm/ · Gradle build"]
    JVM --> Java["jvm/java/ · Java package"]
    JVM --> Kotlin["jvm/kotlin/ · Kotlin/JVM package"]
    Repo --> Rust["rust/ · Cargo library"]
    Repo --> Native["c/ · versioned C ABI"]
    Repo --> Fixtures["test-fixtures/ · shared reference cases"]
    Kotlin -->|"Delegates calculations and validation"| Java
    Native -->|"Compiles C source"| Engine
    Rust --> Engine["rust/engine/ · shared C solar solver"]
    Swift --> Engine
    Cpp["cpp/ · C++20"] --> Native
    ObjC["objective-c/ · Apple Foundation"] --> Native
    Python["python/ · wheel"] --> Native
    PHP["php/ · Composer and FFI"] --> Native
    DotNet["dotnet/ · C# and NuGet"] --> Native
    Swift -->|"Root Package.swift locates targets"| SwiftPM["Swift Package Manager"]
```

## Calculation flow

Each prayer timetable has a civil date for the prayer location and absolute instants for the calculated events. For an instant-based request, convert the instant to the local date first. A date range enumerates civil dates inclusively and uses the same calculation as a single-date request.

```mermaid
flowchart LR
    Instant["Absolute instant"] --> Zone["Resolve civil date in location's time zone"]
    Zone --> Date["Civil date"]
    Range["Inclusive date range"] -->|"One date at a time"| Date
    Date --> Timetable["Calculate timetable for the location"]
    Settings["Method, Asr convention, and overrides"] --> Timetable
    Timetable --> Daily["Five prayers and sunrise"]
    Daily --> Lookup["Current or next prayer"]
    Daily --> Windows["Voluntary prayer windows"]
    Solar["Unadjusted solar markers"] --> Windows
    Tomorrow["Following local day's Fajr"] --> Windows
```

See the [API reference](api.md) for error behavior and the [voluntary prayer guide](voluntary-prayers.md) for the time intervals. Every package exposes astronomy operations for the Sun and Moon. Those operations use the same ephemeris release and separate observer settings from the prayer timetable. [Astronomy APIs](api.md#astronomy)

## Solar model

The prayer solvers compute solar declination and the equation of time at each candidate instant. They bracket altitude crossings on either side of solar noon and solve them by bisection. Sunrise and sunset use a geometric solar-center altitude of −50 arcminutes for a standard horizon. Asr adds the configured shadow lengths to the shadow at solar noon. [NOAA solar calculation details](https://gml.noaa.gov/grad/solcalc/calcdetails.html)

The Moonsighting Committee preset uses a seasonal twilight model with latitude-dependent dawn and dusk limits. Polar fallback can be configured in the editable settings APIs. Solar markers resolve from the requested day’s actual sunrise, transit, and sunset, so they can be available when the full prayer timetable is unavailable. [Moonsighting Committee methodology](https://www.moonsighting.com/how-we.html)

The C solar solver is built into the C, Swift, and Rust packages. The source lives in the Rust directory so Cargo can include it in the crate. CMake compiles it directly into the C library. The TypeScript and JVM ports use the same equations, presets, and rounding rules. Kotlin calls into Java.

The [preset definitions](../tools/calculation-presets.json) hold the named methods’ angles, intervals, offsets, and rounding in one place. The C library, Swift, and Rust read the same preset table from the C engine. JavaScript and Java use tables generated from the same definitions, which keeps npm and JVM builds independent of native library loading. Each package supplies its own public types and date handling. The generated tables are included in the source tree, so package builds use their existing toolchains. [Preset update instructions](../AGENTS.md#where-code-belongs)

Horizon corrections, timetable gap validation, and polar candidate selection run inside the shared C solver for C, Swift, Rust, and the C bindings. The portable JavaScript and Java solvers use the same rules and run against the same reference cases. Kotlin delegates to Java. The test fixtures check equality across implementations without adding a native dependency to npm or JVM apps.

## Native package boundary

The [C ABI](../c/include/quransource_adhan.h) passes civil dates and IANA zones as UTF-8 strings and returns signed Unix milliseconds. It uses caller-owned output storage and explicit status codes. Python exposes aware UTC datetimes, PHP exposes UTC `DateTimeImmutable`, .NET exposes UTC `DateTimeOffset`, Objective-C exposes `NSDate`, and C++ exposes `std::chrono` values. The bindings share the C implementation for date resolution, ordering, and prayer calculations. The C library bundles IANA time-zone transitions so the same database is available on Linux, macOS, and Windows. It also compiles the shared C astronomy adapter, which Swift and Rust use directly. The JVM and JavaScript packages use the corresponding implementations of the same ephemeris.

The PHP package loads an installed C library through FFI and uses generated declarations from the public C header. Composer installs the PHP source and declarations. Deploy the native library for the PHP process’s operating system and architecture. [PHP installation](../php/README.md#install)

## Verification

- **Shared timetables** exercise the same input dates across packages with a one-minute tolerance for the historical baseline. The precision tests compare 48 solar-date cases with an independent astronomical model across both hemispheres and the International Date Line. TypeScript also checks Fajr, Isha, and both Asr conventions against independent altitude crossings.
- **Preset regression tests** compare all 12 named methods to exact UTC instants for Karachi in winter and London in summer, using both Asr conventions across the two locations. CI also checks the generated tables against their source.
- **Calendar tests** compare inclusive ranges with the single-day API, including leap day, DST, year boundaries, and skipped local dates.
- **Package tests** exercise the public prayer and astronomy operations, including the Karachi solar and lunar reference values, absent polar events, and editable settings in the native bindings. The JavaScript suite also checks the generated declarations using NodeNext and Bundler resolution.

- **Schedule and lunar contracts** check the same exact prayer boundaries and lunar quarter references through each package’s public API.
- **Installed-package tests** exercise the npm archive, Composer path package, Python wheel, NuGet package, and installed CMake targets. The CMake consumer also runs the full C, C++, and macOS Objective-C suites using the exported headers and binaries.

[Shared fixture provenance](../test-fixtures/README.md) · [Local test commands](development.md) · [GitHub Actions workflow](../.github/workflows/test.yml)

The native CI jobs run on Linux, macOS, and Windows. The Linux job also checks the C library with address and undefined-behavior sanitizers. The macOS job also builds and tests Objective-C. Successful jobs archive the Python wheel, NuGet package, and CMake installation under `bindings-<runner>` in the workflow run.

PHP CI runs the shared fixture and API tests from a separate Composer installation on Linux, macOS, and Windows. It also checks that the FFI declarations match the C header.
