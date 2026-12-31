package com.quransource.adhan.kotlin

import com.quransource.adhan.Sky
import java.time.Instant

typealias SkyObserver = Sky.SkyObserver
typealias SkyBody = Sky.SkyBody
typealias SunTimes = Sky.SunTimes
typealias MoonTimes = Sky.MoonTimes
typealias SkyPosition = Sky.SkyPosition
typealias MoonPhase = Sky.MoonPhase
typealias MoonQuarter = Sky.MoonQuarter
typealias MoonQuarterName = Sky.MoonQuarterName

/** Calculates sunrise, solar transit, sunset, and twilight on a local civil date. */
fun sunTimes(observer: SkyObserver, date: String, timeZone: String): SunTimes =
    Sky.sunTimes(observer, date, timeZone)

/** Calculates the first lunar rise and set on a local civil date. */
fun moonTimes(observer: SkyObserver, date: String, timeZone: String): MoonTimes =
    Sky.moonTimes(observer, date, timeZone)

/** Calculates the apparent altitude and azimuth of the Sun or Moon. */
fun skyPosition(body: SkyBody, instant: Instant, observer: SkyObserver): SkyPosition =
    Sky.skyPosition(body, instant, observer)

/** Returns the geocentric phase angle and illuminated fraction of the Moon. */
fun moonPhase(instant: Instant): MoonPhase = Sky.moonPhase(instant)

/** Finds the next new moon, first quarter, full moon, or last quarter. */
fun nextMoonQuarter(after: Instant): MoonQuarter = Sky.nextMoonQuarter(after)
