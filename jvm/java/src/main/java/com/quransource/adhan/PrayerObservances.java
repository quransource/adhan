package com.quransource.adhan;

import java.time.Duration;
import java.time.Instant;
import java.time.temporal.ChronoUnit;
import java.util.Optional;

/** Solar reference times and voluntary prayer windows for the date and ensuing night. */
public record PrayerObservances(
        SolarMarkers solar,
        Optional<Instant> ishraq,
        Optional<PrayerWindow> duha,
        Optional<PrayerWindow> awwabinAfterMaghrib,
        Optional<PrayerWindow> tahajjud,
        Optional<PrayerWindow> preferredTahajjud,
        Instant middleOfTheNight,
        Instant lastThirdOfTheNight,
        Instant followingFajr) {
    public Optional<PrayerWindow> witr() {
        return tahajjud;
    }

    static PrayerObservances calculate(SolarMarkers solar, DailyPrayerTimes today,
            Instant fajr, PrayerObservanceOptions options) {
        var sunset = solar.sunset();
        var night = Duration.between(sunset, fajr);
        if (night.isNegative() || night.isZero()) {
            throw new IllegalStateException("The following Fajr must occur after sunset.");
        }
        var lastThird = sunset.plus(night.multipliedBy(2).dividedBy(3));
        var duha = PrayerWindow.between(
                solar.sunrise().plus(options.minutesAfterSunrise(), ChronoUnit.MINUTES),
                solar.solarNoon().minus(options.minutesBeforeSolarNoon(), ChronoUnit.MINUTES));
        var afterIsha = later(sunset, today.isha());
        return new PrayerObservances(
                solar, duha.map(PrayerWindow::start), duha,
                PrayerWindow.between(later(sunset, today.maghrib()), today.isha().isBefore(fajr) ? today.isha() : fajr),
                PrayerWindow.between(afterIsha, fajr),
                PrayerWindow.between(later(afterIsha, lastThird), fajr),
                sunset.plus(night.dividedBy(2)), lastThird, fajr);
    }

    private static Instant later(Instant first, Instant second) {
        return first.isAfter(second) ? first : second;
    }
}
