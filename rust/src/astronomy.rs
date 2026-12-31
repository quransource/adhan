//! Solar and lunar events, apparent positions, and phases.

use chrono::{DateTime, Datelike, NaiveDate, TimeZone, Utc};
use chrono_tz::{GapInfo, Tz};

use crate::{parse_calculation_date, parse_time_zone, validate_coordinates, PrayerTimeError};

/// Observer coordinates in decimal degrees and elevation in meters above sea level.
#[derive(Debug, Clone, Copy)]
#[repr(C)]
pub struct SkyObserver {
    pub latitude: f64,
    pub longitude: f64,
    pub elevation_meters: f64,
}

/// Bodies available for apparent position calculations.
#[derive(Debug, Clone, Copy)]
#[repr(i32)]
pub enum SkyBody {
    Sun,
    Moon,
}

/// Principal lunar phases.
#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub enum MoonQuarterName {
    NewMoon,
    FirstQuarter,
    FullMoon,
    LastQuarter,
}

/// Solar events within a civil date. A missing event is `None`.
#[derive(Debug, Clone)]
pub struct SunTimes {
    pub astronomical_dawn: Option<DateTime<Utc>>,
    pub nautical_dawn: Option<DateTime<Utc>>,
    pub civil_dawn: Option<DateTime<Utc>>,
    pub sunrise: Option<DateTime<Utc>>,
    pub solar_noon: Option<DateTime<Utc>>,
    pub sunset: Option<DateTime<Utc>>,
    pub civil_dusk: Option<DateTime<Utc>>,
    pub nautical_dusk: Option<DateTime<Utc>>,
    pub astronomical_dusk: Option<DateTime<Utc>>,
}

/// First lunar rise and set on a civil date. A missing event is `None`.
#[derive(Debug, Clone)]
pub struct MoonTimes {
    pub moonrise: Option<DateTime<Utc>>,
    pub moonset: Option<DateTime<Utc>>,
}

/// Apparent altitude and azimuth clockwise from true north, in degrees.
#[derive(Debug, Clone)]
pub struct SkyPosition {
    pub altitude_degrees: f64,
    pub azimuth_degrees: f64,
}

/// Geocentric phase angle in degrees and illuminated fraction from zero to one.
#[derive(Debug, Clone)]
pub struct MoonPhase {
    pub angle_degrees: f64,
    pub illuminated_fraction: f64,
}

/// Principal lunar phase and its absolute instant.
#[derive(Debug, Clone)]
pub struct MoonQuarter {
    pub phase: MoonQuarterName,
    pub time: DateTime<Utc>,
}

unsafe extern "C" {
    fn qsa_engine_sun_times(observer: SkyObserver, start: f64, end: f64, out: *mut f64) -> i32;
    fn qsa_engine_moon_times(observer: SkyObserver, start: f64, end: f64, out: *mut f64) -> i32;
    fn qsa_engine_sky_position(
        body: i32,
        instant: f64,
        observer: SkyObserver,
        out: *mut f64,
    ) -> i32;
    fn qsa_engine_moon_phase(instant: f64, out: *mut f64) -> i32;
    fn qsa_engine_next_moon_quarter(after: f64, phase: *mut i32, time: *mut f64) -> i32;
}

/// Calculates Sun rise, set, transit, and three kinds of twilight on a local date.
pub fn sun_times(
    observer: SkyObserver,
    date: &str,
    zone: &str,
) -> Result<SunTimes, PrayerTimeError> {
    validate_observer(observer)?;
    let (start, end) = observing_window(date, zone)?;
    let mut values = [0.0; 9];
    // The C solver writes at most nine double-precision values.
    let status = unsafe { qsa_engine_sun_times(observer, start, end, values.as_mut_ptr()) };
    check(status)?;
    let [astronomical_dawn, nautical_dawn, civil_dawn, sunrise, solar_noon, sunset, civil_dusk, nautical_dusk, astronomical_dusk] =
        values.map(event);
    Ok(SunTimes {
        astronomical_dawn,
        nautical_dawn,
        civil_dawn,
        sunrise,
        solar_noon,
        sunset,
        civil_dusk,
        nautical_dusk,
        astronomical_dusk,
    })
}

