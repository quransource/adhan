#include <quransource_adhan.hpp>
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
