use chrono::{DateTime, Duration, NaiveDate, Utc};
use chrono_tz::Tz;

use crate::{
    calculate_for_date, calculation, local_date_exists, parse_calculation_date, parse_time_zone,
    validate_coordinates, CalculationParameters, HorizonElevation, Madhab, Method, PrayerTimeError,
};

/// Solar reference times on the location's civil date.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SolarMarkers {
    pub sunrise: DateTime<Utc>,
    pub solar_noon: DateTime<Utc>,
    pub sunset: DateTime<Utc>,
}

/// A time interval with an inclusive start and exclusive end.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PrayerWindow {
    pub start: DateTime<Utc>,
    pub end: DateTime<Utc>,
}

impl PrayerWindow {
    fn between(start: DateTime<Utc>, end: DateTime<Utc>) -> Option<Self> {
        (start < end).then_some(Self { start, end })
    }
}

/// Whole-minute buffers for the Duha window. The defaults are 20 and 10 minutes.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PrayerObservanceOptions {
    pub minutes_after_sunrise: u32,
    pub minutes_before_solar_noon: u32,
}

impl Default for PrayerObservanceOptions {
    fn default() -> Self {
        Self {
            minutes_after_sunrise: 20,
            minutes_before_solar_noon: 10,
        }
    }
}

/// Solar reference times and voluntary prayer windows for the date and ensuing night.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PrayerObservances {
    pub solar: SolarMarkers,
    pub ishraq: Option<DateTime<Utc>>,
    pub duha: Option<PrayerWindow>,
    pub awwabin_after_maghrib: Option<PrayerWindow>,
    pub tahajjud: Option<PrayerWindow>,
    pub preferred_tahajjud: Option<PrayerWindow>,
    pub middle_of_the_night: DateTime<Utc>,
    pub last_third_of_the_night: DateTime<Utc>,
    pub following_fajr: DateTime<Utc>,
}

/// Calculates sunrise, solar transit, and sunset without prayer-method offsets.
pub fn solar_markers(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
) -> Result<SolarMarkers, PrayerTimeError> {
    solar_markers_with_elevation(
        latitude,
        longitude,
        date,
        time_zone,
        HorizonElevation::default(),
    )
}

/// Calculates solar markers using the observer's height above each horizon.
pub fn solar_markers_with_elevation(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
    elevation: HorizonElevation,
) -> Result<SolarMarkers, PrayerTimeError> {
    let day = parse_calculation_date(date)?;
    let zone = parse_time_zone(time_zone)?;
    solar_markers_on(latitude, longitude, day, zone, elevation)
}

/// Calculates solar times and voluntary prayer windows from a named preset.
pub fn prayer_observances(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
    method: Method,
    madhab: Madhab,
    options: PrayerObservanceOptions,
) -> Result<PrayerObservances, PrayerTimeError> {
    prayer_observances_with_parameters(
        latitude,
        longitude,
        date,
        time_zone,
        &method.parameters(madhab),
        options,
    )
}

/// Calculates voluntary prayer windows using editable parameters and minute buffers.
pub fn prayer_observances_with_parameters(
    latitude: f64,
    longitude: f64,
    date: &str,
    time_zone: &str,
    parameters: &CalculationParameters,
    options: PrayerObservanceOptions,
) -> Result<PrayerObservances, PrayerTimeError> {
    let day = parse_calculation_date(date)?;
    let zone = parse_time_zone(time_zone)?;
    let today = calculate_for_date(latitude, longitude, day, zone, parameters)?;
    let solar = solar_markers_on(
        latitude,
        longitude,
        day,
        zone,
        parameters.elevation_from_horizon,
    )?;
    let mut next = day.succ_opt().ok_or(PrayerTimeError::InvalidDate)?;
    while !local_date_exists(next, zone) {
        next = next.succ_opt().ok_or(PrayerTimeError::InvalidDate)?;
    }
    let fajr = calculate_for_date(latitude, longitude, next, zone, parameters)?.fajr;
    let night = fajr - solar.sunset;
    if night <= Duration::zero() {
        return Err(PrayerTimeError::Unavailable);
    }

    let last_third = solar.sunset + night * 2 / 3;
    let after_isha = solar.sunset.max(today.isha);
    let duha = PrayerWindow::between(
        solar.sunrise + Duration::minutes(i64::from(options.minutes_after_sunrise)),
        solar.solar_noon - Duration::minutes(i64::from(options.minutes_before_solar_noon)),
    );
    Ok(PrayerObservances {
        solar,
        ishraq: duha.map(|window| window.start),
        duha,
        awwabin_after_maghrib: PrayerWindow::between(
            solar.sunset.max(today.maghrib),
            today.isha.min(fajr),
        ),
        tahajjud: PrayerWindow::between(after_isha, fajr),
        preferred_tahajjud: PrayerWindow::between(after_isha.max(last_third), fajr),
        middle_of_the_night: solar.sunset + night / 2,
        last_third_of_the_night: last_third,
        following_fajr: fajr,
    })
}

fn solar_markers_on(
    latitude: f64,
    longitude: f64,
    day: NaiveDate,
    zone: Tz,
    elevation: HorizonElevation,
) -> Result<SolarMarkers, PrayerTimeError> {
    validate_coordinates(latitude, longitude)?;
    if !local_date_exists(day, zone) {
        return Err(PrayerTimeError::InvalidDate);
    }
    for offset in [0, -1, 1] {
        let seed = day + Duration::days(offset);
        if let Some(markers) = calculation::markers(seed, latitude, longitude, elevation) {
            if markers.solar_noon.with_timezone(&zone).date_naive() == day {
                return Ok(markers);
            }
        }
    }
    Err(PrayerTimeError::Unavailable)
}