/// Calculates the first Moon rise and set in the requested local date and IANA zone.
pub fn moon_times(
    observer: SkyObserver,
    date: &str,
    zone: &str,
) -> Result<MoonTimes, PrayerTimeError> {
    validate_observer(observer)?;
    let (start, end) = observing_window(date, zone)?;
    let mut values = [0.0; 2];
    // The C solver writes at most two double-precision values.
    let status = unsafe { qsa_engine_moon_times(observer, start, end, values.as_mut_ptr()) };
    check(status)?;
    let [moonrise, moonset] = values.map(event);
    Ok(MoonTimes { moonrise, moonset })
}

/// Calculates the apparent horizontal position of the Sun or Moon.
pub fn sky_position(
    body: SkyBody,
    instant: DateTime<Utc>,
    observer: SkyObserver,
) -> Result<SkyPosition, PrayerTimeError> {
    validate_observer(observer)?;
    let mut values = [0.0; 2];
    let instant = millis(instant)?;
    // The C solver writes at most two double-precision values.
    let status =
        unsafe { qsa_engine_sky_position(body as i32, instant, observer, values.as_mut_ptr()) };
    check(status)?;
    let [altitude_degrees, azimuth_degrees] = values;
    Ok(SkyPosition {
        altitude_degrees,
        azimuth_degrees,
    })
}

/// Calculates the Moon's phase angle and illuminated fraction.
pub fn moon_phase(instant: DateTime<Utc>) -> Result<MoonPhase, PrayerTimeError> {
    let mut values = [0.0; 2];
    let instant = millis(instant)?;
    // The C solver writes at most two double-precision values.
    let status = unsafe { qsa_engine_moon_phase(instant, values.as_mut_ptr()) };
    check(status)?;
    let [angle_degrees, illuminated_fraction] = values;
    Ok(MoonPhase {
        angle_degrees,
        illuminated_fraction,
    })
}

/// Finds the next new moon, first quarter, full moon, or last quarter.
pub fn next_moon_quarter(after: DateTime<Utc>) -> Result<MoonQuarter, PrayerTimeError> {
    let mut index = 0;
    let mut time = 0.0;
    let after = millis(after)?;
    // The C solver writes one phase index and one double-precision instant.
    let status = unsafe { qsa_engine_next_moon_quarter(after, &mut index, &mut time) };
    check(status)?;
    let phase = match index {
        0 => MoonQuarterName::NewMoon,
        1 => MoonQuarterName::FirstQuarter,
        2 => MoonQuarterName::FullMoon,
        3 => MoonQuarterName::LastQuarter,
        _ => return Err(PrayerTimeError::Unavailable),
    };
    Ok(MoonQuarter {
        phase,
        time: event(time).ok_or(PrayerTimeError::Unavailable)?,
    })
}

fn observing_window(date: &str, zone: &str) -> Result<(f64, f64), PrayerTimeError> {
    let date = parse_calculation_date(date)?;
    let zone = parse_time_zone(zone)?;
    let start = midnight(date, zone)
        .filter(|start| start.date_naive() == date)
        .ok_or(PrayerTimeError::InvalidDate)?;
    let tomorrow = date.succ_opt().ok_or(PrayerTimeError::InvalidDate)?;
    let end = midnight(tomorrow, zone).ok_or(PrayerTimeError::InvalidDate)?;
    Ok((
        start.timestamp_millis() as f64,
        end.timestamp_millis() as f64,
    ))
}

fn midnight(day: NaiveDate, zone: Tz) -> Option<DateTime<Tz>> {
    let local = day.and_hms_opt(0, 0, 0)?;
    zone.from_local_datetime(&local)
        .earliest()
        .or_else(|| GapInfo::new(&local, &zone)?.end)
}

fn validate_observer(observer: SkyObserver) -> Result<(), PrayerTimeError> {
    validate_coordinates(observer.latitude, observer.longitude)?;
    if observer.elevation_meters.is_finite() {
        Ok(())
    } else {
        Err(PrayerTimeError::InvalidCoordinates)
    }
}

fn millis(instant: DateTime<Utc>) -> Result<f64, PrayerTimeError> {
    if (100..=9999).contains(&instant.year()) {
        Ok(instant.timestamp_millis() as f64)
    } else {
        Err(PrayerTimeError::InvalidDate)
    }
}

fn event(millis: f64) -> Option<DateTime<Utc>> {
    millis
        .is_finite()
        .then(|| DateTime::from_timestamp_millis(millis.round() as i64))
        .flatten()
}

fn check(status: i32) -> Result<(), PrayerTimeError> {
    (status == 1)
        .then_some(())
        .ok_or(PrayerTimeError::Unavailable)
}
