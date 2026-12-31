# QuranSource Adhan for C

The C11 header defines a versioned ABI over the Rust calculation core. Build from the repository checkout with Rust 1.88+ and CMake 3.22+. Build on the target platform.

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
