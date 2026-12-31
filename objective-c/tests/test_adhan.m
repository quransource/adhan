#import "QSAAdhan.h"
#import "QSAAstronomy.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%d: %s\n", __LINE__, #expr); exit(1); } } while (0)

int main(void) {
    @autoreleasepool {
        QSACalculator *calculator = [[QSACalculator alloc] initWithLatitude:24.8607 longitude:67.0011
                                                                    timeZone:@"Asia/Karachi" method:QSAMethodKarachi madhab:QSAMadhabHanafi];
        NSError *error = nil;
        QSAPrayerTimes *times = [calculator prayerTimesForDate:@"2027-01-01" error:&error];
        CHECK(times != nil && error == nil && times.fajr.timeIntervalSince1970 == 1798764900);
        CHECK([[times timeForPrayer:QSAPrayerSunrise error:&error] isEqualToDate:times.sunrise]);
        const qsa_observer observer = {24.8607, 67.0011, 0};
        NSDate *skyTime = [NSDate dateWithTimeIntervalSince1970:1798804800];
        QSASunTimes *sun = [QSAAstronomy sunTimesForDate:@"2027-01-01" timeZone:@"Asia/Karachi"
                                             observer:observer error:&error];
        CHECK(fabs(sun.sunrise.timeIntervalSince1970 - 1798769796.439) < 2 && error == nil);
        QSAMoonTimes *moon = [QSAAstronomy moonTimesForDate:@"2027-01-01" timeZone:@"Asia/Karachi"
                                                observer:observer error:&error];
        CHECK(fabs(moon.moonrise.timeIntervalSince1970 - 1798749211.813) < 2 && error == nil);
        QSASkyPosition *position = [QSAAstronomy skyPositionForBody:QSASkyBodyMoon at:skyTime observer:observer error:&error];
        CHECK(fabs(position.altitudeDegrees + 52.83878) < 0.03 && error == nil);
        QSAMoonPhase *phase = [QSAAstronomy moonPhaseAt:skyTime error:&error];
        CHECK(fabs(phase.illuminatedFraction - 0.33021) < 0.001 && error == nil);
        QSAMoonQuarter *quarter = [QSAAstronomy nextMoonQuarterAfter:skyTime error:&error];
        CHECK(quarter.phase == QSANewMoon && fabs(quarter.time.timeIntervalSince1970 - 1799353505.910) < 2);
        qsa_parameters parameters;
        CHECK(qsa_parameters_for_method(QSA_KARACHI, QSA_HANAFI, &parameters) == QSA_OK);
        parameters.adjustments.fajr = 3;
        QSACalculator *custom = [[QSACalculator alloc] initWithLatitude:24.8607 longitude:67.0011
                                                                    timeZone:@"Asia/Karachi" parameters:parameters];
        QSAPrayerTimes *adjusted = [custom prayerTimesForDate:@"2027-01-01" error:&error];
        CHECK([adjusted.fajr timeIntervalSinceDate:times.fajr] == 180 && error == nil);
        CHECK([[custom prayerTimesAtInstant:skyTime error:&error].times.fajr isEqualToDate:adjusted.fajr]);
        NSArray<QSADatedPrayerTimes *> *customCalendar =
            [custom prayerCalendarFrom:@"2027-01-01" through:@"2027-01-01" error:&error];
        CHECK([customCalendar[0].times.fajr isEqualToDate:adjusted.fajr]);
        QSAPrayerObservances *customWindows = [custom prayerObservancesForDate:@"2027-01-01" minutesAfterSunrise:20
            minutesBeforeSolarNoon:10 error:&error];
        CHECK([customWindows.followingFajr isEqualToDate:[custom prayerTimesForDate:@"2027-01-02" error:&error].fajr]);
        NSDate *at = [NSDate dateWithTimeIntervalSince1970:1798747200];
        QSADatedPrayerTimes *dated = [calculator prayerTimesAtInstant:at error:&error];
        CHECK([dated.date isEqualToString:@"2027-01-01"] && [dated.times.fajr isEqualToDate:times.fajr]);
        NSArray<QSADatedPrayerTimes *> *calendar = [calculator prayerCalendarFrom:@"2028-02-28" through:@"2028-03-01" error:&error];
        CHECK(calendar.count == 3 && [calendar[1].date isEqualToString:@"2028-02-29"]);
        QSAPrayerObservances *windows = [calculator prayerObservancesForDate:@"2027-01-01" minutesAfterSunrise:20
                                                       minutesBeforeSolarNoon:10 error:&error];
        CHECK([windows.ishraq timeIntervalSinceDate:windows.solar.sunrise] == 1200 && windows.witr != nil);
        CHECK([QSACalculator currentPrayerIn:times at:times.sunrise error:&error].prayer == QSAPrayerFajr && error == nil);
        CHECK([QSACalculator nextPrayerIn:times at:times.isha error:&error] == nil && error == nil);
        QSAPrayerTimes *following = [calculator prayerTimesForDate:@"2027-01-02" error:&error];
        CHECK([QSACalculator sunnahTimesFor:times following:following error:&error] != nil && error == nil);
        CHECK(isfinite([calculator qiblaDirectionWithError:&error].doubleValue) && error == nil);
        CHECK([calculator solarMarkersForDate:@"2027-02-29" error:&error] == nil && error.code == QSA_INVALID_DATE);
    }
    return 0;
}
