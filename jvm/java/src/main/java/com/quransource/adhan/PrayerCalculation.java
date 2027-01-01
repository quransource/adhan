package com.quransource.adhan;

import java.time.Instant;
import java.time.LocalDate;

final class PrayerCalculation {
    private static final int SECONDS_PER_DAY = 86_400;
    private static final int MINIMUM_GAP_SECONDS = 300;
    private static final int[] SEASON_BOUNDARIES = {0, 91, 137, 183, 229, 275, 365};
    private static final int[] SEASON_POINTS = {1, 2, 3, 4, 3, 2, 1};
    private static final double[] DAWN = {75, 28.65, 19.44, 32.74, 48.1};
    private static final double[] GENERAL_DUSK = {75, 25.6, 2.05, -9.21, 6.14};
    private static final double[] RED_DUSK = {62, 17.4, -7.16, 5.12, 19.44};
    private static final double[] WHITE_DUSK = {75, 25.6, 7.16, 36.84, 81.84};

    private PrayerCalculation() {}

    static DailyPrayerTimes calculate(LocalDate date, double latitude, double longitude,
                                      CalculationParameters parameters) {
        if (!validAngle(parameters.fajrAngle) || !validAngle(parameters.ishaAngle)
                || !validAngle(parameters.maghribAngle) || parameters.ishaInterval < 0) return null;
        if (parameters.elevationFromHorizon == null) {
            throw new IllegalArgumentException("Provide a horizon elevation.");
        }
        Instant[] events = resolveDay(date, latitude, longitude, parameters);
        if (events == null) return null;
        double[] offsets = parameters.adjustments.values();
        for (int i = 0; i < events.length; i++) {
            events[i] = events[i].plusSeconds((long) Math.floor(offsets[i] * 60));
            if (i > 0 && !orderedGap(events[i - 1], events[i])) return null;
        }
        return new DailyPrayerTimes(events[0], events[1], events[2], events[3], events[4], events[5]);
    }

    private static boolean orderedGap(Instant earlier, Instant later) {
        return later.getEpochSecond() - earlier.getEpochSecond() >= MINIMUM_GAP_SECONDS;
    }

    private static Instant[] candidate(long day, LocalDate date, double latitude, double longitude,
                                       CalculationParameters parameters) {
        var elevation = parameters.elevationFromHorizon;
        var sun = new SolarDay(day, latitude, longitude, elevation);
        if (!Double.isFinite(sun.sunrise + sun.sunset)) return null;
        var next = new SolarDay(day + 1, latitude, longitude, elevation);
        double night = next.sunrise + 1440 - sun.sunset;
        if (!(night > 0)) return null;
        boolean seasonal = parameters.method == Adhan.Method.MOONSIGHTING_COMMITTEE;
        var portions = parameters.nightPortions();
        double dawnLimit = night * portions.fajr();
        double duskLimit = night * portions.isha();
        if (seasonal) {
            var solstice = LocalDate.of(date.getYear(), latitude >= 0 ? 12 : 6, 21);
            if (solstice.isAfter(date)) solstice = solstice.minusYears(1);
            int elapsed = (int) Math.min(date.toEpochDay() - solstice.toEpochDay(), 364);
            dawnLimit = seasonalMinutes(elapsed, latitude, DAWN);
            duskLimit = seasonalMinutes(elapsed, latitude, switch (parameters.shafaq) {
                case GENERAL -> GENERAL_DUSK;
                case AHMER -> RED_DUSK;
                case ABYAD -> WHITE_DUSK;
            });
        }
        boolean seventh = seasonal && Math.abs(latitude) >= 55;
        double dawn = seventh ? sun.sunrise - night / 7 : sun.twilight(parameters.fajrAngle, -1);
        double dusk = seventh ? sun.sunset + night / 7 : sun.twilight(parameters.ishaAngle, 1);
        double safeFajr = sun.sunrise - dawnLimit;
        double safeIsha = sun.sunset + duskLimit;
        double fajr = sun.sunrise - dawn >= 5 ? Math.max(dawn, safeFajr) : safeFajr;
        double isha = dusk - sun.sunset >= 5 ? Math.min(dusk, safeIsha) : safeIsha;
        double maghrib = sun.sunset;
        double twilight = parameters.maghribAngle > 0 ? sun.twilight(parameters.maghribAngle, 1) : Double.NaN;
        if (parameters.ishaInterval > 0) {
            if (twilight > maghrib) maghrib = twilight;
            isha = maghrib + parameters.ishaInterval;
        } else if (twilight > maghrib && twilight < isha) {
            maghrib = twilight;
        }

        int shadow = parameters.madhab == Adhan.Madhab.HANAFI ? 2 : 1;
        double[] minutes = {fajr, sun.sunrise, sun.noon, sun.asr(shadow), maghrib, isha};
        double[] methodOffsets = parameters.methodAdjustments.values();
        Instant[] events = new Instant[minutes.length];
        for (int i = 0; i < minutes.length; i++) {
            double minute = minutes[i] + methodOffsets[i];
            if (!Double.isFinite(minute)) return null;
            minute = switch (parameters.rounding) {
                case NEAREST -> Math.floor(minute + 0.5);
                case UP -> Math.ceil(minute);
                case NONE -> minute;
            };
            events[i] = Instant.ofEpochSecond(date.toEpochDay() * SECONDS_PER_DAY + (long) Math.floor(minute * 60));
            if (i > 0 && !orderedGap(events[i - 1], events[i])) return null;
        }
        return events;
    }

