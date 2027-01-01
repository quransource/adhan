#include "civil.h"
#include "qsa_solar.h"
#include "time_zone/zone.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    qsa_location location;
    const qsa_zone *zone;
    QsaSolarSettings settings;
} qsa_context;

typedef int32_t (*qsa_solar_calculator)(int32_t seed, const qsa_context *context, int64_t *seconds);
static const int day_offsets[] = {0, -1, 1};
static const qsa_horizon_elevation level_horizon = {0};

static bool valid_preset(qsa_location location) {
    return location.method >= 0 && location.method < QSA_PRESET_COUNT
        && (location.madhab == QSA_SHAFI || location.madhab == QSA_HANAFI);
}

qsa_status qsa_parameters_for_method(int32_t method, int32_t madhab, qsa_parameters *out) {
    if (!out || (madhab != QSA_SHAFI && madhab != QSA_HANAFI)) return QSA_INVALID_ARGUMENT;
    QsaSolarSettings selected = {0};
    if (method != QSA_CUSTOM && !qsa_engine_preset(method, &selected)) return QSA_INVALID_ARGUMENT;
    const double *offsets = selected.adjustments;
    *out = (qsa_parameters){.fajr_angle = selected.fajr_angle, .isha_angle = selected.isha_angle,
        .maghrib_angle = selected.maghrib_angle, .isha_interval = selected.isha_interval,
        .method_adjustments = {offsets[0], offsets[1], offsets[2], offsets[3], offsets[4], offsets[5]},
        .method = method, .madhab = madhab, .rounding = selected.rounding};
    return QSA_OK;
}

static bool valid_angle(double angle) {
    return angle >= 0 && angle <= 90;
}

static bool apply_parameters(const qsa_parameters *p, QsaSolarSettings *out) {
    if ((p->madhab != QSA_SHAFI && p->madhab != QSA_HANAFI)
        || p->method < QSA_CUSTOM || p->method >= QSA_PRESET_COUNT
        || p->high_latitude < QSA_MIDDLE_OF_NIGHT || p->high_latitude > QSA_TWILIGHT_ANGLE
        || p->polar < QSA_POLAR_UNRESOLVED || p->polar > QSA_NEAREST_DATE
        || p->rounding < QSA_ROUND_NEAREST || p->rounding > QSA_ROUND_NONE
        || p->shafaq < QSA_SHAFAQ_GENERAL || p->shafaq > QSA_SHAFAQ_ABYAD
        || !valid_angle(p->fajr_angle) || !valid_angle(p->isha_angle) || !valid_angle(p->maghrib_angle)
        || !isfinite(p->isha_interval) || p->isha_interval < 0) return false;
    const qsa_adjustments a = p->adjustments, m = p->method_adjustments;
    *out = (QsaSolarSettings){.fajr_angle = p->fajr_angle, .isha_angle = p->isha_angle,
        .maghrib_angle = p->maghrib_angle, .isha_interval = p->isha_interval,
        .adjustments = {m.fajr, m.sunrise, m.dhuhr, m.asr, m.maghrib, m.isha},
        .custom_adjustments = {a.fajr, a.sunrise, a.dhuhr, a.asr, a.maghrib, a.isha},
        .shadow = p->madhab == QSA_HANAFI ? 2 : 1, .high_latitude = p->high_latitude,
        .polar = p->polar, .rounding = p->rounding, .shafaq = p->shafaq,
        .seasonal = p->method == QSA_MOONSIGHTING_COMMITTEE};
    for (size_t i = 0; i < QSA_SOLAR_EVENT_COUNT; ++i) {
        if (!isfinite(out->adjustments[i]) || !isfinite(out->custom_adjustments[i])) return false;
    }
    return true;
}

