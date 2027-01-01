#include "fixtures.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

static void check_reference(const char *path) {
    FILE *fixture = open_fixture(path, "solar-reference.csv");
    char line[512], name[100], zone[100], date[11];
    CHECK(fgets(line, sizeof line, fixture) != NULL);
    unsigned count = 0;
    while (fgets(line, sizeof line, fixture)) {
        double latitude, longitude;
        long long rise, noon, set;
        CHECK(sscanf(line, "%99[^,],%lf,%lf,%99[^,],%10[^,],%lld,%lld,%lld",
            name, &latitude, &longitude, zone, date, &rise, &noon, &set) == 8);
        const qsa_location location = {latitude, longitude, zone, QSA_KARACHI, QSA_HANAFI};
        qsa_solar_times solar;
        CHECK(qsa_solar_markers(location, date, &solar) == QSA_OK);
        CHECK(llabs(solar.sunrise - rise * 1000) <= 60000);
        CHECK(llabs(solar.solar_noon - noon * 1000) <= 60000);
        CHECK(llabs(solar.sunset - set * 1000) <= 60000);
        count++;
    }
    CHECK(!ferror(fixture) && count == 48);
    CHECK(fclose(fixture) == 0);
}

static void check_timetables(const char *directory, const char *file, int64_t tolerance, unsigned rows) {
    FILE *fixture = open_csv(directory, file);
    timetable_fixture row;
    unsigned count = 0;
    while (read_timetable(fixture, &row)) {
        const qsa_location location = {row.latitude, row.longitude, row.zone, row.method, row.madhab};
        qsa_timetable times, editable;
        qsa_parameters settings;
        require_fixture(qsa_prayer_times(location, row.date, &times) == QSA_OK, row.name);
        require_fixture(qsa_parameters_for_method(row.method, row.madhab, &settings) == QSA_OK, row.name);
        require_fixture(qsa_prayer_times_with_parameters(location, row.date, &settings, &editable) == QSA_OK, row.name);
        const int64_t actual[] = {times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha};
        const int64_t from_settings[] = {editable.fajr, editable.sunrise, editable.dhuhr,
            editable.asr, editable.maghrib, editable.isha};
        for (size_t i = 0; i < 6; ++i) require_fixture(actual[i] == from_settings[i], row.name);
        check_timetable_reference(&row, actual, tolerance);
        ++count;
    }
    CHECK(!ferror(fixture) && count >= rows);
    CHECK(fclose(fixture) == 0);
}

static void check_horizon(const char *directory) {
    FILE *fixture = open_fixture(directory, "horizon-elevation.csv");
    char line[512], name[100], zone[100], date[11], method[100];
    CHECK(fgets(line, sizeof line, fixture));
    unsigned count = 0;
    while (fgets(line, sizeof line, fixture)) {
        double latitude, longitude;
        qsa_horizon_elevation elevation;
        long long expected[7];
        CHECK(sscanf(line, "%99[^,],%lf,%lf,%10[^,],%99[^,],%99[^,],%lf,%lf,%lld,%lld,%lld,%lld,%lld,%lld,%lld",
            name, &latitude, &longitude, date, zone, method, &elevation.sunrise_meters, &elevation.sunset_meters,
            &expected[0], &expected[1], &expected[2], &expected[3], &expected[4], &expected[5], &expected[6]) == 15);
        int32_t preset = QSA_KARACHI;
        if (strcmp(method, "UmmAlQura") == 0) preset = QSA_UMM_AL_QURA;
        else if (strcmp(method, "Tehran") == 0) preset = QSA_TEHRAN;
        else CHECK(strcmp(method, "Karachi") == 0);
        const qsa_location location = {latitude, longitude, zone, preset, QSA_HANAFI};
        qsa_timetable times;
        qsa_solar_times markers;
        CHECK(qsa_prayer_times_with_elevation(location, date, NULL, elevation, &times) == QSA_OK);
        CHECK(qsa_solar_markers_with_elevation(location, date, elevation, &markers) == QSA_OK);
        const int64_t actual[] = {times.fajr, times.sunrise, times.dhuhr, times.asr, markers.sunset, times.maghrib, times.isha};
        for (size_t i = 0; i < 7; ++i) {
            if (actual[i] != expected[i] * 1000) {
                fprintf(stderr, "%s: mismatched horizon fixture event %zu\n", name, i);
                exit(1);
            }
        }
        qsa_dated_timetable entry;
        CHECK(qsa_prayer_times_at_with_elevation(location, times.dhuhr, NULL, elevation, &entry) == QSA_OK);
        CHECK(entry.times.sunrise == times.sunrise);
        size_t required;
        CHECK(qsa_prayer_calendar_with_elevation(location, date, date, NULL, elevation, &entry, 1, &required) == QSA_OK);
        CHECK(required == 1 && entry.times.maghrib == times.maghrib);
        qsa_observances observances;
        CHECK(qsa_prayer_observances_with_elevation(location, date, NULL, elevation, 20, 10, &observances) == QSA_OK);
        CHECK(observances.solar.sunrise == markers.sunrise && observances.solar.sunset == markers.sunset);
        ++count;
    }
    CHECK(!ferror(fixture) && count == 4);
    CHECK(fclose(fixture) == 0);

    qsa_timetable times;
    const qsa_location polar = {69.6492, 18.9553, "Europe/Oslo", QSA_KARACHI, QSA_HANAFI};
    CHECK(qsa_prayer_times_with_elevation(polar, "2026-06-21", NULL,
        (qsa_horizon_elevation){NAN, 0}, &times) == QSA_INVALID_ARGUMENT);
    qsa_parameters parameters;
    CHECK(qsa_parameters_for_method(QSA_KARACHI, QSA_HANAFI, &parameters) == QSA_OK);
    parameters.polar = QSA_NEAREST_LATITUDE;
    CHECK(qsa_prayer_times_with_parameters(polar, "2026-06-21", &parameters, &times) == QSA_OK);
    parameters.adjustments.fajr = (double)(times.sunrise - times.fajr) / 60000 - 5;
    CHECK(qsa_prayer_times_with_parameters(polar, "2026-06-21", &parameters, &times) == QSA_OK);
    CHECK(times.sunrise - times.fajr == 300000);
    parameters.adjustments.fajr += 0.5;
    CHECK(qsa_prayer_times_with_parameters(polar, "2026-06-21", &parameters, &times) == QSA_UNAVAILABLE);
}

