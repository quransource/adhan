#import "QSAAdhan.h"
#import "QSAAstronomy.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

NSErrorDomain const QSAAdhanErrorDomain = @"com.quransource.adhan";

static NSDate *QSADate(int64_t milliseconds) {
    return [NSDate dateWithTimeIntervalSince1970:milliseconds / 1000.0];
}

static BOOL QSAInstant(NSDate *date, int64_t *milliseconds) {
    double value = round(date.timeIntervalSince1970 * 1000.0);
    // Bound the cast before converting a floating-point value to a signed integer.
    if (!date || !isfinite(value) || value < -0x1p63 || value >= 0x1p63) return NO;
    *milliseconds = (int64_t)value;
    return YES;
}

static BOOL QSACheck(qsa_status status, NSError **error) {
    if (error) {
        *error = status == QSA_OK ? nil : [NSError errorWithDomain:QSAAdhanErrorDomain
                                                              code:status
                                                          userInfo:@{NSLocalizedDescriptionKey: @(qsa_status_message(status))}];
    }
    return status == QSA_OK;
}

static const char *QSAString(NSString *value) {
    const char *utf8 = value.UTF8String;
    if (!utf8 || strlen(utf8) != [value lengthOfBytesUsingEncoding:NSUTF8StringEncoding]) return NULL;
    return utf8;
}

@interface QSAPrayerTimes ()
- (instancetype)initWithNative:(qsa_timetable)times;
- (qsa_timetable)nativeTimes;
@end

@implementation QSAPrayerTimes {
    qsa_timetable _times;
}
- (instancetype)initWithNative:(qsa_timetable)value {
    if ((self = [super init])) {
        _times = value;
        _fajr = QSADate(value.fajr);
        _sunrise = QSADate(value.sunrise);
        _dhuhr = QSADate(value.dhuhr);
        _asr = QSADate(value.asr);
        _maghrib = QSADate(value.maghrib);
        _isha = QSADate(value.isha);
    }
    return self;
}
- (qsa_timetable)nativeTimes { return _times; }
- (NSDate *)timeForPrayer:(QSAPrayer)prayer error:(NSError **)error {
    int64_t millis;
    return QSACheck(qsa_time_for_prayer(&_times, prayer, &millis), error) ? QSADate(millis) : nil;
}
@end

@interface QSADatedPrayerTimes ()
- (instancetype)initWithNative:(qsa_dated_timetable)value;
@end
@implementation QSADatedPrayerTimes
- (instancetype)initWithNative:(qsa_dated_timetable)value {
    if ((self = [super init])) {
        _date = [NSString stringWithFormat:@"%04d-%02u-%02u", value.date.year, value.date.month, value.date.day];
        _times = [[QSAPrayerTimes alloc] initWithNative:value.times];
    }
    return self;
}
@end

@interface QSASolarMarkers ()
- (instancetype)initWithNative:(qsa_solar_times)value;
@end
@implementation QSASolarMarkers
- (instancetype)initWithNative:(qsa_solar_times)value {
    if ((self = [super init])) {
        _sunrise = QSADate(value.sunrise);
        _solarNoon = QSADate(value.solar_noon);
        _sunset = QSADate(value.sunset);
    }
    return self;
}
@end

@interface QSAPrayerWindow ()
- (instancetype)initWithNative:(qsa_window)value;
@end
@implementation QSAPrayerWindow
- (instancetype)initWithNative:(qsa_window)value {
    if ((self = [super init])) {
        _start = QSADate(value.start);
        _end = QSADate(value.end);
    }
    return self;
}
@end

static QSAPrayerWindow *QSAWindow(qsa_window value) {
    return value.available ? [[QSAPrayerWindow alloc] initWithNative:value] : nil;
}

@interface QSAPrayerObservances ()
- (instancetype)initWithNative:(qsa_observances)value;
@end
@implementation QSAPrayerObservances
- (instancetype)initWithNative:(qsa_observances)value {
    if ((self = [super init])) {
        _solar = [[QSASolarMarkers alloc] initWithNative:value.solar];
        _duha = QSAWindow(value.duha);
        _awwabinAfterMaghrib = QSAWindow(value.awwabin_after_maghrib);
        _tahajjud = QSAWindow(value.tahajjud);
        _preferredTahajjud = QSAWindow(value.preferred_tahajjud);
        _middleOfTheNight = QSADate(value.middle_of_the_night);
        _lastThirdOfTheNight = QSADate(value.last_third_of_the_night);
        _followingFajr = QSADate(value.following_fajr);
    }
    return self;
}
- (NSDate *)ishraq { return self.duha.start; }
@end

