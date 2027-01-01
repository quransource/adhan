package com.quransource.adhan.kotlin

import java.time.Instant
import java.time.ZoneId
import org.junit.jupiter.api.Assertions.assertEquals
import org.junit.jupiter.api.Assertions.assertThrows
import org.junit.jupiter.api.Assertions.assertTrue
import org.junit.jupiter.api.Test
import org.junit.jupiter.params.ParameterizedTest
import org.junit.jupiter.params.provider.CsvFileSource
import org.junit.jupiter.params.provider.ValueSource

class AdhanTest {
    @Test
    fun exposesPresetParametersAndScheduleUtilities() {
        val method = PrayerCalculationMethod.UMM_AL_QURA
        val today = prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", method)
        val tomorrow = prayerTimes(
            24.8607, 67.0011, "2027-01-02", "Asia/Karachi", method.parameters(PrayerMadhab.SHAFI),
        )
        val night = sunnahTimes(today, tomorrow)
        assertEquals(PrayerName.FAJR, today.currentPrayer(today.sunrise).orElseThrow().prayer)
        assertEquals(PrayerName.DHUHR, today.nextPrayer(today.sunrise).orElseThrow().prayer)
        assertTrue(night.middleOfTheNight > today.maghrib)
        assertTrue(night.lastThirdOfTheNight > night.middleOfTheNight)
        assertTrue(night.lastThirdOfTheNight < tomorrow.fajr)
        assertEquals(58.48, qiblaDirection(40.7128, -74.006), 0.1)
    }

