using System.Globalization;
using System.Runtime.InteropServices;
using static System.DateTimeOffset;

namespace QuranSource.Adhan;

public enum Method
{
    MuslimWorldLeague, Egyptian, Karachi, UmmAlQura, Dubai, MoonsightingCommittee,
    NorthAmerica, Kuwait, Qatar, Singapore, Tehran, Turkey
}
public enum Madhab { Shafi, Hanafi }
public enum Prayer { Fajr, Dhuhr, Asr, Maghrib, Isha, Sunrise }
public enum Status
{
    Ok, InvalidArgument, InvalidCoordinates, InvalidDate, InvalidTimeZone,
    Unavailable, BufferTooSmall, NoPrayer, InternalError
}

public sealed class CalculationException : Exception
{
    public Status Status { get; }

    internal CalculationException(Status status)
        : base(Marshal.PtrToStringUTF8(Native.StatusMessage(status)))
    {
        Status = status;
    }
}

public readonly record struct PrayerTimes(DateTimeOffset Fajr, DateTimeOffset Sunrise, DateTimeOffset Dhuhr,
    DateTimeOffset Asr, DateTimeOffset Maghrib, DateTimeOffset Isha)
{
    /// <summary>Returns a named prayer or sunrise as an absolute instant.</summary>
    public DateTimeOffset TimeForPrayer(Prayer prayer) => prayer switch
    {
        Prayer.Fajr => Fajr,
        Prayer.Dhuhr => Dhuhr,
        Prayer.Asr => Asr,
        Prayer.Maghrib => Maghrib,
        Prayer.Isha => Isha,
        Prayer.Sunrise => Sunrise,
        _ => throw new ArgumentOutOfRangeException(nameof(prayer))
    };
}
public readonly record struct DatedPrayerTimes(DateOnly Date, PrayerTimes Times);
public readonly record struct SolarMarkers(DateTimeOffset Sunrise, DateTimeOffset SolarNoon, DateTimeOffset Sunset);
public readonly record struct PrayerWindow(DateTimeOffset Start, DateTimeOffset End);
public readonly record struct NightTimes(DateTimeOffset MiddleOfTheNight, DateTimeOffset LastThirdOfTheNight);
public readonly record struct PrayerEvent(Prayer Prayer, DateTimeOffset Time);
public readonly record struct PrayerObservances(SolarMarkers Solar, PrayerWindow? Duha, PrayerWindow? AwwabinAfterMaghrib,
    PrayerWindow? Tahajjud, PrayerWindow? PreferredTahajjud, DateTimeOffset MiddleOfTheNight,
    DateTimeOffset LastThirdOfTheNight, DateTimeOffset FollowingFajr)
{
    public DateTimeOffset? Ishraq => Duha?.Start;
}

/// <summary>Calculates timetables for one location and calculation preset.</summary>
public sealed class Calculator
{
    private readonly double latitude, longitude;
    private readonly string timeZone;
    private readonly Method method;
    private readonly Madhab madhab;
    private readonly CalculationParameters? parameters;
    private readonly HorizonElevation elevation;

    /// <summary>Creates a calculator using a named preset. Hanafi is the default Asr convention.</summary>
    public Calculator(double latitude, double longitude, string timeZone,
        Method method = Method.MuslimWorldLeague, Madhab madhab = Madhab.Hanafi)
    {
        ArgumentNullException.ThrowIfNull(timeZone);
        if (timeZone.Contains('\0'))
            throw new ArgumentException("The time zone cannot contain a NUL character.", nameof(timeZone));
        this.latitude = latitude;
        this.longitude = longitude;
        this.timeZone = timeZone;
        this.method = method;
        this.madhab = madhab;
    }

    /// <summary>Creates a calculator with an independent copy of its editable settings.</summary>
    public Calculator(double latitude, double longitude, string timeZone, CalculationParameters parameters)
        : this(latitude, longitude, timeZone)
    {
        this.parameters = parameters;
    }

    public Calculator(double latitude, double longitude, string timeZone, HorizonElevation elevationFromHorizon,
        Method method = Method.MuslimWorldLeague, Madhab madhab = Madhab.Hanafi)
        : this(latitude, longitude, timeZone, method, madhab)
    {
        elevation = elevationFromHorizon;
    }

    public Calculator(double latitude, double longitude, string timeZone, CalculationParameters parameters,
        HorizonElevation elevationFromHorizon)
        : this(latitude, longitude, timeZone, parameters)
    {
        elevation = elevationFromHorizon;
    }

    /// <summary>Calculates the timetable for the location's local calendar date.</summary>
    public unsafe PrayerTimes PrayerTimes(DateOnly date) => AtLocation(location =>
    {
        var key = IsoDate(date);
        var settings = parameters.GetValueOrDefault();
        Check(Native.PrayerTimesWithElevation(location, key, parameters.HasValue ? &settings : null, elevation, out var result));
        return Convert(result);
    });

    /// <summary>Resolves the instant to the location's civil date and calculates its timetable.</summary>
    public unsafe DatedPrayerTimes PrayerTimesAt(DateTimeOffset instant) => AtLocation(location =>
    {
        var at = instant.ToUnixTimeMilliseconds();
        var settings = parameters.GetValueOrDefault();
        Check(Native.PrayerTimesAtWithElevation(location, at, parameters.HasValue ? &settings : null, elevation, out var result));
        return Convert(result);
    });

