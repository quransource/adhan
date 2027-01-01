import Foundation
import Testing
import QuranSourceAdhan

@Test(arguments: [
    (24.8607, 67.0011, "2027-01-01", "Asia/Karachi"),
    (40.7128, -74.0060, "2026-03-08", "America/New_York"),
    (-21.1368, -175.2011, "2027-01-01", "Pacific/Tongatapu"),
])
func calculatesForTheRequestedLocalDay(
    latitude: Double, longitude: Double, date: String, timeZone: String
) throws {
    let times = try prayerTimes(
        latitude: latitude, longitude: longitude, date: date,
        timeZone: timeZone, method: .karachi
    )
    let formatter = ISO8601DateFormatter()
    formatter.formatOptions = [.withFullDate]
    formatter.timeZone = TimeZone(identifier: timeZone)
    #expect(formatter.string(from: times.dhuhr) == date)
    #expect(times.fajr < times.sunrise)
    #expect(times.sunrise < times.dhuhr)
    #expect(times.dhuhr < times.asr)
    #expect(times.asr < times.maghrib)
    #expect(times.maghrib < times.isha)
}

@Test(arguments: [
    "2027-02-29", "2027-2-28", "2011-12-30", "0099-12-31",
    "2026-04-31", "2026-00-01", "2026-01-00", "2026-01-01T12:00:00", "",
])
func rejectsInvalidOrSkippedDates(date: String) {
    #expect(throws: PrayerTimeError.invalidDate) {
        try prayerTimes(
            latitude: -13.8333, longitude: -171.75, date: date,
            timeZone: "Pacific/Apia", method: .muslimWorldLeague
        )
    }
}

@Test(arguments: [("prayer-times.csv", 60.0), ("preset-timetables.csv", 0.0)])
func referenceTimetables(file: String, tolerance: Double) throws {
    let rows = try fixtureRows(file, columns: 13)
    let methods = Dictionary(uniqueKeysWithValues: PrayerCalculationMethod.allCases.map {
        (String(describing: $0), $0)
    })
    let madhabs: [Substring: PrayerMadhab] = ["shafi": .shafi, "hanafi": .hanafi]
    let prayers = ["fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"]
    for columns in rows {
        let latitude = try #require(Double(columns[1]))
        let longitude = try #require(Double(columns[2]))
        let method = try #require(methods[String(columns[5])])
        let madhab = try #require(madhabs[columns[6]])
        let times = try prayerTimes(
            latitude: latitude, longitude: longitude, date: String(columns[3]),
            timeZone: String(columns[4]), method: method, madhab: madhab
        )
        let actual = [times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha]
        for (index, instant) in actual.enumerated() {
            let expected = try #require(Double(columns[index + 7]))
            #expect(abs(instant.timeIntervalSince1970 - expected) <= tolerance,
                    "\(columns[0]) \(prayers[index])")
        }
    }
}

@Test(arguments: [
    (90.1, 67.0), (-90.1, 67.0), (Double.nan, 67.0), (Double.infinity, 67.0),
    (24.0, 181.0), (24.0, -181.0), (24.0, -Double.infinity),
])
func rejectsInvalidCoordinates(latitude: Double, longitude: Double) {
    #expect(throws: PrayerTimeError.invalidCoordinates) {
        try prayerTimes(
            latitude: latitude, longitude: longitude, date: "2027-01-01",
            timeZone: "Asia/Karachi", method: .karachi
        )
    }
}

@Test(arguments: ["Mars/Olympus", "+05:00", ""])
func rejectsInvalidTimeZones(timeZone: String) {
    #expect(throws: PrayerTimeError.invalidTimeZone) {
        try prayerTimes(
            latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
            timeZone: timeZone, method: .karachi
        )
    }
}

@Test(arguments: ["2026-06-21", "2026-12-21"])
func reportsPolarDaysAndNightsAsUnavailable(date: String) {
    #expect(throws: PrayerTimeError.unavailable) {
        try prayerTimes(
            latitude: 78.2232, longitude: 15.6267, date: date,
            timeZone: "Arctic/Longyearbyen", method: .muslimWorldLeague
        )
    }
}

@Test func madhabChangesOnlyAsrAndDefaultsToHanafi() throws {
    let standard = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01", timeZone: "Asia/Karachi", method: .karachi
    )
    let shafi = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
        timeZone: "Asia/Karachi", method: .karachi, madhab: .shafi
    )
    let hanafi = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
        timeZone: "Asia/Karachi", method: .karachi, madhab: .hanafi
    )
    #expect(standard.asr == hanafi.asr)
    #expect(hanafi.asr > shafi.asr)
    #expect([hanafi.fajr, hanafi.sunrise, hanafi.dhuhr, hanafi.maghrib, hanafi.isha] ==
            [shafi.fajr, shafi.sunrise, shafi.dhuhr, shafi.maghrib, shafi.isha])
}
