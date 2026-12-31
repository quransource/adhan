package com.quransource.adhan;

import java.time.Instant;
import java.util.Optional;

/** A time interval with an inclusive start and exclusive end. */
public record PrayerWindow(Instant start, Instant end) {
    public PrayerWindow {
        if (!start.isBefore(end)) {
            throw new IllegalArgumentException("The start must occur before the end.");
        }
    }

    static Optional<PrayerWindow> between(Instant start, Instant end) {
        return start.isBefore(end) ? Optional.of(new PrayerWindow(start, end)) : Optional.empty();
    }
}
