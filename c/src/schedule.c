#include "civil.h"
#include "qsa_solar.h"

uint32_t qsa_abi_version(void) {
    return QSA_ABI_VERSION;
}

const char *qsa_status_message(qsa_status status) {
    static const char *const messages[] = {
        "success", "invalid argument", "latitude or longitude is out of range",
        "invalid date or instant", "invalid IANA time zone", "prayer times unavailable",
        "calendar output buffer too small", "no matching prayer", "internal error",
    };
    return status >= 0 && (size_t)status < sizeof messages / sizeof messages[0]
        ? messages[status] : messages[QSA_INTERNAL_ERROR];
}

qsa_status qsa_qibla_direction(double latitude, double longitude, double *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    if (!qsa_valid_coordinates(latitude, longitude)) return QSA_INVALID_COORDINATES;
    *out = qsa_engine_bearing(latitude, longitude);
    return QSA_OK;
}

static bool representable_instant(int64_t instant) {
    /* Keep the original ABI's absolute instant range for supplied timetables. */
    const int64_t start = (int64_t)qsa_epoch_day((qsa_date){-262143, 1, 1}) * QSA_DAY_SECONDS * 1000;
    const int64_t end = (int64_t)qsa_epoch_day((qsa_date){262143, 1, 1}) * QSA_DAY_SECONDS * 1000;
    return instant >= start && instant < end;
}

static qsa_status validate_timetable(const qsa_timetable *times) {
    if (!times || !(times->fajr < times->sunrise && times->sunrise < times->dhuhr
        && times->dhuhr < times->asr && times->asr < times->maghrib && times->maghrib < times->isha)) {
        return QSA_INVALID_ARGUMENT;
    }
    if (!representable_instant(times->fajr) || !representable_instant(times->isha)) return QSA_INVALID_DATE;
    return QSA_OK;
}

qsa_status qsa_sunnah_times(const qsa_timetable *today, const qsa_timetable *following, qsa_night_times *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    qsa_status status = validate_timetable(today);
    if (status != QSA_OK) return status;
    status = validate_timetable(following);
    if (status != QSA_OK) return status;
    const int64_t night = following->fajr - today->maghrib;
    if (night <= 0) return QSA_UNAVAILABLE;
    *out = (qsa_night_times){today->maghrib + night / 2, today->maghrib + night * 2 / 3};
    return QSA_OK;
}

qsa_status qsa_prayer_lookup(const qsa_timetable *times, int64_t instant, int32_t direction, qsa_prayer_event *out) {
    if (!out) return QSA_INVALID_ARGUMENT;
    const qsa_status status = validate_timetable(times);
    if (status != QSA_OK) return status;
    if (!representable_instant(instant)) return QSA_INVALID_DATE;
    if (direction != QSA_CURRENT_PRAYER && direction != QSA_NEXT_PRAYER) return QSA_INVALID_ARGUMENT;
    const int64_t prayers[] = {times->fajr, times->dhuhr, times->asr, times->maghrib, times->isha};
    const int32_t count = (int32_t)(sizeof prayers / sizeof prayers[0]);
    int32_t next = 0;
    while (next < count && prayers[next] <= instant) ++next;
    const int32_t match = direction == QSA_NEXT_PRAYER ? next : next - 1;
    if (match < 0 || match >= count) return QSA_NO_PRAYER;
    *out = (qsa_prayer_event){prayers[match], match};
    return QSA_OK;
}


qsa_status qsa_time_for_prayer(const qsa_timetable *times, int32_t prayer, int64_t *out) {
    if (!out || prayer < QSA_FAJR || prayer > QSA_SUNRISE) return QSA_INVALID_ARGUMENT;
    const qsa_status status = validate_timetable(times);
    if (status != QSA_OK) return status;
    const int64_t events[] = {times->fajr, times->dhuhr, times->asr, times->maghrib, times->isha, times->sunrise};
    *out = events[prayer];
    return QSA_OK;
}
