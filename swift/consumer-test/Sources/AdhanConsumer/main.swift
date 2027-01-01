import Foundation
import QuranSourceAdhan

let times = try prayerTimes(
    latitude: 24.8607, longitude: 67.0011, date: "2027-01-01",
    timeZone: "Asia/Karachi", method: .karachi, madhab: .hanafi
)
precondition(ISO8601DateFormatter().string(from: times.fajr) == "2027-01-01T00:55:00Z")
