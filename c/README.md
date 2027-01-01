# QuranSource Adhan for C

This library implements the prayer API in C11 and exposes a versioned C ABI. Build with CMake 3.22+ and a C11 compiler on the target platform. The C target compiles the shared solar solver directly from C source.

The distribution embeds [IANA tzdb 2025b](https://data.iana.org/time-zones/releases/tzdata2025b.tar.gz) for civil-date lookup, daylight-saving transitions, and IANA aliases. The bindings use the same bundled data on each platform. [Time-zone data maintenance](tools/README.md)

```sh
cmake -S c -B c/build -DCMAKE_BUILD_TYPE=Release
cmake --build c/build --config Release
ctest --test-dir c/build -C Release --output-on-failure
cmake --install c/build --config Release --prefix /path/to/install
```

The CMake build includes C++ by default and includes Objective-C on macOS. Set `QSA_BUILD_CPP=OFF` and `QSA_BUILD_OBJC=OFF` to build only C. Consumers can use `find_package(QuranSourceAdhan CONFIG REQUIRED COMPONENTS c)` and link `QuranSourceAdhan::c`. Set `CMAKE_PREFIX_PATH` to the installation prefix.

```c
#include <quransource_adhan.h>
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    qsa_location karachi = {24.8607, 67.0011, "Asia/Karachi", QSA_KARACHI, QSA_HANAFI};
    qsa_timetable times;
    qsa_status status = qsa_prayer_times(karachi, "2027-01-01", &times);
    if (status != QSA_OK) {
        fprintf(stderr, "%s\n", qsa_status_message(status));
        return 1;
    }
    printf("Fajr: %" PRId64 "\n", times.fajr);
    return 0;
}
```

Set `qsa_location.madhab` explicitly to `QSA_HANAFI` or `QSA_SHAFI`.

All instant fields are signed Unix milliseconds in UTC. Pass IANA zone names and Gregorian ISO dates as NUL-terminated UTF-8 strings. The caller owns all output storage. Calendar calls support a size query before allocating an output buffer. The header documents status values and pointer contracts.

Use the native library for your executable's platform and architecture. On Windows, place the DLL beside the executable or make it available on the loader path.

## Astronomy and calculation settings

Use `quransource_adhan.h` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
