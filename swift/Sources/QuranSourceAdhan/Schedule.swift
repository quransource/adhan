import Foundation

public enum PrayerName: CaseIterable, Sendable {
    case fajr, dhuhr, asr, maghrib, isha
}

public struct PrayerEvent: Equatable, Sendable {
    public let prayer: PrayerName
    public let time: Date
}

public struct NightPrayerTimes: Equatable, Sendable {
    public let middleOfTheNight: Date
    public let lastThirdOfTheNight: Date
}

extension DailyPrayerTimes {
    /// Returns the absolute instant for one of the five daily prayers.
    public func timeForPrayer(_ prayer: PrayerName) -> Date {
        switch prayer {
        case .fajr: fajr
        case .dhuhr: dhuhr
        case .asr: asr
        case .maghrib: maghrib
        case .isha: isha
        }
    }

    /// Returns the most recent prayer in this timetable, including an exact match.
    public func currentPrayer(at instant: Date = Date()) -> PrayerEvent? {
        events.last { $0.time <= instant }
    }

    /// Returns the next prayer in this timetable, strictly after the instant.
    public func nextPrayer(at instant: Date = Date()) -> PrayerEvent? {
        events.first { $0.time > instant }
    }

    private var events: [PrayerEvent] {
        [.init(prayer: .fajr, time: fajr), .init(prayer: .dhuhr, time: dhuhr),
         .init(prayer: .asr, time: asr), .init(prayer: .maghrib, time: maghrib),
         .init(prayer: .isha, time: isha)]
    }
}

/// The initial Qibla bearing in degrees clockwise from true north.
public func qiblaDirection(latitude: Double, longitude: Double) throws -> Double {
    try validateCoordinates(latitude: latitude, longitude: longitude)
    return solarBearing(latitude: latitude, longitude: longitude)
}

/// Divides the night from the current day's Maghrib to the following day's Fajr.
public func sunnahTimes(
    for today: DailyPrayerTimes, followingDay: DailyPrayerTimes
) throws -> NightPrayerTimes {
    let duration = followingDay.fajr.timeIntervalSince(today.maghrib)
    guard duration > 0 else {
        throw PrayerTimeError.unavailable
    }
    return NightPrayerTimes(
        middleOfTheNight: today.maghrib.addingTimeInterval(duration / 2),
        lastThirdOfTheNight: today.maghrib.addingTimeInterval(2 * duration / 3)
    )
}

func validateCoordinates(latitude: Double, longitude: Double) throws {
    guard latitude.isFinite, abs(latitude) <= 90,
          longitude.isFinite, abs(longitude) <= 180 else {
        throw PrayerTimeError.invalidCoordinates
    }
}
