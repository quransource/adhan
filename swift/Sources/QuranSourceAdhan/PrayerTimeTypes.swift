import Foundation

/// The supported prayer calculation presets.
public enum PrayerCalculationMethod: CaseIterable, Sendable {
    case muslimWorldLeague, egyptian, karachi, ummAlQura, dubai, moonsightingCommittee
    case northAmerica, kuwait, qatar, singapore, tehran, turkey
}

/// The shadow-length convention used to calculate Asr.
public enum PrayerMadhab: Sendable {
    case shafi
    case hanafi
}

/// Five prayer times and sunrise as absolute instants.
public struct DailyPrayerTimes: Sendable {
    public let fajr: Date
    public let sunrise: Date
    public let dhuhr: Date
    public let asr: Date
    public let maghrib: Date
    public let isha: Date
}

/// A timetable paired with its civil date at the prayer location.
public struct DatedPrayerTimes: Sendable {
    /// The Gregorian calendar date in YYYY-MM-DD format.
    public let date: String
    public let times: DailyPrayerTimes
}

/// An invalid request or a day without a complete timetable.
public enum PrayerTimeError: Error, Equatable, Sendable {
    case invalidCoordinates
    case invalidDate
    case invalidTimeZone
    case unavailable
}
