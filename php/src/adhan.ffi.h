/* Generated from c/include/quransource_adhan.h by php/tools/generate-ffi.php. */
typedef int32_t qsa_status;
enum {
    QSA_OK = 0,
    QSA_INVALID_ARGUMENT = 1,
    QSA_INVALID_COORDINATES = 2,
    QSA_INVALID_DATE = 3,
    QSA_INVALID_TIME_ZONE = 4,
    QSA_UNAVAILABLE = 5,
    QSA_BUFFER_TOO_SMALL = 6,
    QSA_NO_PRAYER = 7,
    QSA_INTERNAL_ERROR = 8
};

enum {
    QSA_MUSLIM_WORLD_LEAGUE, QSA_EGYPTIAN, QSA_KARACHI, QSA_UMM_AL_QURA,
    QSA_DUBAI, QSA_MOONSIGHTING_COMMITTEE, QSA_NORTH_AMERICA,
    QSA_KUWAIT, QSA_QATAR, QSA_SINGAPORE, QSA_TEHRAN, QSA_TURKEY
};
enum { QSA_SHAFI, QSA_HANAFI };
enum { QSA_FAJR, QSA_DHUHR, QSA_ASR, QSA_MAGHRIB, QSA_ISHA, QSA_SUNRISE };
enum { QSA_CURRENT_PRAYER, QSA_NEXT_PRAYER };

typedef struct {
    double latitude;
    double longitude;
    const char *time_zone;
    int32_t method;
    int32_t madhab;
} qsa_location;

/* All instant fields are signed milliseconds since the Unix epoch in UTC. */
typedef struct {
    int64_t fajr, sunrise, dhuhr, asr, maghrib, isha;
} qsa_timetable;

typedef struct {
    int32_t year;
    uint32_t month, day;
} qsa_date;

typedef struct { qsa_date date; qsa_timetable times; } qsa_dated_timetable;
typedef struct { int64_t sunrise, solar_noon, sunset; } qsa_solar_times;
typedef struct { int64_t start, end; uint32_t available; } qsa_window;
typedef struct { int64_t middle_of_the_night, last_third_of_the_night; } qsa_night_times;
typedef struct { int64_t time; int32_t prayer; } qsa_prayer_event;

typedef struct {
    qsa_solar_times solar;
    qsa_window duha, awwabin_after_maghrib, tahajjud, preferred_tahajjud;
    int64_t middle_of_the_night, last_third_of_the_night, following_fajr;
} qsa_observances;

/* Returns the major ABI version. Additive functions preserve this version. */
uint32_t qsa_abi_version(void);
/* The returned message is immutable, NUL-terminated, and owned by the library. */
const char *qsa_status_message(qsa_status status);

/*
 * Pass NUL-terminated UTF-8 date and IANA time-zone strings. Date strings use
 * YYYY-MM-DD. Input and output storage belongs to the caller and must stay
 * valid, aligned, and non-overlapping for the duration of each call.
 * Out parameters are written only on success unless specified below.
 */
/* Calculates the timetable for the location's local civil date. */
qsa_status qsa_prayer_times(qsa_location location, const char *date, qsa_timetable *out);
/* Resolves an absolute instant to the location's civil date and calculates its timetable. */
qsa_status qsa_prayer_times_at(qsa_location location, int64_t instant, qsa_dated_timetable *out);
/* Returns sunrise, transit, and sunset without prayer-method offsets. */
qsa_status qsa_solar_markers(qsa_location location, const char *date, qsa_solar_times *out);
/* Ishraq is the start of Duha if available. */
qsa_status qsa_prayer_observances(qsa_location location, const char *date,
    uint32_t minutes_after_sunrise, uint32_t minutes_before_solar_noon, qsa_observances *out);
/* Returns the initial bearing clockwise from true north, in degrees. */
qsa_status qsa_qibla_direction(double latitude, double longitude, double *out);
/* Divides the night from Maghrib to the following Fajr. */
qsa_status qsa_sunnah_times(const qsa_timetable *today, const qsa_timetable *following, qsa_night_times *out);
/* Current includes an exact match. Next is strictly later. Both exclude sunrise. */
qsa_status qsa_prayer_lookup(const qsa_timetable *times, int64_t instant, int32_t direction, qsa_prayer_event *out);

/* Returns a named timetable event. QSA_SUNRISE is also accepted. */
qsa_status qsa_time_for_prayer(const qsa_timetable *times, int32_t prayer, int64_t *out);

/*
 * Inclusive date range. Query size with out == NULL and capacity == 0
 * (validates dates only). On QSA_BUFFER_TOO_SMALL, required receives the
 * necessary entry count. On other errors, the entries and required are unchanged.
 */
qsa_status qsa_prayer_calendar(qsa_location location, const char *first, const char *last,
    qsa_dated_timetable *out, size_t capacity, size_t *required);

/* Editable settings. All offsets and the Isha interval are in minutes.
 * Method adjustments precede rounding. Caller adjustments follow it.
 * Consecutive timetable events must be at least five minutes apart.
 * Set method to QSA_CUSTOM for custom angles. The method also selects the
 * seasonal Moonsighting Committee calculation when applicable. */
