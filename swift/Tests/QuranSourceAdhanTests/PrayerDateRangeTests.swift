import QuranSourceAdhan
import Testing

@Test func dateRangesIncludeBothEndsAndMatchDailyTimetables() throws {
    for row in try fixtureRows("calendar-ranges.csv", columns: 7) {
        let latitude = try #require(Double(row[1]))
        let longitude = try #require(Double(row[2]))
        let timeZone = String(row[3])
        let start = String(row[4])
        let end = String(row[5])
        let count = try #require(Int(row[6]))
        let entries = try prayerCalendar(latitude: latitude, longitude: longitude, startDate: start,
                                         endDate: end, timeZone: timeZone, method: .karachi)
        #expect(entries.count == count, "\(row[0])")
        #expect(entries.first?.date == start && entries.last?.date == end, "\(row[0])")
        #expect(Set(entries.map(\.date)).count == entries.count)
        for entry in entries {
            let expected = try prayerTimes(latitude: latitude, longitude: longitude, date: entry.date,
                                           timeZone: timeZone, method: .karachi)
            #expect(entry.times.fajr == expected.fajr && entry.times.isha == expected.isha)
        }
    }
}

@Test func rejectsReversedRangesAndSkippedCivilDates() {
    let parameters = PrayerCalculationMethod.karachi.parameters()
    #expect(throws: PrayerTimeError.invalidDate) {
        try prayerCalendar(latitude: 24.86, longitude: 67, startDate: "2026-01-02",
                           endDate: "2026-01-01", timeZone: "Asia/Karachi", parameters: parameters)
    }
    #expect(throws: PrayerTimeError.invalidDate) {
        try prayerCalendar(latitude: -13.8333, longitude: -171.75, startDate: "2011-12-29",
                           endDate: "2011-12-31", timeZone: "Pacific/Apia", parameters: parameters)
    }
}
