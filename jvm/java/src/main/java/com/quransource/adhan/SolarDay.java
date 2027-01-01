package com.quransource.adhan;

/** A solar transit and its neighboring altitude crossings, in UTC minutes from the seed date. */
final class SolarDay {
    private static final double RADIANS = Math.PI / 180;
    final double noon;
    final double sunrise;
    final double sunset;
    private final long day;
    private final double latitude;
    private final double meanNoon;

    SolarDay(long day, double latitude, double longitude, CalculationParameters.HorizonElevation elevation) {
        this.day = day;
        this.latitude = latitude * RADIANS;
        meanNoon = 720 - 4 * (longitude == -180 ? 180 : longitude);
        double transit = meanNoon;
        for (int i = 0; i < 4; i++) {
            transit = meanNoon - position(transit).correction();
        }
        noon = transit;
        sunrise = crossing(-1, horizon(elevation.sunriseMeters()));
        sunset = crossing(1, horizon(elevation.sunsetMeters()));
    }

    private static double horizon(double elevation) {
        double altitude = -50.0 / 60 - 0.035333 * Math.sqrt(Math.max(0, elevation));
        return altitude > -90 ? altitude * RADIANS : Double.NaN;
    }

    double twilight(double degrees, int direction) {
        return crossing(direction, -degrees * RADIANS);
    }

    double asr(int shadow) {
        double zenith = Math.abs(latitude - position(noon).declination());
        return zenith < Math.PI / 2 ? crossing(1, Math.atan(1 / (shadow + Math.tan(zenith)))) : Double.NaN;
    }

    static double bearing(double latitude, double longitude) {
        double origin = latitude * RADIANS;
        double target = 21.4225241 * RADIANS;
        double delta = (39.8261818 - longitude) * RADIANS;
        double angle = Math.atan2(Math.sin(delta),
                Math.cos(origin) * Math.tan(target) - Math.sin(origin) * Math.cos(delta));
        return (angle / RADIANS + 360) % 360;
    }

    private double crossing(int direction, double altitude) {
        double above = noon;
        double below = noon + direction * 720;
        if (!(altitudeDifference(above, altitude) >= 0 && altitudeDifference(below, altitude) <= 0)) {
            return Double.NaN;
        }
        for (int i = 0; i < 24; i++) {
            double midpoint = (above + below) / 2;
            if (altitudeDifference(midpoint, altitude) > 0) {
                above = midpoint;
            } else {
                below = midpoint;
            }
        }
        return (above + below) / 2;
    }

    private double altitudeDifference(double minute, double altitude) {
        Position sun = position(minute);
        double angle = (minute - meanNoon + sun.correction()) / 4 * RADIANS;
        return Math.sin(latitude) * Math.sin(sun.declination())
                + Math.cos(latitude) * Math.cos(sun.declination()) * Math.cos(angle) - Math.sin(altitude);
    }

    private record Position(double declination, double correction) {}

    /** NOAA solar coordinates and equation of time. */
    private Position position(double minute) {
        double t = (day + minute / 1440 - 10957.5) / 36525;
        double longitude = (280.46646 + t * (36000.76983 + 0.0003032 * t)) * RADIANS;
        double anomaly = (357.52911 + t * (35999.05029 - 0.0001537 * t)) * RADIANS;
        double eccentricity = 0.016708634 - t * (0.000042037 + 0.0000001267 * t);
        double center = Math.sin(anomaly) * (1.914602 - t * (0.004817 + 0.000014 * t))
                + Math.sin(2 * anomaly) * (0.019993 - 0.000101 * t) + Math.sin(3 * anomaly) * 0.000289;
        double node = (125.04 - 1934.136 * t) * RADIANS;
        double apparent = longitude + (center - 0.00569 - 0.00478 * Math.sin(node)) * RADIANS;
        double obliquity = (23 + (26 + (21.448 - t * (46.815 + t * (0.00059 - t * 0.001813))) / 60) / 60
                + 0.00256 * Math.cos(node)) * RADIANS;
        double tangent = Math.tan(obliquity / 2);
        double y = tangent * tangent;
        double equation = y * Math.sin(2 * longitude) - 2 * eccentricity * Math.sin(anomaly)
                + 4 * eccentricity * y * Math.sin(anomaly) * Math.cos(2 * longitude)
                - y * y / 2 * Math.sin(4 * longitude) - 1.25 * eccentricity * eccentricity * Math.sin(2 * anomaly);
        return new Position(Math.asin(Math.sin(obliquity) * Math.sin(apparent)), 4 * equation / RADIANS);
    }
}
