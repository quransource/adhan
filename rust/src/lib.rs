#![doc = include_str!("../README.md")]

use chrono::{DateTime, Datelike, Duration, NaiveDate, Offset, TimeZone, Utc};
use chrono_tz::Tz;
use std::fmt;

pub mod astronomy;
mod calculation;
mod calendar;
mod observances;
mod schedule;
pub use calculation::{
    CalculationParameters, HighLatitudeRule, HorizonElevation, PolarCircleResolution, Rounding,
    Shafaq,
};
pub use calendar::{prayer_calendar, prayer_calendar_with_parameters};
pub use observances::{
    prayer_observances, prayer_observances_with_parameters, solar_markers,
    solar_markers_with_elevation, PrayerObservanceOptions, PrayerObservances, PrayerWindow,
    SolarMarkers,
};
pub use schedule::{qibla_direction, sunnah_times, NightPrayerTimes, PrayerEvent, PrayerName};

/// Supported prayer calculation presets.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Method {
    // Keep these IDs aligned with the preset IDs in engine/include/qsa_solar.h.
    MuslimWorldLeague = 0,
    Egyptian = 1,
    Karachi = 2,
    UmmAlQura = 3,
    Dubai = 4,
    MoonsightingCommittee = 5,
    NorthAmerica = 6,
    Kuwait = 7,
    Qatar = 8,
    Singapore = 9,
    Tehran = 10,
    Turkey = 11,
}

impl Method {
    /// Builds editable parameters for this preset and the requested Asr convention.
    pub fn parameters(self, madhab: Madhab) -> CalculationParameters {
        CalculationParameters::for_method(self).with_madhab(madhab)
    }
}

/// Asr shadow-length convention. The default is Hanafi.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub enum Madhab {
    Shafi,
    #[default]
    Hanafi,
}

/// Prayer and sunrise times as absolute UTC instants.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DailyPrayerTimes {
    pub fajr: DateTime<Utc>,
    pub sunrise: DateTime<Utc>,
    pub dhuhr: DateTime<Utc>,
    pub asr: DateTime<Utc>,
    pub maghrib: DateTime<Utc>,
    pub isha: DateTime<Utc>,
}

/// A timetable paired with its civil date at the prayer location.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DatedPrayerTimes {
    pub date: NaiveDate,
    pub times: DailyPrayerTimes,
}

/// An invalid request or a day without a complete timetable.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PrayerTimeError {
    InvalidCoordinates,
    InvalidDate,
    InvalidTimeZone,
    Unavailable,
}

impl fmt::Display for PrayerTimeError {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.write_str(match self {
            Self::InvalidCoordinates => "latitude or longitude is out of range",
            Self::InvalidDate => "invalid local date; expected YYYY-MM-DD",
            Self::InvalidTimeZone => "expected an IANA time zone identifier",
            Self::Unavailable => "prayer times are unavailable for this date and location",
        })
    }
}

impl std::error::Error for PrayerTimeError {}

/// Calculate a timetable for a local YYYY-MM-DD date and an IANA time zone.
pub fn prayer_times(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
    method: Method,
    madhab: Madhab,
) -> Result<DailyPrayerTimes, PrayerTimeError> {
    prayer_times_with_parameters(
        latitude,
        longitude,
        date,
        time_zone,
        &method.parameters(madhab),
    )
}

/// Calculate prayer times using editable calculation parameters.
pub fn prayer_times_with_parameters(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
    parameters: &CalculationParameters,
) -> Result<DailyPrayerTimes, PrayerTimeError> {
    let day = parse_calculation_date(date)?;
    calculate_for_date(
        latitude,
        longitude,
        day,
        parse_time_zone(time_zone)?,
        parameters,
    )
}

/// Resolve an instant to the prayer location's civil date and calculate its timetable.
pub fn prayer_times_at(
    instant: DateTime<Utc>,
    latitude: f64,
    longitude: f64,
    time_zone: &str,
    method: Method,
    madhab: Madhab,
) -> Result<DatedPrayerTimes, PrayerTimeError> {
    prayer_times_at_with_parameters(
        instant,
        latitude,
        longitude,
        time_zone,
        &method.parameters(madhab),
    )
}

/// Resolve an instant using editable calculation parameters.
pub fn prayer_times_at_with_parameters(
    instant: DateTime<Utc>,
    latitude: f64,
    longitude: f64,
    time_zone: &str,
    parameters: &CalculationParameters,
) -> Result<DatedPrayerTimes, PrayerTimeError> {
    let zone = parse_time_zone(time_zone)?;
    let utc = instant.naive_utc();
    let date = utc
        .checked_add_offset(zone.offset_from_utc_datetime(&utc).fix())
        .ok_or(PrayerTimeError::InvalidDate)?
        .date();
    let times = calculate_for_date(latitude, longitude, date, zone, parameters)?;
    Ok(DatedPrayerTimes { date, times })
}

fn parse_time_zone(time_zone: &str) -> Result<Tz, PrayerTimeError> {
    time_zone
        .parse()
        .map_err(|_| PrayerTimeError::InvalidTimeZone)
}

fn parse_calculation_date(date: &str) -> Result<NaiveDate, PrayerTimeError> {
    let day =
        NaiveDate::parse_from_str(date, "%Y-%m-%d").map_err(|_| PrayerTimeError::InvalidDate)?;
    if !(100..=9999).contains(&day.year()) || day.format("%Y-%m-%d").to_string() != date {
        return Err(PrayerTimeError::InvalidDate);
    }
    Ok(day)
}

fn local_date_exists(day: NaiveDate, zone: Tz) -> bool {
    [(12, 0), (0, 0), (23, 59)].iter().any(|&(hour, minute)| {
        let time = day.and_hms_opt(hour, minute, 0).expect("valid clock time");
        zone.from_local_datetime(&time).earliest().is_some()
    })
}

fn calculate_for_date(
    latitude: f64,
    longitude: f64,
    day: NaiveDate,
    zone: Tz,
    parameters: &CalculationParameters,
) -> Result<DailyPrayerTimes, PrayerTimeError> {
    validate_coordinates(latitude, longitude)?;
    if !(100..=9999).contains(&day.year()) {
        return Err(PrayerTimeError::InvalidDate);
    }
    if !local_date_exists(day, zone) {
        return Err(PrayerTimeError::InvalidDate);
    }

    // Both representations of the antimeridian denote the same meridian.
    let longitude = if longitude == -180.0 {
        180.0
    } else {
        longitude
    };
    for offset in [0, -1, 1] {
        let seed = day + Duration::days(offset);
        if let Some(times) = calculation::calculate(seed, latitude, longitude, parameters) {
            if times.dhuhr.with_timezone(&zone).date_naive() == day {
                return Ok(times);
            }
        }
    }
    Err(PrayerTimeError::Unavailable)
}

fn validate_coordinates(latitude: f64, longitude: f64) -> Result<(), PrayerTimeError> {
    if !latitude.is_finite()
        || latitude.abs() > 90.0
        || !longitude.is_finite()
        || longitude.abs() > 180.0
    {
        return Err(PrayerTimeError::InvalidCoordinates);
    }
    Ok(())
}
