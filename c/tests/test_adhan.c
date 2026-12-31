#include "quransource_adhan.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

static FILE *open_fixture(const char *directory, const char *name) {
    char path[4096];
    const int length = snprintf(path, sizeof path, "%s/%s", directory, name);
    CHECK(length > 0 && (size_t)length < sizeof path);
    FILE *fixture = fopen(path, "r");
    CHECK(fixture != NULL);
    return fixture;
}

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

static void check_timetables(const char *directory) {
    FILE *fixture = open_fixture(directory, "prayer-times.csv");
    char line[512], name[100], zone[100], date[11], method[100], madhab[20];
    CHECK(fgets(line, sizeof line, fixture));
    unsigned count = 0;
    while (fgets(line, sizeof line, fixture)) {
        double latitude, longitude;
        long long expected[6];
        CHECK(sscanf(line, "%99[^,],%lf,%lf,%10[^,],%99[^,],%99[^,],%19[^,],%lld,%lld,%lld,%lld,%lld,%lld",
            name, &latitude, &longitude, date, zone, method, madhab, &expected[0], &expected[1], &expected[2],
            &expected[3], &expected[4], &expected[5]) == 13);
        int32_t preset = QSA_KARACHI;
        if (strcmp(method, "muslimWorldLeague") == 0) preset = QSA_MUSLIM_WORLD_LEAGUE;
        else if (strcmp(method, "northAmerica") == 0) preset = QSA_NORTH_AMERICA;
        else CHECK(strcmp(method, "karachi") == 0);
        CHECK(strcmp(madhab, "shafi") == 0 || strcmp(madhab, "hanafi") == 0);
        const qsa_location location = {latitude, longitude, zone, preset,
            strcmp(madhab, "shafi") == 0 ? QSA_SHAFI : QSA_HANAFI};
        qsa_timetable times;
        if (qsa_prayer_times(location, date, &times) != QSA_OK) {
            fprintf(stderr, "No timetable for %s\n", name);
            exit(1);
        }
        const int64_t actual[] = {times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha};
        for (size_t i = 0; i < 6; ++i) {
            if (llabs(actual[i] - expected[i] * 1000) > 60000) {
                fprintf(stderr, "%s event %zu outside the one-minute tolerance\n", name, i);
                exit(1);
            }
            if (i) CHECK(actual[i - 1] < actual[i]);
        }
        ++count;
    }
    CHECK(!ferror(fixture) && count >= 28);
    CHECK(fclose(fixture) == 0);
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

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(qsa_abi_version() == QSA_ABI_VERSION);
    check_reference(argv[1]);
    check_timetables(argv[1]);
    check_time_zones();
    check_invalid_inputs();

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
