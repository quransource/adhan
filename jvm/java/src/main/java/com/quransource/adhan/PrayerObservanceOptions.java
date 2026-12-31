package com.quransource.adhan;

/** Whole-minute buffers for the Duha prayer window. */
public record PrayerObservanceOptions(int minutesAfterSunrise, int minutesBeforeSolarNoon) {
    public static final PrayerObservanceOptions DEFAULT = new PrayerObservanceOptions(20, 10);

    public PrayerObservanceOptions {
        if (minutesAfterSunrise < 0 || minutesBeforeSolarNoon < 0) {
            throw new IllegalArgumentException("Prayer window offsets must be nonnegative whole minutes.");
        }
    }
}
