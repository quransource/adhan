import Foundation
import QsaSolarEngine

/// Observer coordinates in decimal degrees and elevation in meters above sea level.
public struct SkyObserver: Sendable {
    public let latitude: Double
    public let longitude: Double
    public let elevationMeters: Double

    public init(latitude: Double, longitude: Double, elevationMeters: Double = 0) {
        self.latitude = latitude
        self.longitude = longitude
        self.elevationMeters = elevationMeters
    }

    fileprivate func engineObserver() throws -> QsaAstroObserver {
        try validateCoordinates(latitude: latitude, longitude: longitude)
        guard elevationMeters.isFinite else { throw AstronomyError.invalidElevation }
        return QsaAstroObserver(latitude: latitude, longitude: longitude, elevation: elevationMeters)
    }
}

/// Astronomy-specific input errors.
public enum AstronomyError: Error, Equatable {
    case invalidElevation
}

/// Sun and Moon are the supported bodies for horizontal position.
public enum SkyBody: Int32, Sendable { case sun, moon }

/// Principal phases in order from new moon through last quarter.
public enum MoonQuarterName: Int32, Sendable { case newMoon, firstQuarter, fullMoon, lastQuarter }

/// Solar events on a civil date. Missing events are nil.
public struct SunTimes: Sendable {
    public let astronomicalDawn, nauticalDawn, civilDawn, sunrise, solarNoon: Date?
    public let sunset, civilDusk, nauticalDusk, astronomicalDusk: Date?
}

/// First lunar rise and set on a civil date. Missing events are nil.
public struct MoonTimes: Sendable { public let moonrise, moonset: Date? }

/// Apparent altitude and azimuth clockwise from true north, in degrees.
public struct SkyPosition: Sendable { public let altitudeDegrees, azimuthDegrees: Double }

/// Geocentric phase angle in degrees and illuminated fraction from zero to one.
public struct MoonPhase: Sendable { public let angleDegrees, illuminatedFraction: Double }

/// A principal lunar phase and its absolute instant.
public struct MoonQuarter: Sendable {
    public let phase: MoonQuarterName
    public let time: Date
}

/// Calculates sunrise, solar transit, sunset, and civil, nautical, and astronomical twilight.
public func sunTimes(observer: SkyObserver, date: String, timeZone: String) throws -> SunTimes {
    let location = try observer.engineObserver()
    let window = try PrayerCalendar(timeZone: timeZone).observingWindow(date)
    var times = [Double](repeating: 0, count: 9)
    guard qsa_engine_sun_times(location, millis(window.start), millis(window.end), &times) == 1 else {
        throw PrayerTimeError.unavailable
    }
    let events = times.map(event)
    return SunTimes(astronomicalDawn: events[0], nauticalDawn: events[1], civilDawn: events[2],
                    sunrise: events[3], solarNoon: events[4], sunset: events[5], civilDusk: events[6],
                    nauticalDusk: events[7], astronomicalDusk: events[8])
}

/// Calculates the first Moon rise and set in the requested civil date and IANA time zone.
public func moonTimes(observer: SkyObserver, date: String, timeZone: String) throws -> MoonTimes {
    let location = try observer.engineObserver()
    let window = try PrayerCalendar(timeZone: timeZone).observingWindow(date)
    var times = [Double](repeating: 0, count: 2)
    guard qsa_engine_moon_times(location, millis(window.start), millis(window.end), &times) == 1 else {
        throw PrayerTimeError.unavailable
    }
    return MoonTimes(moonrise: event(times[0]), moonset: event(times[1]))
}

/// Calculates the apparent position of the Sun or Moon at an absolute instant.
public func skyPosition(body: SkyBody, at instant: Date, observer: SkyObserver) throws -> SkyPosition {
    let location = try observer.engineObserver()
    try validateSkyInstant(instant)
    var values = [Double](repeating: 0, count: 2)
    guard qsa_engine_sky_position(body.rawValue, millis(instant), location, &values) == 1 else {
        throw PrayerTimeError.unavailable
    }
    return SkyPosition(altitudeDegrees: values[0], azimuthDegrees: values[1])
}

/// Calculates the Moon's phase angle and illuminated fraction at an absolute instant.
public func moonPhase(at instant: Date) throws -> MoonPhase {
    try validateSkyInstant(instant)
    var values = [Double](repeating: 0, count: 2)
    guard qsa_engine_moon_phase(millis(instant), &values) == 1 else { throw PrayerTimeError.unavailable }
    return MoonPhase(angleDegrees: values[0], illuminatedFraction: values[1])
}

/// Finds the next new moon, first quarter, full moon, or last quarter.
public func nextMoonQuarter(after instant: Date) throws -> MoonQuarter {
    try validateSkyInstant(instant)
    var phase: Int32 = 0
    var time: Double = 0
    guard qsa_engine_next_moon_quarter(millis(instant), &phase, &time) == 1,
          let quarter = MoonQuarterName(rawValue: phase), let date = event(time) else {
        throw PrayerTimeError.unavailable
    }
    return MoonQuarter(phase: quarter, time: date)
}

private func validateSkyInstant(_ date: Date) throws {
    _ = try PrayerCalendar.utc.isoDate(containing: date)
}

private func millis(_ date: Date) -> Double { date.timeIntervalSince1970 * 1000 }

private func event(_ millis: Double) -> Date? {
    millis.isFinite ? Date(timeIntervalSince1970: millis.rounded() / 1000) : nil
}
