package com.quransource.adhan.kotlin

import java.time.LocalDate
import kotlin.math.abs
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertThrows
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.params.ParameterizedTest
import org.junit.jupiter.params.provider.CsvFileSource

class PrecisionAndCalendarTest {
    @ParameterizedTest(name = "{0} {4}")
    @CsvFileSource(resources = ["/solar-reference.csv"], numLinesToSkip = 1)
    fun agreesWithIndependentSolarModel(
        name: String, latitude: Double, longitude: Double, zone: String, date: String,
        sunrise: Long, noon: Long, sunset: Long,
    ) {
        val actual = solarMarkers(latitude, longitude, date, zone)
        assertTrue(abs(actual.sunrise.epochSecond - sunrise) <= 60, "$name sunrise")
        assertTrue(abs(actual.solarNoon.epochSecond - noon) <= 60, "$name solar noon")
        assertTrue(abs(actual.sunset.epochSecond - sunset) <= 60, "$name sunset")
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/calendar-ranges.csv"], numLinesToSkip = 1)
    fun returnsACompleteRange(
        name: String, latitude: Double, longitude: Double, zone: String,
        startDate: String, endDate: String, expectedCount: Int,
    ) {
        val method = PrayerCalculationMethod.KARACHI
        val entries = prayerCalendar(
            latitude, longitude, startDate, endDate, zone, method.parameters(PrayerMadhab.HANAFI),
        )
        val start = LocalDate.parse(startDate)
        assertEquals(expectedCount, entries.size, name)
        entries.forEachIndexed { index, entry ->
            val day = start.plusDays(index.toLong())
            assertEquals(day, entry.date, name)
            assertEquals(prayerTimes(latitude, longitude, day.toString(), zone, method), entry.times, name)
        }
    }

    @Test
    fun rejectsASkippedCivilDateInsideTheRange() {
        assertThrows(IllegalArgumentException::class.java) {
            prayerCalendar(-13.8333, -171.75, "2011-12-29", "2011-12-31", "Pacific/Apia",
                PrayerCalculationMethod.KARACHI)
        }
    }
}
