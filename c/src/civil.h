#ifndef QSA_CIVIL_H
#define QSA_CIVIL_H

#include "quransource_adhan.h"
#include <stdbool.h>

#define QSA_MIN_YEAR 100
#define QSA_MAX_YEAR 9999
#define QSA_DAY_SECONDS INT64_C(86400)
#define QSA_MINUTE_MILLIS INT64_C(60000)

int64_t qsa_floor_div(int64_t value, int64_t divisor);
bool qsa_leap_year(int32_t year);
uint32_t qsa_month_days(int32_t year, uint32_t month);
int32_t qsa_epoch_day(qsa_date date);
qsa_date qsa_date_from_day(int32_t day);
qsa_status qsa_parse_date(const char *text, int32_t *day);
bool qsa_valid_utf8(const char *text);
bool qsa_valid_coordinates(double latitude, double longitude);

#endif
