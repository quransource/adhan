# Agent workflow and change map

This guide helps an agent decide where to make a change and which checks to run. [AGENTS.md](../AGENTS.md) contains repository-wide requirements; [development.md](development.md) contains complete commands and prerequisites. Existing tests and public declarations are the source of truth for exact signatures. Do not assume two wrappers expose identical names or types.

## Route a change

| Change | Inspect and update | Verification starting point |
| --- | --- | --- |
| JavaScript API or types | `javascript/src/`, exports in `javascript/package.json`, runtime and type tests, package guide | `npm --prefix javascript test`; test the npm archive in a fresh consumer for export or packaging changes |
| Swift API | Root `Package.swift`, `swift/Sources/`, `swift/Tests/`, Swift guide | `swift test` |
| Java behavior | `jvm/java/`; inspect the Kotlin façade and its tests for affected behavior | `./jvm/gradlew -p jvm :java:test :kotlin:test` |
| Kotlin convenience API | `jvm/kotlin/`; calculation and validation belong in Java | `./jvm/gradlew -p jvm :java:test :kotlin:test` |
| Rust API | `rust/src/`, `rust/tests/`, `rust/Cargo.toml`, Rust guide | `cargo test --locked --manifest-path rust/Cargo.toml`, plus Rust format and clippy checks in [development.md](development.md#rust) |
| Prayer equations, rounding, horizon, or polar fallback | `rust/engine/`, the TypeScript and Java solvers, shared fixtures, and affected Swift, Rust, C and binding adapters | Run the affected package suites and shared fixture checks. Compare absolute instants across the independent implementations. |
| Native C ABI | `c/include/quransource_adhan.h`, `c/src/`, C++ and Objective-C headers, Python, PHP, and .NET bindings, package guides | Native CMake suite and affected binding suites; regenerate PHP FFI declarations; run installed CMake consumer tests for packaging changes |
| Date or time-zone handling | Date resolution in every affected implementation and shared date/lookup fixtures | Run affected suites, `python3 tools/testing/check_fixtures.py`, and boundary cases for local versus UTC dates and DST or the Date Line when relevant |
| Astronomy | The affected adapter and shared five-operation contract; check Sun/Moon event absence, observer settings, and time-zone handling | Run affected astronomy suites and shared references. Preserve vendored sources and license notices. |
| Named calculation method | `tools/calculation-presets.json`, generated preset tables, preset fixtures and package documentation | Run the generator and `python3 tools/generate_presets.py --check`; run affected preset suites against recorded UTC instants |
| Documentation or examples | The relevant package README, [API reference](api.md), [input and output types](data-contracts.md), and [prayer examples](prayer-examples.md) | Check local links, signatures and examples against public declarations; execute examples where the relevant toolchain is available. Report what was not executed. |
| Packaging or installation | Package manifest, declared exports, installation instructions and CI consumer | Build and exercise a fresh installed consumer using [development.md](development.md); do not rely only on imports from the checkout |

The root `composer.json` is the Packagist entry point and `php/composer.json` supports the extracted PHP archive and path installs. Keep their package name, description, type, license, and requirements aligned; their autoload paths differ because their roots differ. The PHP CI job checks both manifests and tests each installed package.

Packagist displays the root README. Its first section is generated from `php/README.md`; after editing the PHP guide, run `python3 tools/sync_php_readme.py` and verify with `python3 tools/sync_php_readme.py --check`.

A change to a shared engine or the C ABI can affect several languages even if only one source file changes. Kotlin delegates calculations to Java; C++, Objective-C, Python, PHP and .NET wrap the C ABI; C, Rust and Swift use the shared C solar solver. TypeScript and Java maintain independent calculation implementations. See [architecture.md](architecture.md) for the full dependency map.

## Generated files and fixtures

- Edit `tools/calculation-presets.json` for named presets, then run `python3 tools/generate_presets.py`. It generates `rust/engine/presets.inc`, `javascript/src/method-presets.ts`, and `jvm/java/src/main/java/com/quransource/adhan/MethodPreset.java`. Check with `python3 tools/generate_presets.py --check`.
- When the public C header changes, run `php php/tools/generate-ffi.php` and check with `php php/tools/generate-ffi.php --check`. Review `php/src/adhan.ffi.h` with the header change and update affected bindings.
- `c/src/time_zone/data.inc` is generated from IANA tzdata. Follow [the time-zone generator guide](../c/tools/README.md), including recording the data version; do not edit the generated table by hand.
- Shared regression inputs and expectations live in [test-fixtures/](../test-fixtures/README.md). Preserve their provenance. Before changing an expected result, compare it with the independent reference or documented source, and explain the reason. Validate fixture structure with `python3 tools/testing/check_fixtures.py`.
- Build outputs and dependency directories are generally ignored, including `artifacts/`, `.build/`, `javascript/dist/`, `jvm/*/build/`, `rust/target/`, and language dependency directories. Do not treat them as source or commit them as part of a code change.

## Review and handoff

Before finishing, inspect the diff for unintended edits and run `git diff --check`. Summarize user-visible behavior, relevant implementation boundaries, and validation. State any failing or unrun checks and why, particularly when a change affects a platform unavailable in the current environment. Keep pre-existing user changes intact.
