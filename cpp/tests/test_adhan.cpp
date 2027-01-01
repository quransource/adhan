#include <quransource_adhan.hpp>
#include <quransource_astronomy.hpp>
#include "../../c/tests/fixtures.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (0)

static void check_fixtures(const char *directory, const quransource::adhan::timetable &times) {
    using namespace quransource::adhan;
    using namespace std::chrono;
    FILE *lookups = open_csv(directory, "prayer-lookups.csv");
    lookup_fixture lookup;
    const auto check_event = [&](const std::optional<prayer_event> &event, int32_t expected, const char *name) {
        if (expected == FIXTURE_NO_PRAYER) {
            require_fixture(!event, name);
        } else {
            const auto prayer_name = static_cast<prayer>(expected);
            require_fixture(event && event->name == prayer_name && event->time == time_for_prayer(times, prayer_name), name);
        }
    };
    while (read_lookup(lookups, &lookup)) {
        const auto at = time_for_prayer(times, static_cast<prayer>(lookup.anchor)) + milliseconds{lookup.offset};
        check_event(current_prayer(times, at), lookup.current, lookup.name);
        check_event(next_prayer(times, at), lookup.next, lookup.name);
    }
    CHECK(!ferror(lookups));
    CHECK(fclose(lookups) == 0);

    FILE *quarters = open_csv(directory, "moon-quarters.csv");
    quarter_fixture row;
    while (read_quarter(quarters, &row)) {
        const auto after = instant{milliseconds{row.after}};
        const auto actual = next_moon_quarter(after);
        require_fixture(actual.phase == static_cast<moon_quarter_name>(row.phase) && actual.time > after
            && std::abs(actual.time.time_since_epoch().count() - row.time) <= 2000, row.name);
    }
    CHECK(!ferror(quarters));
    CHECK(fclose(quarters) == 0);
}

static void check_observances(const char *directory) {
    using namespace quransource::adhan;
    using namespace std::chrono;
    FILE *fixture = open_csv(directory, "observances.csv");
    observance_fixture row;
    while (read_observance(fixture, &row)) {
        const calculator app(row.latitude, row.longitude, row.zone, method::karachi);
        const auto windows = app.prayer_observances(row.date, row.after, row.before);
        const auto solar = app.solar_markers(row.date);
        const auto today = app.prayer_times(row.date);
        const auto following = app.prayer_times(row.following_date);
        require_fixture(windows.solar.sunrise == solar.sunrise && windows.solar.solar_noon == solar.solar_noon
            && windows.solar.sunset == solar.sunset, row.name);
        require_fixture(std::abs(solar.sunrise.time_since_epoch().count() - row.sunrise * 1000) <= 60000
            && std::abs(solar.solar_noon.time_since_epoch().count() - row.noon * 1000) <= 60000
            && std::abs(solar.sunset.time_since_epoch().count() - row.sunset * 1000) <= 60000, row.name);
        require_fixture(windows.duha.has_value() == (row.duha_available != 0), row.name);
        if (row.duha_available) {
            require_fixture(windows.ishraq() == solar.sunrise + minutes{row.after}
                && windows.duha->start == windows.ishraq()
                && windows.duha->end == solar.solar_noon - minutes{row.before}, row.name);
        } else {
            require_fixture(!windows.ishraq(), row.name);
        }
        require_fixture(windows.awwabin_after_maghrib
            && windows.awwabin_after_maghrib->start == std::max(today.maghrib, solar.sunset)
            && windows.awwabin_after_maghrib->end == today.isha, row.name);
        require_fixture(windows.following_fajr == following.fajr, row.name);
        const auto night = following.fajr - windows.solar.sunset;
        require_fixture(windows.middle_of_the_night == windows.solar.sunset + night / 2
            && windows.last_third_of_the_night == windows.solar.sunset + night * 2 / 3, row.name);
        if (row.tahajjud_available) {
            require_fixture(windows.tahajjud && windows.tahajjud->start == today.isha
                && windows.tahajjud->end == following.fajr, row.name);
            require_fixture(windows.preferred_tahajjud
                && windows.preferred_tahajjud->start == std::max(today.isha, windows.last_third_of_the_night)
                && windows.preferred_tahajjud->end == following.fajr, row.name);
        } else {
            require_fixture(!windows.tahajjud && !windows.preferred_tahajjud, row.name);
        }
    }
    CHECK(!ferror(fixture));
    CHECK(fclose(fixture) == 0);
}

