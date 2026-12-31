package com.quransource.adhan;

import static org.junit.jupiter.api.Assertions.*;

import java.time.Duration;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.EnumSource;

class ScheduleTest {
    @ParameterizedTest
    @EnumSource(Adhan.Method.class)
    void presetsMatchEditableParameters(Adhan.Method method) {
        var times = Adhan.prayerTimes(24.8607, 67.0011, "2027-01-01", "Asia/Karachi", method);
        var editable = Adhan.prayerTimesWithParameters(24.8607, 67.0011, "2027-01-01", "Asia/Karachi",
                method.parameters(Adhan.Madhab.HANAFI));
        assertEquals(times, editable);
    }

    @Test
    void findsPrayersAroundSunriseAndAtExactBoundaries() {
        var times = timetable("2027-01-01");
        assertTrue(times.currentPrayer(times.fajr().minusSeconds(1)).isEmpty());
        assertEquals(PrayerName.FAJR, times.currentPrayer(times.fajr()).orElseThrow().prayer());
        assertEquals(PrayerName.FAJR, times.currentPrayer(times.sunrise()).orElseThrow().prayer());
        assertEquals(times.dhuhr(), times.nextPrayer(times.sunrise()).orElseThrow().time());
        assertTrue(times.nextPrayer(times.isha()).isEmpty());
    }

    @Test
    void dividesTheNightFromMaghribToFollowingFajr() {
        var today = timetable("2027-01-01");
        var tomorrow = timetable("2027-01-02");
        var night = Duration.between(today.maghrib(), tomorrow.fajr());
        var times = Adhan.sunnahTimes(today, tomorrow);
        assertEquals(today.maghrib().plus(night.dividedBy(2)), times.middleOfTheNight());
        assertEquals(today.maghrib().plus(night.multipliedBy(2).dividedBy(3)), times.lastThirdOfTheNight());
        assertThrows(IllegalArgumentException.class, () -> Adhan.sunnahTimes(today, today));
    }

    @Test
    void findsTrueNorthBearingAndChecksCoordinates() {
        assertEquals(58.48, Adhan.qiblaDirection(40.7128, -74.006), 0.1);
        assertThrows(IllegalArgumentException.class, () -> Adhan.qiblaDirection(0, Double.NaN));
    }

    private DailyPrayerTimes timetable(String date) {
        return Adhan.prayerTimes(24.8607, 67.0011, date, "Asia/Karachi", Adhan.Method.KARACHI);
    }
}