    @Test
    fun usesHorizonElevationForSunsetMaghribAndFixedIsha() {
        val date = "2027-01-01"
        val zone = "Asia/Karachi"
        val elevation = HorizonElevation(0.0, 450.0)
        val settings = PrayerCalculationMethod.UMM_AL_QURA.parameters(PrayerMadhab.HANAFI)
        settings.elevationFromHorizon = elevation
        val times = prayerTimes(24.8607, 67.0011, date, zone, settings)
        val solar = solarMarkers(24.8607, 67.0011, date, zone, elevation)
        assertEquals(1798808280L, times.maghrib.epochSecond)
        assertEquals(solar.sunset, times.maghrib)
        assertEquals(5400L, times.isha.epochSecond - times.maghrib.epochSecond)
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/prayer-times.csv"], numLinesToSkip = 1)
    fun matchesReference(
        name: String, latitude: Double, longitude: Double, date: String, zone: String,
        method: String, madhab: String, fajr: Long, sunrise: Long, dhuhr: Long,
        asr: Long, maghrib: Long, isha: Long,
    ) {
        checkTimetable(name, latitude, longitude, date, zone, method, madhab,
            listOf(fajr, sunrise, dhuhr, asr, maghrib, isha), 60)
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/preset-timetables.csv"], numLinesToSkip = 1)
    fun preservesEveryPreset(
        name: String, latitude: Double, longitude: Double, date: String, zone: String,
        method: String, madhab: String, fajr: Long, sunrise: Long, dhuhr: Long,
        asr: Long, maghrib: Long, isha: Long,
    ) {
        checkTimetable(name, latitude, longitude, date, zone, method, madhab,
            listOf(fajr, sunrise, dhuhr, asr, maghrib, isha), 0)
    }

    private fun checkTimetable(
        name: String, latitude: Double, longitude: Double, date: String, zone: String,
        method: String, madhab: String, expected: List<Long>, tolerance: Long,
    ) {
        val calculationMethod = PrayerCalculationMethod.valueOf(method.replace(Regex("([A-Z])"), "_$1").uppercase())
        val times = prayerTimes(latitude, longitude, date, zone, calculationMethod, PrayerMadhab.valueOf(madhab.uppercase()))
        val actual = listOf(times.fajr, times.sunrise, times.dhuhr, times.asr, times.maghrib, times.isha)
        actual.zip(expected).forEachIndexed { index, (instant, expectedSeconds) ->
            assertTrue(kotlin.math.abs(instant.epochSecond - expectedSeconds) <= tolerance, "$name prayer ${index + 1}")
        }
        assertTrue(actual.zipWithNext().all { (earlier, later) -> earlier < later })
        assertEquals(date, times.dhuhr.atZone(ZoneId.of(zone)).toLocalDate().toString())
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = ["/prayer-lookups.csv"], numLinesToSkip = 1)
    fun sharedPrayerLookupBoundaries(name: String, anchor: String, offset: Long, current: String, next: String) {
        val times = prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", PrayerCalculationMethod.KARACHI)
        val time = if (anchor == "sunrise") times.sunrise else times.timeForPrayer(PrayerName.valueOf(anchor.uppercase()))
        val at = time.plusMillis(offset)
        fun expectedEvent(prayer: String): PrayerEvent? {
            if (prayer == "none") return null
            val eventName = PrayerName.valueOf(prayer.uppercase())
            return PrayerEvent(eventName, times.timeForPrayer(eventName))
        }
        assertEquals(expectedEvent(current), times.currentPrayer(at).orElse(null), name)
        assertEquals(expectedEvent(next), times.nextPrayer(at).orElse(null), name)
    }

    @Test
    fun defaultsToHanafiAndChangesOnlyAsr() {
        val hanafi = prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", PrayerCalculationMethod.KARACHI)
        val shafi = prayerTimes(
            latitude = 24.8607, longitude = 67.0011, date = "2027-01-01", timeZone = "Asia/Karachi",
            method = PrayerCalculationMethod.KARACHI, madhab = PrayerMadhab.SHAFI,
        )
        val explicitHanafi = prayerTimes(
            24.8607, 67.0011, "2027-01-01", "Asia/Karachi", PrayerCalculationMethod.KARACHI, PrayerMadhab.HANAFI,
        )
        assertEquals(explicitHanafi, hanafi)
        assertEquals(Instant.parse("2027-01-01T00:55:00Z"), shafi.fajr)
        assertTrue(hanafi.asr > shafi.asr)
        assertEquals(shafi, DailyPrayerTimes(hanafi.fajr, hanafi.sunrise, hanafi.dhuhr, shafi.asr, hanafi.maghrib, hanafi.isha))
    }

    @ParameterizedTest
    @ValueSource(strings = ["2027-02-29", "2027-2-28", "2011-12-30", "0099-12-31", ""])
    fun rejectsInvalidOrSkippedDates(date: String) {
        assertThrows(IllegalArgumentException::class.java) {
            prayerTimes(-13.8333, -171.75, date, "Pacific/Apia", PrayerCalculationMethod.KARACHI)
        }
    }

    @ParameterizedTest
    @ValueSource(strings = ["Mars/Olympus", "+05:00", ""])
    fun rejectsInvalidTimeZones(zone: String) {
        assertThrows(IllegalArgumentException::class.java) {
            prayerTimes(24.86, 67.0, "2027-01-01", zone, PrayerCalculationMethod.KARACHI)
        }
    }

    @ParameterizedTest
    @ValueSource(doubles = [90.1, -90.1, Double.NaN, Double.POSITIVE_INFINITY])
    fun rejectsInvalidLatitude(latitude: Double) {
        assertThrows(IllegalArgumentException::class.java) {
            prayerTimes(latitude, 67.0, "2027-01-01", "Asia/Karachi", PrayerCalculationMethod.KARACHI)
        }
    }

    @ParameterizedTest
    @ValueSource(strings = ["2026-06-21", "2026-12-21"])
    fun rejectsUnavailablePolarSchedules(date: String) {
        assertThrows(IllegalStateException::class.java) {
            prayerTimes(78.2232, 15.6267, date, "Arctic/Longyearbyen", PrayerCalculationMethod.MUSLIM_WORLD_LEAGUE)
        }
    }
}
