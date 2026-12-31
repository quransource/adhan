#ifndef QSA_ZONE_H
#define QSA_ZONE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct qsa_zone qsa_zone;

const qsa_zone *qsa_find_zone(const char *name);
int32_t qsa_local_day(const qsa_zone *zone, int64_t utc_seconds);
bool qsa_local_day_start(const qsa_zone *zone, int32_t day, int64_t *utc);
bool qsa_local_day_exists(const qsa_zone *zone, int32_t day);

#endif
