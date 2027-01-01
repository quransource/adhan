use chrono::Duration;
use quransource_adhan::{
    prayer_observances, prayer_observances_with_parameters, prayer_times, solar_markers, Madhab,
    Method, PrayerObservanceOptions, PrayerTimeError,
};

#[test]
fn calculates_solar_markers_and_voluntary_prayer_windows() {
    for row in include_str!("../../test-fixtures/observances.csv")
        .lines()
        .skip(1)
    {
        let columns: Vec<_> = row.split(',').collect();
        let name = columns[0];
        let latitude = columns[1].parse().unwrap();
        let longitude = columns[2].parse().unwrap();
        let zone = columns[3];
        let date = columns[4];
        let following_date = columns[5];
        let options = PrayerObservanceOptions {
            minutes_after_sunrise: columns[6].parse().unwrap(),
            minutes_before_solar_noon: columns[7].parse().unwrap(),
        };
        let result = prayer_observances(
            latitude,
            longitude,
            date,
            zone,
            Method::Karachi,
            Madhab::Shafi,
            options,
        )
        .unwrap();
        let solar = result.solar;
        let today = prayer_times(
            latitude,
            longitude,
            date,
            zone,
            Method::Karachi,
            Madhab::Shafi,
        )
        .unwrap();
        let following = prayer_times(
            latitude,
            longitude,
            following_date,
            zone,
            Method::Karachi,
            Madhab::Shafi,
        )
        .unwrap();
        for (actual, expected) in [solar.sunrise, solar.solar_noon, solar.sunset]
            .into_iter()
            .zip(&columns[8..11])
        {
            assert!(
                actual.timestamp().abs_diff(expected.parse().unwrap()) <= 60,
                "{name}: {actual}"
            );
        }
        if columns[11] == "1" {
            let duha = result.duha.unwrap();
            let opening = solar.sunrise + Duration::minutes(options.minutes_after_sunrise.into());
            assert_eq!(result.ishraq, Some(opening), "{name}");
            assert_eq!(duha.start, opening, "{name}");
            assert_eq!(
                duha.end,
                solar.solar_noon - Duration::minutes(options.minutes_before_solar_noon.into()),
                "{name}"
            );
        } else {
            assert_eq!(result.ishraq, None, "{name}");
            assert_eq!(result.duha, None, "{name}");
        }
        let awwabin = result.awwabin_after_maghrib.unwrap();
        assert_eq!(
            (awwabin.start, awwabin.end),
            (today.maghrib, today.isha),
            "{name}"
        );
        assert_eq!(result.following_fajr, following.fajr, "{name}");
        let night = following.fajr - solar.sunset;
        assert_eq!(
            result.middle_of_the_night,
            solar.sunset + night / 2,
            "{name}"
        );
        assert_eq!(
            result.last_third_of_the_night,
            solar.sunset + night * 2 / 3,
            "{name}"
        );
        if columns[12] == "1" {
            let tahajjud = result.tahajjud.unwrap();
            assert_eq!(
                (tahajjud.start, tahajjud.end),
                (today.isha, following.fajr),
                "{name}"
            );
            let preferred = result.preferred_tahajjud.unwrap();
            assert_eq!(
                preferred.start,
                today.isha.max(result.last_third_of_the_night),
                "{name}"
            );
            assert_eq!(preferred.end, following.fajr, "{name}");
        } else {
            assert_eq!(result.tahajjud, None, "{name}");
            assert_eq!(result.preferred_tahajjud, None, "{name}");
        }
    }
}

#[test]
fn uses_solar_sunset_with_adjusted_maghrib_and_late_isha() {
    let mut settings = Method::Karachi.parameters(Madhab::Shafi);
    settings.maghrib_minutes = 5.0;
    settings.isha_minutes = 480.0;
    let result = prayer_observances_with_parameters(
        24.8607,
        67.0011,
        "2027-01-01",
        "Asia/Karachi",
        &settings,
        PrayerObservanceOptions::default(),
    )
    .unwrap();
    let isha = result.tahajjud.unwrap().start;
    assert_eq!(
        result.awwabin_after_maghrib.unwrap().start,
        result.solar.sunset + Duration::minutes(5)
    );
    assert!(result.last_third_of_the_night < isha);
    assert_eq!(result.preferred_tahajjud.unwrap().start, isha);

    settings.isha_minutes = 700.0;
    let delayed = prayer_observances_with_parameters(
        24.8607,
        67.0011,
        "2027-01-01",
        "Asia/Karachi",
        &settings,
        PrayerObservanceOptions::default(),
    )
    .unwrap();
    assert_eq!(delayed.tahajjud, None);
    assert_eq!(delayed.preferred_tahajjud, None);
    assert_eq!(
        delayed.awwabin_after_maghrib.unwrap().end,
        delayed.following_fajr
    );
}

#[test]
fn collapses_the_duha_window_without_removing_tahajjud() {
    let result = prayer_observances(
        24.8607,
        67.0011,
        "2027-01-01",
        "Asia/Karachi",
        Method::Karachi,
        Madhab::Shafi,
        PrayerObservanceOptions {
            minutes_after_sunrise: 600,
            ..Default::default()
        },
    )
    .unwrap();
    assert_eq!(result.ishraq, None);
    assert_eq!(result.duha, None);
    assert!(result.tahajjud.is_some());
}

#[test]
fn skips_a_missing_date_and_reports_polar_sunrise_unavailable() {
    let result = prayer_observances(
        -13.8333,
        -171.75,
        "2011-12-29",
        "Pacific/Apia",
        Method::Karachi,
        Madhab::Shafi,
        PrayerObservanceOptions::default(),
    )
    .unwrap();
    let following = prayer_times(
        -13.8333,
        -171.75,
        "2011-12-31",
        "Pacific/Apia",
        Method::Karachi,
        Madhab::Shafi,
    )
    .unwrap();
    assert_eq!(result.following_fajr, following.fajr);
    assert_eq!(
        solar_markers(78.2232, 15.6267, "2026-06-21", "Arctic/Longyearbyen"),
        Err(PrayerTimeError::Unavailable)
    );
}
