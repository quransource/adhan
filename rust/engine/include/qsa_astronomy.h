#ifndef QSA_ASTRONOMY_ENGINE_H
#define QSA_ASTRONOMY_ENGINE_H

#include <stdint.h>

typedef struct { double latitude, longitude, elevation; } QsaAstroObserver;

/* Instants are Unix milliseconds. Missing daily events are represented by NaN.
 * Returns one on success. Array lengths are 9 for Sun, 2 for Moon, 2 for position
 * (altitude then azimuth), and 2 for phase (angle then illuminated fraction). */
int32_t qsa_engine_sun_times(QsaAstroObserver observer, double start, double end, double result[9]);
int32_t qsa_engine_moon_times(QsaAstroObserver observer, double start, double end, double result[2]);
int32_t qsa_engine_sky_position(int32_t body, double instant, QsaAstroObserver observer, double result[2]);
int32_t qsa_engine_moon_phase(double instant, double result[2]);
int32_t qsa_engine_next_moon_quarter(double after, int32_t *phase, double *time);

#endif
