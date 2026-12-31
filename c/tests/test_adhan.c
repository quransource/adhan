#include "quransource_adhan.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

static void check_reference(const char *path) {
    FILE *fixture = fopen(path, "r");
    CHECK(fixture != NULL);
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

int main(int argc, char **argv) {
    CHECK(argc == 2);
    CHECK(qsa_abi_version() == QSA_ABI_VERSION);
    check_reference(argv[1]);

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
