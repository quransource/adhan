import Foundation

public struct SolarMarkers: Sendable {
    public let sunrise: Date
    public let solarNoon: Date
    public let sunset: Date
}

/// A time interval with an inclusive start and exclusive end.
public struct PrayerWindow: Equatable, Sendable {
    public let start: Date
    public let end: Date

    fileprivate init?(from start: Date, until end: Date) {
        guard start < end else { return nil }
        self.start = start
        self.end = end
    }
}

public struct PrayerObservanceOptions: Sendable {
    public let minutesAfterSunrise: Int
    public let minutesBeforeSolarNoon: Int

    public init(minutesAfterSunrise: Int = 20, minutesBeforeSolarNoon: Int = 10) {
        self.minutesAfterSunrise = minutesAfterSunrise
        self.minutesBeforeSolarNoon = minutesBeforeSolarNoon
    }
}

public enum PrayerObservanceError: Error, Equatable {
    case invalidOffsets
}

/// Solar reference times and prayer windows for a local date and the night following it.
public struct PrayerObservances: Sendable {
    public let solar: SolarMarkers
    public let ishraq: Date?
    public let duha: PrayerWindow?
    public let awwabinAfterMaghrib: PrayerWindow?
    public let tahajjud: PrayerWindow?
    public let preferredTahajjud: PrayerWindow?
    public let middleOfTheNight: Date
    public let lastThirdOfTheNight: Date
    public let followingFajr: Date
}

/// Calculates sunrise, solar transit, and sunset without prayer-method offsets.
public func solarMarkers(
    latitude: Double, longitude: Double, date: String, timeZone: String
) throws -> SolarMarkers {
    try solarMarkers(latitude: latitude, longitude: longitude, date: date, timeZone: timeZone,
                     elevationFromHorizon: .init())
}

public func solarMarkers(
    latitude: Double, longitude: Double, date: String, timeZone: String, elevationFromHorizon: HorizonElevation
) throws -> SolarMarkers {
    try validateCoordinates(latitude: latitude, longitude: longitude)
    let calendar = try PrayerCalendar(timeZone: timeZone)
    let requested = try calendar.civilDate(date)
    let utc = PrayerCalendar.utc
    guard let base = utc.date(from: requested) else { throw PrayerTimeError.invalidDate }
    for offset in [0, -1, 1] {
        if let seed = utc.addingDays(offset, to: base),
           let markers = calculateMarkers(seed: seed, latitude: latitude, longitude: longitude,
                                          elevation: elevationFromHorizon),
           calendar.components(of: markers.solarNoon) == requested {
            return markers
        }
    }
    throw PrayerTimeError.unavailable
}

public func prayerObservances(
    latitude: Double, longitude: Double, date: String, timeZone: String,
    method: PrayerCalculationMethod, madhab: PrayerMadhab = .hanafi,
    options: PrayerObservanceOptions = .init()
) throws -> PrayerObservances {
    try prayerObservances(latitude: latitude, longitude: longitude, date: date, timeZone: timeZone,
                          parameters: method.parameters(madhab: madhab), options: options)
}

public func prayerObservances(
    latitude: Double, longitude: Double, date: String, timeZone: String,
    parameters: PrayerCalculationParameters, options: PrayerObservanceOptions = .init()
) throws -> PrayerObservances {
    guard options.minutesAfterSunrise >= 0, options.minutesBeforeSolarNoon >= 0 else {
        throw PrayerObservanceError.invalidOffsets
    }
    let today = try prayerTimes(latitude: latitude, longitude: longitude, date: date,
                                timeZone: timeZone, parameters: parameters)
    let solar = try solarMarkers(latitude: latitude, longitude: longitude, date: date, timeZone: timeZone,
                                 elevationFromHorizon: parameters.elevationFromHorizon)
    let calendar = try PrayerCalendar(timeZone: timeZone)
    guard let nextNoon = calendar.addingDays(1, to: solar.solarNoon) else {
        throw PrayerTimeError.invalidDate
    }
    let following = try prayerTimesAt(nextNoon, latitude: latitude, longitude: longitude,
                                     timeZone: timeZone, parameters: parameters)
    let fajr = following.times.fajr
    let night = fajr.timeIntervalSince(solar.sunset)
    guard night > 0 else { throw PrayerTimeError.unavailable }

    let lastThird = solar.sunset.addingTimeInterval(2 * night / 3)
    let duha = PrayerWindow(
        from: solar.sunrise.addingTimeInterval(Double(options.minutesAfterSunrise) * 60),
        until: solar.solarNoon.addingTimeInterval(-Double(options.minutesBeforeSolarNoon) * 60)
    )
    let afterIsha = max(solar.sunset, today.isha)
    return PrayerObservances(
        solar: solar, ishraq: duha?.start, duha: duha,
        awwabinAfterMaghrib: PrayerWindow(from: max(solar.sunset, today.maghrib), until: min(today.isha, fajr)),
        tahajjud: PrayerWindow(from: afterIsha, until: fajr),
        preferredTahajjud: PrayerWindow(from: max(afterIsha, lastThird), until: fajr),
        middleOfTheNight: solar.sunset.addingTimeInterval(night / 2),
        lastThirdOfTheNight: lastThird, followingFajr: fajr
    )
}
