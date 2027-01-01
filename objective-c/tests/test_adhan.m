#import "QSAAdhan.h"
#import "QSAAstronomy.h"
#include "../../c/tests/fixtures.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "%d: %s\n", __LINE__, #expr); exit(1); } } while (0)

static void check_event(QSAPrayerTimes *times, QSAPrayerEvent *event, int32_t expected, const char *name) {
    if (expected == FIXTURE_NO_PRAYER) {
        require_fixture(event == nil, name);
    } else {
        NSError *error = nil;
        NSDate *time = [times timeForPrayer:(QSAPrayer)expected error:&error];
        require_fixture(event != nil && event.prayer == (QSAPrayer)expected && [event.time isEqualToDate:time]
            && error == nil, name);
    }
}

static void check_fixtures(const char *directory, QSAPrayerTimes *times) {
    FILE *lookups = open_csv(directory, "prayer-lookups.csv");
    lookup_fixture lookup;
    while (read_lookup(lookups, &lookup)) {
        NSError *error = nil;
        NSDate *anchor = [times timeForPrayer:(QSAPrayer)lookup.anchor error:&error];
        require_fixture(anchor != nil && error == nil, lookup.name);
        NSDate *at = [anchor dateByAddingTimeInterval:(double)lookup.offset / 1000];
        QSAPrayerEvent *current = [QSACalculator currentPrayerIn:times at:at error:&error];
        require_fixture(error == nil, lookup.name);
        check_event(times, current, lookup.current, lookup.name);
        QSAPrayerEvent *next = [QSACalculator nextPrayerIn:times at:at error:&error];
        require_fixture(error == nil, lookup.name);
        check_event(times, next, lookup.next, lookup.name);
    }
    CHECK(!ferror(lookups));
    CHECK(fclose(lookups) == 0);

    FILE *quarters = open_csv(directory, "moon-quarters.csv");
    quarter_fixture row;
    while (read_quarter(quarters, &row)) {
        NSError *error = nil;
        NSDate *after = [NSDate dateWithTimeIntervalSince1970:(double)row.after / 1000];
        QSAMoonQuarter *actual = [QSAAstronomy nextMoonQuarterAfter:after error:&error];
        require_fixture(actual != nil && error == nil && actual.phase == (QSAMoonQuarterName)row.phase, row.name);
        require_fixture([actual.time compare:after] == NSOrderedDescending
            && llabs(llround(actual.time.timeIntervalSince1970 * 1000) - row.time) <= 2000, row.name);
    }
    CHECK(!ferror(quarters));
    CHECK(fclose(quarters) == 0);
}

static void check_observances(const char *directory) {
    FILE *fixture = open_csv(directory, "observances.csv");
    observance_fixture row;
    while (read_observance(fixture, &row)) {
        NSError *error = nil;
        QSACalculator *app = [[QSACalculator alloc] initWithLatitude:row.latitude longitude:row.longitude
            timeZone:[NSString stringWithUTF8String:row.zone] method:QSAMethodKarachi madhab:QSAMadhabHanafi];
        NSString *date = [NSString stringWithUTF8String:row.date];
        QSAPrayerObservances *windows = [app prayerObservancesForDate:date minutesAfterSunrise:row.after
            minutesBeforeSolarNoon:row.before error:&error];
        require_fixture(windows != nil && error == nil, row.name);
        QSASolarMarkers *solar = [app solarMarkersForDate:date error:&error];
        require_fixture(solar != nil && error == nil, row.name);
        QSAPrayerTimes *today = [app prayerTimesForDate:date error:&error];
        QSAPrayerTimes *following = [app prayerTimesForDate:[NSString stringWithUTF8String:row.following_date] error:&error];
        require_fixture(today != nil && following != nil && error == nil, row.name);
        require_fixture([windows.solar.sunrise isEqualToDate:solar.sunrise]
            && [windows.solar.solarNoon isEqualToDate:solar.solarNoon]
            && [windows.solar.sunset isEqualToDate:solar.sunset], row.name);
        require_fixture(fabs(solar.sunrise.timeIntervalSince1970 - row.sunrise) <= 60
            && fabs(solar.solarNoon.timeIntervalSince1970 - row.noon) <= 60
            && fabs(solar.sunset.timeIntervalSince1970 - row.sunset) <= 60, row.name);
        if (row.duha_available) {
            require_fixture(windows.ishraq != nil && [windows.duha.start isEqualToDate:windows.ishraq]
                && [windows.ishraq timeIntervalSinceDate:solar.sunrise] == row.after * 60.0
                && [solar.solarNoon timeIntervalSinceDate:windows.duha.end] == row.before * 60.0, row.name);
        } else {
            require_fixture(windows.ishraq == nil && windows.duha == nil, row.name);
        }
        require_fixture([windows.awwabinAfterMaghrib.start isEqualToDate:[today.maghrib laterDate:solar.sunset]]
            && [windows.awwabinAfterMaghrib.end isEqualToDate:today.isha], row.name);
        require_fixture([windows.followingFajr isEqualToDate:following.fajr], row.name);
        NSTimeInterval night = [following.fajr timeIntervalSinceDate:windows.solar.sunset];
        require_fixture(fabs([windows.middleOfTheNight timeIntervalSinceDate:windows.solar.sunset] - night / 2) <= 0.001
            && fabs([windows.lastThirdOfTheNight timeIntervalSinceDate:windows.solar.sunset] - night * 2 / 3) <= 0.001,
            row.name);
        if (row.tahajjud_available) {
            require_fixture([windows.tahajjud.start isEqualToDate:today.isha]
                && [windows.tahajjud.end isEqualToDate:following.fajr], row.name);
            require_fixture([windows.preferredTahajjud.start isEqualToDate:[today.isha laterDate:windows.lastThirdOfTheNight]]
                && [windows.preferredTahajjud.end isEqualToDate:following.fajr], row.name);
        } else {
            require_fixture(windows.tahajjud == nil && windows.preferredTahajjud == nil, row.name);
        }
    }
    CHECK(!ferror(fixture));
    CHECK(fclose(fixture) == 0);
}

