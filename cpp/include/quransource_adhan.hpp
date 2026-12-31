#ifndef QURANSOURCE_ADHAN_HPP
#define QURANSOURCE_ADHAN_HPP

#include <quransource_adhan.h>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace quransource::adhan {

using instant = std::chrono::sys_time<std::chrono::milliseconds>;
enum class method : int32_t {
    muslim_world_league = QSA_MUSLIM_WORLD_LEAGUE, egyptian = QSA_EGYPTIAN, karachi = QSA_KARACHI,
    umm_al_qura = QSA_UMM_AL_QURA, dubai = QSA_DUBAI, moonsighting_committee = QSA_MOONSIGHTING_COMMITTEE,
    north_america = QSA_NORTH_AMERICA, kuwait = QSA_KUWAIT, qatar = QSA_QATAR,
    singapore = QSA_SINGAPORE, tehran = QSA_TEHRAN, turkey = QSA_TURKEY
};
enum class madhab : int32_t { shafi = QSA_SHAFI, hanafi = QSA_HANAFI };
enum class prayer : int32_t { fajr = QSA_FAJR, dhuhr = QSA_DHUHR, asr = QSA_ASR, maghrib = QSA_MAGHRIB, isha = QSA_ISHA };

struct timetable { instant fajr, sunrise, dhuhr, asr, maghrib, isha; };
struct dated_timetable { std::chrono::year_month_day date; timetable times; };
struct solar_times { instant sunrise, solar_noon, sunset; };
struct prayer_window { instant start, end; };
struct night_times { instant middle_of_the_night, last_third_of_the_night; };
struct prayer_event { prayer name; instant time; };

struct observances {
    solar_times solar;
    std::optional<prayer_window> duha, awwabin_after_maghrib, tahajjud, preferred_tahajjud;
    instant middle_of_the_night, last_third_of_the_night, following_fajr;
    std::optional<instant> ishraq() const { return duha ? std::optional{duha->start} : std::nullopt; }
    std::optional<prayer_window> witr() const { return tahajjud; }
};

class calculation_error : public std::runtime_error {
public:
    explicit calculation_error(qsa_status code) : std::runtime_error(qsa_status_message(code)), code_(code) {}
    qsa_status code() const noexcept { return code_; }
private:
    qsa_status code_;
};

namespace detail {
inline void check(qsa_status state) {
    if (state != QSA_OK) throw calculation_error(state);
}
inline std::string utf8(std::string_view value) {
    if (value.find('\0') != std::string_view::npos) throw calculation_error(QSA_INVALID_ARGUMENT);
    return std::string(value);
}
inline instant time(int64_t milliseconds) { return instant{std::chrono::milliseconds{milliseconds}}; }
inline int64_t millis(instant value) { return value.time_since_epoch().count(); }
inline timetable convert(const qsa_timetable &t) {
    return {time(t.fajr), time(t.sunrise), time(t.dhuhr), time(t.asr), time(t.maghrib), time(t.isha)};
}
inline qsa_timetable convert(const timetable &t) {
    return {millis(t.fajr), millis(t.sunrise), millis(t.dhuhr), millis(t.asr), millis(t.maghrib), millis(t.isha)};
}
inline dated_timetable convert(const qsa_dated_timetable &entry) {
    return {std::chrono::year{entry.date.year} / entry.date.month / entry.date.day, convert(entry.times)};
}
inline solar_times convert(const qsa_solar_times &s) {
    return {time(s.sunrise), time(s.solar_noon), time(s.sunset)};
}
inline std::optional<prayer_window> convert(const qsa_window &w) {
    if (!w.available) return std::nullopt;
    return prayer_window{time(w.start), time(w.end)};
}
inline std::optional<prayer_event> lookup(const timetable &times, instant at, int32_t direction) {
    auto raw = convert(times);
    qsa_prayer_event event;
    auto state = qsa_prayer_lookup(&raw, millis(at), direction, &event);
    if (state == QSA_NO_PRAYER) return std::nullopt;
    check(state);
    return prayer_event{static_cast<prayer>(event.prayer), time(event.time)};
}
}

class calculator {
public:
    calculator(double latitude, double longitude, std::string_view time_zone,
        method preset = method::muslim_world_league, madhab asr = madhab::hanafi)
        : latitude_(latitude), longitude_(longitude), time_zone_(detail::utf8(time_zone)), method_(preset), madhab_(asr) {}

    timetable prayer_times(std::string_view date) const {
        auto key = detail::utf8(date);
        qsa_timetable out;
        detail::check(qsa_prayer_times(location(), key.c_str(), &out));
        return detail::convert(out);
    }

    dated_timetable prayer_times_at(instant at) const {
        qsa_dated_timetable out;
        detail::check(qsa_prayer_times_at(location(), detail::millis(at), &out));
        return detail::convert(out);
    }

    std::vector<dated_timetable> prayer_calendar(std::string_view first, std::string_view last) const {
        auto start = detail::utf8(first);
        auto end = detail::utf8(last);
        size_t count;
        detail::check(qsa_prayer_calendar(location(), start.c_str(), end.c_str(), nullptr, 0, &count));
        std::vector<qsa_dated_timetable> raw(count);
        detail::check(qsa_prayer_calendar(location(), start.c_str(), end.c_str(), raw.data(), raw.size(), &count));
        std::vector<dated_timetable> out;
        out.reserve(count);
        for (const auto &entry : raw) out.push_back(detail::convert(entry));
        return out;
    }

    solar_times solar_markers(std::string_view date) const {
        auto key = detail::utf8(date);
        qsa_solar_times out;
        detail::check(qsa_solar_markers(location(), key.c_str(), &out));
        return detail::convert(out);
    }

    observances prayer_observances(std::string_view date, uint32_t after = 20, uint32_t before = 10) const {
        auto key = detail::utf8(date);
        qsa_observances out;
        detail::check(qsa_prayer_observances(location(), key.c_str(), after, before, &out));
        return {detail::convert(out.solar), detail::convert(out.duha), detail::convert(out.awwabin_after_maghrib),
            detail::convert(out.tahajjud), detail::convert(out.preferred_tahajjud), detail::time(out.middle_of_the_night),
            detail::time(out.last_third_of_the_night), detail::time(out.following_fajr)};
    }

    double qibla_direction() const {
        double out;
        detail::check(qsa_qibla_direction(latitude_, longitude_, &out));
        return out;
    }

private:
    qsa_location location() const noexcept {
        return {latitude_, longitude_, time_zone_.c_str(), static_cast<int32_t>(method_), static_cast<int32_t>(madhab_)};
    }
    double latitude_, longitude_;
    std::string time_zone_;
    method method_;
    madhab madhab_;
};

inline std::optional<prayer_event> current_prayer(const timetable &times, instant at) {
    return detail::lookup(times, at, QSA_CURRENT_PRAYER);
}
inline std::optional<prayer_event> next_prayer(const timetable &times, instant at) {
    return detail::lookup(times, at, QSA_NEXT_PRAYER);
}
inline night_times sunnah_times(const timetable &today, const timetable &following) {
    auto first = detail::convert(today);
    auto next = detail::convert(following);
    qsa_night_times out;
    detail::check(qsa_sunnah_times(&first, &next, &out));
    return {detail::time(out.middle_of_the_night), detail::time(out.last_third_of_the_night)};
}

}
#endif
