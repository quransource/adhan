#include "zone.h"
#include "civil.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

typedef struct { int64_t instant; int32_t offset; } qsa_transition;

/* The month rule uses fields a, b, c for month, week and weekday. Both
 * day-of-year rules use field a, with or without counting leap day. */
typedef struct { int32_t kind, a, b, c, second; } qsa_rule;
enum { QSA_FIXED, QSA_MONTH_WEEKDAY, QSA_JULIAN_WITHOUT_LEAP, QSA_DAY_OF_YEAR };

struct qsa_zone {
    size_t start, count;
    int32_t initial;
    bool future;
    int32_t standard, daylight;
    qsa_rule begin, end;
};

typedef struct { const char *name; size_t index; } qsa_zone_name;
#include "data.inc"

const qsa_zone *qsa_find_zone(const char *name) {
    size_t begin = 0, end = sizeof names / sizeof names[0];
    while (begin < end) {
        const size_t middle = begin + (end - begin) / 2;
        const int order = strcmp(name, names[middle].name);
        if (order == 0) return &zones[names[middle].index];
        if (order < 0) end = middle;
        else begin = middle + 1;
    }
    return NULL;
}

static int64_t rule_instant(int32_t year, qsa_rule rule, int32_t previous_offset) {
    int32_t day;
    if (rule.kind == QSA_MONTH_WEEKDAY) {
        const uint32_t month = (uint32_t)rule.a;
        const int32_t first = qsa_epoch_day((qsa_date){year, month, 1});
        const int32_t weekday = ((first + 4) % 7 + 7) % 7;
        int32_t date = (rule.c - weekday + 7) % 7 + (rule.b - 1) * 7;
        if (date >= (int32_t)qsa_month_days(year, month)) date -= 7;
        day = first + date;
    } else {
        day = qsa_epoch_day((qsa_date){year, 1, 1}) + rule.a;
        if (rule.kind == QSA_JULIAN_WITHOUT_LEAP) {
            day += (rule.a >= 60 && qsa_leap_year(year)) - 1;
        }
    }
    return (int64_t)day * QSA_DAY_SECONDS + rule.second - previous_offset;
}

typedef struct { int32_t offset; int64_t next; } qsa_offset_span;

static qsa_offset_span recurring_span(const qsa_zone *zone, int64_t utc) {
    qsa_offset_span span = {zone->standard, INT64_MAX};
    if (zone->begin.kind == QSA_FIXED) return span;
    const int32_t year = qsa_date_from_day((int32_t)qsa_floor_div(utc, QSA_DAY_SECONDS)).year;
    int64_t previous = INT64_MIN;
    for (int32_t candidate = year - 1; candidate <= year + 1; ++candidate) {
        const qsa_transition rules[] = {
            {rule_instant(candidate, zone->begin, zone->standard), zone->daylight},
            {rule_instant(candidate, zone->end, zone->daylight), zone->standard},
        };
        for (size_t i = 0; i < 2; ++i) {
            const qsa_transition rule = rules[i];
            if (rule.instant <= utc && rule.instant > previous) {
                previous = rule.instant;
                span.offset = rule.offset;
            }
            if (rule.instant > utc && rule.instant < span.next) span.next = rule.instant;
        }
    }
    return span;
}

static qsa_offset_span offset_span(const qsa_zone *zone, int64_t utc) {
    size_t begin = zone->start, end = begin + zone->count;
    const size_t limit = end;
    while (begin < end) {
        const size_t middle = begin + (end - begin) / 2;
        if (transitions[middle].instant <= utc) begin = middle + 1;
        else end = middle;
    }
    if (begin == limit && zone->future) return recurring_span(zone, utc);
    const int32_t offset = begin == zone->start ? zone->initial : transitions[begin - 1].offset;
    return (qsa_offset_span){offset, begin < limit ? transitions[begin].instant : INT64_MAX};
}

int32_t qsa_local_day(const qsa_zone *zone, int64_t utc_seconds) {
    return (int32_t)qsa_floor_div(utc_seconds + offset_span(zone, utc_seconds).offset, QSA_DAY_SECONDS);
}

bool qsa_local_day_start(const qsa_zone *zone, int32_t day, int64_t *utc) {
    const int64_t midnight = (int64_t)day * QSA_DAY_SECONDS;
    const int64_t end = midnight + 2 * QSA_DAY_SECONDS;
    /* IANA UTC offsets are less than one day. Test each overlapping UTC span. */
    for (int64_t start = midnight - QSA_DAY_SECONDS; start < end;) {
        const qsa_offset_span span = offset_span(zone, start);
        const int64_t next = span.next < end ? span.next : end;
        const int64_t local_start = start + span.offset;
        const int64_t local_end = next + span.offset;
        if (local_start < midnight + QSA_DAY_SECONDS && local_end > midnight) {
            *utc = local_start >= midnight ? start : midnight - span.offset;
            return true;
        }
        start = next;
    }
    return false;
}


bool qsa_local_day_exists(const qsa_zone *zone, int32_t day) {
    int64_t start;
    return qsa_local_day_start(zone, day, &start);
}