static void check_date_at(qsa_location location, int64_t instant, qsa_date expected) {
    qsa_dated_timetable entry;
    CHECK(qsa_prayer_times_at(location, instant, &entry) == QSA_OK);
    CHECK(entry.date.year == expected.year && entry.date.month == expected.month && entry.date.day == expected.day);
}

static void check_time_zones(void) {
    qsa_location new_york = {40.7128, -74.006, "America/New_York", QSA_KARACHI, QSA_HANAFI};
    /* The two occurrences of 01:30 at the end of daylight saving time. */
    check_date_at(new_york, INT64_C(1793511000000), (qsa_date){2026, 11, 1});
    check_date_at(new_york, INT64_C(1793514600000), (qsa_date){2026, 11, 1});
    /* Year 2100 uses the recurring rule beyond the explicit transition table. */
    check_date_at(new_york, INT64_C(4118183999000), (qsa_date){2100, 7, 1});
    check_date_at(new_york, INT64_C(4118184900000), (qsa_date){2100, 7, 2});
    check_date_at(new_york, INT64_C(4102546500000), (qsa_date){2100, 1, 1});
    new_york.time_zone = "US/Eastern";
    check_date_at(new_york, INT64_C(4118184900000), (qsa_date){2100, 7, 2});

    const qsa_location kathmandu = {27.7172, 85.324, "Asia/Kathmandu", QSA_KARACHI, QSA_HANAFI};
    check_date_at(kathmandu, INT64_C(1798827299000), (qsa_date){2027, 1, 1});
    check_date_at(kathmandu, INT64_C(1798827300000), (qsa_date){2027, 1, 2});
    check_date_at(kathmandu, -INT64_C(2208922877000), (qsa_date){1900, 1, 1});
    check_date_at(kathmandu, -INT64_C(2208922876000), (qsa_date){1900, 1, 2});

    const qsa_location apia = {-13.8333, -171.75, "Pacific/Apia", QSA_KARACHI, QSA_HANAFI};
    check_date_at(apia, INT64_C(1325239199000), (qsa_date){2011, 12, 29});
    check_date_at(apia, INT64_C(1325239200000), (qsa_date){2011, 12, 31});
    qsa_dated_timetable entries[3] = {0};
    size_t required = 42;
    CHECK(qsa_prayer_calendar(apia, "2011-12-29", "2011-12-31", entries, 3, &required) == QSA_INVALID_DATE);
    CHECK(required == 42 && entries[0].date.year == 0 && entries[2].date.year == 0);

    qsa_timetable following;
    qsa_observances night;
    CHECK(qsa_prayer_observances(apia, "2011-12-29", 20, 10, &night) == QSA_OK);
    CHECK(qsa_prayer_times(apia, "2011-12-31", &following) == QSA_OK);
    CHECK(night.following_fajr == following.fajr);

    const qsa_location polar = {69.6492, 18.9553, "Europe/Oslo", QSA_KARACHI, QSA_SHAFI};
    qsa_solar_times solar;
    CHECK(qsa_solar_markers(polar, "2026-05-17", &solar) == QSA_OK);
    CHECK(qsa_prayer_times(polar, "2026-05-17", &following) == QSA_OK && following.maghrib == solar.sunset);
    CHECK(qsa_prayer_times(polar, "2026-05-18", &following) == QSA_UNAVAILABLE);
    CHECK(qsa_prayer_times(polar, "2026-06-21", &following) == QSA_UNAVAILABLE);
}

