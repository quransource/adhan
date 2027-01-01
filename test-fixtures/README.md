# Prayer-time regression timetables

`prayer-times.csv` records the location, requested civil date, calculation method, Asr convention, and six UTC instants in Unix seconds. The baseline values were captured from the initial TypeScript API using a UTC host.

The implementations allow a one-minute difference from this historical baseline. The fixtures capture calculated times. Mosque timetables can apply additional local conventions.

`preset-timetables.csv` records all 12 named methods for Karachi in winter with Hanafi and London in summer with Shafi. Tests compare the UTC instants exactly, including Dubai’s one-minute Asr offset and the Moonsighting Committee rule south of 55° at Cape Horn.

`horizon-elevation.csv` records seven UTC events per case. The cases use Hanafi, half-night limits, unresolved polar fallback, and the preset’s rounding. The Karachi cases isolate east-only and west-only heights, fixed-interval Isha, and angle-based Maghrib. The Tonga case uses `Pacific/Tongatapu` (UTC+13 on the fixture date).

`instant-dates.csv` records a location, an ISO UTC instant, and its expected civil date. These cases cover the local date differing from the UTC date, an exact midnight boundary, a fractional time-zone offset, and both occurrences of a repeated DST hour. All packages compare the date exactly and verify that the resulting timetable equals an explicit calculation for that date.

`observances.csv` covers sunrise, solar noon, sunset, Ishraq, Duha (Chasht), evening Awwabin, Tahajjud, and preferred Tahajjud in every package. Solar markers are UTC seconds. The seasonal rows use the independent values from `solar-reference.csv`. The original date-transition rows and Karachi buffer cases use minute-rounded regression values. The rows include both DST transitions, the International Date Line, fractional-hour time zones, a year boundary, and zero, touching, and overlapping Duha buffers. In the London summer case, Isha coincides with the following Fajr, so the late-night windows are absent.

`solar-reference.csv` contains sunrise, solar transit, and sunset from [Astronomy Engine 2.1.19](https://github.com/cosinekitty/astronomy/tree/v2.1.19/source/js), rounded to the nearest Unix second. The values came from the astronomy entry point’s `sunTimes` for each location and local date rather than the prayer calculation engine. The precision tests check all three events against this separate model within 60 seconds. The reference uses the coordinates in the file and a standard horizon at sea level. The tolerance is for this dataset and model, since observed sunrise and sunset also depend on terrain and atmospheric conditions.

`calendar-ranges.csv` records inclusive date ranges and expected counts. Tests check that the range contains the same timetables as separate one-day calculations, covering a full leap month, both DST transitions, a year boundary, and a one-day range.

`prayer-lookups.csv` uses the Karachi timetable for `2027-01-01` with Hanafi. Apply `offsetMillis` to the named `anchor`. The expected `current` and `next` names cover one millisecond before, exactly at, and one millisecond after every timetable event. The out-of-day rows check that lookup stays within the supplied timetable. Every language suite verifies both the matched prayer and its instant, and uses `none` for an absent match.

`moon-quarters.csv` records reference searches from [Astronomy Engine 2.1.19](https://github.com/cosinekitty/astronomy/releases/tag/v2.1.19) using `SearchMoonQuarter`. The inputs and results are Unix milliseconds. The cases include all four phases, a date before the Unix epoch, a leap day, and a year boundary. Every suite checks the phase and a result later than the search instant, with two seconds of tolerance for the reported time.

Run `python3 tools/testing/check_fixtures.py` from the repository root to check CSV headers, case IDs, and lookup and quarter coverage.
