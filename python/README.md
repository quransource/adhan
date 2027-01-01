# QuranSource Adhan for Python

Build a wheel from the repository checkout with Python 3.10+, CMake 3.22+, and a C11 compiler.

```sh
python -m pip wheel --no-deps ./python --wheel-dir ./python/dist
python -m pip install ./python/dist/quransource_adhan-*.whl
```

The wheel includes the native library for the operating system and architecture used to build it. The installed package has no third-party Python runtime dependencies.

```python
from datetime import date, datetime, timezone
from quransource_adhan import Calculator, Method, Madhab

adhan = Calculator(24.8607, 67.0011, "Asia/Karachi", Method.KARACHI, Madhab.HANAFI)
times = adhan.prayer_times(date(2027, 1, 1))
today = adhan.prayer_times_at(datetime.now(timezone.utc))
windows = adhan.prayer_observances(today.date)
print(times.fajr, windows.ishraq)
```

The calculator defaults to Hanafi. Pass `madhab=Madhab.SHAFI` to select Shafi.

Timetable values are timezone-aware UTC `datetime` instances. Date inputs accept `date` values or `YYYY-MM-DD` strings. The calculator also provides inclusive calendar ranges, unadjusted solar times, and Qibla bearing. The `current_prayer`, `next_prayer`, and `sunnah_times` functions work with existing timetables. Calculation failures raise `CalculationError` with a typed `status`.

Run tests after installing the wheel with `python -m unittest discover -s python/tests` from the repository root.

## Astronomy and calculation settings

Use `quransource_adhan.astronomy` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
