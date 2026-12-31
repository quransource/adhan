#include "civil.h"
#include "qsa_solar.h"
#include "time_zone/zone.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Preset angles and minute offsets in Fajr through Isha order. */
static const QsaSolarSettings presets[] = {
    [QSA_MUSLIM_WORLD_LEAGUE] = {.fajr_angle = 18, .isha_angle = 17, .adjustments = {0, 0, 1}},
    [QSA_EGYPTIAN] = {.fajr_angle = 19.5, .isha_angle = 17.5, .adjustments = {0, 0, 1}},
    [QSA_KARACHI] = {.fajr_angle = 18, .isha_angle = 18, .adjustments = {0, 0, 1}},
    [QSA_UMM_AL_QURA] = {.fajr_angle = 18.5, .isha_interval = 90},
    [QSA_DUBAI] = {.fajr_angle = 18.2, .isha_angle = 18.2, .adjustments = {0, -3, 3, 3, 3}},
    [QSA_MOONSIGHTING_COMMITTEE] = {.fajr_angle = 18, .isha_angle = 18,
        .adjustments = {0, 0, 5, 0, 3}, .seasonal = 1},
    [QSA_NORTH_AMERICA] = {.fajr_angle = 15, .isha_angle = 15, .adjustments = {0, 0, 1}},
    [QSA_KUWAIT] = {.fajr_angle = 18, .isha_angle = 17.5},
    [QSA_QATAR] = {.fajr_angle = 18, .isha_interval = 90},
    [QSA_SINGAPORE] = {.fajr_angle = 20, .isha_angle = 18, .adjustments = {0, 0, 1}, .rounding = 1},
    [QSA_TEHRAN] = {.fajr_angle = 17.7, .isha_angle = 14, .maghrib_angle = 4.5},
    [QSA_TURKEY] = {.fajr_angle = 18, .isha_angle = 17, .adjustments = {0, -7, 5, 4, 7}},
};

typedef struct {
    qsa_location location;
    const qsa_zone *zone;
    QsaSolarSettings settings;
} qsa_context;

typedef int32_t (*qsa_solar_calculator)(int32_t seed, const qsa_context *context, int64_t *seconds);
static const int day_offsets[] = {0, -1, 1};

static bool valid_preset(qsa_location location) {
    return location.method >= 0 && (size_t)location.method < sizeof presets / sizeof presets[0]
        && (location.madhab == QSA_SHAFI || location.madhab == QSA_HANAFI);
}

qsa_status qsa_parameters_for_method(int32_t method, int32_t madhab, qsa_parameters *out) {
    if (!out || (madhab != QSA_SHAFI && madhab != QSA_HANAFI)
        || method < QSA_CUSTOM || (method >= 0 && (size_t)method >= sizeof presets / sizeof presets[0])) {
        return QSA_INVALID_ARGUMENT;
    }
    const QsaSolarSettings selected = method == QSA_CUSTOM ? (QsaSolarSettings){0} : presets[method];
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
        || p->method < QSA_CUSTOM || (p->method >= 0 && (size_t)p->method >= sizeof presets / sizeof presets[0])
        || p->high_latitude < QSA_MIDDLE_OF_NIGHT || p->high_latitude > QSA_TWILIGHT_ANGLE
        || p->polar < QSA_POLAR_UNRESOLVED || p->polar > QSA_NEAREST_DATE
        || p->rounding < QSA_ROUND_NEAREST || p->rounding > QSA_ROUND_NONE
        || p->shafaq < QSA_SHAFAQ_GENERAL || p->shafaq > QSA_SHAFAQ_ABYAD
        || !valid_angle(p->fajr_angle) || !valid_angle(p->isha_angle) || !valid_angle(p->maghrib_angle)
        || !isfinite(p->isha_interval) || p->isha_interval < 0) return false;
    const qsa_adjustments a = p->adjustments, m = p->method_adjustments;
    *out = (QsaSolarSettings){.fajr_angle = p->fajr_angle, .isha_angle = p->isha_angle,
        .maghrib_angle = p->maghrib_angle, .isha_interval = p->isha_interval,
        .adjustments = {a.fajr + m.fajr, a.sunrise + m.sunrise, a.dhuhr + m.dhuhr,
                        a.asr + m.asr, a.maghrib + m.maghrib, a.isha + m.isha},
        .shadow = p->madhab == QSA_HANAFI ? 2 : 1, .high_latitude = p->high_latitude,
        .polar = p->polar, .rounding = p->rounding, .shafaq = p->shafaq,
        .seasonal = p->method == QSA_MOONSIGHTING_COMMITTEE};
    for (size_t i = 0; i < QSA_SOLAR_EVENT_COUNT; ++i) {
        if (!isfinite(out->adjustments[i])) return false;
    }
    return true;
}