static void check_timetables(const char *directory, const char *name, int64_t tolerance) {
    using namespace quransource::adhan;
    FILE *fixture = open_csv(directory, name);
    timetable_fixture row;
    while (read_timetable(fixture, &row)) {
        const calculator app(row.latitude, row.longitude, row.zone, static_cast<method>(row.method),
            static_cast<madhab>(row.madhab));
        const auto times = app.prayer_times(row.date);
        const int64_t actual[] = {times.fajr.time_since_epoch().count(), times.sunrise.time_since_epoch().count(),
            times.dhuhr.time_since_epoch().count(), times.asr.time_since_epoch().count(),
            times.maghrib.time_since_epoch().count(), times.isha.time_since_epoch().count()};
        check_timetable_reference(&row, actual, tolerance);
    }
    CHECK(!ferror(fixture));
    CHECK(fclose(fixture) == 0);
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    using namespace quransource::adhan;
    using namespace std::chrono;
    calculator app(24.8607, 67.0011, "Asia/Karachi", method::karachi);
    auto today = app.prayer_times("2027-01-01");
    check_fixtures(argv[1], today);
    check_observances(argv[1]);
    check_timetables(argv[1], "prayer-times.csv", 60000);
    check_timetables(argv[1], "preset-timetables.csv", 0);
    const calculator hanafi(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::hanafi);
    const calculator shafi(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::shafi);
    CHECK(today.asr == hanafi.prayer_times("2027-01-01").asr);
    CHECK(today.asr > shafi.prayer_times("2027-01-01").asr);
    const calculator elevated(24.8607, 67.0011, "Asia/Karachi",
        parameters_for_method(method::umm_al_qura), horizon_elevation{0, 450});
    const auto elevated_times = elevated.prayer_times("2027-01-01");
    const auto elevated_solar = elevated.solar_markers("2027-01-01");
    CHECK(duration_cast<seconds>(elevated_times.maghrib.time_since_epoch()).count() == 1798808280);
    CHECK(elevated_times.isha == elevated_times.maghrib + 90min);
    CHECK(elevated_solar.sunset == elevated_times.maghrib);
    CHECK(elevated.prayer_times_at(elevated_times.dhuhr).times.maghrib == elevated_times.maghrib);
    CHECK(elevated.prayer_calendar("2027-01-01", "2027-01-01")[0].times.maghrib == elevated_times.maghrib);
    CHECK(elevated.prayer_observances("2027-01-01").solar.sunset == elevated_solar.sunset);
    const sky_observer observer{24.8607, 67.0011, 0};
    const auto at = sys_days{2027y/January/1d} + 12h;
    CHECK(std::abs(sun_times(observer, "2027-01-01", "Asia/Karachi").sunrise.value().time_since_epoch().count()
        - INT64_C(1798769796439)) < 2000);
    CHECK(std::abs(moon_times(observer, "2027-01-01", "Asia/Karachi").moonrise.value().time_since_epoch().count()
        - INT64_C(1798749211813)) < 2000);
    CHECK(std::abs(sky_position(sky_body::moon, at, observer).altitude_degrees + 52.83878) < 0.03);
    CHECK(std::abs(moon_phase(at).illuminated_fraction - 0.33021) < 0.001);
    const auto quarter = next_moon_quarter(at);
    CHECK(quarter.phase == moon_quarter_name::new_moon);
    CHECK(std::abs(quarter.time.time_since_epoch().count() - INT64_C(1799353505910)) < 2000);

    auto settings = parameters_for_method(method::karachi);
    CHECK(time_for_prayer(today, prayer::sunrise) == today.sunrise);
    CHECK(recommended_high_latitude_rule(-60) == QSA_SEVENTH_OF_NIGHT);
    CHECK(night_portions(settings).fajr == 0.5);
    settings.adjustments.fajr = 3;
    CHECK(custom_parameters(18, 17).method == QSA_CUSTOM);
    const calculator custom(24.8607, 67.0011, "Asia/Karachi", settings);
    auto adjusted = custom.prayer_times("2027-01-01");
    CHECK(adjusted.fajr == today.fajr + 3min);
    CHECK(custom.prayer_times_at(at).times.fajr == adjusted.fajr);
    CHECK(custom.prayer_calendar("2027-01-01", "2027-01-01")[0].times.fajr == adjusted.fajr);
    CHECK(custom.prayer_observances("2027-01-01").following_fajr == custom.prayer_times("2027-01-02").fajr);
    auto following = app.prayer_times("2027-01-02");
    CHECK(today.fajr == sys_days{2027y/January/1d} + 55min);
    const auto by_instant = app.prayer_times_at(sys_days{2026y/December/31d} + 20h);
    CHECK(by_instant.date == 2027y/January/1d && by_instant.times.fajr == today.fajr);
    auto calendar = app.prayer_calendar("2028-02-28", "2028-03-01");
    CHECK(calendar.size() == 3 && calendar[1].date == 2028y/February/29d);
    auto windows = app.prayer_observances("2027-01-01");
    CHECK(windows.ishraq() == app.solar_markers("2027-01-01").sunrise + 20min);
    CHECK(windows.tahajjud->end == following.fajr);
    CHECK(current_prayer(today, today.sunrise)->name == prayer::fajr);
    CHECK(next_prayer(today, today.sunrise)->time == today.dhuhr);
    CHECK(!next_prayer(today, today.isha));
    CHECK(sunnah_times(today, following).last_third_of_the_night < following.fajr);
    CHECK(std::abs(calculator(40.7128, -74.006, "UTC").qibla_direction() - 58.48) < 0.1);
    try {
        app.prayer_times("2027-02-29");
        CHECK(false);
    } catch (const calculation_error &error) {
        CHECK(error.code() == QSA_INVALID_DATE);
    }
}