static void check_timetables(const char *directory, const char *name, int64_t tolerance) {
    FILE *fixture = open_csv(directory, name);
    timetable_fixture row;
    while (read_timetable(fixture, &row)) {
        @autoreleasepool {
            NSError *error = nil;
            QSACalculator *app = [[QSACalculator alloc] initWithLatitude:row.latitude longitude:row.longitude
                timeZone:[NSString stringWithUTF8String:row.zone] method:(QSAMethod)row.method madhab:(QSAMadhab)row.madhab];
            QSAPrayerTimes *times = [app prayerTimesForDate:[NSString stringWithUTF8String:row.date] error:&error];
            require_fixture(times != nil && error == nil, row.name);
            const int64_t actual[] = {llround(times.fajr.timeIntervalSince1970 * 1000),
                llround(times.sunrise.timeIntervalSince1970 * 1000), llround(times.dhuhr.timeIntervalSince1970 * 1000),
                llround(times.asr.timeIntervalSince1970 * 1000), llround(times.maghrib.timeIntervalSince1970 * 1000),
                llround(times.isha.timeIntervalSince1970 * 1000)};
            check_timetable_reference(&row, actual, tolerance);
        }
    }
    CHECK(!ferror(fixture));
    CHECK(fclose(fixture) == 0);
}

int main(int argc, char **argv) {
    CHECK(argc == 2);
    @autoreleasepool {
        QSACalculator *calculator = [[QSACalculator alloc] initWithLatitude:24.8607 longitude:67.0011
                                                                    timeZone:@"Asia/Karachi" method:QSAMethodKarachi madhab:QSAMadhabHanafi];
        NSError *error = nil;
        QSAPrayerTimes *times = [calculator prayerTimesForDate:@"2027-01-01" error:&error];
        CHECK(times != nil && error == nil && times.fajr.timeIntervalSince1970 == 1798764900);
        check_fixtures(argv[1], times);
        check_observances(argv[1]);
        check_timetables(argv[1], "prayer-times.csv", 60000);
        check_timetables(argv[1], "preset-timetables.csv", 0);
        CHECK([[times timeForPrayer:QSAPrayerSunrise error:&error] isEqualToDate:times.sunrise]);
        QSACalculator *elevated = [[QSACalculator alloc] initWithLatitude:24.8607 longitude:67.0011
            timeZone:@"Asia/Karachi" method:QSAMethodUmmAlQura madhab:QSAMadhabHanafi
            elevationFromHorizon:(qsa_horizon_elevation){0, 450}];
        QSAPrayerTimes *elevatedTimes = [elevated prayerTimesForDate:@"2027-01-01" error:&error];
        CHECK(elevatedTimes.maghrib.timeIntervalSince1970 == 1798808280);
        CHECK([elevatedTimes.isha timeIntervalSinceDate:elevatedTimes.maghrib] == 5400);
        QSASolarMarkers *elevatedSolar = [elevated solarMarkersForDate:@"2027-01-01" error:&error];
        CHECK([elevatedSolar.sunset isEqualToDate:elevatedTimes.maghrib]);
        CHECK([elevated prayerTimesAtInstant:elevatedTimes.dhuhr error:&error].times.maghrib.timeIntervalSince1970 == 1798808280);
        QSAPrayerObservances *elevatedWindows = [elevated prayerObservancesForDate:@"2027-01-01"
            minutesAfterSunrise:20 minutesBeforeSolarNoon:10 error:&error];
        CHECK([elevatedWindows.solar.sunset isEqualToDate:elevatedSolar.sunset] && error == nil);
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
        CHECK([windows.ishraq timeIntervalSinceDate:windows.solar.sunrise] == 1200 && windows.tahajjud != nil);
        CHECK([QSACalculator currentPrayerIn:times at:times.sunrise error:&error].prayer == QSAPrayerFajr && error == nil);
        CHECK([QSACalculator nextPrayerIn:times at:times.isha error:&error] == nil && error == nil);
        QSAPrayerTimes *following = [calculator prayerTimesForDate:@"2027-01-02" error:&error];
        CHECK([QSACalculator sunnahTimesFor:times following:following error:&error] != nil && error == nil);
        CHECK(isfinite([calculator qiblaDirectionWithError:&error].doubleValue) && error == nil);
        CHECK([calculator solarMarkersForDate:@"2027-02-29" error:&error] == nil && error.code == QSA_INVALID_DATE);
    }
    return 0;
}
