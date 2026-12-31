package com.quransource.adhan.kotlin

import java.time.Instant
import java.time.LocalDate
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertThrows
import org.junit.jupiter.api.Test
import org.junit.jupiter.params.ParameterizedTest
import org.junit.jupiter.params.provider.CsvFileSource

class InstantTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/instant-dates.csv"], numLinesToSkip = 1)
    fun resolvesCivilDate(
        name: String, latitude: Double, longitude: Double, zone: String, instant: String, date: String,
    ) {
        val at = Instant.parse(instant)
        val method = PrayerCalculationMethod.KARACHI
        val dated = prayerTimesAt(at, latitude, longitude, zone, method)
        val editable = prayerTimesAt(at, latitude, longitude, zone, method.parameters(PrayerMadhab.HANAFI))

        assertEquals(LocalDate.parse(date), dated.date, name)
        assertEquals(prayerTimes(latitude, longitude, date, zone, method), dated.times, name)
        assertEquals(dated, editable, name)
    }

    @Test
    fun validatesTheInstantAndAppliesCustomParameters() {
        val parameters = PrayerCalculationMethod.KARACHI.parameters(PrayerMadhab.SHAFI)
        val at = Instant.parse("2027-01-01T00:00:00Z")
        val initial = prayerTimesAt(at, 24.86, 67.0, "Asia/Karachi", parameters)
        parameters.adjustments.fajr = 3
        val adjusted = prayerTimesAt(at, 24.86, 67.0, "Asia/Karachi", parameters)
        assertEquals(initial.times.fajr.plusSeconds(180), adjusted.times.fajr)
        assertEquals(initial.times.isha, adjusted.times.isha)
        assertThrows(IllegalArgumentException::class.java) {
            prayerTimesAt(Instant.MAX, 24.86, 67.0, "Asia/Karachi", parameters)
        }
    }
}
