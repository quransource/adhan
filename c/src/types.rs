use super::{instant, INVALID_ARGUMENT};
use chrono::{DateTime, Datelike, Utc};
use core::ffi::c_char;
use quransource_adhan as adhan;

#[repr(C)]
pub struct Location {
    pub latitude: f64,
    pub longitude: f64,
    pub time_zone: *const c_char,
    pub method: i32,
    pub madhab: i32,
}

impl Location {
    pub(super) fn preset(&self) -> Result<(adhan::Method, adhan::Madhab), i32> {
        use adhan::Method::*;
        let method = match self.method {
            0 => MuslimWorldLeague,
            1 => Egyptian,
            2 => Karachi,
            3 => UmmAlQura,
            4 => Dubai,
            5 => MoonsightingCommittee,
            6 => NorthAmerica,
            7 => Kuwait,
            8 => Qatar,
            9 => Singapore,
            10 => Tehran,
            11 => Turkey,
            _ => return Err(INVALID_ARGUMENT),
        };
        let madhab = match self.madhab {
            0 => adhan::Madhab::Shafi,
            1 => adhan::Madhab::Hanafi,
            _ => return Err(INVALID_ARGUMENT),
        };
        Ok((method, madhab))
    }
}

#[repr(C)]
pub struct Timetable {
    pub fajr: i64,
    pub sunrise: i64,
    pub dhuhr: i64,
    pub asr: i64,
    pub maghrib: i64,
    pub isha: i64,
}

impl From<adhan::DailyPrayerTimes> for Timetable {
    fn from(value: adhan::DailyPrayerTimes) -> Self {
        Self {
            fajr: value.fajr.timestamp_millis(),
            sunrise: value.sunrise.timestamp_millis(),
            dhuhr: value.dhuhr.timestamp_millis(),
            asr: value.asr.timestamp_millis(),
            maghrib: value.maghrib.timestamp_millis(),
            isha: value.isha.timestamp_millis(),
        }
    }
}

impl Timetable {
    pub(super) fn to_core(&self) -> Result<adhan::DailyPrayerTimes, i32> {
        if ![
            self.fajr,
            self.sunrise,
            self.dhuhr,
            self.asr,
            self.maghrib,
            self.isha,
        ]
        .windows(2)
        .all(|pair| pair[0] < pair[1])
        {
            return Err(INVALID_ARGUMENT);
        }
        Ok(adhan::DailyPrayerTimes {
            fajr: instant(self.fajr)?,
            sunrise: instant(self.sunrise)?,
            dhuhr: instant(self.dhuhr)?,
            asr: instant(self.asr)?,
            maghrib: instant(self.maghrib)?,
            isha: instant(self.isha)?,
        })
    }
}

#[repr(C)]
pub struct CivilDate {
    pub year: i32,
    pub month: u32,
    pub day: u32,
}

#[repr(C)]
pub struct DatedTimetable {
    pub date: CivilDate,
    pub times: Timetable,
}

impl From<adhan::DatedPrayerTimes> for DatedTimetable {
    fn from(value: adhan::DatedPrayerTimes) -> Self {
        Self {
            date: CivilDate {
                year: value.date.year(),
                month: value.date.month(),
                day: value.date.day(),
            },
            times: value.times.into(),
        }
    }
}

#[repr(C)]
pub struct SolarTimes {
    pub sunrise: i64,
    pub solar_noon: i64,
    pub sunset: i64,
}

impl From<adhan::SolarMarkers> for SolarTimes {
    fn from(value: adhan::SolarMarkers) -> Self {
        Self {
            sunrise: value.sunrise.timestamp_millis(),
            solar_noon: value.solar_noon.timestamp_millis(),
            sunset: value.sunset.timestamp_millis(),
        }
    }
}

#[repr(C)]
pub struct Window {
    pub start: i64,
    pub end: i64,
    pub available: u32,
}

impl From<Option<adhan::PrayerWindow>> for Window {
    fn from(value: Option<adhan::PrayerWindow>) -> Self {
        match value {
            Some(window) => Self {
                start: window.start.timestamp_millis(),
                end: window.end.timestamp_millis(),
                available: 1,
            },
            None => Self {
                start: 0,
                end: 0,
                available: 0,
            },
        }
    }
}

#[repr(C)]
pub struct NightTimes {
    pub middle_of_the_night: i64,
    pub last_third_of_the_night: i64,
}

impl From<adhan::NightPrayerTimes> for NightTimes {
    fn from(value: adhan::NightPrayerTimes) -> Self {
        Self {
            middle_of_the_night: value.middle_of_the_night.timestamp_millis(),
            last_third_of_the_night: value.last_third_of_the_night.timestamp_millis(),
        }
    }
}

#[repr(C)]
pub struct PrayerEvent {
    pub time: i64,
    pub prayer: i32,
}

impl From<adhan::PrayerEvent> for PrayerEvent {
    fn from(value: adhan::PrayerEvent) -> Self {
        use adhan::PrayerName::*;
        let prayer = match value.prayer {
            Fajr => 0,
            Dhuhr => 1,
            Asr => 2,
            Maghrib => 3,
            Isha => 4,
        };
        Self {
            time: value.time.timestamp_millis(),
            prayer,
        }
    }
}

#[repr(C)]
pub struct Observances {
    pub solar: SolarTimes,
    pub duha: Window,
    pub awwabin_after_maghrib: Window,
    pub tahajjud: Window,
    pub preferred_tahajjud: Window,
    pub middle_of_the_night: i64,
    pub last_third_of_the_night: i64,
    pub following_fajr: i64,
}

impl From<adhan::PrayerObservances> for Observances {
    fn from(value: adhan::PrayerObservances) -> Self {
        Self {
            solar: value.solar.into(),
            duha: value.duha.into(),
            awwabin_after_maghrib: value.awwabin_after_maghrib.into(),
            tahajjud: value.tahajjud.into(),
            preferred_tahajjud: value.preferred_tahajjud.into(),
            middle_of_the_night: millis(value.middle_of_the_night),
            last_third_of_the_night: millis(value.last_third_of_the_night),
            following_fajr: millis(value.following_fajr),
        }
    }
}

fn millis(value: DateTime<Utc>) -> i64 {
    value.timestamp_millis()
}
