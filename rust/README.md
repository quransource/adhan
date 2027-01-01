# QuranSource Adhan for Rust

Requires Rust 1.88 or later and a C compiler to build the bundled solar solver. Add the `quransource-adhan` crate as a path dependency pointing to this directory. Run `cargo test --locked` from this directory in a repository checkout.

```rust
use quransource_adhan::{prayer_times, Madhab, Method};

let times = prayer_times(
    24.8607, 67.0011, "2027-01-01", "Asia/Karachi", Method::Karachi, Madhab::Hanafi,
).expect("Karachi has a complete timetable");
println!("{}", times.fajr);
```

Named calculations take an explicit `Madhab`. Use `Madhab::Shafi` for Shafi. `Madhab::default()` and custom calculation parameters default to Hanafi.

The result contains six `chrono::DateTime<Utc>` values. Convert them through the prayer location’s time zone for display. A failed calculation returns a typed `PrayerTimeError`.

Use `prayer_times_at` with a `chrono::DateTime<Utc>` to get a `DatedPrayerTimes` containing the location’s `NaiveDate` and timetable. Use `prayer_times_at_with_parameters` to supply editable settings.

The `Method` enum includes 12 presets. Use `method.parameters(madhab)` to edit angles, twilight rules, adjustments, rounding, or polar fallback settings, then call `prayer_times_with_parameters`.

Use `qibla_direction` for the true-north bearing and `sunnah_times(&today, &following_day)` to divide the night. A timetable provides `current_prayer(instant)` and `next_prayer(instant)`, returning `Option<PrayerEvent>`.

Use `prayer_calendar(latitude, longitude, start_date, end_date, zone, method, madhab)` for an inclusive range of local dates. Use `prayer_calendar_with_parameters` for editable settings.

Use `solar_markers` for unadjusted sunrise, solar noon, and sunset. Use `prayer_observances` or `prayer_observances_with_parameters` for Ishraq, Duha, evening Awwabin, and Tahajjud. Pass `PrayerObservanceOptions::default()` for the standard morning buffers.

## Astronomy and calculation settings

Use `quransource_adhan::astronomy` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
