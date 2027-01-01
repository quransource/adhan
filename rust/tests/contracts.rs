use chrono::{DateTime, Duration};
use quransource_adhan::astronomy::{next_moon_quarter, MoonQuarterName};
use quransource_adhan::{prayer_times, Madhab, Method, PrayerName};

fn prayer(name: &str) -> Option<PrayerName> {
    match name {
        "fajr" => Some(PrayerName::Fajr),
        "dhuhr" => Some(PrayerName::Dhuhr),
        "asr" => Some(PrayerName::Asr),
        "maghrib" => Some(PrayerName::Maghrib),
        "isha" => Some(PrayerName::Isha),
        "none" => None,
        _ => panic!("unknown prayer {name}"),
    }
}

#[test]
fn shared_prayer_lookup_boundaries() {
    let times = prayer_times(
        24.8607,
        67.0011,
        "2027-01-01",
        "Asia/Karachi",
        Method::Karachi,
        Madhab::Hanafi,
    )
    .unwrap();
    for row in include_str!("../../test-fixtures/prayer-lookups.csv")
        .lines()
        .skip(1)
    {
        let fields: Vec<_> = row.split(',').collect();
        let anchor = if fields[1] == "sunrise" {
            times.sunrise
        } else {
            times.time_for_prayer(prayer(fields[1]).unwrap())
        };
        let at = anchor + Duration::milliseconds(fields[2].parse().unwrap());
        for (actual, expected) in [
            (times.current_prayer(at), fields[3]),
            (times.next_prayer(at), fields[4]),
        ] {
            let pair = prayer(expected).map(|p| (p, times.time_for_prayer(p)));
            assert_eq!(
                actual.map(|event| (event.prayer, event.time)),
                pair,
                "{}",
                fields[0]
            );
        }
    }
}

#[test]
fn shared_lunar_quarter_references() {
    for row in include_str!("../../test-fixtures/moon-quarters.csv")
        .lines()
        .skip(1)
    {
        let fields: Vec<_> = row.split(',').collect();
        let after = DateTime::from_timestamp_millis(fields[1].parse().unwrap()).unwrap();
        let phase = match fields[2] {
            "newMoon" => MoonQuarterName::NewMoon,
            "firstQuarter" => MoonQuarterName::FirstQuarter,
            "fullMoon" => MoonQuarterName::FullMoon,
            "lastQuarter" => MoonQuarterName::LastQuarter,
            other => panic!("unknown phase {other}"),
        };
        let expected = fields[3].parse().unwrap();
        let actual = next_moon_quarter(after).unwrap();
        assert_eq!(actual.phase, phase, "{}", fields[0]);
        assert!(actual.time > after, "{}", fields[0]);
        assert!(
            actual.time.timestamp_millis().abs_diff(expected) <= 2000,
            "{}",
            fields[0]
        );
    }
}