static void check_invalid_inputs(void) {
    qsa_location location = {0, 0, "Etc/UTC", QSA_KARACHI, QSA_SHAFI};
    qsa_timetable times;
    CHECK(qsa_prayer_times(location, "0100-01-01", &times) == QSA_OK);
    CHECK(qsa_prayer_times(location, "9999-12-31", &times) == QSA_OK);
    CHECK(qsa_prayer_times(location, "0099-12-31", &times) == QSA_INVALID_DATE);
    CHECK(qsa_prayer_times(location, "2100-02-29", &times) == QSA_INVALID_DATE);
    CHECK(qsa_prayer_times(location, "2000-02-29", &times) == QSA_OK);
    CHECK(qsa_prayer_times(location, "2027-01-01T00:00", &times) == QSA_INVALID_DATE);
    CHECK(qsa_prayer_times(location, "2027-01-", &times) == QSA_INVALID_DATE);
    CHECK(qsa_prayer_times(location, "", &times) == QSA_INVALID_DATE);
    CHECK(qsa_prayer_times(location, NULL, &times) == QSA_INVALID_ARGUMENT);
    location.time_zone = "Bad/Zone";
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_INVALID_TIME_ZONE);
    location.time_zone = "\xf0\x80";
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_INVALID_ARGUMENT);
    location.time_zone = NULL;
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_INVALID_ARGUMENT);

    const qsa_location invalid = {0, 0, NULL, 999, 999};
    size_t count = 0;
    CHECK(qsa_prayer_calendar(invalid, "2028-02-28", "2028-03-01", NULL, 0, &count) == QSA_OK);
    CHECK(count == 3);
    CHECK(qsa_prayer_calendar(invalid, "2028-02-28", "2028-03-01", NULL, 1, &count) == QSA_INVALID_ARGUMENT);
    qsa_prayer_event event = {.time = 42, .prayer = 42};
    const qsa_timetable unordered = {0};
    CHECK(qsa_prayer_lookup(&unordered, 0, QSA_NEXT_PRAYER, &event) == QSA_INVALID_ARGUMENT);
    CHECK(event.time == 42 && event.prayer == 42);
    CHECK(strcmp(qsa_status_message(QSA_UNAVAILABLE), "prayer times unavailable") == 0);
}

