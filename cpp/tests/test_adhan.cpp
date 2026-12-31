#include <quransource_adhan.hpp>
#include <quransource_astronomy.hpp>
#include <cmath>
#include <cstdlib>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " << #expr << '\n'; std::exit(1); } } while (0)

int main() {
    using namespace quransource::adhan;
    using namespace std::chrono;
    calculator app(24.8607, 67.0011, "Asia/Karachi", method::karachi);
    auto today = app.prayer_times("2027-01-01");
    const calculator hanafi(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::hanafi);
    const calculator shafi(24.8607, 67.0011, "Asia/Karachi", method::karachi, madhab::shafi);
    CHECK(today.asr == hanafi.prayer_times("2027-01-01").asr);
    CHECK(today.asr > shafi.prayer_times("2027-01-01").asr);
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
    CHECK(windows.witr()->end == following.fajr);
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
