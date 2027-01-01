package com.quransource.adhan.kotlin

import java.time.Instant
import kotlin.math.abs
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.params.ParameterizedTest
import org.junit.jupiter.params.provider.CsvFileSource

class SkyTest {
    @Test
    fun matchesJavaScriptAstronomy() {
        val observer = SkyObserver(24.8607, 67.0011)
        val timetable = prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", PrayerCalculationMethod.KARACHI)
        assertEquals(timetable.fajr(), timetable.timeForPrayer(PrayerName.FAJR))
        assertEquals(HighLatitudeRule.SEVENTH_OF_THE_NIGHT, HighLatitudeRule.recommended(-60.0))
        assertEquals(0.5, PrayerCalculationMethod.KARACHI.parameters(PrayerMadhab.HANAFI).nightPortions().fajr())
        val at = Instant.parse("2027-01-01T12:00:00Z")
        val sun = sunTimes(observer, "2027-01-01", "Asia/Karachi")
        assertTrue(abs(sun.sunrise().toEpochMilli() - 1798769796439L) < 2000)
        val moon = moonTimes(observer, "2027-01-01", "Asia/Karachi")
        assertTrue(abs(moon.moonrise().toEpochMilli() - 1798749211813L) < 2000)
        assertEquals(-52.83878, skyPosition(SkyBody.MOON, at, observer).altitudeDegrees(), 0.03)
        assertEquals(0.33021, moonPhase(at).illuminatedFraction(), 0.001)
        val quarter = nextMoonQuarter(at)
        assertEquals(MoonQuarterName.NEW_MOON, quarter.phase())
        assertTrue(abs(quarter.time().toEpochMilli() - 1799353505910L) < 2000)
    }
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/moon-quarters.csv"], numLinesToSkip = 1)
    fun sharedLunarQuarterReferences(name: String, afterMillis: Long, phase: String, expectedMillis: Long) {
        val after = Instant.ofEpochMilli(afterMillis)
        val actual = nextMoonQuarter(after)
        val expected = MoonQuarterName.valueOf(phase.replace(Regex("([A-Z])"), "_$1").uppercase())
        assertEquals(expected, actual.phase, name)
        assertTrue(actual.time > after, name)
        assertTrue(abs(actual.time.toEpochMilli() - expectedMillis) <= 2000, name)
    }

}
