package com.quransource.adhan;

import java.time.Instant;
import java.util.List;
import java.util.Optional;

/** A complete daily timetable expressed as absolute instants. */
public record DailyPrayerTimes(
        Instant fajr, Instant sunrise, Instant dhuhr, Instant asr, Instant maghrib, Instant isha) {
    /** Returns the absolute instant for one of the five daily prayers. */
    public Instant timeForPrayer(PrayerName prayer) {
        return switch (prayer) {
            case FAJR -> fajr;
            case DHUHR -> dhuhr;
            case ASR -> asr;
            case MAGHRIB -> maghrib;
            case ISHA -> isha;
        };
    }

    /** The most recent prayer in this timetable, including an exact match. */
    public Optional<PrayerEvent> currentPrayer(Instant at) {
        return events().stream().filter(event -> !event.time().isAfter(at)).reduce((first, last) -> last);
    }

    /** The next prayer in this timetable, strictly after the instant. */
    public Optional<PrayerEvent> nextPrayer(Instant at) {
        return events().stream().filter(event -> event.time().isAfter(at)).findFirst();
    }

    private List<PrayerEvent> events() {
        return List.of(new PrayerEvent(PrayerName.FAJR, fajr), new PrayerEvent(PrayerName.DHUHR, dhuhr),
                new PrayerEvent(PrayerName.ASR, asr), new PrayerEvent(PrayerName.MAGHRIB, maghrib),
                new PrayerEvent(PrayerName.ISHA, isha));
    }
}
