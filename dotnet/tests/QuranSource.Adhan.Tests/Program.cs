using System.Globalization;
using QuranSource.Adhan;

var calculator = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Hanafi);
var date = new DateOnly(2027, 1, 1);
var times = calculator.PrayerTimes(date);
var defaultTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi).PrayerTimes(date);
var shafiTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Shafi).PrayerTimes(date);
Check(defaultTimes == times && shafiTimes.Asr < times.Asr, "Hanafi default and Shafi override");
Check(times.Fajr == new DateTimeOffset(2027, 1, 1, 0, 55, 0, TimeSpan.Zero), "Karachi Fajr");
var elevated = new Calculator(24.8607, 67.0011, "Asia/Karachi",
    CalculationParameters.ForMethod(Method.UmmAlQura), new HorizonElevation(0, 450));
var horizonTimes = elevated.PrayerTimes(date);
var horizonSolar = elevated.SolarMarkers(date);
Check(horizonTimes.Maghrib.ToUnixTimeSeconds() == 1798808280, "horizon-adjusted Maghrib");
Check(horizonTimes.Isha - horizonTimes.Maghrib == TimeSpan.FromMinutes(90), "horizon-adjusted fixed Isha");
Check(horizonSolar.Sunset == horizonTimes.Maghrib, "horizon markers");
Check(elevated.PrayerTimesAt(horizonTimes.Dhuhr).Times == horizonTimes, "horizon instant");
Check(elevated.PrayerCalendar(date, date)[0].Times == horizonTimes, "horizon calendar");
Check(elevated.PrayerObservances(date).Solar == horizonSolar, "horizon observances");
var observer = new SkyObserver(24.8607, 67.0011);
var skyTime = DateTimeOffset.FromUnixTimeMilliseconds(1798804800000);
var sun = Sky.SunTimes(observer, date, "Asia/Karachi");
Check(Math.Abs(sun.Sunrise!.Value.ToUnixTimeMilliseconds() - 1798769796439) < 2000, "astronomy sunrise");
var moon = Sky.MoonTimes(observer, date, "Asia/Karachi");
Check(Math.Abs(moon.Moonrise!.Value.ToUnixTimeMilliseconds() - 1798749211813) < 2000, "astronomy moonrise");
Check(Math.Abs(Sky.SkyPosition(SkyBody.Moon, skyTime, observer).AltitudeDegrees + 52.83878) < 0.03, "Moon altitude");
Check(Math.Abs(Sky.MoonPhase(skyTime).IlluminatedFraction - 0.33021) < 0.001, "Moon illumination");
var quarter = Sky.NextMoonQuarter(skyTime);
Check(quarter.Phase == MoonQuarterName.NewMoon && Math.Abs(quarter.Time.ToUnixTimeMilliseconds() - 1799353505910) < 2000,
    "next lunar quarter");
var settings = CalculationParameters.ForMethod(Method.Karachi);
Check(times.TimeForPrayer(Prayer.Sunrise) == times.Sunrise, "named sunrise lookup");
Check(CalculationParameters.RecommendedHighLatitudeRule(-60) == HighLatitudeRule.SeventhOfNight, "rule recommendation");
Check(settings.NightPortions() == (0.5, 0.5), "night portions");
settings.Adjustments.Fajr = 3;
var custom = new Calculator(24.8607, 67.0011, "Asia/Karachi", settings);
var adjusted = custom.PrayerTimes(date);
Check(adjusted.Fajr == times.Fajr.AddMinutes(3), "editable Fajr adjustment");
Check(custom.PrayerTimesAt(skyTime).Times == adjusted, "editable instant lookup");
Check(custom.PrayerCalendar(date, date)[0].Times == adjusted, "editable calendar");
Check(custom.PrayerObservances(date).FollowingFajr == custom.PrayerTimes(date.AddDays(1)).Fajr, "editable observances");
var dated = calculator.PrayerTimesAt(new DateTimeOffset(2026, 12, 31, 20, 0, 0, TimeSpan.Zero));
Check(dated.Date == date && dated.Times == times, "local date rollover");
var calendar = calculator.PrayerCalendar(new DateOnly(2028, 2, 28), new DateOnly(2028, 3, 1));
Check(calendar.Count == 3 && calendar[1].Date == new DateOnly(2028, 2, 29), "inclusive leap-day calendar");
var windows = calculator.PrayerObservances(date);
Check(windows.Ishraq == calculator.SolarMarkers(date).Sunrise.AddMinutes(20), "Ishraq");
Check(windows.Tahajjud?.End == calculator.PrayerTimes(date.AddDays(1)).Fajr, "following Fajr");
Check(Calculator.CurrentPrayer(times, times.Sunrise)?.Prayer == Prayer.Fajr, "sunrise is not an obligatory prayer");
Check(Calculator.NextPrayer(times, times.Sunrise)?.Time == times.Dhuhr, "next prayer");
Check(Calculator.NextPrayer(times, times.Isha) is null, "no prayer follows Isha in this timetable");
Check(Calculator.SunnahTimes(times, calculator.PrayerTimes(date.AddDays(1))).LastThirdOfTheNight < windows.FollowingFajr, "night fractions");
Check(Math.Abs(new Calculator(40.7128, -74.006, "UTC").QiblaDirection() - 58.48) < 0.1, "Qibla");
ExpectError(Status.InvalidDate, () => calculator.PrayerTimes(new DateOnly(99, 1, 1)));
ExpectError(Status.InvalidTimeZone, () => new Calculator(0, 0, "Invalid").PrayerTimes(date));
ExpectError(Status.InvalidArgument, () => new Calculator(0, 0, "UTC", (Method)99).PrayerTimes(date));
ExpectError(Status.Unavailable, () => new Calculator(78, 15, "Arctic/Longyearbyen").SolarMarkers(new DateOnly(2026, 6, 21)));

