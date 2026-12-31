#include "civil.h"
#include <math.h>

int64_t qsa_floor_div(int64_t value, int64_t divisor) {
    return value / divisor - (value % divisor < 0);
}

bool qsa_leap_year(int32_t year) {
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

uint32_t qsa_month_days(int32_t year, uint32_t month) {
    static const uint32_t lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return lengths[month - 1] + (month == 2 && qsa_leap_year(year));
}

static int64_t year_start(int32_t year) {
    const int64_t preceding = (int64_t)year - 1;
    return preceding * 365 + qsa_floor_div(preceding, 4)
        - qsa_floor_div(preceding, 100) + qsa_floor_div(preceding, 400) - 719162;
}

int32_t qsa_epoch_day(qsa_date date) {
    static const int32_t month_start[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    return (int32_t)(year_start(date.year) + month_start[date.month - 1] + date.day - 1
        + (date.month > 2 && qsa_leap_year(date.year)));
}

qsa_date qsa_date_from_day(int32_t day) {
    /* A Gregorian cycle has exactly 146097 days. Find the year within its cycle. */
    const int32_t era = (int32_t)qsa_floor_div((int64_t)day + 719162, 146097);
    int32_t low = era * 400 + 1;
    int32_t high = low + 400;
    while (high - low > 1) {
        const int32_t middle = low + (high - low) / 2;
        if (year_start(middle) <= day) low = middle;
        else high = middle;
    }
    uint32_t month = 1;
    uint32_t remaining = (uint32_t)(day - year_start(low));
    while (remaining >= qsa_month_days(low, month)) {
        remaining -= qsa_month_days(low, month++);
    }
    return (qsa_date){low, month, remaining + 1};
}

bool qsa_valid_utf8(const char *text) {
    if (!text) return false;
    const unsigned char *bytes = (const unsigned char *)text;
    while (*bytes) {
        const unsigned char lead = *bytes++;
        if (lead < 0x80) continue;
        unsigned count;
        uint32_t code;
        uint32_t minimum;
        if (lead >= 0xc2 && lead <= 0xdf) {
            count = 1; code = lead & 0x1f; minimum = 0x80;
        } else if (lead >= 0xe0 && lead <= 0xef) {
            count = 2; code = lead & 0x0f; minimum = 0x800;
        } else if (lead >= 0xf0 && lead <= 0xf4) {
            count = 3; code = lead & 7; minimum = 0x10000;
        } else {
            return false;
        }
        for (unsigned i = 0; i < count; ++i) {
            if ((*bytes & 0xc0) != 0x80) return false;
            code = (code << 6) | (*bytes++ & 0x3f);
        }
        if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) return false;
    }
    return true;
}

qsa_status qsa_parse_date(const char *text, int32_t *day) {
    if (!qsa_valid_utf8(text)) return QSA_INVALID_ARGUMENT;
    unsigned fields[3] = {0};
    size_t position = 0;
    for (unsigned field = 0; field < 3; ++field) {
        if (field && text[position++] != '-') return QSA_INVALID_DATE;
        const unsigned width = field == 0 ? 4u : 2u;
        for (unsigned digit = 0; digit < width; ++digit) {
            const char ch = text[position++];
            if (ch < '0' || ch > '9') return QSA_INVALID_DATE;
            fields[field] = fields[field] * 10u + (unsigned)(ch - '0');
        }
    }
    const qsa_date date = {(int32_t)fields[0], fields[1], fields[2]};
    if (text[position] || date.year < QSA_MIN_YEAR || date.month < 1 || date.month > 12
        || date.day < 1 || date.day > qsa_month_days(date.year, date.month)) return QSA_INVALID_DATE;
    *day = qsa_epoch_day(date);
    return QSA_OK;
}

bool qsa_valid_coordinates(double latitude, double longitude) {
    return isfinite(latitude) && isfinite(longitude) && fabs(latitude) <= 90 && fabs(longitude) <= 180;
}
