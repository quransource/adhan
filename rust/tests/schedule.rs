use chrono::Duration;
use quransource_adhan::{
    prayer_times, prayer_times_with_parameters, qibla_direction, sunnah_times, DailyPrayerTimes,
    Madhab, Method, PrayerName, PrayerTimeError,
};

#[test]
fn all_presets_match_editable_parameters() {
    for method in [
        Method::MuslimWorldLeague,
        Method::Egyptian,
        Method::Karachi,
        Method::UmmAlQura,
        Method::Dubai,
        Method::MoonsightingCommittee,
        Method::NorthAmerica,
        Method::Kuwait,
        Method::Qatar,
        Method::Singapore,
        Method::Tehran,
        Method::Turkey,
    ] {
        let times = prayer_times(
            24.8607,
            67.0011,
            "2027-01-01",
            "Asia/Karachi",
            method,
            Madhab::Shafi,
        );
        let parameters = method.parameters(Madhab::Shafi);
        let editable = prayer_times_with_parameters(
            24.8607,
            67.0011,
            "2027-01-01",
            "Asia/Karachi",
            &parameters,
        );
        assert_eq!(times.unwrap(), editable.unwrap());
    }
}

#[test]
fn navigates_exact_boundaries_and_skips_sunrise() {
    let times = timetable("2027-01-01");
    assert_eq!(
        times.current_prayer(times.fajr - Duration::seconds(1)),
        None
    );
    assert_eq!(
        times.current_prayer(times.fajr).unwrap().prayer,
        PrayerName::Fajr
    );
    assert_eq!(
        times.current_prayer(times.sunrise).unwrap().prayer,
        PrayerName::Fajr
    );
    assert_eq!(times.next_prayer(times.sunrise).unwrap().time, times.dhuhr);
    assert_eq!(times.next_prayer(times.isha), None);
}

#[test]
fn divides_the_night_and_checks_qibla_coordinates() {
    let today = timetable("2027-01-01");
    let tomorrow = timetable("2027-01-02");
    let times = sunnah_times(&today, &tomorrow).unwrap();
    let night = tomorrow.fajr - today.maghrib;
    assert_eq!(times.middle_of_the_night, today.maghrib + night / 2);
    assert_eq!(times.last_third_of_the_night, today.maghrib + night * 2 / 3);
    assert_eq!(
        sunnah_times(&today, &today),
        Err(PrayerTimeError::Unavailable)
    );
    assert!((qibla_direction(40.7128, -74.006).unwrap() - 58.48).abs() < 0.1);
    assert_eq!(
        qibla_direction(f64::NAN, 0.0),
        Err(PrayerTimeError::InvalidCoordinates)
    );
}

fn timetable(date: &str) -> DailyPrayerTimes {
    prayer_times(
        24.8607,
        67.0011,
        date,
        "Asia/Karachi",
        Method::Karachi,
        Madhab::Shafi,
    )
    .unwrap()
}
