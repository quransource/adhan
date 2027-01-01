package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.time.Instant;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvFileSource;

class SolarPrecisionTest {
    @ParameterizedTest(name = "{0} {4}")
    @CsvFileSource(resources = "/solar-reference.csv", numLinesToSkip = 1)
    void agreesWithIndependentSolarModel(String name, double latitude, double longitude, String zone,
            String date, long sunrise, long noon, long sunset) {
        var actual = Adhan.solarMarkers(latitude, longitude, date, zone);
        assertNear(actual.sunrise(), sunrise, "sunrise");
        assertNear(actual.solarNoon(), noon, "solar noon");
        assertNear(actual.sunset(), sunset, "sunset");
        assertTrue(actual.sunrise().isBefore(actual.solarNoon()) && actual.solarNoon().isBefore(actual.sunset()));
    }

    @Test
    void usesTomorrowsSunriseEvenIfTomorrowsSunsetIsMissing() {
        var actual = Adhan.solarMarkers(69.6492, 18.9553, "2026-05-17", "Europe/Oslo");
        assertTrue(actual.sunrise().isBefore(actual.solarNoon()) && actual.solarNoon().isBefore(actual.sunset()));
        var today = Adhan.prayerTimes(69.6492, 18.9553, "2026-05-17", "Europe/Oslo", Adhan.Method.KARACHI);
        assertEquals(actual.sunset(), today.maghrib());
        assertThrows(IllegalStateException.class,
                () -> Adhan.prayerTimes(69.6492, 18.9553, "2026-05-18", "Europe/Oslo", Adhan.Method.KARACHI));
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/horizon-elevation.csv", numLinesToSkip = 1)
    void matchesHorizonCases(String name, double latitude, double longitude, String date, String zone,
            String method, double east, double west, long fajr, long sunrise, long dhuhr, long asr, long sunset,
            long maghrib, long isha) {
        var settings = Adhan.Method.valueOf(method.replaceAll("(?<!^)([A-Z])", "_$1")
                .toUpperCase(java.util.Locale.ROOT)).parameters(Adhan.Madhab.HANAFI);
        var elevation = new CalculationParameters.HorizonElevation(east, west);
        settings.elevationFromHorizon = elevation;
        var times = Adhan.prayerTimesWithParameters(latitude, longitude, date, zone, settings);
        var solar = Adhan.solarMarkers(latitude, longitude, date, zone, elevation);
        long[] actual = {times.fajr().getEpochSecond(), times.sunrise().getEpochSecond(), times.dhuhr().getEpochSecond(),
            times.asr().getEpochSecond(), solar.sunset().getEpochSecond(), times.maghrib().getEpochSecond(),
            times.isha().getEpochSecond()};
        org.junit.jupiter.api.Assertions.assertArrayEquals(
                new long[] {fajr, sunrise, dhuhr, asr, sunset, maghrib, isha}, actual, name);
    }

    private static void assertNear(Instant actual, long expected, String event) {
        long drift = Math.abs(actual.getEpochSecond() - expected);
        assertTrue(drift <= 60, () -> event + " differs by " + drift + " seconds");
    }
}
