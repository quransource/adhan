using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace QuranSource.Adhan;

internal static partial class Native
{
    private const string Library = "quransource_adhan_native";

    static Native()
    {
        if (AbiVersion() != 1)
            throw new InvalidOperationException("Incompatible QuranSource Adhan native ABI.");
    }

    [StructLayout(LayoutKind.Sequential)]
    internal readonly struct Location(double latitude, double longitude, nint zone, Method method, Madhab madhab)
    {
        internal readonly double Latitude = latitude, Longitude = longitude;
        internal readonly nint Zone = zone;
        internal readonly Method Method = method;
        internal readonly Madhab Madhab = madhab;
    }

    [StructLayout(LayoutKind.Sequential)]
    internal struct Table { internal long Fajr, Sunrise, Dhuhr, Asr, Maghrib, Isha; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct CivilDate { internal int Year; internal uint Month, Day; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Dated { internal CivilDate Date; internal Table Times; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Solar { internal long Sunrise, SolarNoon, Sunset; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Window { internal long Start, End; internal uint Available; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Night { internal long MiddleOfTheNight, LastThirdOfTheNight; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Event { internal long Time; internal Prayer Prayer; }
    [StructLayout(LayoutKind.Sequential)]
    internal struct Observances
    {
        internal Solar Solar;
        internal Window Duha, AwwabinAfterMaghrib, Tahajjud, PreferredTahajjud;
        internal long MiddleOfTheNight, LastThirdOfTheNight, FollowingFajr;
    }

    [LibraryImport(Library, EntryPoint = "qsa_abi_version")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    private static partial uint AbiVersion();

    [LibraryImport(Library, EntryPoint = "qsa_status_message")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial nint StatusMessage(Status status);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_times", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status PrayerTimes(Location location, string date, out Table result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_times_at")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status PrayerTimesAt(Location location, long instant, out Dated result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_calendar", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static unsafe partial Status Calendar(Location location, string first, string last, Dated* entries,
        nuint capacity, out nuint required);

    [LibraryImport(Library, EntryPoint = "qsa_solar_markers", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status SolarMarkers(Location location, string date, out Solar result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_observances", StringMarshalling = StringMarshalling.Utf8)]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status PrayerObservances(Location location, string date, uint after, uint before,
        out Observances result);

    [LibraryImport(Library, EntryPoint = "qsa_qibla_direction")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status Qibla(double latitude, double longitude, out double bearing);

    [LibraryImport(Library, EntryPoint = "qsa_sunnah_times")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status SunnahTimes(in Table today, in Table following, out Night result);

    [LibraryImport(Library, EntryPoint = "qsa_prayer_lookup")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    internal static partial Status PrayerLookup(in Table times, long at, int direction, out Event result);
}
