#ifndef QSA_SOLAR_H
#define QSA_SOLAR_H

#include <stdint.h>

enum {
    QSA_FAJR, QSA_SUNRISE, QSA_DHUHR, QSA_ASR, QSA_MAGHRIB, QSA_ISHA,
    QSA_EVENT_COUNT
};

typedef struct {
    double fajr_angle, isha_angle, maghrib_angle;
    double isha_interval;
    /* Minutes indexed by the event constants above. */
    double adjustments[QSA_EVENT_COUNT];
    int32_t shadow;         /* 1 for Shafi, 2 for Hanafi */
    int32_t high_latitude;  /* 0 middle, 1 seventh, 2 angle */
    int32_t polar;          /* 0 unresolved, 1 nearest latitude, 2 nearest date */
    int32_t rounding;       /* 0 nearest minute, 1 up, 2 whole seconds */
    int32_t seasonal;       /* 1 to use the seasonal twilight model */
    int32_t shafaq;         /* 0 general, 1 red, 2 white */
} QsaSolarSettings;

/*
 * Compute six UTC times in seconds from the supplied UTC midnight.
 * solstice_day identifies the most recent nominal winter solstice, with
 * epoch_day and solstice_day both counted from 1970-01-01.
 * Returns 1 when all six events are finite and strictly ordered.
 */
int32_t qsa_engine_calculate(int32_t epoch_day, int32_t solstice_day,
    double latitude, double longitude, QsaSolarSettings settings,
    int64_t times[QSA_EVENT_COUNT]);

/* Sunrise, transit, and sunset, rounded to the nearest minute. */
int32_t qsa_engine_markers(int32_t epoch_day, double latitude, double longitude, int64_t times[3]);

double qsa_engine_bearing(double latitude, double longitude);

#endif
