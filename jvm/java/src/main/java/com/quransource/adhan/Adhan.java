package com.quransource.adhan;

import java.time.DateTimeException;
import java.time.Duration;
import java.time.Instant;
import java.time.LocalDate;
import java.time.LocalTime;
import java.time.ZoneId;
import java.util.List;
import java.util.regex.Pattern;

/** Calculates Islamic prayer times for a location's Gregorian calendar date. */
public final class Adhan {
    private static final Pattern ISO_DATE = Pattern.compile("[0-9]{4}-[0-9]{2}-[0-9]{2}");

    private Adhan() {}

    public enum Method {
        MUSLIM_WORLD_LEAGUE(18, 17),
        EGYPTIAN(19.5, 17.5),
        KARACHI(18, 18),
        UMM_AL_QURA(18.5, 0),
        DUBAI(18.2, 18.2),
        MOONSIGHTING_COMMITTEE(18, 18),
        NORTH_AMERICA(15, 15),
        KUWAIT(18, 17.5),
        QATAR(18, 0),
        SINGAPORE(20, 18),
        TEHRAN(17.7, 14),
        TURKEY(18, 17);

        private final double fajrAngle;
        private final double ishaAngle;

        Method(double fajrAngle, double ishaAngle) {
            this.fajrAngle = fajrAngle;
            this.ishaAngle = ishaAngle;
        }

        /** Builds editable calculation parameters for this preset. */
        public CalculationParameters parameters(Madhab madhab) {
            if (madhab == null) {
                throw new IllegalArgumentException("Provide a madhab.");
            }
            var parameters = new CalculationParameters(this, fajrAngle, ishaAngle);
            parameters.madhab = madhab;
            var offsets = parameters.methodAdjustments;
            switch (this) {
                case MUSLIM_WORLD_LEAGUE, EGYPTIAN, KARACHI, NORTH_AMERICA -> offsets.dhuhr = 1;
                case UMM_AL_QURA, QATAR -> parameters.ishaInterval = 90;
                case DUBAI -> {
                    offsets.sunrise = -3;
                    offsets.dhuhr = offsets.asr = offsets.maghrib = 3;
                }
                case MOONSIGHTING_COMMITTEE -> {
                    offsets.dhuhr = 5;
                    offsets.maghrib = 3;
                }
                case SINGAPORE -> {
                    offsets.dhuhr = 1;
                    parameters.rounding = CalculationParameters.Rounding.UP;
                }
                case TEHRAN -> parameters.maghribAngle = 4.5;
                case TURKEY -> {
                    offsets.sunrise = -7;
                    offsets.dhuhr = 5;
                    offsets.asr = 4;
                    offsets.maghrib = 7;
                }
                case KUWAIT -> { }
            }
            return parameters;
        }
    }

    public enum Madhab { SHAFI, HANAFI }

    public static DailyPrayerTimes prayerTimes(
            double latitude, double longitude, String date, String timeZone, Method method) {
        return prayerTimes(latitude, longitude, date, timeZone, method, Madhab.HANAFI);
    }

    /**
     * Returns absolute instants for a local date in YYYY-MM-DD format.
     *
     * @throws IllegalArgumentException if an input is invalid
     * @throws IllegalStateException if the full timetable is unavailable
     */
    public static DailyPrayerTimes prayerTimes(
            double latitude, double longitude, String date, String timeZone,
            Method method, Madhab madhab) {
        if (method == null) {
            throw new IllegalArgumentException("Provide a calculation method.");
        }
        return prayerTimesWithParameters(latitude, longitude, date, timeZone, method.parameters(madhab));
    }

    /** Calculates a local day's timetable using editable calculation parameters. */
    public static DailyPrayerTimes prayerTimesWithParameters(
            double latitude, double longitude, String date, String timeZone,
            CalculationParameters parameters) {
        validateCoordinates(latitude, longitude);
        var zone = parseTimeZone(timeZone);
        var day = localCalculationDate(date, zone);
        if (parameters == null) {
            throw new IllegalArgumentException("Provide calculation parameters.");
        }
        // Dhuhr identifies which solar calculation day belongs to the civil date.
        for (int offset : new int[] {0, -1, 1}) {
            var seed = day.plusDays(offset);
            var times = PrayerCalculation.calculate(seed, latitude, longitude, parameters);
            if (times != null && times.dhuhr().atZone(zone).toLocalDate().equals(day)) {
                return times;
            }
        }
        throw new IllegalStateException("Prayer times could not be calculated for this date and location.");
    }

    /** Resolves an instant to the prayer location's civil date and calculates its timetable. */
    public static DatedPrayerTimes prayerTimesAt(
            Instant instant, double latitude, double longitude, String timeZone,
            Method method, Madhab madhab) {
        if (method == null) {
            throw new IllegalArgumentException("Provide a calculation method.");
        }
        return prayerTimesAt(instant, latitude, longitude, timeZone, method.parameters(madhab));
    }

    /** Calculates a timetable for each local date, including both endpoints. */
    public static List<DatedPrayerTimes> prayerCalendar(
            double latitude, double longitude, String startDate, String endDate, String timeZone,
            Method method, Madhab madhab) {
        if (method == null) {
            throw new IllegalArgumentException("Provide a calculation method.");
        }
        return prayerCalendar(latitude, longitude, startDate, endDate, timeZone, method.parameters(madhab));
    }