static qsa_status init_context(qsa_location location, bool use_preset, const qsa_parameters *p,
    qsa_horizon_elevation elevation, qsa_context *context) {
    if (!qsa_valid_utf8(location.time_zone)) return QSA_INVALID_ARGUMENT;
    if (!qsa_valid_coordinates(location.latitude, location.longitude)) return QSA_INVALID_COORDINATES;
    const qsa_zone *zone = qsa_find_zone(location.time_zone);
    if (!zone) return QSA_INVALID_TIME_ZONE;
    *context = (qsa_context){.location = location, .zone = zone};
    if (!isfinite(elevation.sunrise_meters) || !isfinite(elevation.sunset_meters)) return QSA_INVALID_ARGUMENT;
    if (p) {
        if (!apply_parameters(p, &context->settings)) return QSA_INVALID_ARGUMENT;
    } else if (use_preset) {
        if (!qsa_engine_preset(location.method, &context->settings)) return QSA_INVALID_ARGUMENT;
        context->settings.shadow = location.madhab == QSA_HANAFI ? 2 : 1;
    }
    context->settings.sunrise_elevation = elevation.sunrise_meters;
    context->settings.sunset_elevation = elevation.sunset_meters;
    return QSA_OK;
}

static int32_t solstice_day(int32_t seed, double latitude) {
    const int32_t year = qsa_date_from_day(seed).year;
    qsa_date solstice = {year, latitude >= 0 ? 12u : 6u, 21};
    const int32_t current = qsa_epoch_day(solstice);
    if (current <= seed) return current;
    --solstice.year;
    return qsa_epoch_day(solstice);
}

static int32_t timetable_at_seed(int32_t seed, const qsa_context *context, int64_t *seconds) {
    const double latitude = context->location.latitude;
    return qsa_engine_calculate(seed, solstice_day(seed, latitude), latitude,
        context->location.longitude, context->settings, seconds);
}

static int32_t markers_at_seed(int32_t seed, const qsa_context *context, int64_t *seconds) {
    return qsa_engine_markers(seed, context->location.latitude, context->location.longitude,
        context->settings.sunrise_elevation, context->settings.sunset_elevation, seconds);
}

static qsa_status events_on_day(const qsa_context *context, int32_t day, qsa_solar_calculator calculate,
    size_t noon_index, int64_t *events, size_t count) {
    const int32_t year = qsa_date_from_day(day).year;
    if (year < QSA_MIN_YEAR || year > QSA_MAX_YEAR || !qsa_local_day_exists(context->zone, day)) {
        return QSA_INVALID_DATE;
    }
    for (size_t index = 0; index < sizeof day_offsets / sizeof day_offsets[0]; ++index) {
        const int32_t seed = day + day_offsets[index];
        const int64_t midnight = (int64_t)seed * QSA_DAY_SECONDS;
        if (calculate(seed, context, events)
            && qsa_local_day(context->zone, midnight + events[noon_index]) == day) {
            for (size_t i = 0; i < count; ++i) events[i] = (midnight + events[i]) * 1000;
            return QSA_OK;
        }
    }
    return QSA_UNAVAILABLE;
}

static qsa_status timetable_on_day(const qsa_context *context, int32_t day, qsa_timetable *out) {
    int64_t events[QSA_SOLAR_EVENT_COUNT];
    const qsa_status status = events_on_day(context, day, timetable_at_seed,
        QSA_SOLAR_DHUHR, events, QSA_SOLAR_EVENT_COUNT);
    if (status == QSA_OK) {
        *out = (qsa_timetable){events[0], events[1], events[2], events[3], events[4], events[5]};
    }
    return status;
}

static qsa_status markers_on_day(const qsa_context *context, int32_t day, qsa_solar_times *out) {
    int64_t events[3];
    const qsa_status status = events_on_day(context, day, markers_at_seed, 1, events, 3);
    if (status == QSA_OK) *out = (qsa_solar_times){events[0], events[1], events[2]};
    return status;
}

static qsa_status times(qsa_location location, const char *date, const qsa_parameters *p,
    qsa_horizon_elevation elevation, qsa_timetable *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, true, p, elevation, &context);
    return status == QSA_OK ? timetable_on_day(&context, day, out) : status;
}

