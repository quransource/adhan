import Foundation
import Testing
import QuranSourceAdhan

@Test func resolvesThePrayerLocationsDateFromAnInstant() throws {
    let rows = try fixtureRows("instant-dates.csv", columns: 6)
    let formatter = ISO8601DateFormatter()
    let parameters = PrayerCalculationMethod.karachi.parameters()

    for columns in rows {
        let latitude = try #require(Double(columns[1]))
        let longitude = try #require(Double(columns[2]))
        let timeZone = String(columns[3])
        let instant = try #require(formatter.date(from: String(columns[4])))
        let expected = String(columns[5])
        let dated = try prayerTimesAt(
            instant, latitude: latitude, longitude: longitude, timeZone: timeZone, method: .karachi
        )
        let editable = try prayerTimesAt(
            instant, latitude: latitude, longitude: longitude, timeZone: timeZone, parameters: parameters
        )
        let explicit = try prayerTimes(
            latitude: latitude, longitude: longitude, date: expected, timeZone: timeZone, method: .karachi
        )
        #expect(dated.date == expected, "\(columns[0])")
        #expect(editable.date == expected, "\(columns[0])")
        #expect(dated.times.fajr == explicit.fajr, "\(columns[0])")
        #expect(dated.times.isha == editable.times.isha, "\(columns[0])")
    }
}

@Test func rejectsInvalidInstantsAndTimeZones() {
    #expect(throws: PrayerTimeError.invalidDate) {
        try prayerTimesAt(
            Date(timeIntervalSince1970: .nan),
            latitude: 24.86, longitude: 67, timeZone: "Asia/Karachi", method: .karachi
        )
    }
    #expect(throws: PrayerTimeError.invalidTimeZone) {
        try prayerTimesAt(
            Date(timeIntervalSince1970: 0),
            latitude: 24.86, longitude: 67, timeZone: "Unknown/City", method: .karachi
        )
    }
}

@Test func appliesEditableMinuteAdjustments() throws {
    let instant = Date(timeIntervalSince1970: 1_798_761_600)
    var parameters = PrayerCalculationMethod.karachi.parameters()
    let initial = try prayerTimesAt(
        instant, latitude: 24.86, longitude: 67, timeZone: "Asia/Karachi", parameters: parameters
    )
    parameters.adjustments.fajr = 3
    let adjusted = try prayerTimesAt(
        instant, latitude: 24.86, longitude: 67, timeZone: "Asia/Karachi", parameters: parameters
    )
    #expect(adjusted.times.fajr.timeIntervalSince(initial.times.fajr) == 180)
    #expect(adjusted.times.isha == initial.times.isha)
}
