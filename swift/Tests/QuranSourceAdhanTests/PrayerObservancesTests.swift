import Foundation
import QuranSourceAdhan
import Testing

@Test func calculatesSolarMarkersAndVoluntaryPrayerWindows() throws {
    for column in try fixtureRows("observances.csv", columns: 13) {
        let latitude = try #require(Double(column[1]))
        let longitude = try #require(Double(column[2]))
        let timeZone = String(column[3])
        let date = String(column[4])
        let followingDate = String(column[5])
        let after = try #require(Int(column[6]))
        let before = try #require(Int(column[7]))
        let result = try prayerObservances(
            latitude: latitude, longitude: longitude, date: date, timeZone: timeZone, method: .karachi,
            options: .init(minutesAfterSunrise: after, minutesBeforeSolarNoon: before)
        )
        let today = try prayerTimes(latitude: latitude, longitude: longitude, date: date,
                                    timeZone: timeZone, method: .karachi)
        let following = try prayerTimes(latitude: latitude, longitude: longitude, date: followingDate,
                                        timeZone: timeZone, method: .karachi)
        let solar = [result.solar.sunrise, result.solar.solarNoon, result.solar.sunset]
        for (actual, raw) in zip(solar, column[8...10]) {
            let expected = try #require(Double(raw))
            #expect(abs(actual.timeIntervalSince1970 - expected) <= 60, "\(column[0])")
        }
        if column[11] == "1" {
            #expect(result.ishraq == result.solar.sunrise.addingTimeInterval(Double(after) * 60))
            #expect(result.duha?.start == result.ishraq)
            #expect(result.duha?.end == result.solar.solarNoon.addingTimeInterval(-Double(before) * 60))
        } else {
            #expect(result.ishraq == nil)
            #expect(result.duha == nil)
        }
        #expect(result.awwabinAfterMaghrib?.start == max(today.maghrib, result.solar.sunset))
        #expect(result.awwabinAfterMaghrib?.end == today.isha)
        #expect(result.followingFajr == following.fajr)
        let night = following.fajr.timeIntervalSince(result.solar.sunset)
        #expect(result.middleOfTheNight == result.solar.sunset.addingTimeInterval(night / 2))
        #expect(result.lastThirdOfTheNight == result.solar.sunset.addingTimeInterval(night * 2 / 3))
        if column[12] == "1" {
            #expect(result.tahajjud?.start == today.isha)
            #expect(result.tahajjud?.end == following.fajr)
            #expect(result.preferredTahajjud?.start == max(today.isha, result.lastThirdOfTheNight))
            #expect(result.preferredTahajjud?.end == following.fajr)
        } else {
            #expect(result.tahajjud == nil)
            #expect(result.preferredTahajjud == nil)
        }
    }
}

@Test func usesUnadjustedSunsetAndHonorsLateIsha() throws {
    var settings = PrayerCalculationMethod.karachi.parameters()
    settings.adjustments.maghrib = 5
    settings.adjustments.isha = 480
    let today = try prayerTimes(latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
                                timeZone: "Asia/Karachi", parameters: settings)
    let times = try prayerObservances(latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
                                      timeZone: "Asia/Karachi", parameters: settings)
    #expect(today.maghrib.timeIntervalSince(times.solar.sunset) == 300)
    #expect(times.awwabinAfterMaghrib?.start == today.maghrib)
    #expect(times.lastThirdOfTheNight < today.isha)
    #expect(times.preferredTahajjud?.start == today.isha)

    settings.adjustments.isha = 700
    let delayed = try prayerObservances(latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
                                        timeZone: "Asia/Karachi", parameters: settings)
    #expect(delayed.tahajjud == nil)
    #expect(delayed.preferredTahajjud == nil)
    #expect(delayed.awwabinAfterMaghrib?.end == delayed.followingFajr)
}

@Test func handlesInvalidBuffersAndAnEmptyDuhaWindow() throws {
    #expect(throws: PrayerObservanceError.invalidOffsets) {
        try karachi(options: .init(minutesBeforeSolarNoon: -1))
    }
    let times = try karachi(options: .init(minutesAfterSunrise: 600))
    #expect(times.ishraq == nil)
    #expect(times.duha == nil)
    #expect(times.tahajjud != nil)
}

@Test func skipsAMissingLocalDateWhenFindingFollowingFajr() throws {
    let before = try prayerObservances(latitude: -13.8333, longitude: -171.75, date: "2011-12-29",
                                       timeZone: "Pacific/Apia", method: .karachi)
    let following = try prayerTimes(latitude: -13.8333, longitude: -171.75, date: "2011-12-31",
                                    timeZone: "Pacific/Apia", method: .karachi)
    #expect(before.followingFajr == following.fajr)
}

@Test func reportsUnavailableSolarMarkersDuringPolarDay() {
    #expect(throws: PrayerTimeError.unavailable) {
        try solarMarkers(latitude: 78.2232, longitude: 15.6267, date: "2026-06-21", timeZone: "Arctic/Longyearbyen")
    }
}

private func karachi(options: PrayerObservanceOptions = .init()) throws -> PrayerObservances {
    try prayerObservances(latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
                          timeZone: "Asia/Karachi", method: .karachi, options: options)
}
