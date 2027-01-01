use chrono::{Datelike, Duration, NaiveDate};

use crate::{DailyPrayerTimes, Madhab, Method, SolarMarkers};

/// Night portions used to limit the start of Fajr and Isha.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub enum HighLatitudeRule {
    #[default]
    MiddleOfTheNight,
    SeventhOfTheNight,
    TwilightAngle,
}

impl HighLatitudeRule {
    /// Recommends one seventh of the night beyond 48 degrees latitude.
    pub fn recommended(latitude: f64) -> Self {
        if latitude.abs() > 48.0 {
            Self::SeventhOfTheNight
        } else {
            Self::MiddleOfTheNight
        }
    }
}

/// How to estimate times during polar day or night.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub enum PolarCircleResolution {
    #[default]
    Unresolved,
    AqrabBalad,
    AqrabYaum,
}

/// Precision of the returned instants.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub enum Rounding {
    #[default]
    Nearest,
    Up,
    None,
}

/// The twilight convention for the Moonsighting Committee preset.
#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
#[repr(i32)]
pub enum Shafaq {
    #[default]
    General,
    Ahmer,
    Abyad,
}

/// Height above the eastern and western horizons, in meters.
#[derive(Debug, Default, Clone, Copy, PartialEq)]
pub struct HorizonElevation {
    pub sunrise_meters: f64,
    pub sunset_meters: f64,
}

impl HorizonElevation {
    pub const fn uniform(meters: f64) -> Self {
        Self {
            sunrise_meters: meters,
            sunset_meters: meters,
        }
    }
}

/// Editable angles in degrees and adjustments in minutes.
#[derive(Debug, Default, Clone, Copy, PartialEq)]
pub struct CalculationParameters {
    pub method: Option<Method>,
    pub fajr_angle: f64,
    pub isha_angle: f64,
    pub isha_interval: f64,
    pub maghrib_angle: f64,
    pub madhab: Madhab,
    pub high_latitude_rule: HighLatitudeRule,
    pub rounding: Rounding,
    pub shafaq: Shafaq,
    pub polar_circle_resolution: PolarCircleResolution,
    pub elevation_from_horizon: HorizonElevation,
    pub fajr_minutes: f64,
    pub sunrise_minutes: f64,
    pub dhuhr_minutes: f64,
    pub asr_minutes: f64,
    pub maghrib_minutes: f64,
    pub isha_minutes: f64,
    method_minutes: [f64; 6],
}

impl CalculationParameters {
    /// Creates custom settings using the specified Fajr and Isha angles.
    pub fn new(fajr_angle: f64, isha_angle: f64) -> Self {
        Self {
            fajr_angle,
            isha_angle,
            ..Self::default()
        }
    }

    /// Returns the fractions of the night used to limit Fajr and Isha.
    pub fn night_portions(&self) -> (f64, f64) {
        match self.high_latitude_rule {
            HighLatitudeRule::MiddleOfTheNight => (0.5, 0.5),
            HighLatitudeRule::SeventhOfTheNight => (1.0 / 7.0, 1.0 / 7.0),
            HighLatitudeRule::TwilightAngle => (self.fajr_angle / 60.0, self.isha_angle / 60.0),
        }
    }

    /// Creates editable settings using the named preset.
    pub fn for_method(method: Method) -> Self {
        let mut preset = SolarSettings::default();
        // Method discriminants follow the shared C preset IDs. The solver fills one settings value.
        let found = unsafe { qsa_engine_preset(method as i32, &mut preset) };
        assert_eq!(found, 1, "unknown native calculation preset");
        Self {
            method: Some(method),
            fajr_angle: preset.fajr_angle,
            isha_angle: preset.isha_angle,
            isha_interval: preset.isha_interval,
            maghrib_angle: preset.maghrib_angle,
            rounding: match preset.rounding {
                0 => Rounding::Nearest,
                1 => Rounding::Up,
                2 => Rounding::None,
                _ => unreachable!("unknown preset rounding"),
            },
            method_minutes: preset.adjustments,
            ..Self::default()
        }
    }

    pub fn with_madhab(mut self, madhab: Madhab) -> Self {
        self.madhab = madhab;
        self
    }

    pub fn with_high_latitude_rule(mut self, rule: HighLatitudeRule) -> Self {
        self.high_latitude_rule = rule;
        self
    }
}

