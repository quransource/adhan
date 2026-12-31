using System.Globalization;
using QuranSource.Adhan;

var calculator = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Hanafi);
var date = new DateOnly(2027, 1, 1);
var times = calculator.PrayerTimes(date);
var defaultTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi).PrayerTimes(date);
var shafiTimes = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Shafi).PrayerTimes(date);
Check(defaultTimes == times && shafiTimes.Asr < times.Asr, "Hanafi default and Shafi override");
Check(times.Fajr == new DateTimeOffset(2027, 1, 1, 0, 55, 0, TimeSpan.Zero), "Karachi Fajr");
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
Console.WriteLine("C# API checks and 48 solar reference cases passed.");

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