static void check_astronomy(void) {
    const qsa_observer karachi = {24.8607, 67.0011, 0};
    const int64_t at = INT64_C(1798804800000);
    qsa_sun_times_result sun;
    CHECK(qsa_sun_times(karachi, "2027-01-01", "Asia/Karachi", &sun) == QSA_OK);
    CHECK(sun.astronomical_dawn.available && sun.sunrise.available && sun.sunset.available);
    CHECK(llabs(sun.sunrise.time - INT64_C(1798769796439)) < 2000);
    CHECK(sun.astronomical_dawn.time < sun.nautical_dawn.time && sun.solar_noon.time < sun.sunset.time);
    CHECK(sun.civil_dusk.time < sun.nautical_dusk.time && sun.nautical_dusk.time < sun.astronomical_dusk.time);
    const qsa_observer polar = {78.22, 15.64, 0};
    CHECK(qsa_sun_times(polar, "2027-06-21", "Arctic/Longyearbyen", &sun) == QSA_OK);
    CHECK(!sun.sunrise.available && sun.solar_noon.available);
    CHECK(qsa_sun_times(karachi, "2011-12-30", "Pacific/Apia", &sun) == QSA_INVALID_DATE);

    qsa_moon_times_result moon;
    CHECK(qsa_moon_times(karachi, "2027-01-01", "Asia/Karachi", &moon) == QSA_OK);
    CHECK(moon.moonrise.available && moon.moonset.available);
    CHECK(llabs(moon.moonrise.time - INT64_C(1798749211813)) < 2000);
    qsa_sky_position_result position;
    CHECK(qsa_sky_position(QSA_MOON, at, karachi, &position) == QSA_OK);
    CHECK(fabs(position.altitude_degrees + 52.83878) < 0.03 && fabs(position.azimuth_degrees - 275.48925) < 0.03);
    CHECK(qsa_sky_position(99, at, karachi, &position) == QSA_INVALID_ARGUMENT);
    CHECK(qsa_sky_position(QSA_SUN, at, (qsa_observer){0, 0, NAN}, &position) == QSA_INVALID_ARGUMENT);
    qsa_moon_phase_result phase;
    CHECK(qsa_moon_phase(at, &phase) == QSA_OK);
    CHECK(fabs(phase.angle_degrees - 290.07042) < 0.03 && fabs(phase.illuminated_fraction - 0.33021) < 0.001);
    qsa_moon_quarter quarter;
    CHECK(qsa_next_moon_quarter(at, &quarter) == QSA_OK);
    CHECK(quarter.phase == QSA_NEW_MOON && llabs(quarter.time - INT64_C(1799353505910)) < 2000);
    CHECK(qsa_next_moon_quarter(INT64_MAX, &quarter) == QSA_INVALID_DATE);
}

static void check_parameters(void) {
    const qsa_location location = {24.8607, 67.0011, "Asia/Karachi", QSA_KARACHI, QSA_HANAFI};
    qsa_parameters parameters;
    CHECK(qsa_parameters_for_method(QSA_KARACHI, QSA_HANAFI, &parameters) == QSA_OK);
    qsa_timetable baseline, adjusted;
    CHECK(qsa_prayer_times(location, "2027-01-01", &baseline) == QSA_OK);
    int64_t named;
    CHECK(qsa_time_for_prayer(&baseline, QSA_SUNRISE, &named) == QSA_OK && named == baseline.sunrise);
    CHECK(qsa_time_for_prayer(&baseline, 999, &named) == QSA_INVALID_ARGUMENT);
    int32_t rule;
    CHECK(qsa_recommended_high_latitude_rule(-60, &rule) == QSA_OK && rule == QSA_SEVENTH_OF_NIGHT);
    qsa_night_portions_result portions;
    parameters.high_latitude = QSA_TWILIGHT_ANGLE;
    CHECK(qsa_night_portions(&parameters, &portions) == QSA_OK && fabs(portions.fajr - 0.3) < 1e-12);
    parameters.high_latitude = QSA_MIDDLE_OF_NIGHT;
    parameters.adjustments.fajr = 3;
    CHECK(qsa_prayer_times_with_parameters(location, "2027-01-01", &parameters, &adjusted) == QSA_OK);
    CHECK(adjusted.fajr - baseline.fajr == 180000 && adjusted.asr == baseline.asr);
    qsa_dated_timetable dated;
    CHECK(qsa_prayer_times_at_with_parameters(location, adjusted.dhuhr, &parameters, &dated) == QSA_OK);
    CHECK(dated.times.fajr == adjusted.fajr);
    size_t count;
    CHECK(qsa_prayer_calendar_with_parameters(location, "2027-01-01", "2027-01-01", &parameters,
        &dated, 1, &count) == QSA_OK && count == 1 && dated.times.fajr == adjusted.fajr);
    qsa_observances observances;
    CHECK(qsa_prayer_observances_with_parameters(location, "2027-01-01", &parameters, 20, 10, &observances) == QSA_OK);
    CHECK(qsa_prayer_times_with_parameters(location, "2027-01-02", &parameters, &adjusted) == QSA_OK);
    CHECK(observances.following_fajr == adjusted.fajr);
    parameters.rounding = 99;
    CHECK(qsa_prayer_times_with_parameters(location, "2027-01-01", &parameters, &adjusted) == QSA_INVALID_ARGUMENT);
    CHECK(qsa_parameters_for_method(QSA_CUSTOM, QSA_HANAFI, &parameters) == QSA_OK);
    CHECK(parameters.method == QSA_CUSTOM && parameters.adjustments.fajr == 0);
}

