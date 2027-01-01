package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.*;

import java.time.Duration;
import java.time.Instant;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvFileSource;

class PrayerObservancesTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/observances.csv", numLinesToSkip = 1)
    void calculatesWindows(String name, double latitude, double longitude, String zone, String date,
            String followingDate, int after, int before, long sunrise, long noon, long sunset,
            int duhaAvailable, int tahajjudAvailable) {
        var result = Adhan.prayerObservances(latitude, longitude, date, zone,
                Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI), new PrayerObservanceOptions(after, before));
        var today = Adhan.prayerTimes(latitude, longitude, date, zone, Adhan.Method.KARACHI);
        var following = Adhan.prayerTimes(latitude, longitude, followingDate, zone, Adhan.Method.KARACHI);
        var solar = result.solar();
        assertClose(solar.sunrise(), sunrise, name);
        assertClose(solar.solarNoon(), noon, name);
        assertClose(solar.sunset(), sunset, name);
        if (duhaAvailable == 1) {
            assertEquals(solar.sunrise().plusSeconds(after * 60L), result.ishraq().orElseThrow());
            assertEquals(result.ishraq().orElseThrow(), result.duha().orElseThrow().start());
            assertEquals(solar.solarNoon().minusSeconds(before * 60L), result.duha().orElseThrow().end());
        } else {
            assertTrue(result.ishraq().isEmpty());
            assertTrue(result.duha().isEmpty());
        }
        assertEquals(new PrayerWindow(today.maghrib(), today.isha()), result.awwabinAfterMaghrib().orElseThrow());
        assertEquals(following.fajr(), result.followingFajr());
        var night = Duration.between(solar.sunset(), following.fajr());
        assertEquals(solar.sunset().plus(night.dividedBy(2)), result.middleOfTheNight());
        assertEquals(solar.sunset().plus(night.multipliedBy(2).dividedBy(3)), result.lastThirdOfTheNight());
        var preferredStart = today.isha().isAfter(result.lastThirdOfTheNight()) ? today.isha() : result.lastThirdOfTheNight();
        if (tahajjudAvailable == 1) {
            assertEquals(new PrayerWindow(today.isha(), following.fajr()), result.tahajjud().orElseThrow());
            assertEquals(new PrayerWindow(preferredStart, following.fajr()), result.preferredTahajjud().orElseThrow());
        } else {
            assertTrue(result.tahajjud().isEmpty());
            assertTrue(result.preferredTahajjud().isEmpty());
        }
    }

    @Test
    void usesSolarSunsetInsteadOfAdjustedMaghribAndAccountsForLateIsha() {
        var settings = Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI);
        settings.adjustments.maghrib = 5;
        settings.adjustments.isha = 480;
        var result = Adhan.prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
                settings, PrayerObservanceOptions.DEFAULT);
        var today = Adhan.prayerTimesWithParameters(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", settings);
        assertEquals(result.solar().sunset().plusSeconds(300), today.maghrib());
        assertEquals(today.maghrib(), result.awwabinAfterMaghrib().orElseThrow().start());
        assertTrue(result.lastThirdOfTheNight().isBefore(today.isha()));
        assertEquals(today.isha(), result.preferredTahajjud().orElseThrow().start());

        settings.adjustments.isha = 700;
        var delayed = Adhan.prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
                settings, PrayerObservanceOptions.DEFAULT);
        assertTrue(delayed.tahajjud().isEmpty());
        assertTrue(delayed.preferredTahajjud().isEmpty());
        assertEquals(delayed.followingFajr(), delayed.awwabinAfterMaghrib().orElseThrow().end());
    }

    @Test
    void rejectsNegativeBuffersAndKeepsNightWindowsWhenDuhaCollapses() {
        assertThrows(IllegalArgumentException.class, () -> new PrayerObservanceOptions(-1, 0));
        var result = Adhan.prayerObservances(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
                Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI), new PrayerObservanceOptions(600, 10));
        assertTrue(result.ishraq().isEmpty());
        assertTrue(result.duha().isEmpty());
        assertTrue(result.tahajjud().isPresent());
    }

    @Test
    void skipsAMissingCivilDateAndReportsPolarSunriseUnavailable() {
        var before = Adhan.prayerObservances(-13.8333, -171.75, "2011-12-29", "Pacific/Apia",
                Adhan.Method.KARACHI, Adhan.Madhab.SHAFI);
        var following = Adhan.prayerTimes(-13.8333, -171.75, "2011-12-31", "Pacific/Apia", Adhan.Method.KARACHI);
        assertEquals(following.fajr(), before.followingFajr());
        assertThrows(IllegalStateException.class, () ->
                Adhan.solarMarkers(78.2232, 15.6267, "2026-06-21", "Arctic/Longyearbyen"));
    }

    private static void assertClose(Instant actual, long expected, String caseName) {
        assertTrue(Math.abs(actual.getEpochSecond() - expected) <= 60, caseName + " " + actual);
    }
}
