use chrono_tz::Tz;
use quransource_adhan::{prayer_times, DailyPrayerTimes, Madhab, Method, PrayerTimeError};

#[test]
fn matches_reference_timetables() {
    check_timetables(include_str!("../../test-fixtures/prayer-times.csv"), 60);
}

#[test]
fn preserves_every_preset() {
    check_timetables(include_str!("../../test-fixtures/preset-timetables.csv"), 0);
}

fn check_timetables(fixture: &str, tolerance: u64) {
    let labels = ["Fajr", "sunrise", "Dhuhr", "Asr", "Maghrib", "Isha"];
    for row in fixture.lines().skip(1) {
        let columns: Vec<_> = row.split(',').collect();
        let name = columns[0];
        let method = match columns[5] {
            "muslimWorldLeague" => Method::MuslimWorldLeague,
            "egyptian" => Method::Egyptian,
            "karachi" => Method::Karachi,
            "ummAlQura" => Method::UmmAlQura,
            "dubai" => Method::Dubai,
            "moonsightingCommittee" => Method::MoonsightingCommittee,
            "northAmerica" => Method::NorthAmerica,
            "kuwait" => Method::Kuwait,
            "qatar" => Method::Qatar,
            "singapore" => Method::Singapore,
            "tehran" => Method::Tehran,
            "turkey" => Method::Turkey,
            method => panic!("unknown fixture method: {method}"),
        };
        let madhab = match columns[6] {
            "shafi" => Madhab::Shafi,
            "hanafi" => Madhab::Hanafi,
            madhab => panic!("unknown fixture madhab: {madhab}"),
        };
        let times = prayer_times(
            columns[1].parse().unwrap(),
            columns[2].parse().unwrap(),
            columns[3],
            columns[4],
            method,
            madhab,
        )
        .unwrap_or_else(|error| panic!("{name}: {error}"));
        let times_in_order = [
            times.fajr,
            times.sunrise,
            times.dhuhr,
            times.asr,
            times.maghrib,
            times.isha,
        ];
        for (index, instant) in times_in_order.iter().enumerate() {
            let expected = columns[index + 7].parse::<i64>().unwrap();
            let difference = instant.timestamp().abs_diff(expected);
            assert!(
                difference <= tolerance,
                "{name} {}: {difference} seconds",
                labels[index]
            );
        }
        assert!(
            times_in_order.windows(2).all(|pair| pair[0] < pair[1]),
            "{name}"
        );
        let zone: Tz = columns[4].parse().unwrap();
        assert_eq!(
            times.dhuhr.with_timezone(&zone).date_naive().to_string(),
            columns[3],
            "{name}"
        );
    }
}

#[test]
fn rejects_invalid_or_skipped_dates() {
    for date in [
        "2027-02-29",
        "2027-2-28",
        "2011-12-30",
        "0099-12-31",
        "2026-04-31",
        "2026-00-01",
        "2026-01-00",
        "2026-01-01T12:00:00",
        "",
    ] {
        assert_eq!(
            prayer_times(
                -13.8333,
                -171.75,
                date,
                "Pacific/Apia",
                Method::Karachi,
                Madhab::Shafi
            ),
            Err(PrayerTimeError::InvalidDate),
            "{date}"
        );
    }
}

#[test]
fn rejects_invalid_coordinates() {
    for (latitude, longitude) in [
        (90.1, 67.0),
        (-90.1, 67.0),
        (f64::NAN, 67.0),
        (f64::INFINITY, 67.0),
        (24.0, 181.0),
        (24.0, -181.0),
        (24.0, f64::NEG_INFINITY),
    ] {
        assert_eq!(
            prayer_times(
                latitude,
                longitude,
                "2027-01-01",
                "Asia/Karachi",
                Method::Karachi,
                Madhab::Shafi
            ),
            Err(PrayerTimeError::InvalidCoordinates)
        );
    }
}

#[test]
fn rejects_invalid_time_zones() {
    for zone in ["Mars/Olympus", "+05:00", ""] {
        assert_eq!(
            prayer_times(
                24.8607,
                67.0011,
                "2027-01-01",
                zone,
                Method::Karachi,
                Madhab::Shafi
            ),
            Err(PrayerTimeError::InvalidTimeZone)
        );
    }
}

#[test]
fn reports_polar_day_and_night_as_unavailable() {
    for date in ["2026-06-21", "2026-12-21"] {
        assert_eq!(
            prayer_times(
                78.2232,
                15.6267,
                date,
                "Arctic/Longyearbyen",
                Method::MuslimWorldLeague,
                Madhab::Shafi
            ),
            Err(PrayerTimeError::Unavailable)
        );
    }
}

#[test]
fn madhab_changes_only_asr() {
    let calculate = |madhab| {
        prayer_times(
            24.8607,
            67.0011,
            "2027-01-01",
            "Asia/Karachi",
            Method::Karachi,
            madhab,
        )
        .unwrap()
    };
    let standard = calculate(Madhab::default());
    let shafi = calculate(Madhab::Shafi);
    assert_eq!(standard, calculate(Madhab::Hanafi));
    assert!(standard.asr > shafi.asr);
    assert_eq!(
        DailyPrayerTimes {
            asr: shafi.asr,
            ..standard
        },
        shafi
    );
}
