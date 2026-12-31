#import "QSAAdhan.h"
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