static qsa_status init_context(qsa_location location, bool use_preset, const qsa_parameters *p,
    qsa_context *context) {
    if (!qsa_valid_utf8(location.time_zone)) return QSA_INVALID_ARGUMENT;
    if (!qsa_valid_coordinates(location.latitude, location.longitude)) return QSA_INVALID_COORDINATES;
    const qsa_zone *zone = qsa_find_zone(location.time_zone);
    if (!zone) return QSA_INVALID_TIME_ZONE;
    *context = (qsa_context){.location = location, .zone = zone};
    if (p) return apply_parameters(p, &context->settings) ? QSA_OK : QSA_INVALID_ARGUMENT;
    if (use_preset) {
        context->settings = presets[location.method];
        context->settings.shadow = location.madhab == QSA_HANAFI ? 2 : 1;
    }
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
    return qsa_engine_markers(seed, context->location.latitude, context->location.longitude, seconds);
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

static qsa_status times(qsa_location location, const char *date, const qsa_parameters *p, qsa_timetable *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, true, p, &context);
    return status == QSA_OK ? timetable_on_day(&context, day, out) : status;
}

static qsa_status times_at(qsa_location location, int64_t instant, const qsa_parameters *p, qsa_dated_timetable *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    const int64_t earliest = (int64_t)(qsa_epoch_day((qsa_date){QSA_MIN_YEAR, 1, 1}) - 1)
        * QSA_DAY_SECONDS * 1000;
    const int64_t end = (int64_t)(qsa_epoch_day((qsa_date){QSA_MAX_YEAR + 1, 1, 1}) + 1)
        * QSA_DAY_SECONDS * 1000;
    if (instant < earliest || instant >= end) return QSA_INVALID_DATE;
    qsa_context context;
    qsa_status status = init_context(location, true, p, &context);
    if (status != QSA_OK) return status;

    const int32_t day = qsa_local_day(context.zone, qsa_floor_div(instant, 1000));
    qsa_dated_timetable result = {.date = qsa_date_from_day(day)};
    status = timetable_on_day(&context, day, &result.times);
    if (status == QSA_OK) *out = result;
    return status;
}

qsa_status qsa_solar_markers(qsa_location location, const char *date, qsa_solar_times *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, false, NULL, &context);
    return status == QSA_OK ? markers_on_day(&context, day, out) : status;
}

static qsa_window window(int64_t start, int64_t end) {
    return start < end ? (qsa_window){start, end, 1} : (qsa_window){0};
}

static int64_t later(int64_t first, int64_t second) { return first > second ? first : second; }
static int64_t earlier(int64_t first, int64_t second) { return first < second ? first : second; }

static qsa_status observances(qsa_location location, const char *date, const qsa_parameters *p, uint32_t after, uint32_t before,
    qsa_observances *out) {
    if (!out || (!p && !valid_preset(location))) return QSA_INVALID_ARGUMENT;
    int32_t day;
    qsa_status status = qsa_parse_date(date, &day);
    if (status != QSA_OK) return status;
    qsa_context context;
    status = init_context(location, true, p, &context);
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
    qsa_dated_timetable *out, size_t capacity, size_t *required) {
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
    status = init_context(location, true, p, &context);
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
    return times(location, date, NULL, out);
}

qsa_status qsa_prayer_times_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *p, qsa_timetable *out) {
    return p ? times(location, date, p, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_times_at(qsa_location location, int64_t instant, qsa_dated_timetable *out) {
    return times_at(location, instant, NULL, out);
}

qsa_status qsa_prayer_times_at_with_parameters(qsa_location location, int64_t instant,
    const qsa_parameters *p, qsa_dated_timetable *out) {
    return p ? times_at(location, instant, p, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_observances(qsa_location location, const char *date, uint32_t after,
    uint32_t before, qsa_observances *out) {
    return observances(location, date, NULL, after, before, out);
}

qsa_status qsa_prayer_observances_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *p, uint32_t after, uint32_t before, qsa_observances *out) {
    return p ? observances(location, date, p, after, before, out) : QSA_INVALID_ARGUMENT;
}

qsa_status qsa_prayer_calendar(qsa_location location, const char *first, const char *last,
    qsa_dated_timetable *out, size_t capacity, size_t *required) {
    return calendar(location, first, last, NULL, out, capacity, required);
}

qsa_status qsa_prayer_calendar_with_parameters(qsa_location location, const char *first, const char *last,
    const qsa_parameters *p, qsa_dated_timetable *out, size_t capacity, size_t *required) {
    return p ? calendar(location, first, last, p, out, capacity, required) : QSA_INVALID_ARGUMENT;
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
