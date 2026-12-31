use chrono::Duration;

use crate::{
    calculate_for_date, parse_calculation_date, parse_time_zone, CalculationParameters,
    DatedPrayerTimes, Madhab, Method, PrayerTimeError,
};

/// Calculates one timetable per local date, including both endpoints.
pub fn prayer_calendar(
    latitude: f64,
    longitude: f64,
    start_date: &str,
    end_date: &str,
    time_zone: &str,
    method: Method,
    madhab: Madhab,
) -> Result<Vec<DatedPrayerTimes>, PrayerTimeError> {
    prayer_calendar_with_parameters(
        latitude,
        longitude,
        start_date,
        end_date,
        time_zone,
        &method.parameters(madhab),
    )
}

/// Calculates a date range using editable calculation parameters.
pub fn prayer_calendar_with_parameters(
    latitude: f64,
    longitude: f64,
    start_date: &str,
    end_date: &str,
    time_zone: &str,
    parameters: &CalculationParameters,
) -> Result<Vec<DatedPrayerTimes>, PrayerTimeError> {
    let start = parse_calculation_date(start_date)?;
    let end = parse_calculation_date(end_date)?;
    if end < start {
        return Err(PrayerTimeError::InvalidDate);
    }
    let zone = parse_time_zone(time_zone)?;
    (0..=(end - start).num_days())
        .map(|offset| {
            let date = start + Duration::days(offset);
            let times = calculate_for_date(latitude, longitude, date, zone, parameters)?;
            Ok(DatedPrayerTimes { date, times })
        })
        .collect()
}
