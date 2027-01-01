#include "qsa_solar.h"
#include <math.h>

static const QsaSolarSettings presets[QSA_PRESET_COUNT] = {
#include "presets.inc"
};

int32_t qsa_engine_preset(int32_t method, QsaSolarSettings *out) {
    if (method < 0 || method >= QSA_PRESET_COUNT || !out) return 0;
    *out = presets[method];
    return 1;
}

static const double rad = 0.017453292519943295;
static const double day_minutes = 1440;

typedef struct { double declination, correction; } SolarPosition;
typedef struct {
    int32_t day;
    double latitude, mean_noon, noon, sunrise, sunset;
} SolarDay;

/* NOAA solar coordinates and equation of time. */
static SolarPosition position(int32_t day, double minute) {
    const double t = (day + minute / day_minutes - 10957.5) / 36525;
    const double longitude = (280.46646 + t * (36000.76983 + 0.0003032 * t)) * rad;
    const double anomaly = (357.52911 + t * (35999.05029 - 0.0001537 * t)) * rad;
    const double eccentricity = 0.016708634 - t * (0.000042037 + 0.0000001267 * t);
    const double center = sin(anomaly) * (1.914602 - t * (0.004817 + 0.000014 * t))
        + sin(2 * anomaly) * (0.019993 - 0.000101 * t) + sin(3 * anomaly) * 0.000289;
    const double node = (125.04 - 1934.136 * t) * rad;
    const double apparent = longitude + (center - 0.00569 - 0.00478 * sin(node)) * rad;
    const double obliquity = (23 + (26 + (21.448 - t * (46.815 + t * (0.00059 - t * 0.001813))) / 60) / 60
        + 0.00256 * cos(node)) * rad;
    const double tangent = tan(obliquity / 2);
    const double y = tangent * tangent;
    const double equation = y * sin(2 * longitude) - 2 * eccentricity * sin(anomaly)
        + 4 * eccentricity * y * sin(anomaly) * cos(2 * longitude)
        - y * y / 2 * sin(4 * longitude) - 1.25 * eccentricity * eccentricity * sin(2 * anomaly);
    return (SolarPosition){ asin(sin(obliquity) * sin(apparent)), 4 * equation / rad };
}

static double altitude_difference(SolarDay solar, double minute, double altitude) {
    const SolarPosition sun = position(solar.day, minute);
    const double angle = (minute - solar.mean_noon + sun.correction) / 4 * rad;
    return sin(solar.latitude) * sin(sun.declination)
        + cos(solar.latitude) * cos(sun.declination) * cos(angle) - sin(altitude);
}

static double crossing(SolarDay solar, int direction, double altitude) {
    double above = solar.noon;
    double below = solar.noon + direction * 720;
    if (!(altitude_difference(solar, above, altitude) >= 0 &&
          altitude_difference(solar, below, altitude) <= 0)) return NAN;
    for (int i = 0; i < 24; ++i) {
        const double midpoint = (above + below) / 2;
        if (altitude_difference(solar, midpoint, altitude) > 0) above = midpoint;
        else below = midpoint;
    }
    return (above + below) / 2;
}

static double horizon_altitude(double elevation) {
    const double altitude = -50.0 / 60 - 0.035333 * sqrt(fmax(0, elevation));
    return altitude > -90 ? altitude * rad : NAN;
}

static SolarDay solar_day(int32_t day, double latitude, double longitude,
    double sunrise_elevation, double sunset_elevation) {
    const double mean_noon = 720 - 4 * (longitude == -180 ? 180 : longitude);
    SolarDay solar = { day, latitude * rad, mean_noon, mean_noon, NAN, NAN };
    for (int i = 0; i < 4; ++i) solar.noon = mean_noon - position(day, solar.noon).correction;
    solar.sunrise = crossing(solar, -1, horizon_altitude(sunrise_elevation));
    solar.sunset = crossing(solar, 1, horizon_altitude(sunset_elevation));
    return solar;
}