    static SolarMarkers markers(LocalDate date, double latitude, double longitude,
                                CalculationParameters.HorizonElevation elevation) {
        long day = date.toEpochDay();
        var solar = new SolarDay(day, latitude, longitude, elevation);
        if (!Double.isFinite(solar.sunrise + solar.sunset)) return null;
        long midnight = day * SECONDS_PER_DAY;
        var sunrise = Instant.ofEpochSecond(midnight + Math.round(solar.sunrise) * 60);
        var noon = Instant.ofEpochSecond(midnight + Math.round(solar.noon) * 60);
        var sunset = Instant.ofEpochSecond(midnight + Math.round(solar.sunset) * 60);
        return sunrise.isBefore(noon) && noon.isBefore(sunset) ? new SolarMarkers(sunrise, noon, sunset) : null;
    }

    private static boolean validAngle(double angle) {
        return angle >= 0 && angle <= 90;
    }

    private static double seasonalMinutes(int elapsed, double latitude, double[] coefficients) {
        int segment = 0;
        while (elapsed >= SEASON_BOUNDARIES[segment + 1]) segment++;
        double fraction = (double) (elapsed - SEASON_BOUNDARIES[segment])
                / (SEASON_BOUNDARIES[segment + 1] - SEASON_BOUNDARIES[segment]);
        double start = coefficients[SEASON_POINTS[segment]];
        double end = coefficients[SEASON_POINTS[segment + 1]];
        return coefficients[0] + Math.abs(latitude) / 55 * (start + (end - start) * fraction);
    }

    private static Instant[] resolveDay(LocalDate date, double latitude, double longitude,
                                        CalculationParameters parameters) {
        long day = date.toEpochDay();
        Instant[] direct = candidate(day, date, latitude, longitude, parameters);
        if (direct != null) return direct;
        if (parameters.polarCircleResolution == CalculationParameters.PolarCircleResolution.AQRAB_BALAD) {
            for (double nearby = Math.abs(latitude); nearby > 0;) {
                nearby = Math.max(0, nearby - 0.5);
                Instant[] result = candidate(day, date, Math.copySign(nearby, latitude), longitude, parameters);
                if (result != null) return result;
            }
        } else if (parameters.polarCircleResolution == CalculationParameters.PolarCircleResolution.AQRAB_YAUM) {
            for (int offset = 1; offset <= 183; ++offset) {
                Instant[] result = candidate(day + offset, date, latitude, longitude, parameters);
                if (result == null) result = candidate(day - offset, date, latitude, longitude, parameters);
                if (result != null) return result;
            }
        }
        return null;
    }
}
