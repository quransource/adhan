package com.quransource.adhan;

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
    void solarMarkersRemainAvailableBeforeTheFollowingSunriseDisappears() {
        var actual = Adhan.solarMarkers(69.6492, 18.9553, "2026-05-17", "Europe/Oslo");
        assertTrue(actual.sunrise().isBefore(actual.solarNoon()) && actual.solarNoon().isBefore(actual.sunset()));
        assertThrows(IllegalStateException.class,
                () -> Adhan.prayerTimes(69.6492, 18.9553, "2026-05-17", "Europe/Oslo", Adhan.Method.KARACHI));
    }

    private static void assertNear(Instant actual, long expected, String event) {
        long drift = Math.abs(actual.getEpochSecond() - expected);
        assertTrue(drift <= 60, () -> event + " differs by " + drift + " seconds");
    }
}