static double seasonal_minutes(int32_t day, int32_t solstice, double latitude, const double coefficients[5]) {
    const int boundaries[] = { 0, 91, 137, 183, 229, 275, 365 };
    const int points[] = { 1, 2, 3, 4, 3, 2, 1 };
    const int elapsed = day - solstice < 365 ? day - solstice : 364;
    int segment = 0;
    while (elapsed >= boundaries[segment + 1]) ++segment;
    const double fraction = (double)(elapsed - boundaries[segment]) /
        (boundaries[segment + 1] - boundaries[segment]);
    const double start = coefficients[points[segment]];
    const double end = coefficients[points[segment + 1]];
    return coefficients[0] + fabs(latitude) / 55 * (start + (end - start) * fraction);
}

static int64_t const minimum_gap_seconds = 300;

static int ordered_gap(int64_t earlier, int64_t later) {
    return later - earlier >= minimum_gap_seconds;
}

static int candidate(int32_t day, int32_t seasonal_day, int32_t solstice_day,
    double latitude, double longitude, const QsaSolarSettings *p, int64_t times[QSA_SOLAR_EVENT_COUNT]) {
    const QsaSolarSettings settings = *p;
    const SolarDay solar = solar_day(day, latitude, longitude, settings.sunrise_elevation, settings.sunset_elevation);
    if (!isfinite(solar.sunrise + solar.sunset)) return 0;
    const SolarDay next = solar_day(day + 1, latitude, longitude, settings.sunrise_elevation, settings.sunset_elevation);
    const double night = next.sunrise + day_minutes - solar.sunset;
    if (!(night > 0)) return 0;

    const double morning[] = { 75, 28.65, 19.44, 32.74, 48.1 };
    const double evening[][5] = {
        { 75, 25.6, 2.05, -9.21, 6.14 },
        { 62, 17.4, -7.16, 5.12, 19.44 },
        { 75, 25.6, 7.16, 36.84, 81.84 },
    };
    const double common_portion = settings.high_latitude == 1 ? 1.0 / 7 : 0.5;
    const double fajr_portion = settings.high_latitude == 2 ? settings.fajr_angle / 60 : common_portion;
    const double isha_portion = settings.high_latitude == 2 ? settings.isha_angle / 60 : common_portion;
    const double safe_fajr = solar.sunrise - (settings.seasonal
        ? seasonal_minutes(seasonal_day, solstice_day, latitude, morning) : night * fajr_portion);
    const double safe_isha = solar.sunset + (settings.seasonal
        ? seasonal_minutes(seasonal_day, solstice_day, latitude, evening[settings.shafaq]) : night * isha_portion);
    const int seventh = settings.seasonal && fabs(latitude) >= 55;
    const double dawn = seventh ? solar.sunrise - night / 7 : crossing(solar, -1, -settings.fajr_angle * rad);
    const double dusk = seventh ? solar.sunset + night / 7 : crossing(solar, 1, -settings.isha_angle * rad);
    const double twilight = settings.maghrib_angle > 0 ? crossing(solar, 1, -settings.maghrib_angle * rad) : NAN;
    const double fajr = solar.sunrise - dawn < 5 ? safe_fajr : fmax(dawn, safe_fajr);
    double maghrib = solar.sunset;
    double isha = dusk - solar.sunset < 5 ? safe_isha : fmin(dusk, safe_isha);
    if (settings.isha_interval > 0) {
        if (twilight > maghrib) maghrib = twilight;
        isha = maghrib + settings.isha_interval;
    } else if (twilight > maghrib && twilight < isha) {
        maghrib = twilight;
    }

    const double zenith = fabs(solar.latitude - position(solar.day, solar.noon).declination);
    const double asr = zenith < 90 * rad
        ? crossing(solar, 1, atan(1 / (settings.shadow + tan(zenith)))) : NAN;
    const double events[] = { fajr, solar.sunrise, solar.noon,
        asr, maghrib, isha };
    for (int i = 0; i < QSA_SOLAR_EVENT_COUNT; ++i) {
        double minute = events[i] + settings.adjustments[i];
        if (settings.rounding == 0) minute = floor(minute + 0.5);
        if (settings.rounding == 1) minute = ceil(minute);
        const double seconds = floor(minute * 60);
        if (!isfinite(seconds) || fabs(seconds) > 0x1p52) return 0;
        times[i] = (int64_t) seconds;
        if (i && !ordered_gap(times[i - 1], times[i])) return 0;
    }
    return 1;
}