@interface QSANightTimes ()
- (instancetype)initWithNative:(qsa_night_times)value;
@end
@implementation QSANightTimes
- (instancetype)initWithNative:(qsa_night_times)value {
    if ((self = [super init])) {
        _middleOfTheNight = QSADate(value.middle_of_the_night);
        _lastThirdOfTheNight = QSADate(value.last_third_of_the_night);
    }
    return self;
}
@end

@interface QSAPrayerEvent ()
- (instancetype)initWithNative:(qsa_prayer_event)value;
@end
@implementation QSAPrayerEvent
- (instancetype)initWithNative:(qsa_prayer_event)value {
    if ((self = [super init])) {
        _prayer = (QSAPrayer)value.prayer;
        _time = QSADate(value.time);
    }
    return self;
}
@end

static QSAPrayerEvent *QSALookup(QSAPrayerTimes *times, NSDate *instant, int32_t direction, NSError **error) {
    int64_t at;
    if (!times || !QSAInstant(instant, &at)) {
        QSACheck(QSA_INVALID_ARGUMENT, error);
        return nil;
    }
    qsa_timetable table = [times nativeTimes];
    qsa_prayer_event result;
    qsa_status status = qsa_prayer_lookup(&table, at, direction, &result);
    if (status == QSA_NO_PRAYER) {
        QSACheck(QSA_OK, error);
        return nil;
    }
    return QSACheck(status, error) ? [[QSAPrayerEvent alloc] initWithNative:result] : nil;
}

@implementation QSACalculator {
    double _latitude;
    double _longitude;
    NSString *_timeZone;
    QSAMethod _method;
    QSAMadhab _madhab;
    BOOL _hasParameters;
    qsa_parameters _parameters;
    qsa_horizon_elevation _elevation;
}
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                          method:(QSAMethod)method madhab:(QSAMadhab)madhab {
    if ((self = [super init])) {
        _latitude = latitude;
        _longitude = longitude;
        _timeZone = [timeZone copy];
        _method = method;
        _madhab = madhab;
    }
    return self;
}
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                      parameters:(qsa_parameters)parameters {
    if ((self = [self initWithLatitude:latitude longitude:longitude timeZone:timeZone
                                 method:QSAMethodMuslimWorldLeague madhab:QSAMadhabHanafi])) {
        _hasParameters = YES;
        _parameters = parameters;
    }
    return self;
}

- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                      parameters:(qsa_parameters)parameters elevationFromHorizon:(qsa_horizon_elevation)elevation {
    if ((self = [self initWithLatitude:latitude longitude:longitude timeZone:timeZone parameters:parameters])) {
        _elevation = elevation;
    }
    return self;
}
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                          method:(QSAMethod)method madhab:(QSAMadhab)madhab
            elevationFromHorizon:(qsa_horizon_elevation)elevation {
    if ((self = [self initWithLatitude:latitude longitude:longitude timeZone:timeZone method:method madhab:madhab])) {
        _elevation = elevation;
    }
    return self;
}

