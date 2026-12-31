package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.*;

import java.time.Instant;
import java.time.LocalDate;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvFileSource;

class InstantTest {
    @ParameterizedTest(name = "{0}")
    @CsvFileSource(resources = "/instant-dates.csv", numLinesToSkip = 1)
    void resolvesCivilDate(String name, double latitude, double longitude, String zone,
            String instant, String date) {
        var at = Instant.parse(instant);
        var method = Adhan.Method.KARACHI;
        var dated = Adhan.prayerTimesAt(at, latitude, longitude, zone, method, Adhan.Madhab.HANAFI);
        var editable = Adhan.prayerTimesAt(at, latitude, longitude, zone, method.parameters(Adhan.Madhab.HANAFI));

        assertEquals(LocalDate.parse(date), dated.date(), name);
        assertEquals(Adhan.prayerTimes(latitude, longitude, date, zone, method), dated.times(), name);
        assertEquals(dated, editable, name);
    }

    @Test
    void rejectsInvalidInstantsAndTimeZones() {
        var parameters = Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI);
        assertThrows(IllegalArgumentException.class, () ->
                Adhan.prayerTimesAt(null, 24.86, 67, "Asia/Karachi", parameters));
        assertThrows(IllegalArgumentException.class, () ->
                Adhan.prayerTimesAt(Instant.MAX, 24.86, 67, "Asia/Karachi", parameters));
        assertThrows(IllegalArgumentException.class, () ->
                Adhan.prayerTimesAt(Instant.EPOCH, 24.86, 67, "+05:00", parameters));
    }

    @Test
    void appliesEditableMinuteAdjustments() {
        var parameters = Adhan.Method.KARACHI.parameters(Adhan.Madhab.SHAFI);
        var at = Instant.parse("2027-01-01T00:00:00Z");
        var initial = Adhan.prayerTimesAt(at, 24.86, 67, "Asia/Karachi", parameters);
        parameters.adjustments.fajr = 3;
        var adjusted = Adhan.prayerTimesAt(at, 24.86, 67, "Asia/Karachi", parameters);
        assertEquals(initial.times().fajr().plusSeconds(180), adjusted.times().fajr());
        assertEquals(initial.times().isha(), adjusted.times().isha());
    }
}
