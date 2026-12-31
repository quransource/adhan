//! Stable C ABI for the QuranSource prayer calculations.
#![deny(unsafe_op_in_unsafe_fn)]

mod types;

use chrono::{DateTime, Datelike, NaiveDate, Utc};
use core::ffi::{c_char, CStr};
use quransource_adhan as core_adhan;
use std::panic::{catch_unwind, AssertUnwindSafe};
use types::*;

const OK: i32 = 0;
const INVALID_ARGUMENT: i32 = 1;
const INVALID_COORDINATES: i32 = 2;
const INVALID_DATE: i32 = 3;
const INVALID_TIME_ZONE: i32 = 4;
const UNAVAILABLE: i32 = 5;
const BUFFER_TOO_SMALL: i32 = 6;
const NO_PRAYER: i32 = 7;
const INTERNAL_ERROR: i32 = 8;

#[no_mangle]
pub extern "C" fn qsa_abi_version() -> u32 {
    1
}

#[no_mangle]
pub extern "C" fn qsa_status_message(status: i32) -> *const c_char {
    match status {
        OK => c"success",
        INVALID_ARGUMENT => c"invalid argument",
        INVALID_COORDINATES => c"latitude or longitude is out of range",
        INVALID_DATE => c"invalid date or instant",
        INVALID_TIME_ZONE => c"invalid IANA time zone",
        UNAVAILABLE => c"prayer times unavailable",
        BUFFER_TOO_SMALL => c"calendar output buffer too small",
        NO_PRAYER => c"no matching prayer",
        _ => c"internal error",
    }
    .as_ptr()
}

fn status(error: core_adhan::PrayerTimeError) -> i32 {
    use core_adhan::PrayerTimeError::*;
    match error {
        InvalidCoordinates => INVALID_COORDINATES,
        InvalidDate => INVALID_DATE,
        InvalidTimeZone => INVALID_TIME_ZONE,
        Unavailable => UNAVAILABLE,
    }
}

fn boundary(call: impl FnOnce() -> Result<(), i32>) -> i32 {
    match catch_unwind(AssertUnwindSafe(call)) {
        Ok(Ok(())) => OK,
        Ok(Err(error)) => error,
        Err(_) => INTERNAL_ERROR,
    }
}

/// # Safety
/// The output points to writable, aligned storage of type T.
unsafe fn output<T>(out: *mut T, call: impl FnOnce() -> Result<T, i32>) -> i32 {
    boundary(|| {
        if out.is_null() {
            return Err(INVALID_ARGUMENT);
        }
        let value = call()?;
        unsafe { out.write(value) };
        Ok(())
    })
}

/// # Safety
/// The pointer, if nonnull, is a readable NUL-terminated string for the call.
unsafe fn text<'a>(value: *const c_char) -> Result<&'a str, i32> {
    if value.is_null() {
        return Err(INVALID_ARGUMENT);
    }
    unsafe { CStr::from_ptr(value) }
        .to_str()
        .map_err(|_| INVALID_ARGUMENT)
}

fn instant(milliseconds: i64) -> Result<DateTime<Utc>, i32> {
    DateTime::from_timestamp_millis(milliseconds).ok_or(INVALID_DATE)
}

/// # Safety
/// Follow the string and output pointer requirements of quransource_adhan.h.
#[no_mangle]
pub unsafe extern "C" fn qsa_prayer_times(
    location: Location,
    date: *const c_char,
    out: *mut Timetable,
) -> i32 {
    unsafe {
        output(out, || {
            let (method, madhab) = location.preset()?;
            core_adhan::prayer_times(
                location.latitude,
                location.longitude,
                text(date)?,
                text(location.time_zone)?,
                method,
                madhab,
            )
            .map(Into::into)
            .map_err(status)
        })
    }
}

/// # Safety
/// Follow the string and output pointer requirements of quransource_adhan.h.
#[no_mangle]
pub unsafe extern "C" fn qsa_prayer_times_at(
    location: Location,
    at: i64,
    out: *mut DatedTimetable,
) -> i32 {
    unsafe {
        output(out, || {
            let (method, madhab) = location.preset()?;
            core_adhan::prayer_times_at(
                instant(at)?,
                location.latitude,
                location.longitude,
                text(location.time_zone)?,
                method,
                madhab,
            )
            .map(Into::into)
            .map_err(status)
        })
    }
}