- (qsa_location)location {
    return (qsa_location){_latitude, _longitude, QSAString(_timeZone), _method, _madhab};
}
- (QSAPrayerTimes *)prayerTimesForDate:(NSString *)date error:(NSError **)error {
    qsa_timetable result;
    qsa_status status = qsa_prayer_times_with_elevation([self location], QSAString(date),
        _hasParameters ? &_parameters : NULL, _elevation, &result);
    return QSACheck(status, error) ? [[QSAPrayerTimes alloc] initWithNative:result] : nil;
}
- (QSADatedPrayerTimes *)prayerTimesAtInstant:(NSDate *)instant error:(NSError **)error {
    int64_t at;
    if (!QSAInstant(instant, &at)) {
        QSACheck(QSA_INVALID_DATE, error);
        return nil;
    }
    qsa_dated_timetable result;
    qsa_status status = qsa_prayer_times_at_with_elevation([self location], at,
        _hasParameters ? &_parameters : NULL, _elevation, &result);
    return QSACheck(status, error) ? [[QSADatedPrayerTimes alloc] initWithNative:result] : nil;
}
- (NSArray<QSADatedPrayerTimes *> *)prayerCalendarFrom:(NSString *)first through:(NSString *)last error:(NSError **)error {
    size_t count;
    qsa_location location = [self location];
    const char *start = QSAString(first);
    const char *end = QSAString(last);
    const qsa_parameters *parameters = _hasParameters ? &_parameters : NULL;
    qsa_status status = qsa_prayer_calendar_with_elevation(location, start, end, parameters, _elevation, NULL, 0, &count);
    if (!QSACheck(status, error)) return nil;
    qsa_dated_timetable *buffer = calloc(count, sizeof(*buffer));
    if (!buffer) {
        QSACheck(QSA_INTERNAL_ERROR, error);
        return nil;
    }
    @try {
        status = qsa_prayer_calendar_with_elevation(location, start, end, parameters, _elevation, buffer, count, &count);
        if (!QSACheck(status, error)) return nil;
        NSMutableArray<QSADatedPrayerTimes *> *results = [NSMutableArray arrayWithCapacity:count];
        for (size_t index = 0; index < count; index++) {
            [results addObject:[[QSADatedPrayerTimes alloc] initWithNative:buffer[index]]];
        }
        return [results copy];
    } @finally {
        free(buffer);
    }
}
- (QSASolarMarkers *)solarMarkersForDate:(NSString *)date error:(NSError **)error {
    qsa_solar_times result;
    qsa_status status = qsa_solar_markers_with_elevation([self location], QSAString(date), _elevation, &result);
    return QSACheck(status, error) ? [[QSASolarMarkers alloc] initWithNative:result] : nil;
}
- (QSAPrayerObservances *)prayerObservancesForDate:(NSString *)date minutesAfterSunrise:(uint32_t)after
                            minutesBeforeSolarNoon:(uint32_t)before error:(NSError **)error {
    qsa_observances result;
    qsa_status status = qsa_prayer_observances_with_elevation([self location], QSAString(date),
        _hasParameters ? &_parameters : NULL, _elevation, after, before, &result);
    return QSACheck(status, error) ? [[QSAPrayerObservances alloc] initWithNative:result] : nil;
}
- (NSNumber *)qiblaDirectionWithError:(NSError **)error {
    double result;
    return QSACheck(qsa_qibla_direction(_latitude, _longitude, &result), error) ? @(result) : nil;
}
+ (QSAPrayerEvent *)currentPrayerIn:(QSAPrayerTimes *)times at:(NSDate *)instant error:(NSError **)error {
    return QSALookup(times, instant, QSA_CURRENT_PRAYER, error);
}
+ (QSAPrayerEvent *)nextPrayerIn:(QSAPrayerTimes *)times at:(NSDate *)instant error:(NSError **)error {
    return QSALookup(times, instant, QSA_NEXT_PRAYER, error);
}
+ (QSANightTimes *)sunnahTimesFor:(QSAPrayerTimes *)today following:(QSAPrayerTimes *)following error:(NSError **)error {
    if (!today || !following) {
        QSACheck(QSA_INVALID_ARGUMENT, error);
        return nil;
    }
    qsa_timetable first = [today nativeTimes], second = [following nativeTimes];
    qsa_night_times result;
    qsa_status status = qsa_sunnah_times(&first, &second, &result);
    return QSACheck(status, error) ? [[QSANightTimes alloc] initWithNative:result] : nil;
}
@end

static NSDate *QSASkyDate(qsa_sky_event event) {
    return event.available ? QSADate(event.time) : nil;
}

@interface QSASunTimes ()
- (instancetype)initWithNative:(qsa_sun_times_result)value;
@end