static void check_lookup_result(const qsa_timetable *times, int64_t at, int32_t direction,
    int32_t expected, const char *name) {
    qsa_prayer_event event;
    const qsa_status status = qsa_prayer_lookup(times, at, direction, &event);
    if (expected == FIXTURE_NO_PRAYER) {
        require_fixture(status == QSA_NO_PRAYER, name);
    } else {
        int64_t time;
        require_fixture(qsa_time_for_prayer(times, expected, &time) == QSA_OK, name);
        require_fixture(status == QSA_OK && event.prayer == expected && event.time == time, name);
    }
}

static void check_shared_contracts(const char *directory) {
    const qsa_location location = {24.8607, 67.0011, "Asia/Karachi", QSA_KARACHI, QSA_HANAFI};
    qsa_timetable times;
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_OK);
    FILE *lookups = open_csv(directory, "prayer-lookups.csv");
    lookup_fixture lookup;
    while (read_lookup(lookups, &lookup)) {
        int64_t time;
        require_fixture(qsa_time_for_prayer(&times, lookup.anchor, &time) == QSA_OK, lookup.name);
        check_lookup_result(&times, time + lookup.offset, QSA_CURRENT_PRAYER, lookup.current, lookup.name);
        check_lookup_result(&times, time + lookup.offset, QSA_NEXT_PRAYER, lookup.next, lookup.name);
    }
    CHECK(!ferror(lookups));
    CHECK(fclose(lookups) == 0);

    FILE *quarters = open_csv(directory, "moon-quarters.csv");
    quarter_fixture row;
    while (read_quarter(quarters, &row)) {
        qsa_moon_quarter event;
        require_fixture(qsa_next_moon_quarter(row.after, &event) == QSA_OK, row.name);
        require_fixture(event.phase == row.phase && event.time > row.after
            && llabs(event.time - row.time) <= 2000, row.name);
    }
    CHECK(!ferror(quarters));
    CHECK(fclose(quarters) == 0);
}