/// # Safety
/// Follow the string and output pointer requirements of quransource_adhan.h.
#[no_mangle]
pub unsafe extern "C" fn qsa_solar_markers(
    location: Location,
    date: *const c_char,
    out: *mut SolarTimes,
) -> i32 {
    unsafe {
        output(out, || {
            core_adhan::solar_markers(
                location.latitude,
                location.longitude,
                text(date)?,
                text(location.time_zone)?,
            )
            .map(Into::into)
            .map_err(status)
        })
    }
}

/// # Safety
/// Follow the string and output pointer requirements of quransource_adhan.h.
#[no_mangle]
pub unsafe extern "C" fn qsa_prayer_observances(
    location: Location,
    date: *const c_char,
    after: u32,
    before: u32,
    out: *mut Observances,
) -> i32 {
    unsafe {
        output(out, || {
            let (method, madhab) = location.preset()?;
            let options = core_adhan::PrayerObservanceOptions {
                minutes_after_sunrise: after,
                minutes_before_solar_noon: before,
            };
            core_adhan::prayer_observances(
                location.latitude,
                location.longitude,
                text(date)?,
                text(location.time_zone)?,
                method,
                madhab,
                options,
            )
            .map(Into::into)
            .map_err(status)
        })
    }
}

/// # Safety
/// The output must be a writable, aligned double.
#[no_mangle]
pub unsafe extern "C" fn qsa_qibla_direction(latitude: f64, longitude: f64, out: *mut f64) -> i32 {
    unsafe {
        output(out, || {
            core_adhan::qibla_direction(latitude, longitude).map_err(status)
        })
    }
}

/// # Safety
/// Timetable pointers must be readable and the output must be writable and aligned.
#[no_mangle]
pub unsafe extern "C" fn qsa_sunnah_times(
    today: *const Timetable,
    following: *const Timetable,
    out: *mut NightTimes,
) -> i32 {
    unsafe {
        output(out, || {
            let today = today.as_ref().ok_or(INVALID_ARGUMENT)?.to_core()?;
            let following = following.as_ref().ok_or(INVALID_ARGUMENT)?.to_core()?;
            core_adhan::sunnah_times(&today, &following)
                .map(Into::into)
                .map_err(status)
        })
    }
}

/// # Safety
/// The timetable pointer must be readable and the output must be writable and aligned.
#[no_mangle]
pub unsafe extern "C" fn qsa_prayer_lookup(
    times: *const Timetable,
    at: i64,
    direction: i32,
    out: *mut PrayerEvent,
) -> i32 {
    unsafe {
        output(out, || {
            let times = times.as_ref().ok_or(INVALID_ARGUMENT)?.to_core()?;
            let at = instant(at)?;
            let event = match direction {
                0 => times.current_prayer(at),
                1 => times.next_prayer(at),
                _ => return Err(INVALID_ARGUMENT),
            };
            event.ok_or(NO_PRAYER).map(Into::into)
        })
    }
}

/// # Safety
/// Follow the string, buffer and output requirements of quransource_adhan.h.
#[no_mangle]
pub unsafe extern "C" fn qsa_prayer_calendar(
    location: Location,
    first: *const c_char,
    last: *const c_char,
    out: *mut DatedTimetable,
    capacity: usize,
    required: *mut usize,
) -> i32 {
    boundary(|| {
        if required.is_null() || (out.is_null() && capacity != 0) {
            return Err(INVALID_ARGUMENT);
        }
        let first = unsafe { text(first)? };
        let last = unsafe { text(last)? };
        let parse = |value: &str| {
            NaiveDate::parse_from_str(value, "%Y-%m-%d")
                .ok()
                .filter(|day| (100..=9999).contains(&day.year()) && day.to_string() == value)
                .ok_or(INVALID_DATE)
        };
        let range = parse(last)? - parse(first)?;
        if range.num_days() < 0 {
            return Err(INVALID_DATE);
        }
        let count = (range.num_days() + 1) as usize;
        if out.is_null() || capacity < count {
            unsafe { required.write(count) };
            return if out.is_null() {
                Ok(())
            } else {
                Err(BUFFER_TOO_SMALL)
            };
        }
        let (method, madhab) = location.preset()?;
        let entries = core_adhan::prayer_calendar(
            location.latitude,
            location.longitude,
            first,
            last,
            unsafe { text(location.time_zone)? },
            method,
            madhab,
        )
        .map_err(status)?;
        for (index, entry) in entries.into_iter().enumerate() {
            unsafe { out.add(index).write(entry.into()) };
        }
        unsafe { required.write(count) };
        Ok(())
    })
}
