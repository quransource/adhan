package com.quransource.adhan;

import java.time.LocalDate;

/** A timetable paired with its civil date at the prayer location. */
public record DatedPrayerTimes(LocalDate date, DailyPrayerTimes times) {}
