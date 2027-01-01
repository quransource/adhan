package com.quransource.adhan;

/** Editable twilight angles, offsets, Asr convention, and high-latitude rules. */
public final class CalculationParameters {
    public enum HighLatitudeRule {
        MIDDLE_OF_THE_NIGHT, SEVENTH_OF_THE_NIGHT, TWILIGHT_ANGLE;

        /** Recommends one seventh of the night beyond 48 degrees latitude. */
        public static HighLatitudeRule recommended(double latitude) {
            return Math.abs(latitude) > 48 ? SEVENTH_OF_THE_NIGHT : MIDDLE_OF_THE_NIGHT;
        }
    }

    /** Fractions of the night used to limit Fajr and Isha. */
    public record NightPortions(double fajr, double isha) {}

    /** Returns the fractions selected by the current high-latitude rule. */
    public NightPortions nightPortions() {
        return switch (highLatitudeRule) {
            case MIDDLE_OF_THE_NIGHT -> new NightPortions(0.5, 0.5);
            case SEVENTH_OF_THE_NIGHT -> new NightPortions(1.0 / 7, 1.0 / 7);
            case TWILIGHT_ANGLE -> new NightPortions(fajrAngle / 60, ishaAngle / 60);
        };
    }
    public enum PolarCircleResolution { UNRESOLVED, AQRAB_BALAD, AQRAB_YAUM }
    public enum Rounding { NEAREST, UP, NONE }
    public enum Shafaq { GENERAL, AHMER, ABYAD }

    /** Height above the eastern and western horizons in meters. */
    public record HorizonElevation(double sunriseMeters, double sunsetMeters) {
        public static final HorizonElevation LEVEL = new HorizonElevation(0);

        public HorizonElevation(double meters) {
            this(meters, meters);
        }

        public HorizonElevation {
            if (!Double.isFinite(sunriseMeters) || !Double.isFinite(sunsetMeters)) {
                throw new IllegalArgumentException("Horizon elevations must be finite.");
            }
        }
    }

    /** Offsets in whole minutes, applied after the astronomical calculation. */
    public static final class Adjustments {
        public int fajr;
        public int sunrise;
        public int dhuhr;
        public int asr;
        public int maghrib;
        public int isha;

        double[] values() {
            return new double[] {fajr, sunrise, dhuhr, asr, maghrib, isha};
        }
    }

    public final Adhan.Method method;
    public double fajrAngle;
    public double ishaAngle;
    public double maghribAngle;
    public int ishaInterval;
    public Adhan.Madhab madhab = Adhan.Madhab.HANAFI;
    public HighLatitudeRule highLatitudeRule = HighLatitudeRule.MIDDLE_OF_THE_NIGHT;
    public PolarCircleResolution polarCircleResolution = PolarCircleResolution.UNRESOLVED;
    public Rounding rounding = Rounding.NEAREST;
    public Shafaq shafaq = Shafaq.GENERAL;
    public HorizonElevation elevationFromHorizon = HorizonElevation.LEVEL;
    public final Adjustments adjustments = new Adjustments();
    public final Adjustments methodAdjustments = new Adjustments();

    public CalculationParameters(double fajrAngle, double ishaAngle) {
        this(null, fajrAngle, ishaAngle);
    }

    public CalculationParameters(double fajrAngle, double ishaAngle, int ishaInterval) {
        this(fajrAngle, ishaAngle);
        this.ishaInterval = ishaInterval;
    }

    CalculationParameters(Adhan.Method method, double fajrAngle, double ishaAngle) {
        this.method = method;
        this.fajrAngle = fajrAngle;
        this.ishaAngle = ishaAngle;
    }
}
