import Foundation
import Testing
import QuranSourceAdhan

@Test(arguments: PrayerCalculationMethod.allCases)
func namedPresetsMatchEditableParameters(method: PrayerCalculationMethod) throws {
    let times = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
        timeZone: "Asia/Karachi", method: method
    )
    let editable = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
        timeZone: "Asia/Karachi", parameters: method.parameters()
    )
    #expect(times.fajr == editable.fajr)
    #expect(times.isha == editable.isha)
    #expect(times.asr == editable.asr)
}

@Test func prayerNavigationUsesExactBoundariesAndSkipsSunrise() throws {
    let times = try timetable(day: "2027-01-01")
    #expect(times.currentPrayer(at: times.fajr.addingTimeInterval(-1)) == nil)
    #expect(times.currentPrayer(at: times.fajr)?.prayer == .fajr)
    #expect(times.currentPrayer(at: times.sunrise)?.prayer == .fajr)
    #expect(times.nextPrayer(at: times.sunrise)?.time == times.dhuhr)
    #expect(times.nextPrayer(at: times.isha) == nil)
}

@Test func nightStartsAtMaghribAndEndsAtFollowingFajr() throws {
    let today = try timetable(day: "2027-01-01")
    let tomorrow = try timetable(day: "2027-01-02")
    let result = try sunnahTimes(for: today, followingDay: tomorrow)
    let duration = tomorrow.fajr.timeIntervalSince(today.maghrib)
    #expect(result.middleOfTheNight == today.maghrib.addingTimeInterval(duration / 2))
    #expect(result.lastThirdOfTheNight == today.maghrib.addingTimeInterval(duration * 2 / 3))
    #expect(throws: PrayerTimeError.unavailable) { try sunnahTimes(for: today, followingDay: today) }
}

@Test func calculatesTheQiblaBearingAndRejectsInvalidCoordinates() throws {
    let direction = try qiblaDirection(latitude: 40.7128, longitude: -74.006)
    #expect(abs(direction - 58.48) < 0.1)
    #expect(throws: PrayerTimeError.invalidCoordinates) {
        try qiblaDirection(latitude: .infinity, longitude: 0)
    }
}

private func timetable(day: String) throws -> DailyPrayerTimes {
    try prayerTimes(latitude: 24.8607, longitude: 67.0011, date: day, timeZone: "Asia/Karachi", method: .karachi)
}