enum { QSA_CUSTOM = -1 };
enum { QSA_MIDDLE_OF_NIGHT, QSA_SEVENTH_OF_NIGHT, QSA_TWILIGHT_ANGLE };
enum { QSA_POLAR_UNRESOLVED, QSA_NEAREST_LATITUDE, QSA_NEAREST_DATE };
enum { QSA_ROUND_NEAREST, QSA_ROUND_UP, QSA_ROUND_NONE };
enum { QSA_SHAFAQ_GENERAL, QSA_SHAFAQ_AHMER, QSA_SHAFAQ_ABYAD };
typedef struct {
    double fajr, sunrise, dhuhr, asr, maghrib, isha;
} qsa_adjustments;
typedef struct {
    double fajr_angle, isha_angle, maghrib_angle, isha_interval;
    qsa_adjustments adjustments, method_adjustments;
    int32_t method, madhab, high_latitude, polar, rounding, shafaq;
} qsa_parameters;

/* Initializes a preset, including its method adjustments. QSA_CUSTOM starts
 * with zero angles and offsets. Select QSA_HANAFI for the default convention. */
qsa_status qsa_parameters_for_method(int32_t method, int32_t madhab, qsa_parameters *out);
/* Editable settings replace the method and madhab fields of location. */
qsa_status qsa_prayer_times_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *parameters, qsa_timetable *out);
qsa_status qsa_prayer_times_at_with_parameters(qsa_location location, int64_t instant,
    const qsa_parameters *parameters, qsa_dated_timetable *out);
qsa_status qsa_prayer_observances_with_parameters(qsa_location location, const char *date,
    const qsa_parameters *parameters, uint32_t after, uint32_t before, qsa_observances *out);
/* Same inclusive range and two-call buffer contract as qsa_prayer_calendar. */
qsa_status qsa_prayer_calendar_with_parameters(qsa_location location, const char *first,
    const char *last, const qsa_parameters *parameters, qsa_dated_timetable *out, size_t capacity, size_t *required);

/* Height above the eastern (sunrise) and western (sunset) horizons, in meters.
 * Negative values are treated as zero. Nonfinite values are invalid.
 * A NULL parameters pointer selects the location's named method and madhab.
 * Zero heights produce the same results as the corresponding original functions. */
typedef struct { double sunrise_meters, sunset_meters; } qsa_horizon_elevation;
qsa_status qsa_prayer_times_with_elevation(qsa_location location, const char *date,
    const qsa_parameters *parameters, qsa_horizon_elevation elevation, qsa_timetable *out);
qsa_status qsa_prayer_times_at_with_elevation(qsa_location location, int64_t instant,
    const qsa_parameters *parameters, qsa_horizon_elevation elevation, qsa_dated_timetable *out);
qsa_status qsa_solar_markers_with_elevation(qsa_location location, const char *date,
    qsa_horizon_elevation elevation, qsa_solar_times *out);
qsa_status qsa_prayer_observances_with_elevation(qsa_location location, const char *date,
    const qsa_parameters *parameters, qsa_horizon_elevation elevation, uint32_t after, uint32_t before,
    qsa_observances *out);
qsa_status qsa_prayer_calendar_with_elevation(qsa_location location, const char *first, const char *last,
    const qsa_parameters *parameters, qsa_horizon_elevation elevation, qsa_dated_timetable *out,
    size_t capacity, size_t *required);

/* Suggested rule for an absolute latitude above 48 degrees, in either hemisphere. */
qsa_status qsa_recommended_high_latitude_rule(double latitude, int32_t *out);
/* Returns the configured Fajr and Isha fractions of the night. */
typedef struct { double fajr, isha; } qsa_night_portions_result;
qsa_status qsa_night_portions(const qsa_parameters *parameters, qsa_night_portions_result *out);

/* Observer coordinates in decimal degrees and elevation in meters above sea level. */
typedef struct { double latitude, longitude, elevation_meters; } qsa_observer;
typedef struct { int64_t time; uint32_t available; } qsa_sky_event;
typedef struct {
    qsa_sky_event astronomical_dawn, nautical_dawn, civil_dawn, sunrise, solar_noon,
        sunset, civil_dusk, nautical_dusk, astronomical_dusk;
} qsa_sun_times_result;
typedef struct { qsa_sky_event moonrise, moonset; } qsa_moon_times_result;
typedef struct { double altitude_degrees, azimuth_degrees; } qsa_sky_position_result;
typedef struct { double angle_degrees, illuminated_fraction; } qsa_moon_phase_result;
typedef struct { int64_t time; int32_t phase; } qsa_moon_quarter;
enum { QSA_SUN, QSA_MOON };
enum { QSA_NEW_MOON, QSA_FIRST_QUARTER, QSA_FULL_MOON, QSA_LAST_QUARTER };

/* Events within the local date. An absent event has available == 0. */
qsa_status qsa_sun_times(qsa_observer observer, const char *date, const char *time_zone,
    qsa_sun_times_result *out);
qsa_status qsa_moon_times(qsa_observer observer, const char *date, const char *time_zone,
    qsa_moon_times_result *out);
/* Refraction-corrected altitude and azimuth clockwise from true north. */
qsa_status qsa_sky_position(int32_t body, int64_t instant, qsa_observer observer,
    qsa_sky_position_result *out);
/* Geocentric phase angle [0, 360) and illuminated fraction [0, 1]. */
qsa_status qsa_moon_phase(int64_t instant, qsa_moon_phase_result *out);
/* First principal lunar phase after the supplied instant. */
qsa_status qsa_next_moon_quarter(int64_t after, qsa_moon_quarter *out);
