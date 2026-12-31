package com.quransource.adhan;

import io.github.cosinekitty.astronomy.Aberration;
import io.github.cosinekitty.astronomy.Astronomy;
import io.github.cosinekitty.astronomy.Body;
import io.github.cosinekitty.astronomy.Direction;
import io.github.cosinekitty.astronomy.EquatorEpoch;
import io.github.cosinekitty.astronomy.Observer;
import io.github.cosinekitty.astronomy.Refraction;
import io.github.cosinekitty.astronomy.Time;
import java.time.Duration;
import java.time.Instant;

/** Sun and Moon events using local civil dates or absolute instants. */
public final class Sky {
    private Sky() {}

    /** Observer coordinates in decimal degrees and elevation in meters above sea level. */
    public record SkyObserver(double latitude, double longitude, double elevationMeters) {
        public SkyObserver(double latitude, double longitude) {
            this(latitude, longitude, 0);
        }

        public SkyObserver {
            Adhan.validateCoordinates(latitude, longitude);
            if (!Double.isFinite(elevationMeters)) throw new IllegalArgumentException("Use a finite elevation.");
        }

        private Observer engineObserver() {
            return new Observer(latitude, longitude, elevationMeters);
        }
    }

    /** Bodies available for apparent horizontal positions. */
    public enum SkyBody { SUN, MOON }

    /** Principal phases in order from new moon through last quarter. */
    public enum MoonQuarterName { NEW_MOON, FIRST_QUARTER, FULL_MOON, LAST_QUARTER }

    /** Solar events within a civil date. Missing events are null. */
    public record SunTimes(Instant astronomicalDawn, Instant nauticalDawn, Instant civilDawn,
            Instant sunrise, Instant solarNoon, Instant sunset, Instant civilDusk,
            Instant nauticalDusk, Instant astronomicalDusk) {}

    /** First lunar rise and set within a civil date. Missing events are null. */
    public record MoonTimes(Instant moonrise, Instant moonset) {}

    /** Apparent altitude and azimuth clockwise from true north, in degrees. */
    public record SkyPosition(double altitudeDegrees, double azimuthDegrees) {}

    /** Geocentric phase angle in degrees and illuminated fraction from zero to one. */
    public record MoonPhase(double angleDegrees, double illuminatedFraction) {}

    /** Principal lunar phase and its absolute instant. */
    public record MoonQuarter(MoonQuarterName phase, Instant time) {}

    private record ObservingWindow(Time from, Instant end, double days) {}

    /** Calculates Sun rise, set, transit, and three kinds of twilight for a local date. */
    public static SunTimes sunTimes(SkyObserver location, String date, String timeZone) {
        var window = observingWindow(date, timeZone);
        var observer = location.engineObserver();
        return new SunTimes(
                twilight(observer, window, Direction.Rise, -18), twilight(observer, window, Direction.Rise, -12),
                twilight(observer, window, Direction.Rise, -6), riseSet(Body.Sun, observer, window, Direction.Rise),
                inWindow(Astronomy.searchHourAngle(Body.Sun, observer, 0, window.from(), 1).getTime(), window),
                riseSet(Body.Sun, observer, window, Direction.Set), twilight(observer, window, Direction.Set, -6),
                twilight(observer, window, Direction.Set, -12), twilight(observer, window, Direction.Set, -18));
    }

    /** Calculates the first Moon rise and set within a local date. */
    public static MoonTimes moonTimes(SkyObserver location, String date, String timeZone) {
        var window = observingWindow(date, timeZone);
        var observer = location.engineObserver();
        return new MoonTimes(riseSet(Body.Moon, observer, window, Direction.Rise),
                riseSet(Body.Moon, observer, window, Direction.Set));
    }

    /** Calculates the apparent position of the Sun or Moon at an absolute instant. */
    public static SkyPosition skyPosition(SkyBody body, Instant instant, SkyObserver location) {
        var time = timeAt(instant);
        var observer = location.engineObserver();
        var target = switch (body) { case SUN -> Body.Sun; case MOON -> Body.Moon; };
        var equator = Astronomy.equator(target, time, observer, EquatorEpoch.OfDate, Aberration.Corrected);
        var horizontal = Astronomy.horizon(time, observer, equator.getRa(), equator.getDec(), Refraction.Normal);
        return new SkyPosition(horizontal.getAltitude(), horizontal.getAzimuth());
    }

    /** Calculates the Moon's phase angle and illuminated fraction. */
    public static MoonPhase moonPhase(Instant instant) {
        var time = timeAt(instant);
        return new MoonPhase(Astronomy.moonPhase(time), Astronomy.illumination(Body.Moon, time).getPhaseFraction());
    }

    /** Finds the next new moon, first quarter, full moon, or last quarter. */
    public static MoonQuarter nextMoonQuarter(Instant after) {
        var quarter = Astronomy.searchMoonQuarter(timeAt(after));
        return new MoonQuarter(MoonQuarterName.values()[quarter.getQuarter()], instant(quarter.getTime()));
    }

    private static ObservingWindow observingWindow(String date, String timeZone) {
        var zone = Adhan.parseTimeZone(timeZone);
        var day = Adhan.parseCalendarDate(date);
        var start = day.atStartOfDay(zone);
        if (!start.toLocalDate().equals(day)) {
            throw new IllegalArgumentException("This calendar date does not exist in the requested time zone.");
        }
        var end = day.plusDays(1).atStartOfDay(zone).toInstant();
        return new ObservingWindow(timeAt(start.toInstant()), end,
                Duration.between(start.toInstant(), end).toMillis() / 86_400_000.0);
    }

    private static Instant twilight(Observer observer, ObservingWindow window, Direction direction, double angle) {
        return inWindow(Astronomy.searchAltitude(Body.Sun, observer, direction, window.from(), window.days(), angle), window);
    }

    private static Instant riseSet(Body body, Observer observer, ObservingWindow window, Direction direction) {
        return inWindow(Astronomy.searchRiseSet(body, observer, direction, window.from(), window.days(), 0), window);
    }

    private static Instant inWindow(Time time, ObservingWindow window) {
        if (time == null) return null;
        var result = instant(time);
        return result.isBefore(window.end()) ? result : null;
    }

    private static Time timeAt(Instant instant) {
        if (instant == null || instant.isBefore(Instant.parse("0099-12-31T00:00:00Z"))
                || !instant.isBefore(Instant.parse("+10000-01-02T00:00:00Z"))) {
            throw new IllegalArgumentException("Instant is outside the supported astronomy range.");
        }
        return Time.Companion.fromMillisecondsSince1970(instant.toEpochMilli());
    }

    private static Instant instant(Time time) {
        return Instant.ofEpochMilli(time.toMillisecondsSince1970());
    }
}
