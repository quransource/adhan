import QuranSourceAdhan
import Testing

@Test func solarMarkersAgreeWithTheIndependentModel() throws {
    for row in try fixtureRows("solar-reference.csv", columns: 8) {
        let latitude = try #require(Double(row[1]))
        let longitude = try #require(Double(row[2]))
        let times = try solarMarkers(
            latitude: latitude, longitude: longitude, date: String(row[4]), timeZone: String(row[3])
        )
        let actual = [times.sunrise, times.solarNoon, times.sunset]
        let names = ["sunrise", "solar noon", "sunset"]
        for (index, instant) in actual.enumerated() {
            let reference = try #require(Double(row[5 + index]))
            let drift = abs(instant.timeIntervalSince1970 - reference)
            #expect(drift <= 60, "\(row[0]) \(row[4]) \(names[index]): \(drift) seconds")
        }
        #expect(times.sunrise < times.solarNoon && times.solarNoon < times.sunset)
    }
}

@Test func usesTomorrowsSunriseEvenIfTomorrowsSunsetIsMissing() throws {
    let markers = try solarMarkers(
        latitude: 69.6492, longitude: 18.9553, date: "2026-05-17", timeZone: "Europe/Oslo"
    )
    #expect(markers.sunrise < markers.solarNoon && markers.solarNoon < markers.sunset)
    let today = try prayerTimes(latitude: 69.6492, longitude: 18.9553, date: "2026-05-17",
                                timeZone: "Europe/Oslo", method: .karachi)
    #expect(today.maghrib == markers.sunset)
    #expect(throws: PrayerTimeError.unavailable) {
        try prayerTimes(latitude: 69.6492, longitude: 18.9553, date: "2026-05-18",
                        timeZone: "Europe/Oslo", method: .karachi)
    }
}

@Test func matchesHorizonCases() throws {
    let methods: [Substring: PrayerCalculationMethod] = [
        "UmmAlQura": .ummAlQura, "Tehran": .tehran, "Karachi": .karachi,
    ]
    for row in try fixtureRows("horizon-elevation.csv", columns: 15) {
        let latitude = try #require(Double(row[1]))
        let longitude = try #require(Double(row[2]))
        let method = try #require(methods[row[5]])
        var parameters = method.parameters()
        let elevation = HorizonElevation(sunriseMeters: try #require(Double(row[6])),
                                         sunsetMeters: try #require(Double(row[7])))
        parameters.elevationFromHorizon = elevation
        let date = String(row[3])
        let zone = String(row[4])
        let times = try prayerTimes(latitude: latitude, longitude: longitude, date: date,
                                    timeZone: zone, parameters: parameters)
        let markers = try solarMarkers(latitude: latitude, longitude: longitude, date: date,
                                       timeZone: zone, elevationFromHorizon: elevation)
        let actual = [times.fajr, times.sunrise, times.dhuhr, times.asr, markers.sunset, times.maghrib, times.isha]
        let expected = try row.dropFirst(8).map { try #require(Double($0)) }
        #expect(actual.map(\.timeIntervalSince1970) == expected, "\(row[0])")
        let observances = try prayerObservances(latitude: latitude, longitude: longitude, date: date,
                                                timeZone: zone, parameters: parameters)
        #expect(observances.solar.sunset == markers.sunset)
    }
}
