package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.time.LocalDate;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvFileSource;

class PrayerCalendarTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/calendar-ranges.csv", numLinesToSkip = 1)
    void returnsACompleteRange(String name, double latitude, double longitude, String zone,
            String startDate, String endDate, int expectedCount) {
        var entries = Adhan.prayerCalendar(latitude, longitude, startDate, endDate, zone,
                Adhan.Method.KARACHI, Adhan.Madhab.HANAFI);
        var start = LocalDate.parse(startDate);
        assertEquals(expectedCount, entries.size(), name);
        for (int index = 0; index < entries.size(); index++) {
            var date = start.plusDays(index);
            var entry = entries.get(index);
            assertEquals(date, entry.date(), name);
            assertEquals(Adhan.prayerTimes(latitude, longitude, date.toString(), zone, Adhan.Method.KARACHI),
                    entry.times(), name);
        }
    }

    @Test
    void rejectsReversedAndSkippedDatesUsingEditableParameters() {
        var parameters = Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI);
        assertThrows(IllegalArgumentException.class, () ->
                Adhan.prayerCalendar(24.86, 67, "2026-01-02", "2026-01-01", "Asia/Karachi", parameters));
        assertThrows(IllegalArgumentException.class, () ->
                Adhan.prayerCalendar(-13.8333, -171.75, "2011-12-29", "2011-12-31", "Pacific/Apia", parameters));
    }
}
