import Foundation
import QsaSolarEngine

func calculateTimetable(seed: Date, latitude: Double, longitude: Double,
                        parameters: PrayerCalculationParameters) -> DailyPrayerTimes? {
    let utc = PrayerCalendar.utc
    guard let year = utc.components(of: seed).year else { return nil }
    let month = latitude >= 0 ? 12 : 6
    guard let nominalSolstice = utc.date(from: DateComponents(year: year, month: month, day: 21)),
          let solstice = utc.date(from: DateComponents(
            year: nominalSolstice > seed ? year - 1 : year, month: month, day: 21
          )) else { return nil }

    let user = parameters.adjustments
    let preset = parameters.methodAdjustments
    let settings = QsaSolarSettings(
        fajr_angle: parameters.fajrAngle, isha_angle: parameters.ishaAngle,
        maghrib_angle: parameters.maghribAngle ?? 0, isha_interval: Double(parameters.ishaInterval),
        adjustments: (Double(preset.fajr), Double(preset.sunrise), Double(preset.dhuhr),
                      Double(preset.asr), Double(preset.maghrib), Double(preset.isha)),
        custom_adjustments: (Double(user.fajr), Double(user.sunrise), Double(user.dhuhr),
                             Double(user.asr), Double(user.maghrib), Double(user.isha)),
        sunrise_elevation: parameters.elevationFromHorizon.sunriseMeters,
        sunset_elevation: parameters.elevationFromHorizon.sunsetMeters,
        shadow: parameters.madhab == .hanafi ? 2 : 1, high_latitude: parameters.highLatitudeRule.rawValue,
        polar: parameters.polarCircleResolution.rawValue, rounding: parameters.rounding.rawValue,
        seasonal: parameters.method == .moonsightingCommittee ? 1 : 0, shafaq: parameters.shafaq.rawValue
    )
    var times = [Int64](repeating: 0, count: Int(QSA_SOLAR_EVENT_COUNT))
    guard qsa_engine_calculate(epochDay(seed), epochDay(solstice), latitude, longitude, settings, &times) == 1 else {
        return nil
    }
    let dates = times.map { seed.addingTimeInterval(Double($0)) }
    return DailyPrayerTimes(fajr: dates[0], sunrise: dates[1], dhuhr: dates[2],
                            asr: dates[3], maghrib: dates[4], isha: dates[5])
}

private func epochDay(_ date: Date) -> Int32 {
    Int32(floor(date.timeIntervalSince1970 / 86_400))
}

func solarBearing(latitude: Double, longitude: Double) -> Double {
    qsa_engine_bearing(latitude, longitude)
}

func calculateMarkers(seed: Date, latitude: Double, longitude: Double, elevation: HorizonElevation) -> SolarMarkers? {
    var times = [Int64](repeating: 0, count: 3)
    guard qsa_engine_markers(epochDay(seed), latitude, longitude, elevation.sunriseMeters,
                             elevation.sunsetMeters, &times) == 1 else { return nil }
    let dates = times.map { seed.addingTimeInterval(Double($0)) }
    return SolarMarkers(sunrise: dates[0], solarNoon: dates[1], sunset: dates[2])
}
