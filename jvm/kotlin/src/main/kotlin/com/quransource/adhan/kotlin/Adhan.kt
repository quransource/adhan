package com.quransource.adhan.kotlin

import com.quransource.adhan.Adhan
import java.time.Instant

typealias PrayerCalculationMethod = Adhan.Method
typealias PrayerCalculationParameters = com.quransource.adhan.CalculationParameters
typealias HorizonElevation = com.quransource.adhan.CalculationParameters.HorizonElevation
typealias HighLatitudeRule = com.quransource.adhan.CalculationParameters.HighLatitudeRule
typealias PrayerMadhab = Adhan.Madhab
typealias DailyPrayerTimes = com.quransource.adhan.DailyPrayerTimes
typealias DatedPrayerTimes = com.quransource.adhan.DatedPrayerTimes
typealias NightPrayerTimes = com.quransource.adhan.NightPrayerTimes
typealias PrayerName = com.quransource.adhan.PrayerName
typealias PrayerEvent = com.quransource.adhan.PrayerEvent
typealias SolarMarkers = com.quransource.adhan.SolarMarkers
typealias PrayerWindow = com.quransource.adhan.PrayerWindow
typealias PrayerObservances = com.quransource.adhan.PrayerObservances
typealias PrayerObservanceOptions = com.quransource.adhan.PrayerObservanceOptions

/**
 * Calculates absolute prayer-time instants for [date] (YYYY-MM-DD) in [timeZone].
 * The time zone is an IANA identifier for the prayer location.
 */
fun prayerTimes(
    latitude: Double,
    longitude: Double,
    date: String,
    timeZone: String,
    method: PrayerCalculationMethod,
    madhab: PrayerMadhab = PrayerMadhab.HANAFI,
): DailyPrayerTimes = Adhan.prayerTimes(latitude, longitude, date, timeZone, method, madhab)

/** Calculates a local day's timetable using editable calculation parameters. */
fun prayerTimes(
    latitude: Double,
    longitude: Double,
    date: String,
    timeZone: String,
    parameters: PrayerCalculationParameters,
): DailyPrayerTimes = Adhan.prayerTimesWithParameters(latitude, longitude, date, timeZone, parameters)

/** Resolves an instant to the prayer location's civil date and calculates its timetable. */
fun prayerTimesAt(
    instant: Instant,
    latitude: Double,
    longitude: Double,
    timeZone: String,
    method: PrayerCalculationMethod,
    madhab: PrayerMadhab = PrayerMadhab.HANAFI,
): DatedPrayerTimes = Adhan.prayerTimesAt(instant, latitude, longitude, timeZone, method, madhab)

/** Resolves an instant using editable calculation parameters. */
fun prayerTimesAt(
    instant: Instant,
    latitude: Double,
    longitude: Double,
    timeZone: String,
    parameters: PrayerCalculationParameters,
): DatedPrayerTimes = Adhan.prayerTimesAt(instant, latitude, longitude, timeZone, parameters)

/** Calculates a timetable for every local date, including both endpoints. */
fun prayerCalendar(
    latitude: Double, longitude: Double, startDate: String, endDate: String, timeZone: String,
    method: PrayerCalculationMethod, madhab: PrayerMadhab = PrayerMadhab.HANAFI,
): List<DatedPrayerTimes> = Adhan.prayerCalendar(latitude, longitude, startDate, endDate, timeZone, method, madhab)

/** Calculates a date range with editable calculation parameters. */
fun prayerCalendar(
    latitude: Double, longitude: Double, startDate: String, endDate: String, timeZone: String,
    parameters: PrayerCalculationParameters,
): List<DatedPrayerTimes> = Adhan.prayerCalendar(latitude, longitude, startDate, endDate, timeZone, parameters)

/** The initial Qibla bearing in degrees clockwise from true north. */
fun qiblaDirection(latitude: Double, longitude: Double): Double =
    Adhan.qiblaDirection(latitude, longitude)

/** Divides the night from the current day's Maghrib to the following day's Fajr. */
fun sunnahTimes(today: DailyPrayerTimes, followingDay: DailyPrayerTimes): NightPrayerTimes =
    Adhan.sunnahTimes(today, followingDay)

/** Calculates sunrise, solar transit, and sunset without prayer-method offsets. */
fun solarMarkers(latitude: Double, longitude: Double, date: String, timeZone: String): SolarMarkers =
    Adhan.solarMarkers(latitude, longitude, date, timeZone)

/** Calculates solar markers at the supplied eastern and western horizon heights. */
fun solarMarkers(
    latitude: Double, longitude: Double, date: String, timeZone: String, elevationFromHorizon: HorizonElevation,
): SolarMarkers = Adhan.solarMarkers(latitude, longitude, date, timeZone, elevationFromHorizon)

/** Calculates the date's solar times and voluntary prayer windows. */
fun prayerObservances(
    latitude: Double, longitude: Double, date: String, timeZone: String,
    method: PrayerCalculationMethod, madhab: PrayerMadhab = PrayerMadhab.HANAFI,
    options: PrayerObservanceOptions = PrayerObservanceOptions.DEFAULT,
): PrayerObservances = prayerObservances(latitude, longitude, date, timeZone, method.parameters(madhab), options)

/** Calculates voluntary prayer windows using editable parameters and minute buffers. */
fun prayerObservances(
    latitude: Double, longitude: Double, date: String, timeZone: String,
    parameters: PrayerCalculationParameters,
    options: PrayerObservanceOptions = PrayerObservanceOptions.DEFAULT,
): PrayerObservances = Adhan.prayerObservances(latitude, longitude, date, timeZone, parameters, options)
