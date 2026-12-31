use chrono::{DateTime, Duration, NaiveDate, Utc};
use quransource_adhan::{
    prayer_times, prayer_times_at, prayer_times_at_with_parameters, Madhab, Method, PrayerTimeError,
};

#[test]
fn resolves_the_prayer_locations_civil_date() {
    let parameters = Method::Karachi.parameters(Madhab::Shafi);
    for row in include_str!("../../test-fixtures/instant-dates.csv")
        .lines()
        .skip(1)
    {
        let columns: Vec<_> = row.split(',').collect();
        let name = columns[0];
        let latitude = columns[1].parse().unwrap();
        let longitude = columns[2].parse().unwrap();
        let zone = columns[3];
        let at = columns[4].parse::<DateTime<Utc>>().unwrap();
        let date = columns[5];
        let result = prayer_times_at(
            at,
            latitude,
            longitude,
            zone,
            Method::Karachi,
            Madhab::Shafi,
        )
        .unwrap();
        let editable =
            prayer_times_at_with_parameters(at, latitude, longitude, zone, &parameters).unwrap();
        let explicit = prayer_times(
            latitude,
            longitude,
            date,
            zone,
            Method::Karachi,
            Madhab::Shafi,
        )
        .unwrap();

        assert_eq!(result.date, date.parse::<NaiveDate>().unwrap(), "{name}");
        assert_eq!(result.times, explicit, "{name}");
        assert_eq!(result, editable, "{name}");
    }
}

#[test]
fn rejects_out_of_range_instants_and_invalid_zones() {
    let parameters = Method::Karachi.parameters(Madhab::Shafi);
    assert_eq!(
        prayer_times_at_with_parameters(
            DateTime::<Utc>::MAX_UTC,
            24.86,
            67.0,
            "Asia/Karachi",
            &parameters
        ),
        Err(PrayerTimeError::InvalidDate)
    );
    assert_eq!(
        prayer_times_at_with_parameters(
            DateTime::<Utc>::UNIX_EPOCH,
            24.86,
            67.0,
            "+05:00",
            &parameters
        ),
        Err(PrayerTimeError::InvalidTimeZone)
    );
}

#[test]
fn applies_custom_minute_offsets() {
    let at = "2027-01-01T00:00:00Z".parse().unwrap();
    let mut parameters = Method::Karachi.parameters(Madhab::Shafi);
    let initial =
        prayer_times_at_with_parameters(at, 24.86, 67.0, "Asia/Karachi", &parameters).unwrap();
    parameters.fajr_minutes = 3.0;
    let adjusted =
        prayer_times_at_with_parameters(at, 24.86, 67.0, "Asia/Karachi", &parameters).unwrap();
    assert_eq!(
        adjusted.times.fajr,
        initial.times.fajr + Duration::minutes(3)
    );
    assert_eq!(adjusted.times.isha, initial.times.isha);
}