// Matches QsaSolarSettings in engine/include/qsa_solar.h.
#[derive(Default)]
#[repr(C)]
struct SolarSettings {
    fajr_angle: f64,
    isha_angle: f64,
    maghrib_angle: f64,
    isha_interval: f64,
    adjustments: [f64; 6],
    custom_adjustments: [f64; 6],
    sunrise_elevation: f64,
    sunset_elevation: f64,
    shadow: i32,
    high_latitude: i32,
    polar: i32,
    rounding: i32,
    seasonal: i32,
    shafaq: i32,
}

unsafe extern "C" {
    fn qsa_engine_preset(method: i32, out: *mut SolarSettings) -> i32;
    fn qsa_engine_markers(
        epoch_day: i32,
        latitude: f64,
        longitude: f64,
        sunrise_elevation: f64,
        sunset_elevation: f64,
        times: *mut i64,
    ) -> i32;
    fn qsa_engine_bearing(latitude: f64, longitude: f64) -> f64;
    fn qsa_engine_calculate(
        epoch_day: i32,
        solstice_day: i32,
        latitude: f64,
        longitude: f64,
        settings: SolarSettings,
        times: *mut i64,
    ) -> i32;
}

pub(crate) fn calculate(
    date: NaiveDate,
    latitude: f64,
    longitude: f64,
    parameters: &CalculationParameters,
) -> Option<DailyPrayerTimes> {
    let midnight = date.and_hms_opt(0, 0, 0)?.and_utc();
    let (month, day) = if latitude >= 0.0 { (12, 21) } else { (6, 21) };
    let mut solstice = NaiveDate::from_ymd_opt(date.year(), month, day)?;
    if solstice > date {
        solstice = NaiveDate::from_ymd_opt(date.year() - 1, month, day)?;
    }
    let custom_adjustments = [
        parameters.fajr_minutes,
        parameters.sunrise_minutes,
        parameters.dhuhr_minutes,
        parameters.asr_minutes,
        parameters.maghrib_minutes,
        parameters.isha_minutes,
    ];
    let settings = SolarSettings {
        fajr_angle: parameters.fajr_angle,
        isha_angle: parameters.isha_angle,
        maghrib_angle: parameters.maghrib_angle,
        isha_interval: parameters.isha_interval,
        adjustments: parameters.method_minutes,
        custom_adjustments,
        sunrise_elevation: parameters.elevation_from_horizon.sunrise_meters,
        sunset_elevation: parameters.elevation_from_horizon.sunset_meters,
        shadow: if parameters.madhab == Madhab::Hanafi {
            2
        } else {
            1
        },
        high_latitude: parameters.high_latitude_rule as i32,
        polar: parameters.polar_circle_resolution as i32,
        rounding: parameters.rounding as i32,
        seasonal: i32::from(parameters.method == Some(Method::MoonsightingCommittee)),
        shafaq: parameters.shafaq as i32,
    };
    let mut times = [0; 6];
    // The native solver writes at most six signed 64-bit offsets to this array.
    let status = unsafe {
        qsa_engine_calculate(
            day_number(date),
            day_number(solstice),
            latitude,
            longitude,
            settings,
            times.as_mut_ptr(),
        )
    };
    if status != 1 {
        return None;
    }

    let instant = |index: usize| midnight.checked_add_signed(Duration::try_seconds(times[index])?);
    Some(DailyPrayerTimes {
        fajr: instant(0)?,
        sunrise: instant(1)?,
        dhuhr: instant(2)?,
        asr: instant(3)?,
        maghrib: instant(4)?,
        isha: instant(5)?,
    })
}

fn day_number(date: NaiveDate) -> i32 {
    date.num_days_from_ce() - 719_163
}

pub(crate) fn markers(
    date: NaiveDate,
    latitude: f64,
    longitude: f64,
    elevation: HorizonElevation,
) -> Option<SolarMarkers> {
    let midnight = date.and_hms_opt(0, 0, 0)?.and_utc();
    let mut times = [0; 3];
    // The native solver writes at most three signed 64-bit offsets to this array.
    let status = unsafe {
        qsa_engine_markers(
            day_number(date),
            latitude,
            longitude,
            elevation.sunrise_meters,
            elevation.sunset_meters,
            times.as_mut_ptr(),
        )
    };
    (status == 1).then(|| SolarMarkers {
        sunrise: midnight + Duration::seconds(times[0]),
        solar_noon: midnight + Duration::seconds(times[1]),
        sunset: midnight + Duration::seconds(times[2]),
    })
}

pub(crate) fn bearing(latitude: f64, longitude: f64) -> f64 {
    // The calculation takes only validated scalar coordinates.
    unsafe { qsa_engine_bearing(latitude, longitude) }
}
