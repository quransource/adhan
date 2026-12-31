#include "qsa_astronomy.h"
#include "astronomy/astronomy.h"

#include <math.h>

static const double unix_j2000 = 946728000000.0;
static const double day_millis = 86400000.0;

static astro_time_t to_time(double millis) {
    return Astronomy_TimeFromDays((millis - unix_j2000) / day_millis);
}

static double to_millis(astro_time_t time) {
    return time.ut * day_millis + unix_j2000;
}

static astro_observer_t to_observer(QsaAstroObserver observer) {
    return Astronomy_MakeObserver(observer.latitude, observer.longitude, observer.elevation);
}

static int32_t event(astro_search_result_t search, double start, double end, double *result) {
    if (search.status == ASTRO_SEARCH_FAILURE) {
        *result = NAN;
        return 1;
    }
    if (search.status != ASTRO_SUCCESS) return 0;
    const double time = to_millis(search.time);
    *result = time >= start && time < end ? time : NAN;
    return 1;
}

int32_t qsa_engine_sun_times(QsaAstroObserver location, double start, double end, double result[9]) {
    const astro_time_t from = to_time(start);
    const astro_observer_t observer = to_observer(location);
    const double days = (end - start) / day_millis;
    const double angles[] = {-18, -12, -6};
    for (int i = 0; i < 3; ++i) {
        if (!event(Astronomy_SearchAltitude(BODY_SUN, observer, DIRECTION_RISE, from, days, angles[i]),
            start, end, &result[i])) return 0;
        if (!event(Astronomy_SearchAltitude(BODY_SUN, observer, DIRECTION_SET, from, days, angles[i]),
            start, end, &result[8 - i])) return 0;
    }
    const astro_hour_angle_t noon = Astronomy_SearchHourAngle(BODY_SUN, observer, 0, from);
    const astro_search_result_t transit = {noon.status, noon.time};
    return event(Astronomy_SearchRiseSet(BODY_SUN, observer, DIRECTION_RISE, from, days), start, end, &result[3])
        && event(transit, start, end, &result[4])
        && event(Astronomy_SearchRiseSet(BODY_SUN, observer, DIRECTION_SET, from, days), start, end, &result[5]);
}

int32_t qsa_engine_moon_times(QsaAstroObserver location, double start, double end, double result[2]) {
    const astro_time_t from = to_time(start);
    const astro_observer_t observer = to_observer(location);
    const double days = (end - start) / day_millis;
    return event(Astronomy_SearchRiseSet(BODY_MOON, observer, DIRECTION_RISE, from, days), start, end, &result[0])
        && event(Astronomy_SearchRiseSet(BODY_MOON, observer, DIRECTION_SET, from, days), start, end, &result[1]);
}

int32_t qsa_engine_sky_position(int32_t body, double instant, QsaAstroObserver location, double result[2]) {
    if (body != 0 && body != 1) return 0;
    const astro_observer_t observer = to_observer(location);
    astro_time_t time = to_time(instant);
    const astro_equatorial_t equator = Astronomy_Equator(body == 0 ? BODY_SUN : BODY_MOON,
        &time, observer, EQUATOR_OF_DATE, ABERRATION);
    if (equator.status != ASTRO_SUCCESS) return 0;
    const astro_horizon_t horizontal = Astronomy_Horizon(&time, observer, equator.ra, equator.dec, REFRACTION_NORMAL);
    result[0] = horizontal.altitude;
    result[1] = horizontal.azimuth;
    return isfinite(result[0]) && isfinite(result[1]);
}

int32_t qsa_engine_moon_phase(double instant, double result[2]) {
    const astro_time_t time = to_time(instant);
    const astro_angle_result_t angle = Astronomy_MoonPhase(time);
    const astro_illum_t illumination = Astronomy_Illumination(BODY_MOON, time);
    if (angle.status != ASTRO_SUCCESS || illumination.status != ASTRO_SUCCESS) return 0;
    result[0] = angle.angle;
    result[1] = illumination.phase_fraction;
    return 1;
}

int32_t qsa_engine_next_moon_quarter(double after, int32_t *phase, double *time) {
    const astro_moon_quarter_t quarter = Astronomy_SearchMoonQuarter(to_time(after));
    if (quarter.status != ASTRO_SUCCESS) return 0;
    *time = to_millis(quarter.time);
    *phase = quarter.quarter;
    return 1;
}