    /** Calculates a date range with editable calculation parameters. */
    public static List<DatedPrayerTimes> prayerCalendar(
            double latitude, double longitude, String startDate, String endDate, String timeZone,
            CalculationParameters parameters) {
        var first = parseCalendarDate(startDate);
        var last = parseCalendarDate(endDate);
        if (last.isBefore(first)) {
            throw new IllegalArgumentException("The last date must be on or after the first date.");
        }
        return first.datesUntil(last.plusDays(1))
                .map(date -> new DatedPrayerTimes(date, prayerTimesWithParameters(
                        latitude, longitude, date.toString(), timeZone, parameters)))
                .toList();
    }

    /** Resolves an instant using editable calculation parameters. */
    public static DatedPrayerTimes prayerTimesAt(
            Instant instant, double latitude, double longitude, String timeZone,
            CalculationParameters parameters) {
        var zone = parseTimeZone(timeZone);
        if (instant == null) {
            throw new IllegalArgumentException("Provide a valid instant.");
        }
        final LocalDate date;
        try {
            date = instant.atZone(zone).toLocalDate();
        } catch (DateTimeException error) {
            throw new IllegalArgumentException("The instant is outside the supported calendar range.", error);
        }
        return new DatedPrayerTimes(date, prayerTimesWithParameters(
                latitude, longitude, date.toString(), timeZone, parameters));
    }

    /** Returns the initial Qibla bearing in degrees clockwise from true north. */
    public static double qiblaDirection(double latitude, double longitude) {
        validateCoordinates(latitude, longitude);
        return SolarDay.bearing(latitude, longitude);
    }

    /** Divides the night from the current day's Maghrib to the following day's Fajr. */
    public static NightPrayerTimes sunnahTimes(DailyPrayerTimes today, DailyPrayerTimes followingDay) {
        var night = Duration.between(today.maghrib(), followingDay.fajr());
        if (night.isNegative() || night.isZero()) {
            throw new IllegalArgumentException("The following Fajr must occur after Maghrib.");
        }
        return new NightPrayerTimes(
                today.maghrib().plus(night.dividedBy(2)),
                today.maghrib().plus(night.multipliedBy(2).dividedBy(3)));
    }

    /** Calculates sunrise, solar transit, and sunset without prayer-method offsets. */
    public static SolarMarkers solarMarkers(double latitude, double longitude, String date, String timeZone) {
        validateCoordinates(latitude, longitude);
        var zone = parseTimeZone(timeZone);
        var day = localCalculationDate(date, zone);
        for (int offset : new int[] {0, -1, 1}) {
            var solar = PrayerCalculation.markers(day.plusDays(offset), latitude, longitude);
            if (solar != null && solar.solarNoon().atZone(zone).toLocalDate().equals(day)) return solar;
        }
        throw new IllegalStateException("Solar markers could not be calculated for this date and location.");
    }

    /** Calculates solar times and voluntary prayer windows using the default minute buffers. */
    public static PrayerObservances prayerObservances(
            double latitude, double longitude, String date, String timeZone, Method method, Madhab madhab) {
        if (method == null) {
            throw new IllegalArgumentException("Provide a calculation method.");
        }
        return prayerObservances(latitude, longitude, date, timeZone,
                method.parameters(madhab), PrayerObservanceOptions.DEFAULT);
    }

    /** Calculates voluntary prayer windows using editable parameters and minute buffers. */
    public static PrayerObservances prayerObservances(
            double latitude, double longitude, String date, String timeZone,
            CalculationParameters parameters, PrayerObservanceOptions options) {
        if (options == null) {
            throw new IllegalArgumentException("Provide prayer observance options.");
        }
        var today = prayerTimesWithParameters(latitude, longitude, date, timeZone, parameters);
        var solar = solarMarkers(latitude, longitude, date, timeZone);
        // Resolving local noon also handles a civil date skipped by a time-zone transition.
        var followingDate = LocalDate.parse(date).plusDays(1).atTime(LocalTime.NOON)
                .atZone(parseTimeZone(timeZone)).toLocalDate();
        var next = prayerTimesWithParameters(latitude, longitude, followingDate.toString(), timeZone, parameters);
        return PrayerObservances.calculate(solar, today, next.fajr(), options);
    }

    private static LocalDate localCalculationDate(String date, ZoneId zone) {
        var day = parseCalendarDate(date);
        if (!day.atTime(LocalTime.NOON).atZone(zone).toLocalDate().equals(day)) {
            throw new IllegalArgumentException("This calendar date does not exist in the requested time zone.");
        }
        return day;
    }

    private static void validateCoordinates(double latitude, double longitude) {
        if (!Double.isFinite(latitude) || Math.abs(latitude) > 90 ||
                !Double.isFinite(longitude) || Math.abs(longitude) > 180) {
            throw new IllegalArgumentException("Latitude or longitude is out of range.");
        }
    }

    private static ZoneId parseTimeZone(String timeZone) {
        if (timeZone == null || !ZoneId.getAvailableZoneIds().contains(timeZone)) {
            throw new IllegalArgumentException("Use an IANA time zone identifier.");
        }
        return ZoneId.of(timeZone);
    }

    private static LocalDate parseCalendarDate(String date) {
        if (date == null || !ISO_DATE.matcher(date).matches()) {
            throw new IllegalArgumentException("Use a calendar date in YYYY-MM-DD format.");
        }
        final LocalDate day;
        try {
            day = LocalDate.parse(date);
        } catch (DateTimeException error) {
            throw new IllegalArgumentException("Invalid calendar date.", error);
        }
        if (day.getYear() < 100) {
            throw new IllegalArgumentException("The year must be 0100 or later.");
        }
        return day;
    }
}
