# QuranSource Adhan contributor guide

Use this guide for changes anywhere in the repository.

## Where code belongs

| Area | Source | Tests |
| --- | --- | --- |
| JavaScript and TypeScript declarations | `javascript/src/` | `javascript/test/`, `javascript/type-tests/` |
| Swift | `swift/Sources/QuranSourceAdhan/` | `swift/Tests/QuranSourceAdhanTests/` |
| Java | `jvm/java/src/main/java/` | `jvm/java/src/test/java/` |
| Kotlin/JVM | `jvm/kotlin/src/main/kotlin/` | `jvm/kotlin/src/test/kotlin/` |
| Rust | `rust/src/` | `rust/tests/` |
| Shared C solar solver | `rust/engine/` | C, Rust, and Swift precision suites |
| C library and ABI | `c/src/`, `c/include/` | `c/tests/` |
| C++ | `cpp/include/` | `cpp/tests/` |
| Objective-C | `objective-c/src/`, `objective-c/include/` | `objective-c/tests/` |
| Python | `python/src/` | `python/tests/` |
| PHP | `php/src/` | `php/tests/` |
| .NET | `dotnet/src/` | `dotnet/tests/` |

Use [the architecture guide](docs/architecture.md) to locate build entry points and [the API reference](docs/api.md) for cross-platform contracts. Keep the Swift manifest at the repository root and the library and tests under `swift/`. Keep the shared Gradle wrapper and build files under `jvm/`. Keep Kotlin's calculation behavior in the Java implementation and Kotlin-specific conveniences in its façade. Keep astronomy imports behind the npm `./astronomy` entry point.

Keep the public C ABI and C11 implementation in `c/`. Keep the shared C solar solver in `rust/engine/` so Cargo can bundle it in the crate. Keep the equations, preset settings, and rounding aligned across the C, Rust, Swift, TypeScript, and JVM implementations. Coordinate ABI changes across the C header, C++ and Objective-C wrappers, and Python, PHP, and .NET bindings. Regenerate the PHP FFI declarations with `php php/tools/generate-ffi.php` when changing the public C header. Keep time units, pointer ownership, status codes, and ABI version documented in the C header.

Edit [the shared preset definitions](tools/calculation-presets.json) when changing a named method. Run `python3 tools/generate_presets.py` and commit the generated C, TypeScript, and Java tables. Swift and Rust read the C engine’s presets. The preset timetable tests compare all 12 methods against recorded UTC instants.

Keep the astronomy adapters aligned with the five operations in the [API reference](docs/api.md#astronomy). Keep vendored ephemeris sources and their MIT notices together. Verify changes against the shared reference case before updating an expected value.

## Public API and calculation changes

- Keep date strings in `YYYY-MM-DD` format and interpret them in the prayer location's IANA time zone. APIs taking an instant must resolve the civil date in that same zone. Return absolute instants and leave formatting to callers.
- Keep sunrise available in the timetable and outside the five-prayer lookup. At a prayer's exact instant, the current lookup returns that prayer and the next lookup advances to the following prayer in the supplied timetable.
- Preserve existing public signatures, defaults, error behavior, and package names unless a change calls for a migration. Keep compatibility exports and package-owned TypeScript types available through the declared npm entry points.
- Give public TypeScript inputs and results named types where callers benefit from importing them. Test the built declarations from the package entry points with both NodeNext and Bundler resolution.
- Name any platform differences in the API reference. Update the relevant package guide when adding a feature or changing an example.
- Keep the project MIT licensed. Preserve required notices when adding or redistributing third-party material.

## Verification

Run the affected suites from the repository root. Run the shared fixture suites when changing expected times or date handling.

| Area | Commands |
| --- | --- |
| JavaScript | `npm --prefix javascript ci` then `npm --prefix javascript test` |
| Swift | `swift test` |
| Java and Kotlin/JVM | `./jvm/gradlew -p jvm :java:test :kotlin:test` |
| Rust | `cargo test --locked --manifest-path rust/Cargo.toml` |
| C, C++, and Objective-C | `cmake -S c -B c/build` then `cmake --build c/build` and `ctest --test-dir c/build --output-on-failure` |
| Python | [Build and install the wheel](python/README.md), then `python -m unittest discover -s python/tests` |
| PHP | [Build and configure the C library](php/README.md#install), then `composer --working-dir=php install`, `composer --working-dir=php test`, and `php php/tools/generate-ffi.php --check` |
| .NET | `dotnet run --project dotnet/tests/QuranSource.Adhan.Tests` |

Use Node.js 22+, Swift 6+, JDK 17, and Rust 1.88+. The JavaScript command builds declarations, checks consumer types, and runs runtime tests. Verify export or packaging changes from a fresh consumer by packing the npm package from `javascript/` and installing the archive there.

Add shared input and expectation rows under [test-fixtures](test-fixtures) for cross-platform regressions. For time-zone changes, cover a UTC/local date boundary and include DST or the International Date Line when relevant. For prayer methods, compare absolute instants and preserve fixture provenance. Check invalid and unavailable cases as well as successful timetables.

The [test workflow](.github/workflows/test.yml) runs the package suites on pushes to `main`, pull requests, and manual runs.
The native matrix tests Linux, macOS, and Windows, with Objective-C enabled on macOS. The native jobs upload the wheel, NuGet package, and CMake installation as build artifacts.
The PHP job installs the Composer package into a separate project and tests it on Linux, macOS, and Windows.
