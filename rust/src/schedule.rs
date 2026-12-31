use crate::{validate_coordinates, DailyPrayerTimes, PrayerTimeError};
use chrono::{DateTime, Utc};

/// The five daily prayers in timetable order.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PrayerName {
    Fajr,
    Dhuhr,
    Asr,
    Maghrib,
    Isha,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PrayerEvent {
    pub prayer: PrayerName,
    pub time: DateTime<Utc>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NightPrayerTimes {
    pub middle_of_the_night: DateTime<Utc>,
    pub last_third_of_the_night: DateTime<Utc>,
}

impl DailyPrayerTimes {
    /// Returns the absolute instant for one of the five daily prayers.
    pub fn time_for_prayer(&self, prayer: PrayerName) -> DateTime<Utc> {
        match prayer {
            PrayerName::Fajr => self.fajr,
            PrayerName::Dhuhr => self.dhuhr,
            PrayerName::Asr => self.asr,
            PrayerName::Maghrib => self.maghrib,
            PrayerName::Isha => self.isha,
        }
    }

    /// The most recent prayer in this timetable, including an exact match.
    pub fn current_prayer(&self, at: DateTime<Utc>) -> Option<PrayerEvent> {
        self.events()
            .into_iter()
            .rev()
            .find(|event| event.time <= at)
    }

    /// The next prayer in this timetable, strictly after the instant.
    pub fn next_prayer(&self, at: DateTime<Utc>) -> Option<PrayerEvent> {
        self.events().into_iter().find(|event| event.time > at)
    }

    fn events(&self) -> [PrayerEvent; 5] {
        [
            (PrayerName::Fajr, self.fajr),
            (PrayerName::Dhuhr, self.dhuhr),
            (PrayerName::Asr, self.asr),
            (PrayerName::Maghrib, self.maghrib),
            (PrayerName::Isha, self.isha),
        ]
        .map(|(prayer, time)| PrayerEvent { prayer, time })
    }
}

/// The initial Qibla bearing in degrees clockwise from true north.
pub fn qibla_direction(latitude: f64, longitude: f64) -> Result<f64, PrayerTimeError> {
    validate_coordinates(latitude, longitude)?;
    Ok(crate::calculation::bearing(latitude, longitude))
}

/// Divide the night from the current day's Maghrib to the following day's Fajr.
pub fn sunnah_times(
    today: &DailyPrayerTimes,
    following_day: &DailyPrayerTimes,
) -> Result<NightPrayerTimes, PrayerTimeError> {
    let night = following_day.fajr - today.maghrib;
    if night <= chrono::Duration::zero() {
        return Err(PrayerTimeError::Unavailable);
    }
    Ok(NightPrayerTimes {
        middle_of_the_night: today.maghrib + night / 2,
        last_third_of_the_night: today.maghrib + night * 2 / 3,
    })
}
