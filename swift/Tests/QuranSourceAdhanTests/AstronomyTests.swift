import Foundation
import QuranSourceAdhan
import Testing

@Test func astronomyMatchesJavaScriptReference() throws {
    let observer = SkyObserver(latitude: 24.8607, longitude: 67.0011)
    let date = "2027-01-01"
    #expect(HighLatitudeRule.recommended(latitude: -60) == .seventhOfTheNight)
    #expect(PrayerCalculationMethod.karachi.parameters().nightPortions().fajr == 0.5)
    let timetable = try prayerTimes(latitude: observer.latitude, longitude: observer.longitude,
                                    date: date, timeZone: "Asia/Karachi", method: .karachi)
    #expect(timetable.timeForPrayer(.fajr) == timetable.fajr)
    let zone = "Asia/Karachi"
    let at = Date(timeIntervalSince1970: 1_798_804_800)
    let sun = try sunTimes(observer: observer, date: date, timeZone: zone)
    let sunrise = try #require(sun.sunrise)
    #expect(abs(sunrise.timeIntervalSince1970 - 1_798_769_796.439) < 2)
    let moon = try moonTimes(observer: observer, date: date, timeZone: zone)
    let moonrise = try #require(moon.moonrise)
    #expect(abs(moonrise.timeIntervalSince1970 - 1_798_749_211.813) < 2)
    #expect(moon.moonset != nil)
    let position = try skyPosition(body: .moon, at: at, observer: observer)
    #expect(abs(position.altitudeDegrees + 52.83878) < 0.03)
    #expect(abs(position.azimuthDegrees - 275.48925) < 0.03)
    let phase = try moonPhase(at: at)
    #expect(abs(phase.angleDegrees - 290.07042) < 0.03)
    #expect(abs(phase.illuminatedFraction - 0.33021) < 0.001)
    let quarter = try nextMoonQuarter(after: at)
    #expect(quarter.phase == .newMoon)
    #expect(abs(quarter.time.timeIntervalSince1970 - 1_799_353_505.910) < 2)
}

@Test func polarAstronomyReturnsAbsentEventsAndValidatesCivilDates() throws {
    let observer = SkyObserver(latitude: 78.22, longitude: 15.64)
    let summer = try sunTimes(observer: observer, date: "2027-06-21", timeZone: "Arctic/Longyearbyen")
    #expect(summer.sunrise == nil && summer.solarNoon != nil)
    #expect(throws: PrayerTimeError.invalidDate) {
        try moonTimes(observer: observer, date: "2011-12-30", timeZone: "Pacific/Apia")
    }
}
