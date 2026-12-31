using System.Globalization;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace QuranSource.Adhan;

/// <summary>Observer coordinates in degrees and elevation in meters above sea level.</summary>
[StructLayout(LayoutKind.Sequential)]
public readonly record struct SkyObserver(
    double Latitude, double Longitude, double ElevationMeters = 0);

/// <summary>Bodies available for apparent horizontal positions.</summary>
public enum SkyBody { Sun, Moon }

/// <summary>Principal lunar phases.</summary>
public enum MoonQuarterName { NewMoon, FirstQuarter, FullMoon, LastQuarter }

/// <summary>Solar events in UTC. Missing events have a null value.</summary>
public sealed record SunTimes(DateTimeOffset? AstronomicalDawn, DateTimeOffset? NauticalDawn,
    DateTimeOffset? CivilDawn, DateTimeOffset? Sunrise, DateTimeOffset? SolarNoon, DateTimeOffset? Sunset,
    DateTimeOffset? CivilDusk, DateTimeOffset? NauticalDusk, DateTimeOffset? AstronomicalDusk);

/// <summary>The first lunar rise and set in UTC. Missing events have a null value.</summary>
public sealed record MoonTimes(DateTimeOffset? Moonrise, DateTimeOffset? Moonset);

/// <summary>Apparent altitude and azimuth clockwise from true north, in degrees.</summary>
[StructLayout(LayoutKind.Sequential)]
public readonly record struct SkyPosition(double AltitudeDegrees, double AzimuthDegrees);

/// <summary>Geocentric phase angle in degrees and illuminated fraction from zero to one.</summary>
[StructLayout(LayoutKind.Sequential)]
public readonly record struct MoonPhase(double AngleDegrees, double IlluminatedFraction);

/// <summary>A principal lunar phase and its absolute UTC instant.</summary>
public readonly record struct MoonQuarter(MoonQuarterName Phase, DateTimeOffset Time);

/// <summary>Calculates solar and lunar phenomena for civil dates and absolute instants.</summary>
public static class Sky
{
    /// <summary>Calculates sunrise, solar transit, sunset, and twilight on a local date.</summary>
    public static SunTimes SunTimes(SkyObserver observer, DateOnly date, string timeZone)
    {
        Check(Native.SunTimes(observer, DateKey(date), ZoneKey(timeZone), out var result));
        return new(result.AstronomicalDawn.Date, result.NauticalDawn.Date, result.CivilDawn.Date, result.Sunrise.Date,
            result.SolarNoon.Date, result.Sunset.Date, result.CivilDusk.Date, result.NauticalDusk.Date, result.AstronomicalDusk.Date);
    }

    /// <summary>Calculates the first lunar rise and set within the local date.</summary>
    public static MoonTimes MoonTimes(SkyObserver observer, DateOnly date, string timeZone)
    {
        Check(Native.MoonTimes(observer, DateKey(date), ZoneKey(timeZone), out var result));
        return new(result.Moonrise.Date, result.Moonset.Date);
    }

    /// <summary>Calculates the apparent position of the Sun or Moon at an absolute instant.</summary>
    public static SkyPosition SkyPosition(SkyBody body, DateTimeOffset at, SkyObserver observer)
    {
        Check(Native.SkyPosition(body, at.ToUnixTimeMilliseconds(), observer, out var result));
        return result;
    }

    /// <summary>Calculates the Moon's phase angle and illuminated fraction.</summary>
    public static MoonPhase MoonPhase(DateTimeOffset at)
    {
        Check(Native.MoonPhase(at.ToUnixTimeMilliseconds(), out var result));
        return result;
    }

    /// <summary>Finds the next principal lunar phase after an absolute instant.</summary>
    public static MoonQuarter NextMoonQuarter(DateTimeOffset after)
    {
        Check(Native.NextMoonQuarter(after.ToUnixTimeMilliseconds(), out var result));
        return new(result.Phase, DateTimeOffset.FromUnixTimeMilliseconds(result.Time));
    }

    private static string DateKey(DateOnly date) => date.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture);

    private static string ZoneKey(string zone) =>
        zone is null || zone.Contains('\0') ? throw new CalculationException(Status.InvalidArgument) : zone;

    private static void Check(Status status)
    {
        if (status != Status.Ok) throw new CalculationException(status);
    }
}

internal static partial class Native
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct SkyEvent
    {
        internal long Time;
        internal uint Available;
        internal readonly DateTimeOffset? Date => Available == 0 ? null : DateTimeOffset.FromUnixTimeMilliseconds(Time);
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct SunEvents
    {
        internal SkyEvent AstronomicalDawn, NauticalDawn, CivilDawn, Sunrise, SolarNoon, Sunset, CivilDusk,
            NauticalDusk, AstronomicalDusk;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct MoonEvents { internal SkyEvent Moonrise, Moonset; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Quarter { internal long Time; internal MoonQuarterName Phase; }

    [LibraryImport(Library, EntryPoint = "qsa_sun_times", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status SunTimes(SkyObserver observer, string date, string zone, out SunEvents result);

    [LibraryImport(Library, EntryPoint = "qsa_moon_times", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status MoonTimes(SkyObserver observer, string date, string zone, out MoonEvents result);

    [LibraryImport(Library, EntryPoint = "qsa_sky_position")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status SkyPosition(SkyBody body, long at, SkyObserver observer, out SkyPosition result);

    [LibraryImport(Library, EntryPoint = "qsa_moon_phase")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status MoonPhase(long at, out MoonPhase result);

    [LibraryImport(Library, EntryPoint = "qsa_next_moon_quarter")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status NextMoonQuarter(long after, out Quarter result);
}
