package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.*;

import java.time.Instant;
import java.util.Locale;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvFileSource;

class SkyTest {
    @Test
    void matchesJavaScriptAstronomy() {
        var observer = new Sky.SkyObserver(24.8607, 67.0011);
        var timetable = Adhan.prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", Adhan.Method.KARACHI);
        assertEquals(timetable.fajr(), timetable.timeForPrayer(PrayerName.FAJR));
        assertEquals(CalculationParameters.HighLatitudeRule.SEVENTH_OF_THE_NIGHT,
                CalculationParameters.HighLatitudeRule.recommended(-60));
        assertEquals(0.5, Adhan.Method.KARACHI.parameters(Adhan.Madhab.HANAFI).nightPortions().fajr());
        var at = Instant.parse("2027-01-01T12:00:00Z");
        var sun = Sky.sunTimes(observer, "2027-01-01", "Asia/Karachi");
        assertTrue(Math.abs(sun.sunrise().toEpochMilli() - 1798769796439L) < 2000);
        var moon = Sky.moonTimes(observer, "2027-01-01", "Asia/Karachi");
        assertTrue(Math.abs(moon.moonrise().toEpochMilli() - 1798749211813L) < 2000);
        assertNotNull(moon.moonset());
        var position = Sky.skyPosition(Sky.SkyBody.MOON, at, observer);
        assertEquals(-52.83878, position.altitudeDegrees(), 0.03);
        assertEquals(275.48925, position.azimuthDegrees(), 0.03);
        var phase = Sky.moonPhase(at);
        assertEquals(290.07042, phase.angleDegrees(), 0.03);
        assertEquals(0.33021, phase.illuminatedFraction(), 0.001);
        var quarter = Sky.nextMoonQuarter(at);
        assertEquals(Sky.MoonQuarterName.NEW_MOON, quarter.phase());
        assertTrue(Math.abs(quarter.time().toEpochMilli() - 1799353505910L) < 2000);
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/moon-quarters.csv", numLinesToSkip = 1)
    void sharedLunarQuarterReferences(String name, long afterMillis, String phase, long expectedMillis) {
        var after = Instant.ofEpochMilli(afterMillis);
        var actual = Sky.nextMoonQuarter(after);
        var expected = Sky.MoonQuarterName.valueOf(phase.replaceAll("([A-Z])", "_$1").toUpperCase(Locale.ROOT));
        assertEquals(expected, actual.phase(), name);
        assertTrue(actual.time().isAfter(after), name);
        assertTrue(Math.abs(actual.time().toEpochMilli() - expectedMillis) <= 2000, name);
    }

    @Test
    void treatsPolarEventsAsAbsentAndRejectsSkippedDates() {
        var polar = new Sky.SkyObserver(78.22, 15.64);
        var sun = Sky.sunTimes(polar, "2027-06-21", "Arctic/Longyearbyen");
        assertNull(sun.sunrise());
        assertNotNull(sun.solarNoon());
        assertThrows(IllegalArgumentException.class, () -> Sky.moonTimes(polar, "2011-12-30", "Pacific/Apia"));
    }
}
