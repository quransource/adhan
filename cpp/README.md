# QuranSource Adhan for C++

The C++20 header wraps the [C library](../c/README.md) using typed enums, `std::chrono` instants and dates, and standard containers. Build the native distribution with the instructions in the C guide. Consumers can use `find_package(QuranSourceAdhan CONFIG REQUIRED COMPONENTS cpp)` and link `QuranSourceAdhan::cpp`.

```cpp
#include <quransource_adhan.hpp>
#include <iostream>

int main() {
    using namespace quransource::adhan;
    calculator app(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::hanafi);
    const auto times = app.prayer_times("2027-01-01");
    std::cout << times.fajr.time_since_epoch().count() << '\n';
}
```

The calculator defaults to Hanafi. Pass `madhab::shafi` to select Shafi.

The calculator supports date- and instant-based timetables, inclusive calendar ranges, solar markers, voluntary prayer windows, and Qibla bearing. Pass existing timetables to `current_prayer`, `next_prayer`, and `sunnah_times`. Failures throw `calculation_error`. Absent events and windows use `std::optional`.

## Astronomy and calculation settings

Use `quransource_astronomy.hpp` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
