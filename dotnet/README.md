# QuranSource Adhan for C# and .NET

Build from the repository checkout using the .NET 8 SDK or newer, CMake 3.22 or newer, and a C11 compiler. The project builds the native library for the SDK host platform and packages it alongside the managed assembly.

```sh
dotnet build dotnet/src/QuranSource.Adhan
dotnet pack dotnet/src/QuranSource.Adhan --configuration Release
```

Reference the project from the checkout or install `QuranSource.Adhan` from a local NuGet source containing the built package. Each locally built NuGet package includes the native library for that build's runtime identifier.

```csharp
using QuranSource.Adhan;

var adhan = new Calculator(24.8607, 67.0011, "Asia/Karachi", Method.Karachi, Madhab.Hanafi);
var times = adhan.PrayerTimes(new DateOnly(2027, 1, 1));
var today = adhan.PrayerTimesAt(DateTimeOffset.UtcNow);
var windows = adhan.PrayerObservances(today.Date);
Console.WriteLine($"{times.Fajr:O} {windows.Ishraq:O}");
```

The calculator defaults to Hanafi. Pass `madhab: Madhab.Shafi` to select Shafi.

Times are UTC `DateTimeOffset` values. Use `PrayerCalendar`, `SolarMarkers`, and `QiblaDirection` for the other calculations. `Calculator.CurrentPrayer`, `NextPrayer`, and `SunnahTimes` accept existing timetables. Calculation failures throw `CalculationException` with a typed `Status`.

Run `dotnet run --project dotnet/tests/QuranSource.Adhan.Tests` from the repository root to execute the package tests.

## Astronomy and calculation settings

Use `QuranSource.Adhan.Sky` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