@implementation QSASunTimes
- (instancetype)initWithNative:(qsa_sun_times_result)value {
    if ((self = [super init])) {
        _astronomicalDawn = QSASkyDate(value.astronomical_dawn);
        _nauticalDawn = QSASkyDate(value.nautical_dawn);
        _civilDawn = QSASkyDate(value.civil_dawn);
        _sunrise = QSASkyDate(value.sunrise);
        _solarNoon = QSASkyDate(value.solar_noon);
        _sunset = QSASkyDate(value.sunset);
        _civilDusk = QSASkyDate(value.civil_dusk);
        _nauticalDusk = QSASkyDate(value.nautical_dusk);
        _astronomicalDusk = QSASkyDate(value.astronomical_dusk);
    }
    return self;
}
@end

@interface QSAMoonTimes ()
- (instancetype)initWithNative:(qsa_moon_times_result)value;
@end

@implementation QSAMoonTimes
- (instancetype)initWithNative:(qsa_moon_times_result)value {
    if ((self = [super init])) {
        _moonrise = QSASkyDate(value.moonrise);
        _moonset = QSASkyDate(value.moonset);
    }
    return self;
}
@end

@interface QSASkyPosition ()
- (instancetype)initWithNative:(qsa_sky_position_result)value;
@end

@implementation QSASkyPosition
- (instancetype)initWithNative:(qsa_sky_position_result)value {
    if ((self = [super init])) {
        _altitudeDegrees = value.altitude_degrees;
        _azimuthDegrees = value.azimuth_degrees;
    }
    return self;
}
@end

@interface QSAMoonPhase ()
- (instancetype)initWithNative:(qsa_moon_phase_result)value;
@end

@implementation QSAMoonPhase
- (instancetype)initWithNative:(qsa_moon_phase_result)value {
    if ((self = [super init])) {
        _angleDegrees = value.angle_degrees;
        _illuminatedFraction = value.illuminated_fraction;
    }
    return self;
}
@end

@interface QSAMoonQuarter ()
- (instancetype)initWithNative:(qsa_moon_quarter)value;
@end

@implementation QSAMoonQuarter
- (instancetype)initWithNative:(qsa_moon_quarter)value {
    if ((self = [super init])) {
        _phase = value.phase;
        _time = QSADate(value.time);
    }
    return self;
}
@end

@implementation QSAAstronomy
+ (QSASunTimes *)sunTimesForDate:(NSString *)date timeZone:(NSString *)zone
                        observer:(qsa_observer)observer error:(NSError **)error {
    qsa_sun_times_result result;
    if (!QSACheck(qsa_sun_times(observer, QSAString(date), QSAString(zone), &result), error)) return nil;
    return [[QSASunTimes alloc] initWithNative:result];
}

+ (QSAMoonTimes *)moonTimesForDate:(NSString *)date timeZone:(NSString *)zone
                          observer:(qsa_observer)observer error:(NSError **)error {
    qsa_moon_times_result result;
    if (!QSACheck(qsa_moon_times(observer, QSAString(date), QSAString(zone), &result), error)) return nil;
    return [[QSAMoonTimes alloc] initWithNative:result];
}

+ (QSASkyPosition *)skyPositionForBody:(QSASkyBody)body at:(NSDate *)instant
                               observer:(qsa_observer)observer error:(NSError **)error {
    int64_t at;
    if (!QSAInstant(instant, &at)) {
        QSACheck(QSA_INVALID_DATE, error);
        return nil;
    }
    qsa_sky_position_result result;
    if (!QSACheck(qsa_sky_position(body, at, observer, &result), error)) return nil;
    return [[QSASkyPosition alloc] initWithNative:result];
}

+ (QSAMoonPhase *)moonPhaseAt:(NSDate *)instant error:(NSError **)error {
    int64_t at;
    if (!QSAInstant(instant, &at)) {
        QSACheck(QSA_INVALID_DATE, error);
        return nil;
    }
    qsa_moon_phase_result result;
    if (!QSACheck(qsa_moon_phase(at, &result), error)) return nil;
    return [[QSAMoonPhase alloc] initWithNative:result];
}

+ (QSAMoonQuarter *)nextMoonQuarterAfter:(NSDate *)after error:(NSError **)error {
    int64_t at;
    if (!QSAInstant(after, &at)) {
        QSACheck(QSA_INVALID_DATE, error);
        return nil;
    }
    qsa_moon_quarter result;
    if (!QSACheck(qsa_next_moon_quarter(at, &result), error)) return nil;
    return [[QSAMoonQuarter alloc] initWithNative:result];
}
@end
