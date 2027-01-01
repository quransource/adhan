import Foundation
import QuranSourceAdhan
import Testing

@Test func sharedPrayerLookupBoundaries() throws {
    let times = try prayerTimes(
        latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
        timeZone: "Asia/Karachi", method: .karachi
    )
    let prayers: [Substring: PrayerName] = [
        "fajr": .fajr, "dhuhr": .dhuhr, "asr": .asr, "maghrib": .maghrib, "isha": .isha,
    ]
    for row in try fixtureRows("prayer-lookups.csv", columns: 5) {
        let anchor = row[1] == "sunrise" ? times.sunrise : times.timeForPrayer(try #require(prayers[row[1]]))
        let offset = try #require(Double(row[2]))
        let at = anchor.addingTimeInterval(offset / 1000)
        for (expected, event) in [(row[3], times.currentPrayer(at: at)), (row[4], times.nextPrayer(at: at))] {
            if expected == "none" {
                #expect(event == nil, "\(row[0])")
            } else {
                let prayer = try #require(prayers[expected])
                #expect(event?.prayer == prayer, "\(row[0])")
                #expect(event?.time == times.timeForPrayer(prayer), "\(row[0])")
            }
        }
    }
}

@Test func sharedLunarQuarterReferences() throws {
    let phases: [Substring: MoonQuarterName] = [
        "newMoon": .newMoon, "firstQuarter": .firstQuarter, "fullMoon": .fullMoon, "lastQuarter": .lastQuarter,
    ]
    for row in try fixtureRows("moon-quarters.csv", columns: 4) {
        let after = Date(timeIntervalSince1970: try #require(Double(row[1])) / 1000)
        let expected = try #require(Double(row[3]))
        let actual = try nextMoonQuarter(after: after)
        #expect(actual.phase == phases[row[2]], "\(row[0])")
        #expect(actual.time > after, "\(row[0])")
        #expect(abs(actual.time.timeIntervalSince1970 * 1000 - expected) <= 2000, "\(row[0])")
    }
}
