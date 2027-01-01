# QuranSource Adhan for Swift

Requires Swift 6 or later.

## Add to an Xcode project

In Xcode, choose **File → Add Package Dependencies** and enter:

```text
https://github.com/quransource/adhan.git
```

Choose a version requirement starting at `0.1.0` and add the `QuranSourceAdhan` library to your target.

## Add to a Swift package

Add the GitHub repository to your `Package.swift` dependencies and the library to your target:

```swift
dependencies: [
    .package(url: "https://github.com/quransource/adhan.git", from: "0.1.0"),
],
targets: [
    .target(name: "YourTarget", dependencies: [
        .product(name: "QuranSourceAdhan", package: "adhan"),
    ]),
]
```

SwiftPM resolves versions from the repository's Git tags. To use an exact version, replace `from: "0.1.0"` with `exact: "0.1.0"`. For local development, Xcode's **Add Local** option can select a checkout instead.

The repository root contains `Package.swift`. Source code lives in [swift/Sources](Sources) and tests in [swift/Tests](Tests).

## Usage

```swift
import Foundation
import QuranSourceAdhan

let timeZone = "Asia/Karachi"
let times = try prayerTimes(
    latitude: 24.8607,
    longitude: 67.0011,
    date: "2027-01-01",
    timeZone: timeZone,
    method: .karachi,
    madhab: .hanafi
)

let formatter = DateFormatter()
formatter.timeStyle = .short
formatter.timeZone = TimeZone(identifier: timeZone)
print(formatter.string(from: times.fajr))
```

The result contains six Foundation `Date` values for the daily prayers and sunrise. The Asr calculation defaults to `.hanafi`. Pass `madhab: .shafi` to select Shafi. Invalid input and unavailable timetables throw `PrayerTimeError`.

Use `prayerTimesAt(_:latitude:longitude:timeZone:method:madhab:)` to start with an instant such as `Date()`. Its `DatedPrayerTimes` result contains the local date string and the timetable.

`PrayerCalculationMethod.allCases` lists the 12 presets. Call `method.parameters(madhab:)` to create editable angles, offsets, and rounding rules, then pass them to the `prayerTimes(..., parameters:)` overload.

Call `qiblaDirection(latitude:longitude:)` for a bearing clockwise from true north. A timetable provides `currentPrayer(at:)` and `nextPrayer(at:)`. Use `sunnahTimes(for:followingDay:)` with consecutive local timetables to divide the night from Maghrib to Fajr.

Use `prayerCalendar(latitude:longitude:startDate:endDate:timeZone:method:madhab:)` for an inclusive range of local dates. It returns an array of `DatedPrayerTimes` entries.

Use `solarMarkers` and `prayerObservances` for [solar reference times and voluntary prayer windows](../docs/voluntary-prayers.md).

Run `swift test` from the repository root to verify the package.

[Back to QuranSource Adhan](../README.md)

## Astronomy and calculation settings

Use `QuranSourceAdhan` for Sun and Moon events, apparent positions, lunar phases, and quarter searches. [Astronomy function reference](../docs/api.md#astronomy)

See the [calculation settings reference](../docs/api.md#calculation-settings) for custom angles, offsets, rounding, and polar fallback.

Use the [horizon elevation reference](../docs/api.md#height-above-the-horizon) to configure sunrise and sunset for a known height above either horizon.

## Inputs, results, and complete signatures

See [Inputs and results](../docs/data-contracts.md) for date and instant formats, result fields, missing values, and links to this package’s exact function and type declarations. The [API reference](../docs/api.md) maps the operations and calculation settings across languages.

For calls that retrieve every daily prayer, Ishraq, Duha, Awwabin, and Tahajjud, see the [examples for all languages](../docs/prayer-examples.md).