static qsa_status times_at(qsa_location location, int64_t instant, const qsa_parameters *p,
    qsa_horizon_elevation elevation, qsa_dated_timetable *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    const int64_t earliest = (int64_t)(qsa_epoch_day((qsa_date){QSA_MIN_YEAR, 1, 1}) - 1)
        * QSA_DAY_SECONDS * 1000;
    const int64_t end = (int64_t)(qsa_epoch_day((qsa_date){QSA_MAX_YEAR + 1, 1, 1}) + 1)
        * QSA_DAY_SECONDS * 1000;
    if (instant < earliest || instant >= end) return QSA_INVALID_DATE;
    qsa_context context;
    qsa_status status = init_context(location, true, p, elevation, &context);
    if (status != QSA_OK) return status;

    const int32_t day = qsa_local_day(context.zone, qsa_floor_div(instant, 1000));
    qsa_dated_timetable result = {.date = qsa_date_from_day(day)};
    status = timetable_on_day(&context, day, &result.times);
    if (status == QSA_OK) *out = result;
    return status;
}

qsa_status qsa_solar_markers(qsa_location location, const char *date, qsa_solar_times *out) {
    return qsa_solar_markers_with_elevation(location, date, level_horizon, out);
}

qsa_status qsa_solar_markers_with_elevation(qsa_location location, const char *date,
    qsa_horizon_elevation elevation, qsa_solar_times *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, false, NULL, elevation, &context);
    return status == QSA_OK ? markers_on_day(&context, day, out) : status;
}

static qsa_window window(int64_t start, int64_t end) {
    return start < end ? (qsa_window){start, end, 1} : (qsa_window){0};
}

static int64_t later(int64_t first, int64_t second) { return first > second ? first : second; }
static int64_t earlier(int64_t first, int64_t second) { return first < second ? first : second; }

static qsa_status observances(qsa_location location, const char *date, const qsa_parameters *p,
    qsa_horizon_elevation elevation, uint32_t after, uint32_t before, qsa_observances *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, true, p, elevation, &context);
    if (status != QSA_OK) return status;

    qsa_timetable today, following;
    qsa_solar_times solar;
    status = timetable_on_day(&context, day, &today);
    if (status != QSA_OK) return status;
    status = markers_on_day(&context, day, &solar);
    if (status != QSA_OK) return status;
    do {
        ++day;
    } while (!qsa_local_day_exists(context.zone, day));
    status = timetable_on_day(&context, day, &following);
    if (status != QSA_OK) return status;

    const int64_t night = following.fajr - solar.sunset;
    if (night <= 0) return QSA_UNAVAILABLE;
    const int64_t last_third = solar.sunset + night * 2 / 3;
    const int64_t after_isha = later(solar.sunset, today.isha);
    *out = (qsa_observances){
        .solar = solar,
        .duha = window(solar.sunrise + after * QSA_MINUTE_MILLIS, solar.solar_noon - before * QSA_MINUTE_MILLIS),
        .awwabin_after_maghrib = window(later(solar.sunset, today.maghrib), earlier(today.isha, following.fajr)),
        .tahajjud = window(after_isha, following.fajr),
        .preferred_tahajjud = window(later(after_isha, last_third), following.fajr),
        .middle_of_the_night = solar.sunset + night / 2,
        .last_third_of_the_night = last_third,
        .following_fajr = following.fajr,
    };
    return QSA_OK;
}

static qsa_status calendar(qsa_location location, const char *first, const char *last, const qsa_parameters *p,
    qsa_horizon_elevation elevation, qsa_dated_timetable *out, size_t capacity, size_t *required) {
    if (!required || (!out && capacity)) return QSA_INVALID_ARGUMENT;
    int32_t start, end;
    qsa_status status = qsa_parse_date(first, &start);
    if (status != QSA_OK) return status;
    status = qsa_parse_date(last, &end);
    if (status != QSA_OK) return status;
    if (end < start) return QSA_INVALID_DATE;
    const size_t count = (size_t)(end - start) + 1;
    if (!out || capacity < count) {
        *required = count;
        return out ? QSA_BUFFER_TOO_SMALL : QSA_OK;
    }

    if (!p && !valid_preset(location)) return QSA_INVALID_ARGUMENT;
    qsa_context context;
    status = init_context(location, true, p, elevation, &context);
    if (status != QSA_OK) return status;
    if (count > SIZE_MAX / sizeof *out) return QSA_INTERNAL_ERROR;
    qsa_dated_timetable *entries = malloc(count * sizeof *entries);
    if (!entries) return QSA_INTERNAL_ERROR;
    for (size_t index = 0; index < count; ++index) {
        const int32_t day = start + (int32_t)index;
        entries[index].date = qsa_date_from_day(day);
        status = timetable_on_day(&context, day, &entries[index].times);
        if (status != QSA_OK) break;
    }
    if (status == QSA_OK) {
        memcpy(out, entries, count * sizeof *entries);
        *required = count;
    }
    free(entries);
    return status;
}


