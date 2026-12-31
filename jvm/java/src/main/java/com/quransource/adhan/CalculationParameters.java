package com.quransource.adhan;

/** Editable twilight angles, offsets, Asr convention, and high-latitude rules. */
public final class CalculationParameters {
    public enum HighLatitudeRule { MIDDLE_OF_THE_NIGHT, SEVENTH_OF_THE_NIGHT, TWILIGHT_ANGLE }
    public enum PolarCircleResolution { UNRESOLVED, AQRAB_BALAD, AQRAB_YAUM }
    public enum Rounding { NEAREST, UP, NONE }
    public enum Shafaq { GENERAL, AHMER, ABYAD }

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
