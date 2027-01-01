package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.*;

import java.time.Instant;
import java.time.ZoneId;
import java.util.List;
import java.util.Locale;
import java.util.stream.Stream;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.CsvFileSource;
import org.junit.jupiter.params.provider.MethodSource;
import org.junit.jupiter.params.provider.ValueSource;

class AdhanTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/prayer-times.csv", numLinesToSkip = 1)
    void matchesReference(String name, double latitude, double longitude, String date, String zone,
            String methodName, String madhabName, long fajr, long sunrise, long dhuhr,
            long asr, long maghrib, long isha) {
        checkTimetable(name, latitude, longitude, date, zone, methodName, madhabName,
                List.of(fajr, sunrise, dhuhr, asr, maghrib, isha), 60);
    }

    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/preset-timetables.csv", numLinesToSkip = 1)
    void preservesEveryPreset(String name, double latitude, double longitude, String date, String zone,
            String methodName, String madhabName, long fajr, long sunrise, long dhuhr,
            long asr, long maghrib, long isha) {
        checkTimetable(name, latitude, longitude, date, zone, methodName, madhabName,
                List.of(fajr, sunrise, dhuhr, asr, maghrib, isha), 0);
    }

    private void checkTimetable(String name, double latitude, double longitude, String date, String zone,
            String methodName, String madhabName, List<Long> expected, long tolerance) {
        var method = Adhan.Method.valueOf(methodName.replaceAll("([A-Z])", "_$1").toUpperCase(Locale.ROOT));
        var madhab = switch (madhabName) {
            case "shafi" -> Adhan.Madhab.SHAFI;
            case "hanafi" -> Adhan.Madhab.HANAFI;
            default -> throw new AssertionError(madhabName);
        };
        var times = Adhan.prayerTimes(latitude, longitude, date, zone, method, madhab);
        var actual = List.of(times.fajr(), times.sunrise(), times.dhuhr(), times.asr(), times.maghrib(), times.isha());
        var labels = List.of("Fajr", "sunrise", "Dhuhr", "Asr", "Maghrib", "Isha");
        for (int index = 0; index < actual.size(); index++) {
            long difference = Math.abs(actual.get(index).getEpochSecond() - expected.get(index));
            assertTrue(difference <= tolerance, name + " " + labels.get(index) + ": " + difference + " seconds");
            if (index > 0) assertTrue(actual.get(index - 1).isBefore(actual.get(index)));
        }
        assertEquals(date, times.dhuhr().atZone(ZoneId.of(zone)).toLocalDate().toString());
    }

    @ParameterizedTest
    @ValueSource(strings = {"2027-02-29", "2027-2-28", "2011-12-30", "0099-12-31",
            "2026-04-31", "2026-00-01", "2026-01-00", "2026-01-01T12:00:00", ""})
    void rejectsInvalidOrSkippedDates(String date) {
        assertThrows(IllegalArgumentException.class, () -> Adhan.prayerTimes(
                -13.8333, -171.75, date, "Pacific/Apia", Adhan.Method.KARACHI));
    }

    @ParameterizedTest
    @ValueSource(strings = {"Mars/Olympus", "+05:00", ""})
    void rejectsInvalidTimeZones(String zone) {
        assertThrows(IllegalArgumentException.class, () -> Adhan.prayerTimes(
                24.86, 67, "2027-01-01", zone, Adhan.Method.KARACHI));
    }

    static Stream<Arguments> invalidCoordinates() {
        return Stream.of(
                Arguments.of(Double.NaN, 67), Arguments.of(Double.POSITIVE_INFINITY, 67),
                Arguments.of(90.1, 67), Arguments.of(-90.1, 67),
                Arguments.of(24, 181), Arguments.of(24, -181),
                Arguments.of(24, Double.NEGATIVE_INFINITY));
    }

    @ParameterizedTest
    @MethodSource("invalidCoordinates")
    void rejectsInvalidCoordinates(double latitude, double longitude) {
        assertThrows(IllegalArgumentException.class, () -> Adhan.prayerTimes(
                latitude, longitude, "2027-01-01", "Asia/Karachi", Adhan.Method.KARACHI));
    }

    @ParameterizedTest
    @ValueSource(strings = {"2026-06-21", "2026-12-21"})
    void rejectsUnavailablePolarSchedules(String date) {
        assertThrows(IllegalStateException.class, () -> Adhan.prayerTimes(
                78.2232, 15.6267, date, "Arctic/Longyearbyen", Adhan.Method.MUSLIM_WORLD_LEAGUE));
    }

    @Test
    void defaultsToHanafiAndChangesOnlyAsr() {
        var standard = Adhan.prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", Adhan.Method.KARACHI);
        var shafi = Adhan.prayerTimes(
                24.8607, 67.0011, "2027-01-01", "Asia/Karachi", Adhan.Method.KARACHI, Adhan.Madhab.SHAFI);
        var hanafi = Adhan.prayerTimes(
                24.8607, 67.0011, "2027-01-01", "Asia/Karachi", Adhan.Method.KARACHI, Adhan.Madhab.HANAFI);
        assertEquals(hanafi, standard);
        assertEquals(Adhan.Madhab.HANAFI, new CalculationParameters(18, 18).madhab);
        assertEquals(Instant.parse("2027-01-01T00:55:00Z"), hanafi.fajr());
        assertTrue(hanafi.asr().isAfter(shafi.asr()));
        assertEquals(shafi, new DailyPrayerTimes(
                hanafi.fajr(), hanafi.sunrise(), hanafi.dhuhr(), shafi.asr(), hanafi.maghrib(), hanafi.isha()));
    }
}
