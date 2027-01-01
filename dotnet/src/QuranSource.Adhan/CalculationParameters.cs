using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace QuranSource.Adhan;

/// <summary>Night fraction used to constrain dawn and dusk.</summary>
public enum HighLatitudeRule { MiddleOfNight, SeventhOfNight, TwilightAngle }
/// <summary>Fallback when sunrise or sunset is unavailable.</summary>
public enum PolarCircleResolution { Unresolved, NearestLatitude, NearestDate }
/// <summary>Rounding applied after prayer offsets.</summary>
public enum PrayerRounding { Nearest, Up, None }
/// <summary>Twilight convention for the Moonsighting Committee method.</summary>
public enum Shafaq { General, Ahmer, Abyad }

/// <summary>Minutes added to each prayer event.</summary>
[StructLayout(LayoutKind.Sequential)]
public struct PrayerAdjustments
{
    public double Fajr, Sunrise, Dhuhr, Asr, Maghrib, Isha;
}

/// <summary>Editable twilight angles in degrees, a fixed Isha interval in minutes, and prayer rules.</summary>
[StructLayout(LayoutKind.Sequential)]
public struct CalculationParameters
{
    public double FajrAngle, IshaAngle, MaghribAngle, IshaInterval;
    public PrayerAdjustments Adjustments, MethodAdjustments;
    private int method;
    public Madhab Madhab;
    public HighLatitudeRule HighLatitudeRule;
    public PolarCircleResolution PolarCircleResolution;
    public PrayerRounding Rounding;
    public Shafaq Shafaq;

    /// <summary>Creates custom settings with the specified dawn and dusk angles.</summary>
    public CalculationParameters(double fajrAngle, double ishaAngle)
    {
        method = -1;
        Madhab = Madhab.Hanafi;
        FajrAngle = fajrAngle;
        IshaAngle = ishaAngle;
    }

    /// <summary>Returns the Fajr and Isha fractions of the night.</summary>
    public readonly (double Fajr, double Isha) NightPortions() => HighLatitudeRule switch
    {
        HighLatitudeRule.MiddleOfNight => (0.5, 0.5),
        HighLatitudeRule.SeventhOfNight => (1.0 / 7, 1.0 / 7),
        HighLatitudeRule.TwilightAngle => (FajrAngle / 60, IshaAngle / 60),
        _ => throw new CalculationException(Status.InvalidArgument)
    };

    /// <summary>Recommends one seventh of the night beyond 48 degrees latitude.</summary>
    public static HighLatitudeRule RecommendedHighLatitudeRule(double latitude) =>
        Math.Abs(latitude) > 48 ? HighLatitudeRule.SeventhOfNight : HighLatitudeRule.MiddleOfNight;

    /// <summary>Creates an independent editable copy of a named preset.</summary>
    public static CalculationParameters ForMethod(Method method, Madhab madhab = Madhab.Hanafi)
    {
        var status = Native.ParametersForMethod(method, madhab, out var parameters);
        if (status != Status.Ok) throw new CalculationException(status);
        return parameters;
    }
}

/// <summary>Height above the eastern and western horizons in meters.</summary>
[StructLayout(LayoutKind.Sequential)]
public readonly struct HorizonElevation(double sunriseMeters, double sunsetMeters)
{
    public readonly double SunriseMeters = sunriseMeters, SunsetMeters = sunsetMeters;

    public HorizonElevation(double meters) : this(meters, meters) { }
}

internal static partial class Native
{
    [LibraryImport(Library, EntryPoint = "qsa_parameters_for_method")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status ParametersForMethod(Method method, Madhab madhab, out CalculationParameters result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_times_with_elevation", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial Status PrayerTimesWithElevation(Location location, string date,
        CalculationParameters* parameters, HorizonElevation elevation, out Table result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_times_at_with_elevation")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial Status PrayerTimesAtWithElevation(Location location, long at,
        CalculationParameters* parameters, HorizonElevation elevation, out Dated result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_calendar_with_elevation", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial Status CalendarWithElevation(Location location, string first, string last,
        CalculationParameters* parameters, HorizonElevation elevation, Dated* entries, nuint capacity, out nuint required);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_observances_with_elevation", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial Status PrayerObservancesWithElevation(Location location, string date,
        CalculationParameters* parameters, HorizonElevation elevation, uint after, uint before, out Observances result);

    [LibraryImport(Library, EntryPoint = "qsa_solar_markers_with_elevation", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status SolarMarkersWithElevation(Location location, string date, HorizonElevation elevation,
        out Solar result);
}