qsa_status qsa_prayer_times(qsa_location location, const char *date, qsa_timetable *out) {
    return times(location, date, NULL, level_horizon, out);
}

qsa_status qsa_prayer_times_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *p, qsa_timetable *out) {
    return p ? times(location, date, p, level_horizon, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_times_at(qsa_location location, int64_t instant, qsa_dated_timetable *out) {
    return times_at(location, instant, NULL, level_horizon, out);
}

qsa_status qsa_prayer_times_at_with_parameters(qsa_location location, int64_t instant,
    const qsa_parameters *p, qsa_dated_timetable *out) {
    return p ? times_at(location, instant, p, level_horizon, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_observances(qsa_location location, const char *date, uint32_t after,
    uint32_t before, qsa_observances *out) {
    return observances(location, date, NULL, level_horizon, after, before, out);
}

qsa_status qsa_prayer_observances_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *p, uint32_t after, uint32_t before, qsa_observances *out) {
    return p ? observances(location, date, p, level_horizon, after, before, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_calendar(qsa_location location, const char *first, const char *last,
    qsa_dated_timetable *out, size_t capacity, size_t *required) {
    return calendar(location, first, last, NULL, level_horizon, out, capacity, required);
}

qsa_status qsa_prayer_calendar_with_parameters(qsa_location location, const char *first, const char *last,
    const qsa_parameters *p, qsa_dated_timetable *out, size_t capacity, size_t *required) {
    return p ? calendar(location, first, last, p, level_horizon, out, capacity, required) : QSA_INVALID_ARGUMENT;
}


qsa_status qsa_prayer_times_with_elevation(qsa_location location, const char *date,
    const qsa_parameters *p, qsa_horizon_elevation elevation, qsa_timetable *out) {
    return times(location, date, p, elevation, out);
}

qsa_status qsa_prayer_times_at_with_elevation(qsa_location location, int64_t instant,
    const qsa_parameters *p, qsa_horizon_elevation elevation, qsa_dated_timetable *out) {
    return times_at(location, instant, p, elevation, out);
}

qsa_status qsa_prayer_observances_with_elevation(qsa_location location, const char *date,
    const qsa_parameters *p, qsa_horizon_elevation elevation, uint32_t after, uint32_t before, qsa_observances *out) {
    return observances(location, date, p, elevation, after, before, out);
}

qsa_status qsa_prayer_calendar_with_elevation(qsa_location location, const char *first, const char *last,
    const qsa_parameters *p, qsa_horizon_elevation elevation, qsa_dated_timetable *out,
    size_t capacity, size_t *required) {
    return calendar(location, first, last, p, elevation, out, capacity, required);
}

qsa_status qsa_recommended_high_latitude_rule(double latitude, int32_t *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    if (!qsa_valid_coordinates(latitude, 0)) return QSA_INVALID_COORDINATES;
    *out = fabs(latitude) > 48 ? QSA_SEVENTH_OF_NIGHT : QSA_MIDDLE_OF_NIGHT;
    return QSA_OK;
}

qsa_status qsa_night_portions(const qsa_parameters *p, qsa_night_portions_result *out) {
    if (!p || !out) return QSA_INVALID_ARGUMENT;
    const double common = p->high_latitude == QSA_SEVENTH_OF_NIGHT ? 1.0 / 7 : 0.5;
    switch (p->high_latitude) {
        case QSA_MIDDLE_OF_NIGHT:
        case QSA_SEVENTH_OF_NIGHT:
            *out = (qsa_night_portions_result){common, common};
            return QSA_OK;
        case QSA_TWILIGHT_ANGLE:
            if (!valid_angle(p->fajr_angle) || !valid_angle(p->isha_angle)) return QSA_INVALID_ARGUMENT;
            *out = (qsa_night_portions_result){p->fajr_angle / 60, p->isha_angle / 60};
            return QSA_OK;
        default:
            return QSA_INVALID_ARGUMENT;
    }
}
