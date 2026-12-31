import Foundation

/// Gregorian calendar utilities shared by timetables and voluntary prayer windows.
struct PrayerCalendar {
    static let dateFields: Set<Calendar.Component> = [.year, .month, .day]
    static let utc = PrayerCalendar(zone: TimeZone(secondsFromGMT: 0)!)

    private let calendar: Calendar

    init(timeZone: String) throws {
        guard let zone = TimeZone(identifier: timeZone) else {
            throw PrayerTimeError.invalidTimeZone
        }
        self.init(zone: zone)
    }

    private init(zone: TimeZone) {
        var calendar = Calendar(identifier: .gregorian)
        calendar.timeZone = zone
        self.calendar = calendar
    }

    func components(of instant: Date) -> DateComponents {
        calendar.dateComponents(Self.dateFields, from: instant)
    }

    func civilDate(_ isoDate: String) throws -> DateComponents {
        let fields = isoDate.split(separator: "-", omittingEmptySubsequences: false)
        guard fields.map({ $0.utf8.count }) == [4, 2, 2],
              fields.allSatisfy({ $0.utf8.allSatisfy { (48...57).contains($0) } }),
              let year = Int(fields[0]), year >= 100,
              let month = Int(fields[1]), let day = Int(fields[2]) else {
            throw PrayerTimeError.invalidDate
        }
        let requested = DateComponents(year: year, month: month, day: day)
        var noon = requested
        noon.hour = 12
        guard let instant = calendar.date(from: noon), components(of: instant) == requested else {
            throw PrayerTimeError.invalidDate
        }
        return requested
    }

    func observingWindow(_ date: String) throws -> DateInterval {
        var noon = try civilDate(date)
        noon.hour = 12
        guard let instant = calendar.date(from: noon),
              let interval = calendar.dateInterval(of: .day, for: instant) else {
            throw PrayerTimeError.invalidDate
        }
        return interval
    }

    func isoDate(containing instant: Date) throws -> String {
        guard instant.timeIntervalSinceReferenceDate.isFinite else {
            throw PrayerTimeError.invalidDate
        }
        let parts = calendar.dateComponents(Self.dateFields.union([.era]), from: instant)
        guard parts.era == 1, let year = parts.year, (100...9999).contains(year),
              let month = parts.month, let day = parts.day else {
            throw PrayerTimeError.invalidDate
        }
        return String(format: "%04d-%02d-%02d", year, month, day)
    }

    func date(from components: DateComponents) -> Date? {
        calendar.date(from: components)
    }

    func addingDays(_ days: Int, to instant: Date) -> Date? {
        calendar.date(byAdding: .day, value: days, to: instant)
    }
}