static int resolve(int32_t day, int32_t solstice, double latitude, double longitude,
    const QsaSolarSettings *settings, int64_t times[QSA_SOLAR_EVENT_COUNT]) {
    if (candidate(day, day, solstice, latitude, longitude, settings, times)) return 1;
    if (settings->polar == 1) {
        for (double nearby = fabs(latitude); nearby > 0;) {
            nearby = fmax(0, nearby - 0.5);
            if (candidate(day, day, solstice, copysign(nearby, latitude), longitude, settings, times)) return 1;
        }
    } else if (settings->polar == 2) {
        for (int offset = 1; offset <= 183; ++offset) {
            if (candidate(day + offset, day, solstice, latitude, longitude, settings, times) ||
                candidate(day - offset, day, solstice, latitude, longitude, settings, times)) return 1;
        }
    }
    return 0;
}

int32_t qsa_engine_calculate(int32_t epoch_day, int32_t solstice_day,
    double latitude, double longitude, QsaSolarSettings settings, int64_t times[QSA_SOLAR_EVENT_COUNT]) {
    if (!(settings.fajr_angle >= 0 && settings.fajr_angle <= 90 &&
          settings.isha_angle >= 0 && settings.isha_angle <= 90 &&
          settings.maghrib_angle >= 0 && settings.maghrib_angle <= 90 &&
          isfinite(settings.isha_interval) && settings.isha_interval >= 0 &&
          isfinite(settings.sunrise_elevation) && isfinite(settings.sunset_elevation)) ||
        settings.shafaq < 0 || settings.shafaq > 2 ||
        (settings.seasonal && (epoch_day < solstice_day || epoch_day - solstice_day > 366))) return 0;
    if (!resolve(epoch_day, solstice_day, latitude, longitude, &settings, times)) return 0;
    for (int i = 0; i < QSA_SOLAR_EVENT_COUNT; ++i) {
        const double seconds = floor((double)times[i] + settings.custom_adjustments[i] * 60);
        if (!isfinite(seconds) || fabs(seconds) > 0x1p52) return 0;
        times[i] = (int64_t)seconds;
        if (i && !ordered_gap(times[i - 1], times[i])) return 0;
    }
    return 1;
}

int32_t qsa_engine_markers(int32_t epoch_day, double latitude, double longitude,
    double sunrise_elevation, double sunset_elevation, int64_t times[3]) {
    if (!isfinite(sunrise_elevation) || !isfinite(sunset_elevation)) return 0;
    const SolarDay solar = solar_day(epoch_day, latitude, longitude, sunrise_elevation, sunset_elevation);
    if (!isfinite(solar.sunrise + solar.sunset)) return 0;
    times[0] = (int64_t)floor(solar.sunrise + 0.5) * 60;
    times[1] = (int64_t)floor(solar.noon + 0.5) * 60;
    times[2] = (int64_t)floor(solar.sunset + 0.5) * 60;
    return times[0] < times[1] && times[1] < times[2];
}

double qsa_engine_bearing(double latitude, double longitude) {
    const double origin = latitude * rad;
    const double target = 21.4225241 * rad;
    const double delta = (39.8261818 - longitude) * rad;
    const double bearing = atan2(sin(delta), cos(origin) * tan(target) -
        sin(origin) * cos(delta)) / rad;
    return fmod(bearing + 360, 360);
}
