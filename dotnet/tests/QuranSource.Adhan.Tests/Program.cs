using System.Globalization;
using QuranSource.Adhan;

var calculator = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Hanafi);
var date = new DateOnly(2027, 1, 1);
var times = calculator.PrayerTimes(date);
var defaultTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi).PrayerTimes(date);
var shafiTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Shafi).PrayerTimes(date);
Check(defaultTimes == times && shafiTimes.Asr < times.Asr, "Hanafi default and Shafi override");
Check(times.Fajr == new DateTimeOffset(2027, 1, 1, 0, 55, 0, TimeSpan.Zero), "Karachi Fajr");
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
Check(windows.Witr?.End == calculator.PrayerTimes(date.AddDays(1)).Fajr, "following Fajr");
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
