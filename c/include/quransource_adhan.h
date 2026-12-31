#ifndef QURANSOURCE_ADHAN_H
#define QURANSOURCE_ADHAN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(QSA_BUILD_SHARED) && defined(_WIN32)
#define QSA_API __declspec(dllexport)
#elif defined(QSA_BUILD_SHARED) && (defined(__GNUC__) || defined(__clang__))
#define QSA_API __attribute__((visibility("default")))
#else
#define QSA_API
#endif

#define QSA_ABI_VERSION UINT32_C(1)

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
enum { QSA_FAJR, QSA_DHUHR, QSA_ASR, QSA_MAGHRIB, QSA_ISHA };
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

QSA_API uint32_t qsa_abi_version(void);
/* The returned message is immutable, NUL-terminated, and owned by the library. */
QSA_API const char *qsa_status_message(qsa_status status);

/*
 * Pass NUL-terminated UTF-8 date and IANA time-zone strings. Date strings use
 * YYYY-MM-DD. Input and output storage belongs to the caller and must stay
 * valid, aligned, and non-overlapping for the duration of each call.
 * Out parameters are written only on success unless specified below.
 */
QSA_API qsa_status qsa_prayer_times(qsa_location location, const char *date, qsa_timetable *out);
QSA_API qsa_status qsa_prayer_times_at(qsa_location location, int64_t instant, qsa_dated_timetable *out);
QSA_API qsa_status qsa_solar_markers(qsa_location location, const char *date, qsa_solar_times *out);
/* Ishraq is the start of Duha if available. Witr shares the Tahajjud window. */
QSA_API qsa_status qsa_prayer_observances(qsa_location location, const char *date,
    uint32_t minutes_after_sunrise, uint32_t minutes_before_solar_noon, qsa_observances *out);
QSA_API qsa_status qsa_qibla_direction(double latitude, double longitude, double *out);
QSA_API qsa_status qsa_sunnah_times(const qsa_timetable *today, const qsa_timetable *following, qsa_night_times *out);
QSA_API qsa_status qsa_prayer_lookup(const qsa_timetable *times, int64_t instant, int32_t direction, qsa_prayer_event *out);

/*
 * Inclusive date range. Query size with out == NULL and capacity == 0
 * (validates dates only). On QSA_BUFFER_TOO_SMALL, required receives the
 * necessary entry count. On other errors, the entries and required are unchanged.
 */
QSA_API qsa_status qsa_prayer_calendar(qsa_location location, const char *first, const char *last,
    qsa_dated_timetable *out, size_t capacity, size_t *required);

#undef QSA_API

#ifdef __cplusplus
}
#endif
#endif