CheckTimetables("prayer-times.csv", 60);
CheckTimetables("preset-timetables.csv", 0);

CheckSharedContracts(times);
CheckSharedDates();
CheckSharedObservances();

var rows = File.ReadAllLines(Path.Combine(AppContext.BaseDirectory, "solar-reference.csv"));
Check(rows.Length == 49, "precision fixture length");
foreach (var row in rows.Skip(1))
{
    var columns = row.Split(',');
    var latitude = double.Parse(columns[1], CultureInfo.InvariantCulture);
    var longitude = double.Parse(columns[2], CultureInfo.InvariantCulture);
    var solar = new Calculator(latitude, longitude, columns[3])
        .SolarMarkers(DateOnly.ParseExact(columns[4], "yyyy-MM-dd", CultureInfo.InvariantCulture));
    DateTimeOffset[] actual = [solar.Sunrise, solar.SolarNoon, solar.Sunset];
    for (int index = 0; index < actual.Length; index++)
    {
        var expected = long.Parse(columns[index + 5], CultureInfo.InvariantCulture);
        Check(Math.Abs(actual[index].ToUnixTimeSeconds() - expected) <= 60, $"solar reference {columns[0]}");
    }
}
Console.WriteLine("C# API, timetable, and solar reference checks passed.");

static IEnumerable<string[]> FixtureRows(string file) =>
    File.ReadLines(Path.Combine(AppContext.BaseDirectory, file)).Skip(1).Select(row => row.Split(','));

static void CheckSharedContracts(PrayerTimes times)
{
    foreach (var row in FixtureRows("prayer-lookups.csv"))
    {
        var anchor = times.TimeForPrayer(Enum.Parse<Prayer>(row[1], ignoreCase: true));
        var offset = long.Parse(row[2], CultureInfo.InvariantCulture);
        var at = anchor.AddMilliseconds(offset);
        CheckEvent(Calculator.CurrentPrayer(times, at), row[3], times, row[0] + " current");
        CheckEvent(Calculator.NextPrayer(times, at), row[4], times, row[0] + " next");
    }
    foreach (var row in FixtureRows("moon-quarters.csv"))
    {
        var after = DateTimeOffset.FromUnixTimeMilliseconds(long.Parse(row[1], CultureInfo.InvariantCulture));
        var actual = Sky.NextMoonQuarter(after);
        var expected = Enum.Parse<MoonQuarterName>(row[2], ignoreCase: true);
        var expectedMillis = long.Parse(row[3], CultureInfo.InvariantCulture);
        Check(actual.Phase == expected && actual.Time > after, row[0] + " quarter");
        Check(Math.Abs(actual.Time.ToUnixTimeMilliseconds() - expectedMillis) <= 2000, row[0] + " quarter instant");
    }
}

static void CheckEvent(PrayerEvent? actual, string expected, PrayerTimes times, string label)
{
    if (expected == "none")
    {
        Check(actual is null, label);
        return;
    }
    var prayer = Enum.Parse<Prayer>(expected, ignoreCase: true);
    Check(actual?.Prayer == prayer && actual?.Time == times.TimeForPrayer(prayer), label);
}

static void CheckSharedDates()
{
    var culture = CultureInfo.InvariantCulture;
    Calculator Create(string[] row) => new(double.Parse(row[1], culture), double.Parse(row[2], culture), row[3]);
    DateOnly Date(string date) => DateOnly.ParseExact(date, "yyyy-MM-dd", culture);
    foreach (var row in FixtureRows("instant-dates.csv"))
    {
        var calculator = Create(row);
        var at = DateTimeOffset.Parse(row[4], culture);
        var date = Date(row[5]);
        var actual = calculator.PrayerTimesAt(at);
        Check(actual.Date == date && actual.Times == calculator.PrayerTimes(date), row[0]);
    }
    foreach (var row in FixtureRows("calendar-ranges.csv"))
    {
        var calculator = Create(row);
        var first = Date(row[4]);
        var entries = calculator.PrayerCalendar(first, Date(row[5]));
        Check(entries.Count == int.Parse(row[6], culture), row[0] + " calendar length");
        for (int i = 0; i < entries.Count; i++)
        {
            var date = first.AddDays(i);
            Check(entries[i].Date == date && entries[i].Times == calculator.PrayerTimes(date), row[0] + " " + date);
        }
    }
}

