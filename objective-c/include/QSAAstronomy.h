#import <QSAAdhan.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(int32_t, QSASkyBody) { QSASkyBodySun = QSA_SUN, QSASkyBodyMoon = QSA_MOON };
typedef NS_ENUM(int32_t, QSAMoonQuarterName) {
    QSANewMoon = QSA_NEW_MOON, QSAFirstQuarter = QSA_FIRST_QUARTER,
    QSAFullMoon = QSA_FULL_MOON, QSALastQuarter = QSA_LAST_QUARTER
};

/// Solar events in UTC. Missing events have a nil value.
@interface QSASunTimes : NSObject
@property(nonatomic, readonly, nullable) NSDate *astronomicalDawn, *nauticalDawn, *civilDawn, *sunrise;
@property(nonatomic, readonly, nullable) NSDate *solarNoon, *sunset, *civilDusk, *nauticalDusk, *astronomicalDusk;
- (instancetype)init NS_UNAVAILABLE;
@end

/// First lunar rise and set on a local date. Missing events have a nil value.
@interface QSAMoonTimes : NSObject
@property(nonatomic, readonly, nullable) NSDate *moonrise, *moonset;
- (instancetype)init NS_UNAVAILABLE;
@end

/// Apparent altitude and azimuth clockwise from true north, in degrees.
@interface QSASkyPosition : NSObject
@property(nonatomic, readonly) double altitudeDegrees, azimuthDegrees;
- (instancetype)init NS_UNAVAILABLE;
@end

/// Geocentric phase angle in degrees and illuminated fraction from zero to one.
@interface QSAMoonPhase : NSObject
@property(nonatomic, readonly) double angleDegrees, illuminatedFraction;
- (instancetype)init NS_UNAVAILABLE;
@end

/// Principal lunar phase and its absolute instant.
@interface QSAMoonQuarter : NSObject
@property(nonatomic, readonly) QSAMoonQuarterName phase;
@property(nonatomic, readonly) NSDate *time;
- (instancetype)init NS_UNAVAILABLE;
@end

/// Sun and Moon calculations. The observer uses decimal degrees and meters above sea level.
@interface QSAAstronomy : NSObject
/// Calculates sunrise, solar transit, sunset, and twilight within the local date.
+ (nullable QSASunTimes *)sunTimesForDate:(NSString *)date timeZone:(NSString *)zone
                                observer:(qsa_observer)observer error:(NSError **)error;
/// Calculates the first lunar rise and set within the local date.
+ (nullable QSAMoonTimes *)moonTimesForDate:(NSString *)date timeZone:(NSString *)zone
                                  observer:(qsa_observer)observer error:(NSError **)error;
/// Calculates the apparent position of the Sun or Moon at an absolute instant.
+ (nullable QSASkyPosition *)skyPositionForBody:(QSASkyBody)body at:(NSDate *)instant
                                       observer:(qsa_observer)observer error:(NSError **)error;
/// Calculates the Moon's phase angle and illuminated fraction.
+ (nullable QSAMoonPhase *)moonPhaseAt:(NSDate *)instant error:(NSError **)error;
/// Finds the next principal lunar phase.
+ (nullable QSAMoonQuarter *)nextMoonQuarterAfter:(NSDate *)after error:(NSError **)error;
@end

NS_ASSUME_NONNULL_END
