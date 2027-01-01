# Prayer-time regression timetables

`prayer-times.csv` records the location, requested civil date, calculation method, Asr convention, and six UTC instants in Unix seconds. The baseline values were captured from the initial TypeScript API using a UTC host.

The implementations allow a one-minute difference from this historical baseline. The fixtures capture calculated times. Mosque timetables can apply additional local conventions.

`preset-timetables.csv` records all 12 named methods for Karachi in winter with Hanafi and London in summer with Shafi. Before consolidating the preset definitions, the TypeScript and C implementations produced identical UTC instants for all 24 rows. Tests compare these regression values exactly. The fixture records previous package behavior, while the independent solar model is covered by `solar-reference.csv`.

`instant-dates.csv` records a location, an ISO UTC instant, and its expected civil date. These cases cover the local date differing from the UTC date, an exact midnight boundary, a fractional time-zone offset, and both occurrences of a repeated DST hour. All packages compare the date exactly and verify that the resulting timetable equals an explicit calculation for that date.

`observances.csv` records civil date pairs, morning buffers, and unadjusted solar markers in Unix seconds. The marker values were captured from the JavaScript API with a UTC host. All packages verify Ishraq, Duha, evening Awwabin, and Tahajjud against the solar markers and local prayer timetables. The date pairs cover both DST changes, the International Date Line, and a year boundary.

`solar-reference.csv` contains sunrise, solar transit, and sunset from [Astronomy Engine 2.1.19](https://github.com/cosinekitty/astronomy/tree/v2.1.19/source/js), rounded to the nearest Unix second. The values came from the astronomy entry point’s `sunTimes` for each location and local date rather than the prayer calculation engine. The precision tests check all three events against this separate model within 60 seconds. The reference uses the coordinates in the file and a standard horizon at sea level. The tolerance is for this dataset and model, since observed sunrise and sunset also depend on terrain and atmospheric conditions.

`calendar-ranges.csv` records inclusive date ranges and expected counts. Tests check that the range contains the same timetables as separate one-day calculations, covering a full leap month, both DST transitions, a year boundary, and a one-day range.