static void CheckSharedObservances()
{
    var culture = CultureInfo.InvariantCulture;
    foreach (var row in FixtureRows("observances.csv"))
    {
        var calculator = new Calculator(double.Parse(row[1], culture), double.Parse(row[2], culture), row[3], Method.Karachi);
        var date = DateOnly.ParseExact(row[4], "yyyy-MM-dd", culture);
        var following = DateOnly.ParseExact(row[5], "yyyy-MM-dd", culture);
        var after = uint.Parse(row[6], culture);
        var before = uint.Parse(row[7], culture);
        var windows = calculator.PrayerObservances(date, after, before);
        var today = calculator.PrayerTimes(date);
        var fajr = calculator.PrayerTimes(following).Fajr;
        Check(windows.Solar == calculator.SolarMarkers(date), row[0] + " solar markers");
        var markers = new[] { windows.Solar.Sunrise, windows.Solar.SolarNoon, windows.Solar.Sunset };
        for (var index = 0; index < markers.Length; index++)
        {
            Check(Math.Abs(markers[index].ToUnixTimeSeconds() - long.Parse(row[8 + index], culture)) <= 60,
                row[0] + " solar marker " + index);
        }
        if (row[11] == "1")
        {
            Check(windows.Ishraq == windows.Solar.Sunrise.AddMinutes(after)
                && windows.Duha?.Start == windows.Ishraq
                && windows.Duha?.End == windows.Solar.SolarNoon.AddMinutes(-(double)before), row[0] + " Duha");
        }
        else
        {
            Check(windows.Ishraq is null && windows.Duha is null, row[0] + " no morning window");
        }
        var awwabinStart = today.Maghrib > windows.Solar.Sunset ? today.Maghrib : windows.Solar.Sunset;
        Check(windows.AwwabinAfterMaghrib?.Start == awwabinStart && windows.AwwabinAfterMaghrib?.End == today.Isha,
            row[0] + " Awwabin");
        Check(windows.FollowingFajr == fajr, row[0] + " following Fajr");
        var night = (fajr - windows.Solar.Sunset).TotalMilliseconds;
        Check(Math.Abs((windows.MiddleOfTheNight - windows.Solar.Sunset).TotalMilliseconds - night / 2) <= 1,
            row[0] + " middle of the night");
        Check(Math.Abs((windows.LastThirdOfTheNight - windows.Solar.Sunset).TotalMilliseconds - night * 2 / 3) <= 1,
            row[0] + " last third");
        var preferredStart = today.Isha > windows.LastThirdOfTheNight ? today.Isha : windows.LastThirdOfTheNight;
        if (row[12] == "1")
        {
            Check(windows.Tahajjud?.Start == today.Isha && windows.Tahajjud?.End == fajr, row[0] + " Tahajjud");
            Check(windows.PreferredTahajjud?.Start == preferredStart && windows.PreferredTahajjud?.End == fajr,
                row[0] + " preferred Tahajjud");
        }
        else
        {
            Check(windows.Tahajjud is null && windows.PreferredTahajjud is null, row[0] + " no late-night window");
        }
    }
}

static void CheckTimetables(string file, long tolerance)
{
    var culture = CultureInfo.InvariantCulture;
    foreach (var row in File.ReadLines(Path.Combine(AppContext.BaseDirectory, file)).Skip(1))
    {
        var columns = row.Split(',');
        var latitude = double.Parse(columns[1], culture);
        var longitude = double.Parse(columns[2], culture);
        var date = DateOnly.ParseExact(columns[3], "yyyy-MM-dd", culture);
        var method = Enum.Parse<Method>(columns[5], ignoreCase: true);
        var madhab = Enum.Parse<Madhab>(columns[6], ignoreCase: true);
        var times = new Calculator(latitude, longitude, columns[4], method, madhab).PrayerTimes(date);
        DateTimeOffset[] actual = [times.Fajr, times.Sunrise, times.Dhuhr, times.Asr, times.Maghrib, times.Isha];
        string[] events = ["Fajr", "sunrise", "Dhuhr", "Asr", "Maghrib", "Isha"];
        for (int index = 0; index < actual.Length; index++)
        {
            var expected = long.Parse(columns[index + 7], culture);
            var difference = Math.Abs(actual[index].ToUnixTimeMilliseconds() - expected * 1000);
            Check(difference <= tolerance * 1000, $"{file} {columns[0]} {events[index]} differs by {difference} ms");
        }
    }
}

static void Check(bool condition, string context)
{
    if (!condition) throw new Exception($"Test failed: {context}");
}

static void ExpectError(Status status, Action action)
{
    try { action(); }
    catch (CalculationException error) when (error.Status == status) { return; }
    throw new Exception($"Expected: {status}");
}
