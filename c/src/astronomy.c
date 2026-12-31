#include "civil.h"
#include "qsa_astronomy.h"
#include "time_zone/zone.h"
#include <math.h>

static qsa_status validate_observer(qsa_observer observer) {
    if (!qsa_valid_coordinates(observer.latitude, observer.longitude)) return QSA_INVALID_COORDINATES;
    return isfinite(observer.elevation_meters) ? QSA_OK : QSA_INVALID_ARGUMENT;
}

static QsaAstroObserver engine_observer(qsa_observer observer) {
    return (QsaAstroObserver){observer.latitude, observer.longitude, observer.elevation_meters};
}

static qsa_status observing_window(const char *date, const char *time_zone, double *start, double *end) {
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    if (!qsa_valid_utf8(time_zone)) return QSA_INVALID_ARGUMENT;
    const qsa_zone *zone = qsa_find_zone(time_zone);
    if (!zone) return QSA_INVALID_TIME_ZONE;
    int64_t first, last;
    if (!qsa_local_day_start(zone, day, &first)) return QSA_INVALID_DATE;
    do {
        ++day;
    } while (!qsa_local_day_start(zone, day, &last));
    *start = first * 1000.0;
    *end = last * 1000.0;
    return QSA_OK;
}

static qsa_sky_event sky_event(double value) {
    return isfinite(value) ? (qsa_sky_event){(int64_t)round(value), 1} : (qsa_sky_event){0};
}

static bool valid_instant(int64_t millis) {
    const int64_t start = (int64_t)qsa_epoch_day((qsa_date){QSA_MIN_YEAR, 1, 1}) * QSA_DAY_SECONDS * 1000;
    const int64_t end = (int64_t)qsa_epoch_day((qsa_date){QSA_MAX_YEAR + 1, 1, 1}) * QSA_DAY_SECONDS * 1000;
    return millis >= start && millis < end;
}

qsa_status qsa_sun_times(qsa_observer observer, const char *date, const char *time_zone, qsa_sun_times_result *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    qsa_status status = validate_observer(observer);
    if (status != QSA_OK) return status;
    double start, end, times[9];
    status = observing_window(date, time_zone, &start, &end);
    if (status != QSA_OK) return status;
    if (!qsa_engine_sun_times(engine_observer(observer), start, end, times)) return QSA_UNAVAILABLE;
    *out = (qsa_sun_times_result){
        sky_event(times[0]), sky_event(times[1]), sky_event(times[2]),
        sky_event(times[3]), sky_event(times[4]), sky_event(times[5]),
        sky_event(times[6]), sky_event(times[7]), sky_event(times[8]),
    };
    return QSA_OK;
}

qsa_status qsa_moon_times(qsa_observer observer, const char *date, const char *time_zone, qsa_moon_times_result *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    qsa_status status = validate_observer(observer);
    if (status != QSA_OK) return status;
    double start, end, times[2];
    status = observing_window(date, time_zone, &start, &end);
    if (status != QSA_OK) return status;
    if (!qsa_engine_moon_times(engine_observer(observer), start, end, times)) return QSA_UNAVAILABLE;
    *out = (qsa_moon_times_result){sky_event(times[0]), sky_event(times[1])};
    return QSA_OK;
}

qsa_status qsa_sky_position(int32_t body, int64_t instant, qsa_observer observer, qsa_sky_position_result *out) {
    if (!out || (body != QSA_SUN && body != QSA_MOON)) return QSA_INVALID_ARGUMENT;
    if (!valid_instant(instant)) return QSA_INVALID_DATE;
    const qsa_status status = validate_observer(observer);
    if (status != QSA_OK) return status;
    double position[2];
    if (!qsa_engine_sky_position(body, (double)instant, engine_observer(observer), position)) return QSA_UNAVAILABLE;
    *out = (qsa_sky_position_result){position[0], position[1]};
    return QSA_OK;
}

qsa_status qsa_moon_phase(int64_t instant, qsa_moon_phase_result *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    if (!valid_instant(instant)) return QSA_INVALID_DATE;
    double phase[2];
    if (!qsa_engine_moon_phase((double)instant, phase)) return QSA_UNAVAILABLE;
    *out = (qsa_moon_phase_result){phase[0], phase[1]};
    return QSA_OK;
}

qsa_status qsa_next_moon_quarter(int64_t after, qsa_moon_quarter *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    if (!valid_instant(after)) return QSA_INVALID_DATE;
    int32_t phase;
    double time;
    if (!qsa_engine_next_moon_quarter((double)after, &phase, &time)) return QSA_UNAVAILABLE;
    *out = (qsa_moon_quarter){(int64_t)round(time), phase};
    return QSA_OK;
}
