use chrono::{DateTime, Utc};
use quransource_adhan::astronomy::{
    moon_phase, moon_times, next_moon_quarter, sky_position, sun_times, MoonQuarterName, SkyBody,
    SkyObserver,
};
use quransource_adhan::{prayer_times, HighLatitudeRule, Madhab, Method, PrayerName};

#[test]
fn matches_javascript_solar_and_lunar_events() {
    let observer = SkyObserver {
        latitude: 24.8607,
        longitude: 67.0011,
        elevation_meters: 0.0,
    };
    let date = "2027-01-01";
    let zone = "Asia/Karachi";
    let at = DateTime::<Utc>::from_timestamp_millis(1798804800000).unwrap();
    assert_eq!(
        HighLatitudeRule::recommended(-60.0),
        HighLatitudeRule::SeventhOfTheNight
    );
    assert_eq!(
        Method::Karachi.parameters(Madhab::Hanafi).night_portions(),
        (0.5, 0.5)
    );
    let timetable = prayer_times(
        observer.latitude,
        observer.longitude,
        date,
        zone,
        Method::Karachi,
        Madhab::Hanafi,
    )
    .unwrap();
    assert_eq!(timetable.fajr, timetable.time_for_prayer(PrayerName::Fajr));
    let sun = sun_times(observer, date, zone).unwrap();
    assert!(
        sun.sunrise
            .unwrap()
            .timestamp_millis()
            .abs_diff(1798769796439)
            < 2000
    );
    assert!(sun.astronomical_dawn < sun.civil_dawn && sun.solar_noon < sun.sunset);
    let moon = moon_times(observer, date, zone).unwrap();
    assert!(
        moon.moonrise
            .unwrap()
            .timestamp_millis()
            .abs_diff(1798749211813)
            < 2000
    );
    assert!(moon.moonset.is_some());
    let position = sky_position(SkyBody::Moon, at, observer).unwrap();
    assert!((position.altitude_degrees + 52.83878).abs() < 0.03);
    assert!((position.azimuth_degrees - 275.48925).abs() < 0.03);
    let phase = moon_phase(at).unwrap();
    assert!((phase.angle_degrees - 290.07042).abs() < 0.03);
    assert!((phase.illuminated_fraction - 0.33021).abs() < 0.001);
    let quarter = next_moon_quarter(at).unwrap();
    assert_eq!(quarter.phase, MoonQuarterName::NewMoon);
    assert!(quarter.time.timestamp_millis().abs_diff(1799353505910) < 2000);
    assert!(sun_times(observer, "2011-12-30", "Pacific/Apia").is_err());
    let polar = SkyObserver {
        latitude: 78.22,
        longitude: 15.64,
        elevation_meters: 0.0,
    };
    let polar_sun = sun_times(polar, "2027-06-21", "Arctic/Longyearbyen").unwrap();
    assert!(polar_sun.sunrise.is_none() && polar_sun.solar_noon.is_some());
}
