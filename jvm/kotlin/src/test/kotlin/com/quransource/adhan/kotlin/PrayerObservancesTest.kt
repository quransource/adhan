package com.quransource.adhan.kotlin

import java.time.Duration
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertThrows
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.params.ParameterizedTest
import org.junit.jupiter.params.provider.CsvFileSource

class PrayerObservancesTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/observances.csv"], numLinesToSkip = 1)
    fun calculatesWindows(
        name: String, latitude: Double, longitude: Double, zone: String, date: String,
        followingDate: String, after: Int, before: Int, sunrise: Long, noon: Long, sunset: Long,
    ) {
        val location = PrayerCalculationMethod.KARACHI
        val result = prayerObservances(latitude, longitude, date, zone, location,
            options = PrayerObservanceOptions(after, before))
        val markers = solarMarkers(latitude, longitude, date, zone)
        val today = prayerTimes(latitude, longitude, date, zone, location)
        val tomorrow = prayerTimes(latitude, longitude, followingDate, zone, location)
        assertEquals(markers, result.solar, name)
        for ((actual, expected) in listOf(markers.sunrise to sunrise, markers.solarNoon to noon, markers.sunset to sunset)) {
            assertTrue(kotlin.math.abs(actual.epochSecond - expected) <= 60, name)
        }
        assertEquals(markers.sunrise.plusSeconds(after * 60L), result.ishraq.orElseThrow(), name)
        assertEquals(markers.solarNoon.minusSeconds(before * 60L), result.duha.orElseThrow().end, name)
        assertEquals(PrayerWindow(today.maghrib, today.isha), result.awwabinAfterMaghrib.orElseThrow(), name)
        assertEquals(PrayerWindow(today.isha, tomorrow.fajr), result.tahajjud.orElseThrow(), name)
        assertEquals(result.tahajjud, result.witr(), name)
        val night = Duration.between(markers.sunset, tomorrow.fajr)
        assertEquals(markers.sunset.plus(night.multipliedBy(2).dividedBy(3)), result.lastThirdOfTheNight, name)
    }

    @Test
    fun handlesCustomOffsetsAndUnavailableWindows() {
        val parameters = PrayerCalculationMethod.KARACHI.parameters(PrayerMadhab.SHAFI)
        parameters.adjustments.maghrib = 5
        val result = prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", parameters,
            PrayerObservanceOptions(600, 10))
        assertEquals(result.solar.sunset.plusSeconds(300), result.awwabinAfterMaghrib.orElseThrow().start)
        assertTrue(result.ishraq.isEmpty)
        assertTrue(result.duha.isEmpty)
        assertTrue(result.tahajjud.isPresent)
        assertThrows(IllegalArgumentException::class.java) { PrayerObservanceOptions(0, -1) }
    }
}
