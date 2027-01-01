use chrono::{Duration, NaiveDate};
use quransource_adhan::{
    prayer_calendar, prayer_calendar_with_parameters, prayer_times, solar_markers, Madhab, Method,
    PrayerTimeError,
};

#[test]
fn agrees_with_independent_solar_model() {
    for row in include_str!("../../test-fixtures/solar-reference.csv")
        .lines()
        .skip(1)
    {
        let fields: Vec<_> = row.split(',').collect();
        let [name, latitude, longitude, zone, date, sunrise, noon, sunset] = fields.as_slice()
        else {
            panic!("malformed solar fixture: {row}");
        };
        let actual = solar_markers(
            latitude.parse().unwrap(),
            longitude.parse().unwrap(),
            date,
            zone,
        )
        .unwrap();
        for (label, time, reference) in [
            ("sunrise", actual.sunrise, sunrise),
            ("solar noon", actual.solar_noon, noon),
            ("sunset", actual.sunset, sunset),
        ] {
            let drift = time.timestamp().abs_diff(reference.parse().unwrap());
            assert!(drift <= 60, "{name} {date} {label}: {drift} seconds");
        }
        assert!(actual.sunrise < actual.solar_noon && actual.solar_noon < actual.sunset);
    }
}

#[test]
fn returns_complete_date_ranges() {
    for row in include_str!("../../test-fixtures/calendar-ranges.csv")
        .lines()
        .skip(1)
    {
        let fields: Vec<_> = row.split(',').collect();
        let [name, latitude, longitude, zone, start, end, count] = fields.as_slice() else {
            panic!("malformed range fixture: {row}");
        };
        let latitude = latitude.parse().unwrap();
        let longitude = longitude.parse().unwrap();
        let entries = prayer_calendar(
            latitude,
            longitude,
            start,
            end,
            zone,
            Method::Karachi,
            Madhab::Shafi,
        )
        .unwrap();
        let start: NaiveDate = start.parse().unwrap();
        assert_eq!(entries.len(), count.parse::<usize>().unwrap(), "{name}");
        for (index, entry) in entries.iter().enumerate() {
            let date = start + Duration::days(index as i64);
            let expected = prayer_times(
                latitude,
                longitude,
                &date.to_string(),
                zone,
                Method::Karachi,
                Madhab::Shafi,
            )
            .unwrap();
            assert_eq!(entry.date, date, "{name}");
            assert_eq!(entry.times, expected, "{name}");
        }
    }
}

#[test]
fn rejects_reversed_dates_and_skipped_civil_dates() {
    let parameters = Method::Karachi.parameters(Madhab::Shafi);
    assert_eq!(
        prayer_calendar_with_parameters(
            24.86,
            67.0,
            "2026-01-02",
            "2026-01-01",
            "Asia/Karachi",
            &parameters
        ),
        Err(PrayerTimeError::InvalidDate)
    );
    assert_eq!(
        prayer_calendar_with_parameters(
            -13.8333,
            -171.75,
            "2011-12-29",
            "2011-12-31",
            "Pacific/Apia",
            &parameters
        ),
        Err(PrayerTimeError::InvalidDate)
    );
}

#[test]
fn uses_tomorrows_sunrise_even_if_tomorrows_sunset_is_missing() {
    let result = solar_markers(69.6492, 18.9553, "2026-05-17", "Europe/Oslo").unwrap();
    assert!(result.sunrise < result.solar_noon && result.solar_noon < result.sunset);
    let today = prayer_times(
        69.6492,
        18.9553,
        "2026-05-17",
        "Europe/Oslo",
        Method::Karachi,
        Madhab::Shafi,
    )
    .unwrap();
    assert_eq!(today.maghrib, result.sunset);
    assert_eq!(
        prayer_times(
            69.6492,
            18.9553,
            "2026-05-18",
            "Europe/Oslo",
            Method::Karachi,
            Madhab::Shafi
        ),
        Err(PrayerTimeError::Unavailable)
    );
}

#[test]
fn polar_strategies_produce_distinct_timetables() {
    use quransource_adhan::{prayer_times_with_parameters, PolarCircleResolution};

    let calculate = |mode| {
        let mut parameters = Method::Karachi.parameters(Madhab::Shafi);
        parameters.polar_circle_resolution = mode;
        prayer_times_with_parameters(69.6492, 18.9553, "2026-06-21", "Europe/Oslo", &parameters)
    };
    assert_eq!(
        calculate(PolarCircleResolution::Unresolved),
        Err(PrayerTimeError::Unavailable)
    );
    let latitude = calculate(PolarCircleResolution::AqrabBalad).unwrap();
    let date = calculate(PolarCircleResolution::AqrabYaum).unwrap();
    assert_ne!(latitude.maghrib, date.maghrib);
}

#[test]
fn matches_horizon_cases() {
    use quransource_adhan::{
        prayer_times_with_parameters, solar_markers_with_elevation, HorizonElevation,
    };
    for row in include_str!("../../test-fixtures/horizon-elevation.csv")
        .lines()
        .skip(1)
    {
        let columns: Vec<_> = row.split(',').collect();
        let latitude = columns[1].parse().unwrap();
        let longitude = columns[2].parse().unwrap();
        let (date, zone) = (columns[3], columns[4]);
        let method = match columns[5] {
            "UmmAlQura" => Method::UmmAlQura,
            "Tehran" => Method::Tehran,
            "Karachi" => Method::Karachi,
            name => panic!("unknown method: {name}"),
        };
        let elevation = HorizonElevation {
            sunrise_meters: columns[6].parse().unwrap(),
            sunset_meters: columns[7].parse().unwrap(),
        };
        let mut parameters = method.parameters(Madhab::Hanafi);
        parameters.elevation_from_horizon = elevation;
        let times =
            prayer_times_with_parameters(latitude, longitude, date, zone, &parameters).unwrap();
        let solar =
            solar_markers_with_elevation(latitude, longitude, date, zone, elevation).unwrap();
        let actual = [
            times.fajr,
            times.sunrise,
            times.dhuhr,
            times.asr,
            solar.sunset,
            times.maghrib,
            times.isha,
        ];
        let expected: Vec<i64> = columns[8..]
            .iter()
            .map(|value| value.parse().unwrap())
            .collect();
        assert_eq!(
            actual.map(|instant| instant.timestamp()).as_slice(),
            expected,
            "{}",
            columns[0]
        );
    }
}
