#import <Foundation/Foundation.h>
#include <quransource_adhan.h>

NS_ASSUME_NONNULL_BEGIN

FOUNDATION_EXPORT NSErrorDomain const QSAAdhanErrorDomain;

typedef NS_ENUM(int32_t, QSAMethod) {
    QSAMethodMuslimWorldLeague = QSA_MUSLIM_WORLD_LEAGUE, QSAMethodEgyptian = QSA_EGYPTIAN,
    QSAMethodKarachi = QSA_KARACHI, QSAMethodUmmAlQura = QSA_UMM_AL_QURA, QSAMethodDubai = QSA_DUBAI,
    QSAMethodMoonsightingCommittee = QSA_MOONSIGHTING_COMMITTEE, QSAMethodNorthAmerica = QSA_NORTH_AMERICA,
    QSAMethodKuwait = QSA_KUWAIT, QSAMethodQatar = QSA_QATAR, QSAMethodSingapore = QSA_SINGAPORE,
    QSAMethodTehran = QSA_TEHRAN, QSAMethodTurkey = QSA_TURKEY,
};
typedef NS_ENUM(int32_t, QSAMadhab) { QSAMadhabShafi = QSA_SHAFI, QSAMadhabHanafi = QSA_HANAFI };
typedef NS_ENUM(int32_t, QSAPrayer) {
    QSAPrayerFajr = QSA_FAJR, QSAPrayerDhuhr = QSA_DHUHR, QSAPrayerAsr = QSA_ASR,
    QSAPrayerMaghrib = QSA_MAGHRIB, QSAPrayerIsha = QSA_ISHA, QSAPrayerSunrise = QSA_SUNRISE,
};

@interface QSAPrayerTimes : NSObject
@property(nonatomic, readonly) NSDate *fajr;
@property(nonatomic, readonly) NSDate *sunrise;
@property(nonatomic, readonly) NSDate *dhuhr;
@property(nonatomic, readonly) NSDate *asr;
@property(nonatomic, readonly) NSDate *maghrib;
@property(nonatomic, readonly) NSDate *isha;
/// Returns a named prayer or sunrise instant from the timetable.
- (nullable NSDate *)timeForPrayer:(QSAPrayer)prayer error:(NSError **)error;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSADatedPrayerTimes : NSObject
@property(nonatomic, readonly) NSString *date;
@property(nonatomic, readonly) QSAPrayerTimes *times;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSASolarMarkers : NSObject
@property(nonatomic, readonly) NSDate *sunrise;
@property(nonatomic, readonly) NSDate *solarNoon;
@property(nonatomic, readonly) NSDate *sunset;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSAPrayerWindow : NSObject
@property(nonatomic, readonly) NSDate *start;
@property(nonatomic, readonly) NSDate *end;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSANightTimes : NSObject
@property(nonatomic, readonly) NSDate *middleOfTheNight;
@property(nonatomic, readonly) NSDate *lastThirdOfTheNight;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSAPrayerObservances : NSObject
@property(nonatomic, readonly) QSASolarMarkers *solar;
@property(nonatomic, readonly, nullable) NSDate *ishraq;
@property(nonatomic, readonly, nullable) QSAPrayerWindow *duha;
@property(nonatomic, readonly, nullable) QSAPrayerWindow *awwabinAfterMaghrib;
@property(nonatomic, readonly, nullable) QSAPrayerWindow *tahajjud;
@property(nonatomic, readonly, nullable) QSAPrayerWindow *preferredTahajjud;
@property(nonatomic, readonly) NSDate *middleOfTheNight;
@property(nonatomic, readonly) NSDate *lastThirdOfTheNight;
@property(nonatomic, readonly) NSDate *followingFajr;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSAPrayerEvent : NSObject
@property(nonatomic, readonly) QSAPrayer prayer;
@property(nonatomic, readonly) NSDate *time;
- (instancetype)init NS_UNAVAILABLE;
@end

@interface QSACalculator : NSObject
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                          method:(QSAMethod)method madhab:(QSAMadhab)madhab NS_DESIGNATED_INITIALIZER;
/// Creates a calculator with a copy of the supplied editable settings.
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                      parameters:(qsa_parameters)parameters;
/// Creates a calculator with configured eastern and western horizon heights in meters.
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                      parameters:(qsa_parameters)parameters elevationFromHorizon:(qsa_horizon_elevation)elevation;
- (instancetype)initWithLatitude:(double)latitude longitude:(double)longitude timeZone:(NSString *)timeZone
                          method:(QSAMethod)method madhab:(QSAMadhab)madhab
            elevationFromHorizon:(qsa_horizon_elevation)elevation;
- (instancetype)init NS_UNAVAILABLE;
/// Calculates the timetable for a local date in YYYY-MM-DD format.
- (nullable QSAPrayerTimes *)prayerTimesForDate:(NSString *)date error:(NSError **)error;
/// Resolves the instant to the location’s civil date and calculates the timetable.
- (nullable QSADatedPrayerTimes *)prayerTimesAtInstant:(NSDate *)instant error:(NSError **)error;
/// Calculates every local date in the inclusive range.
- (nullable NSArray<QSADatedPrayerTimes *> *)prayerCalendarFrom:(NSString *)first through:(NSString *)last
                                                         error:(NSError **)error;
/// Returns sunrise, solar transit, and sunset without prayer adjustments.
- (nullable QSASolarMarkers *)solarMarkersForDate:(NSString *)date error:(NSError **)error;
/// Returns voluntary prayer windows with the supplied morning buffers in minutes.
- (nullable QSAPrayerObservances *)prayerObservancesForDate:(NSString *)date
                                       minutesAfterSunrise:(uint32_t)after
                                     minutesBeforeSolarNoon:(uint32_t)before error:(NSError **)error;
/// Returns the Qibla bearing clockwise from true north in degrees.
- (nullable NSNumber *)qiblaDirectionWithError:(NSError **)error;
/// Returns the latest obligatory prayer at or before the instant, or nil without an error.
+ (nullable QSAPrayerEvent *)currentPrayerIn:(QSAPrayerTimes *)times at:(NSDate *)instant error:(NSError **)error;
/// Returns the next obligatory prayer strictly after the instant, or nil without an error.
+ (nullable QSAPrayerEvent *)nextPrayerIn:(QSAPrayerTimes *)times at:(NSDate *)instant error:(NSError **)error;
/// Divides the night from the supplied Maghrib to the following Fajr.
+ (nullable QSANightTimes *)sunnahTimesFor:(QSAPrayerTimes *)today
                                following:(QSAPrayerTimes *)following error:(NSError **)error;
@end

NS_ASSUME_NONNULL_END
