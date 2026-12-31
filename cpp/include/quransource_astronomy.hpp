#ifndef QURANSOURCE_ASTRONOMY_HPP
#define QURANSOURCE_ASTRONOMY_HPP

#include <quransource_adhan.hpp>

namespace quransource::adhan {

/// Coordinates in decimal degrees and elevation in meters above sea level.
using sky_observer = qsa_observer;
enum class sky_body : int32_t { sun = QSA_SUN, moon = QSA_MOON };
enum class moon_quarter_name : int32_t {
    new_moon = QSA_NEW_MOON, first_quarter = QSA_FIRST_QUARTER,
    full_moon = QSA_FULL_MOON, last_quarter = QSA_LAST_QUARTER
};

/// Solar events within a civil date. Missing events are std::nullopt.
struct sun_events {
    std::optional<instant> astronomical_dawn, nautical_dawn, civil_dawn, sunrise, solar_noon, sunset,
        civil_dusk, nautical_dusk, astronomical_dusk;
};

/// First Moon rise and set within a civil date.
struct moon_events { std::optional<instant> moonrise, moonset; };
using horizontal_position = qsa_sky_position_result;
using lunar_phase = qsa_moon_phase_result;
struct moon_quarter { moon_quarter_name phase; instant time; };

namespace detail {
inline std::optional<instant> convert(const qsa_sky_event &event) {
    return event.available ? std::optional{time(event.time)} : std::nullopt;
}
}

/// Calculates sunrise, solar transit, sunset, and twilight within the local date.
inline sun_events sun_times(sky_observer observer, std::string_view date, std::string_view zone) {
    auto key = detail::utf8(date), time_zone = detail::utf8(zone);
    qsa_sun_times_result result;
    detail::check(qsa_sun_times(observer, key.c_str(), time_zone.c_str(), &result));
    return {detail::convert(result.astronomical_dawn), detail::convert(result.nautical_dawn),
        detail::convert(result.civil_dawn), detail::convert(result.sunrise), detail::convert(result.solar_noon),
        detail::convert(result.sunset), detail::convert(result.civil_dusk), detail::convert(result.nautical_dusk),
        detail::convert(result.astronomical_dusk)};
}

/// Calculates the first lunar rise and set within the local date.
inline moon_events moon_times(sky_observer observer, std::string_view date, std::string_view zone) {
    auto key = detail::utf8(date), time_zone = detail::utf8(zone);
    qsa_moon_times_result result;
    detail::check(qsa_moon_times(observer, key.c_str(), time_zone.c_str(), &result));
    return {detail::convert(result.moonrise), detail::convert(result.moonset)};
}

/// Returns apparent altitude and azimuth clockwise from true north, in degrees.
inline horizontal_position sky_position(sky_body body, instant at, sky_observer observer) {
    horizontal_position result;
    detail::check(qsa_sky_position(static_cast<int32_t>(body), detail::millis(at), observer, &result));
    return result;
}

/// Returns the Moon's geocentric phase angle in degrees and illuminated fraction.
inline lunar_phase moon_phase(instant at) {
    lunar_phase result;
    detail::check(qsa_moon_phase(detail::millis(at), &result));
    return result;
}

/// Finds the next principal lunar phase.
inline moon_quarter next_moon_quarter(instant after) {
    qsa_moon_quarter result;
    detail::check(qsa_next_moon_quarter(detail::millis(after), &result));
    return {static_cast<moon_quarter_name>(result.phase), detail::time(result.time)};
}

}
#endif