static void check_shared_observances(const char *directory) {
    FILE *fixture = open_csv(directory, "observances.csv");
    observance_fixture row;
    while (read_observance(fixture, &row)) {
        const qsa_location location = {row.latitude, row.longitude, row.zone, QSA_KARACHI, QSA_HANAFI};
        qsa_observances windows;
        qsa_solar_times solar;
        qsa_timetable times, following;
        require_fixture(qsa_prayer_observances(location, row.date, row.after, row.before, &windows) == QSA_OK, row.name);
        require_fixture(qsa_solar_markers(location, row.date, &solar) == QSA_OK, row.name);
        require_fixture(qsa_prayer_times(location, row.date, &times) == QSA_OK, row.name);
        require_fixture(qsa_prayer_times(location, row.following_date, &following) == QSA_OK, row.name);
        require_fixture(llabs(windows.solar.sunrise - row.sunrise * 1000) <= 60000
            && llabs(windows.solar.solar_noon - row.noon * 1000) <= 60000
            && llabs(windows.solar.sunset - row.sunset * 1000) <= 60000, row.name);
        require_fixture(windows.solar.sunrise == solar.sunrise && windows.solar.solar_noon == solar.solar_noon
            && windows.solar.sunset == solar.sunset, row.name);
        require_fixture(windows.duha.available == row.duha_available, row.name);
        if (row.duha_available) {
            require_fixture(windows.duha.start == solar.sunrise + row.after * INT64_C(60000)
                && windows.duha.end == solar.solar_noon - row.before * INT64_C(60000), row.name);
        }
        const int64_t awwabin_start = times.maghrib > solar.sunset ? times.maghrib : solar.sunset;
        require_fixture(windows.awwabin_after_maghrib.available && windows.awwabin_after_maghrib.start == awwabin_start
            && windows.awwabin_after_maghrib.end == times.isha, row.name);
        require_fixture(windows.following_fajr == following.fajr, row.name);
        const int64_t night = following.fajr - windows.solar.sunset;
        require_fixture(windows.middle_of_the_night == windows.solar.sunset + night / 2
            && windows.last_third_of_the_night == windows.solar.sunset + night * 2 / 3, row.name);
        const int64_t preferred_start = times.isha > windows.last_third_of_the_night
            ? times.isha : windows.last_third_of_the_night;
        require_fixture(windows.tahajjud.available == row.tahajjud_available
            && windows.preferred_tahajjud.available == row.tahajjud_available, row.name);
        if (row.tahajjud_available) {
            require_fixture(windows.tahajjud.start == times.isha && windows.tahajjud.end == following.fajr, row.name);
            require_fixture(windows.preferred_tahajjud.start == preferred_start
                && windows.preferred_tahajjud.end == following.fajr, row.name);
        }
    }
    CHECK(!ferror(fixture));
    CHECK(fclose(fixture) == 0);
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(qsa_abi_version() == QSA_ABI_VERSION);
    check_reference(argv[1]);
    check_shared_contracts(argv[1]);
    check_shared_observances(argv[1]);
    check_timetables(argv[1], "prayer-times.csv", 60000, 28);
    check_timetables(argv[1], "preset-timetables.csv", 0, 25);
    check_horizon(argv[1]);
    check_time_zones();
    check_invalid_inputs();
    check_astronomy();
    check_parameters();

    qsa_location location = {24.8607, 67.0011, "Asia/Karachi", QSA_KARACHI, QSA_HANAFI};
    qsa_timetable times = {0};
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_OK);
    CHECK(times.fajr == INT64_C(1798764900000));
    CHECK(times.fajr < times.sunrise && times.sunrise < times.dhuhr && times.dhuhr < times.asr);
    CHECK(qsa_prayer_times(location, "2027-02-29", &times) == QSA_INVALID_DATE);
    CHECK(times.fajr == INT64_C(1798764900000)); /* failure leaves output untouched */
    CHECK(qsa_prayer_times(location, "2027-01-01", NULL) == QSA_INVALID_ARGUMENT);
    CHECK(qsa_prayer_times(location, "\xff", &times) == QSA_INVALID_ARGUMENT);

    qsa_dated_timetable at;
    CHECK(qsa_prayer_times_at(location, INT64_C(1798747200000), &at) == QSA_OK);
    CHECK(at.date.year == 2027 && at.date.month == 1 && at.date.day == 1);
    CHECK(at.times.fajr == times.fajr);
    CHECK(qsa_prayer_times_at(location, INT64_MAX, &at) == QSA_INVALID_DATE);

    size_t count = 0;
    qsa_dated_timetable calendar[3] = {0};
    CHECK(qsa_prayer_calendar(location, "2028-02-28", "2028-03-01", NULL, 0, &count) == QSA_OK && count == 3);
    CHECK(qsa_prayer_calendar(location, "2028-02-28", "2028-03-01", calendar, 2, &count) == QSA_BUFFER_TOO_SMALL);
    CHECK(count == 3 && calendar[0].date.year == 0);
    CHECK(qsa_prayer_calendar(location, "2028-02-28", "2028-03-01", calendar, 3, &count) == QSA_OK);
    CHECK(calendar[1].date.month == 2 && calendar[1].date.day == 29 && calendar[2].date.month == 3);
    CHECK(qsa_prayer_calendar(location, "2028-03-01", "2028-02-29", calendar, 3, &count) == QSA_INVALID_DATE);

    qsa_observances observances;
    CHECK(qsa_prayer_observances(location, "2027-01-01", 20, 10, &observances) == QSA_OK);
    CHECK(observances.duha.available && observances.duha.start - observances.solar.sunrise == 1200000);
    CHECK(observances.preferred_tahajjud.end == observances.following_fajr);
    CHECK(qsa_prayer_observances(location, "2027-01-01", 600, 10, &observances) == QSA_OK);
    CHECK(!observances.duha.available && observances.tahajjud.available);
    qsa_prayer_event event;
    CHECK(qsa_prayer_lookup(&times, times.sunrise, QSA_NEXT_PRAYER, &event) == QSA_OK && event.prayer == QSA_DHUHR);
    CHECK(qsa_prayer_lookup(&times, times.isha, QSA_NEXT_PRAYER, &event) == QSA_NO_PRAYER);
    CHECK(qsa_prayer_lookup(&times, times.fajr, 500, &event) == QSA_INVALID_ARGUMENT);

    qsa_timetable following;
    qsa_night_times night;
    CHECK(qsa_prayer_times(location, "2027-01-02", &following) == QSA_OK);
    CHECK(qsa_sunnah_times(&times, &following, &night) == QSA_OK && night.last_third_of_the_night < following.fajr);

    double bearing;
    CHECK(qsa_qibla_direction(40.7128, -74.006, &bearing) == QSA_OK && fabs(bearing - 58.48) < 0.1);
    CHECK(qsa_qibla_direction(NAN, 0, &bearing) == QSA_INVALID_COORDINATES);
    location.method = 99;
    CHECK(qsa_prayer_times(location, "2027-01-01", &times) == QSA_INVALID_ARGUMENT);
    return 0;
}
