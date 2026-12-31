import Foundation

/// Calculates prayer times as absolute instants for the location's Gregorian date.
/// - Parameters:
///   - date: The location's local date in YYYY-MM-DD format.
///   - timeZone: The location's IANA time zone identifier.
public func prayerTimes(
    latitude: Double,
    longitude: Double,
    date: String,
    timeZone: String,
    method: PrayerCalculationMethod,
    madhab: PrayerMadhab = .hanafi
) throws -> DailyPrayerTimes {
    try prayerTimes(
        latitude: latitude, longitude: longitude, date: date, timeZone: timeZone,
        parameters: method.parameters(madhab: madhab)
    )
}

/// Calculates a local day's timetable using editable calculation parameters.
public func prayerTimes(
    latitude: Double,
    longitude: Double,
    date: String,
    timeZone: String,
    parameters: PrayerCalculationParameters
) throws -> DailyPrayerTimes {
    try validateCoordinates(latitude: latitude, longitude: longitude)
    let calendar = try PrayerCalendar(timeZone: timeZone)
    let requested = try calendar.civilDate(date)
    let utc = PrayerCalendar.utc
    guard let base = utc.date(from: requested) else {
        throw PrayerTimeError.invalidDate
    }

    // Dhuhr identifies which solar calculation day belongs to the civil date.
    for offset in [0, -1, 1] {
        guard let seed = utc.addingDays(offset, to: base),
              let times = calculateTimetable(
                  seed: seed, latitude: latitude, longitude: longitude, parameters: parameters
              ),
              calendar.components(of: times.dhuhr) == requested else {
            continue
        }
        return times
    }
    throw PrayerTimeError.unavailable
}

/// Resolves an instant to the prayer location's civil date and calculates its timetable.
public func prayerTimesAt(
    _ instant: Date,
    latitude: Double,
    longitude: Double,
    timeZone: String,
    method: PrayerCalculationMethod,
    madhab: PrayerMadhab = .hanafi
) throws -> DatedPrayerTimes {
    try prayerTimesAt(
        instant, latitude: latitude, longitude: longitude, timeZone: timeZone,
        parameters: method.parameters(madhab: madhab)
    )
}

/// Resolves an instant using editable calculation parameters.
public func prayerTimesAt(
    _ instant: Date,
    latitude: Double,
    longitude: Double,
    timeZone: String,
    parameters: PrayerCalculationParameters
) throws -> DatedPrayerTimes {
    let date = try PrayerCalendar(timeZone: timeZone).isoDate(containing: instant)
    let times = try prayerTimes(
        latitude: latitude, longitude: longitude, date: date, timeZone: timeZone, parameters: parameters
    )
    return DatedPrayerTimes(date: date, times: times)
}
