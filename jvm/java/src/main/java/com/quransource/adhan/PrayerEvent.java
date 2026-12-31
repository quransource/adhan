package com.quransource.adhan;

import java.time.Instant;

public record PrayerEvent(PrayerName prayer, Instant time) {}