    /// <summary>Calculates each local date in the inclusive range.</summary>
    public unsafe IReadOnlyList<DatedPrayerTimes> PrayerCalendar(DateOnly first, DateOnly last) => AtLocation(location =>
    {
        string start = IsoDate(first), end = IsoDate(last);
        var settings = parameters.GetValueOrDefault();
        CalculationParameters* options = parameters.HasValue ? &settings : null;
        Status Calculate(Native.Dated* entries, nuint capacity, out nuint required) =>
            Native.CalendarWithElevation(location, start, end, options, elevation, entries, capacity, out required);
        Check(Calculate(null, 0, out var count));
        var raw = new Native.Dated[checked((int)count)];
        fixed (Native.Dated* entries = raw)
            Check(Calculate(entries, count, out _));
        return Array.AsReadOnly(Array.ConvertAll(raw, Convert));
    });

    /// <summary>Returns sunrise, solar transit, and sunset without prayer offsets.</summary>
    public SolarMarkers SolarMarkers(DateOnly date) => AtLocation(location =>
    {
        Check(Native.SolarMarkersWithElevation(location, IsoDate(date), elevation, out var result));
        return Convert(result);
    });

    /// <summary>Returns voluntary prayer windows for the date and following night.</summary>
    public unsafe PrayerObservances PrayerObservances(DateOnly date, uint minutesAfterSunrise = 20,
        uint minutesBeforeSolarNoon = 10) => AtLocation(location =>
    {
        var key = IsoDate(date);
        var settings = parameters.GetValueOrDefault();
        Check(Native.PrayerObservancesWithElevation(location, key, parameters.HasValue ? &settings : null, elevation,
            minutesAfterSunrise, minutesBeforeSolarNoon, out var result));
        return new PrayerObservances(Convert(result.Solar), Convert(result.Duha), Convert(result.AwwabinAfterMaghrib),
            Convert(result.Tahajjud), Convert(result.PreferredTahajjud), FromUnixTimeMilliseconds(result.MiddleOfTheNight),
            FromUnixTimeMilliseconds(result.LastThirdOfTheNight), FromUnixTimeMilliseconds(result.FollowingFajr));
    });

    /// <summary>Returns the initial bearing clockwise from true north.</summary>
    public double QiblaDirection()
    {
        Check(Native.Qibla(latitude, longitude, out var result));
        return result;
    }

    /// <summary>Returns the last prayer at or before the instant, excluding sunrise.</summary>
    public static PrayerEvent? CurrentPrayer(PrayerTimes times, DateTimeOffset at) => Lookup(times, at, 0);
    /// <summary>Returns the first prayer strictly after the instant, excluding sunrise.</summary>
    public static PrayerEvent? NextPrayer(PrayerTimes times, DateTimeOffset at) => Lookup(times, at, 1);

    /// <summary>Divides the night from Maghrib to the following Fajr.</summary>
    public static NightTimes SunnahTimes(PrayerTimes today, PrayerTimes following)
    {
        Check(Native.SunnahTimes(Convert(today), Convert(following), out var result));
        return new NightTimes(FromUnixTimeMilliseconds(result.MiddleOfTheNight), FromUnixTimeMilliseconds(result.LastThirdOfTheNight));
    }

    private T AtLocation<T>(Func<Native.Location, T> action)
    {
        var zone = Marshal.StringToCoTaskMemUTF8(timeZone);
        try { return action(new Native.Location(latitude, longitude, zone, method, madhab)); }
        finally { Marshal.FreeCoTaskMem(zone); }
    }

    private static PrayerEvent? Lookup(PrayerTimes times, DateTimeOffset at, int direction)
    {
        var status = Native.PrayerLookup(Convert(times), at.ToUnixTimeMilliseconds(), direction, out var result);
        if (status == Status.NoPrayer)
            return null;
        Check(status);
        return new PrayerEvent(result.Prayer, FromUnixTimeMilliseconds(result.Time));
    }

    private static void Check(Status status)
    {
        if (status != Status.Ok)
            throw new CalculationException(status);
    }

    private static string IsoDate(DateOnly date) => date.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture);
    private static PrayerTimes Convert(Native.Table value) => new(
        FromUnixTimeMilliseconds(value.Fajr), FromUnixTimeMilliseconds(value.Sunrise),
        FromUnixTimeMilliseconds(value.Dhuhr), FromUnixTimeMilliseconds(value.Asr),
        FromUnixTimeMilliseconds(value.Maghrib), FromUnixTimeMilliseconds(value.Isha));
    private static Native.Table Convert(PrayerTimes value) => new()
    {
        Fajr = value.Fajr.ToUnixTimeMilliseconds(), Sunrise = value.Sunrise.ToUnixTimeMilliseconds(),
        Dhuhr = value.Dhuhr.ToUnixTimeMilliseconds(), Asr = value.Asr.ToUnixTimeMilliseconds(),
        Maghrib = value.Maghrib.ToUnixTimeMilliseconds(), Isha = value.Isha.ToUnixTimeMilliseconds()
    };
    private static DatedPrayerTimes Convert(Native.Dated value) => new(
        new DateOnly(value.Date.Year, (int)value.Date.Month, (int)value.Date.Day), Convert(value.Times));
    private static SolarMarkers Convert(Native.Solar value) => new(
        FromUnixTimeMilliseconds(value.Sunrise), FromUnixTimeMilliseconds(value.SolarNoon),
        FromUnixTimeMilliseconds(value.Sunset));
    private static PrayerWindow? Convert(Native.Window value) => value.Available == 0 ? null : new(
        FromUnixTimeMilliseconds(value.Start), FromUnixTimeMilliseconds(value.End));
}
