import Foundation

/// Calculates timetables for local dates from startDate through endDate, inclusive.
public func prayerCalendar(
    latitude: Double,
    longitude: Double,
    startDate: String,
    endDate: String,
    timeZone: String,
    method: PrayerCalculationMethod,
    madhab: PrayerMadhab = .hanafi
) throws -> [DatedPrayerTimes] {
    try prayerCalendar(
        latitude: latitude, longitude: longitude, startDate: startDate, endDate: endDate,
        timeZone: timeZone, parameters: method.parameters(madhab: madhab)
    )
}

/// Calculates a date range with editable calculation parameters.
public func prayerCalendar(
    latitude: Double,
    longitude: Double,
    startDate: String,
    endDate: String,
    timeZone: String,
    parameters: PrayerCalculationParameters
) throws -> [DatedPrayerTimes] {
    // Step through date labels in UTC so a skipped date is reported by prayerTimes.
    let calendar = PrayerCalendar.utc
    let start = try calendar.civilDate(startDate)
    let end = try calendar.civilDate(endDate)
    guard var day = calendar.date(from: start), let last = calendar.date(from: end), day <= last else {
        throw PrayerTimeError.invalidDate
    }
    var timetables: [DatedPrayerTimes] = []
    while day <= last {
        let date = try calendar.isoDate(containing: day)
        let times = try prayerTimes(
            latitude: latitude, longitude: longitude, date: date, timeZone: timeZone, parameters: parameters
        )
        timetables.append(DatedPrayerTimes(date: date, times: times))
        guard let next = calendar.addingDays(1, to: day) else {
            throw PrayerTimeError.invalidDate
        }
        day = next
    }
    return timetables
}
