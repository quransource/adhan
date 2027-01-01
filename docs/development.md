# Build and test the packages

Run commands from the repository root unless a step names another directory. To install a package in your own app, use the [installation guide](../README.md#install-a-package).

## Source and build locations

| Location | Purpose |
| --- | --- |
| Each language’s package directory | Public API, build manifest, package guide, and tests |
| Root `Package.swift` and `swift/` | SwiftPM entry point and Swift sources |
| `jvm/` | One Gradle wrapper and build for Java and Kotlin/JVM |
| `rust/engine/` and `c/` | Shared solar and astronomy implementation, and the public C ABI |
| `test-fixtures/` | Cross-language CSV cases and their provenance |
| `tools/` and `tools/testing/` | Generated presets and checks shared by package suites |
| `c/tests/installed/` · `dotnet/tests/installed/` | Consumer projects that run existing suites against staged CMake and NuGet packages |
| `artifacts/` | Local build trees, install prefixes, and packages created by the commands below |

Toolchains also write their usual ignored outputs, such as `.build/`, `javascript/dist/`, `jvm/*/build/`, `rust/target/`, and .NET `bin/` and `obj/` directories.

## JavaScript and TypeScript

Use Node.js 22 or later.

```sh
npm --prefix javascript ci
npm --prefix javascript test
```

The suite builds the JavaScript and declarations, runs runtime tests, and checks TypeScript consumers using NodeNext and Bundler resolution. CI also installs the npm archive in a separate project and exercises both package entry points. [Package guide](../javascript/README.md)

## Swift

Use Swift 6 or later.

```sh
swift test
swift run --package-path swift/consumer-test --scratch-path "$PWD/.build/consumer-test"
```

Run from the checkout root containing `Package.swift`. The second command builds a separate SwiftPM consumer against the package product. [Package guide](../swift/README.md)

## Java and Kotlin/JVM

Use JDK 17. The Gradle wrapper runs both packages.

```sh
./jvm/gradlew -p jvm :java:test :kotlin:test
```

On Windows, use `jvm\gradlew.bat -p jvm :java:test :kotlin:test`. [Java guide](../jvm/java/README.md) · [Kotlin/JVM guide](../jvm/kotlin/README.md)

## Rust

Use Rust 1.88 or later and a C compiler.

```sh
cargo test --locked --manifest-path rust/Cargo.toml
cargo fmt --manifest-path rust/Cargo.toml -- --check
cargo clippy --locked --manifest-path rust/Cargo.toml --all-targets -- -D warnings
```

To verify the crate can build from its packaged sources, run `cargo package --locked --manifest-path rust/Cargo.toml`. [Package guide](../rust/README.md)

## C, C++, and Objective-C

Use CMake 3.22+, a C11 compiler, and a C++20 compiler for the C++ suite. Objective-C requires an Apple SDK and is enabled by default on macOS.

```sh
cmake -S c -B artifacts/build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build artifacts/build/native --config Release
ctest --test-dir artifacts/build/native -C Release --output-on-failure --no-tests=error
```

Stage that build and run the same suites through the installed `find_package` targets.

```sh
cmake --install artifacts/build/native --config Release --prefix "$PWD/artifacts/install/native"
cmake -S c/tests/installed -B artifacts/build/installed -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$PWD/artifacts/install/native"
cmake --build artifacts/build/installed --config Release
ctest --test-dir artifacts/build/installed -C Release --output-on-failure --no-tests=error
```

Use `-DQSA_BUILD_CPP=OFF -DQSA_BUILD_OBJC=OFF` for C-only builds. For a C-only installation, pass `-DQSA_TEST_CPP=OFF -DQSA_TEST_OBJC=OFF` to the installed test project as well. [C guide](../c/README.md) · [C++ guide](../cpp/README.md) · [Objective-C guide](../objective-c/README.md)

## Python

Use Python 3.10+, CMake 3.22+, and a C11 compiler. Activate a virtual environment before installing the wheel.

```sh
python -m pip wheel --no-deps ./python --wheel-dir artifacts/python
python -m pip install artifacts/python/quransource_adhan-*.whl
python -m unittest discover -s python/tests
```

In PowerShell, pass the wheel’s full filename if the wildcard is passed through to pip. [Package guide](../python/README.md)

## PHP

Use 64-bit PHP 8.2+, FFI, Composer 2, CMake 3.22+, and a C11 compiler. Build the native library and set `QURANSOURCE_ADHAN_LIBRARY` to its absolute path using the [PHP installation instructions](../php/README.md#install).

```sh
composer --working-dir=php install
composer --working-dir=php test
composer validate --strict
php php/tools/generate-ffi.php --check
```

CI installs both the `php/` archive package and the repository-root Composer package into separate projects, and runs the same suite through each project’s autoloader.

## .NET

Use the .NET 8 SDK or later, CMake 3.22+, and a C11 compiler. The build invokes CMake.

```sh
dotnet run --configuration Release --project dotnet/tests/QuranSource.Adhan.Tests
dotnet pack dotnet/src/QuranSource.Adhan --configuration Release --output artifacts/nuget
```

The NuGet package contains a native library for the build platform. Run the installed-package suite with the version in the filename produced by `dotnet pack`.

```sh
dotnet run --configuration Release --project dotnet/tests/installed/QuranSource.Adhan.InstalledTests.csproj \
  -p:AdhanPackageVersion=0.1.0 "-p:RestoreSources=$PWD/artifacts/nuget"
```

[Package guide](../dotnet/README.md)

## Shared verification

```sh
python3 tools/testing/check_fixtures.py
python3 tools/generate_presets.py --check
```

Run a package’s suite after changing its API or bindings. For a change to a shared calculation, run the affected language suites and record an absolute-time regression in [the shared fixtures](../test-fixtures/README.md). Include the source of new expected values. A reference-data change needs an explanation for any changed expected output.

| Coverage | How the suites exercise it |
| --- | --- |
| Presets, date handling, and solar precision | Historical timetables, exact preset regressions, and independent solar reference cases |
| Prayer lookup | All packages check one millisecond before, at, and after each timetable event |
| Astronomy | All packages check all four lunar quarters, including a pre-epoch search and year rollover, plus package-level Sun and Moon checks |
| Voluntary windows | Shared Karachi, DST, Date Line, and year-boundary cases check sunrise and night-window calculations |
| Packaging | A fresh consumer compiles or calls public APIs using installed artifacts |

The [test workflow](../.github/workflows/test.yml) runs the language suites, checks generated sources, exercises installed npm, Composer, Python, NuGet, and CMake packages, and runs the C library under address and undefined-behavior sanitizers on Linux. It runs for pull requests and manual requests. Pushes to `main` run the same workflow once through the coordinated release, provided release automation is enabled. Jobs are queued by platform: at most one Linux, one macOS, and one Windows job run at a time across the repository's workflows. This reduces simultaneous runner use but makes releases take longer. GitHub Actions artifacts are retained for seven days; published GitHub release assets remain available separately.
