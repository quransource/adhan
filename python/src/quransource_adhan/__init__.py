"""Timezone-aware Islamic prayer calculations."""

from __future__ import annotations

from ctypes import byref, c_double, c_size_t
from dataclasses import dataclass, fields
from datetime import date, datetime, timedelta, timezone
from enum import IntEnum

from . import _native as _ffi

__all__ = [
    "Calculator", "CalculationError", "Status", "Method", "Madhab", "Prayer", "PrayerTimes",
    "DatedPrayerTimes", "SolarMarkers", "PrayerWindow", "PrayerObservances", "NightTimes",
    "PrayerEvent", "current_prayer", "next_prayer", "sunnah_times",
]

_EPOCH = datetime(1970, 1, 1, tzinfo=timezone.utc)


class Status(IntEnum):
    INVALID_ARGUMENT = 1
    INVALID_COORDINATES = 2
    INVALID_DATE = 3
    INVALID_TIME_ZONE = 4
    UNAVAILABLE = 5
    BUFFER_TOO_SMALL = 6
    NO_PRAYER = 7
    INTERNAL_ERROR = 8


class CalculationError(ValueError):
    def __init__(self, status: Status):
        self.status = status
        super().__init__(_ffi.status_message(status).decode("utf-8"))


class Method(IntEnum):
    MUSLIM_WORLD_LEAGUE = 0
    EGYPTIAN = 1
    KARACHI = 2
    UMM_AL_QURA = 3
    DUBAI = 4
    MOONSIGHTING_COMMITTEE = 5
    NORTH_AMERICA = 6
    KUWAIT = 7
    QATAR = 8
    SINGAPORE = 9
    TEHRAN = 10
    TURKEY = 11


class Madhab(IntEnum):
    SHAFI = 0
    HANAFI = 1


class Prayer(IntEnum):
    FAJR = 0
    DHUHR = 1
    ASR = 2
    MAGHRIB = 3
    ISHA = 4


@dataclass(frozen=True, slots=True)
class PrayerTimes:
    fajr: datetime
    sunrise: datetime
    dhuhr: datetime
    asr: datetime
    maghrib: datetime
    isha: datetime


@dataclass(frozen=True, slots=True)
class DatedPrayerTimes:
    date: date
    times: PrayerTimes


@dataclass(frozen=True, slots=True)
class SolarMarkers:
    sunrise: datetime
    solar_noon: datetime
    sunset: datetime


@dataclass(frozen=True, slots=True)
class PrayerWindow:
    start: datetime
    end: datetime


@dataclass(frozen=True, slots=True)
class PrayerObservances:
    solar: SolarMarkers
    duha: PrayerWindow | None
    awwabin_after_maghrib: PrayerWindow | None
    tahajjud: PrayerWindow | None
    preferred_tahajjud: PrayerWindow | None
    middle_of_the_night: datetime
    last_third_of_the_night: datetime
    following_fajr: datetime

    @property
    def ishraq(self) -> datetime | None:
        return self.duha.start if self.duha else None

    @property
    def witr(self) -> PrayerWindow | None:
        return self.tahajjud


@dataclass(frozen=True, slots=True)
class PrayerEvent:
    prayer: Prayer
    time: datetime


@dataclass(frozen=True, slots=True)
class NightTimes:
    middle_of_the_night: datetime
    last_third_of_the_night: datetime


def _check(status: int) -> None:
    if status:
        raise CalculationError(Status(status))


def _text(value: str | date) -> bytes:
    if not isinstance(value, str):
        value = value.isoformat()
    if "\0" in value:
        raise CalculationError(Status.INVALID_ARGUMENT)
    return value.encode("utf-8")


def _minutes(value: int) -> int:
    if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= 2**32 - 1:
        raise CalculationError(Status.INVALID_ARGUMENT)
    return value


def _instant(value: int) -> datetime:
    return _EPOCH + timedelta(milliseconds=value)


def _milliseconds(value: datetime) -> int:
    if value.utcoffset() is None:
        raise CalculationError(Status.INVALID_DATE)
    return (value - _EPOCH) // timedelta(milliseconds=1)


def _table(value: _ffi.Table) -> PrayerTimes:
    return PrayerTimes(*(_instant(getattr(value, field.name)) for field in fields(PrayerTimes)))


def _raw(value: PrayerTimes) -> _ffi.Table:
    return _ffi.Table(*(_milliseconds(getattr(value, field.name)) for field in fields(PrayerTimes)))


def _dated(value: _ffi.Dated) -> DatedPrayerTimes:
    return DatedPrayerTimes(date(value.date.year, value.date.month, value.date.day), _table(value.times))


def _solar(value: _ffi.Solar) -> SolarMarkers:
    return SolarMarkers(_instant(value.sunrise), _instant(value.solar_noon), _instant(value.sunset))


def _window(value: _ffi.Window) -> PrayerWindow | None:
    return PrayerWindow(_instant(value.start), _instant(value.end)) if value.available else None


@dataclass(frozen=True, slots=True)
class Calculator:
    latitude: float
    longitude: float
    time_zone: str
    method: Method = Method.MUSLIM_WORLD_LEAGUE
    madhab: Madhab = Madhab.HANAFI

    def _location(self) -> _ffi.Location:
        return _ffi.Location(self.latitude, self.longitude, _text(self.time_zone),
                             Method(self.method), Madhab(self.madhab))

    def prayer_times(self, day: date | str) -> PrayerTimes:
        """Calculate the timetable for the location's local date."""
        result = _ffi.Table()
        _check(_ffi.prayer_times(self._location(), _text(day), byref(result)))
        return _table(result)

    def prayer_times_at(self, instant: datetime) -> DatedPrayerTimes:
        """Calculate the location's timetable for a timezone-aware instant."""
        result = _ffi.Dated()
        _check(_ffi.prayer_times_at(self._location(), _milliseconds(instant), byref(result)))
        return _dated(result)

    def prayer_calendar(self, first: date | str, last: date | str) -> list[DatedPrayerTimes]:
        """Calculate each local date in the inclusive range."""
        location, start, end = self._location(), _text(first), _text(last)
        count = c_size_t()
        _check(_ffi.prayer_calendar(location, start, end, None, 0, byref(count)))
        results = (_ffi.Dated * count.value)()
        _check(_ffi.prayer_calendar(location, start, end, results, len(results), byref(count)))
        return [_dated(value) for value in results]

    def solar_markers(self, day: date | str) -> SolarMarkers:
        """Calculate sunrise, solar noon, and sunset without prayer offsets."""
        result = _ffi.Solar()
        _check(_ffi.solar_markers(self._location(), _text(day), byref(result)))
        return _solar(result)

    def prayer_observances(self, day: date | str, *, minutes_after_sunrise: int = 20,
                           minutes_before_solar_noon: int = 10) -> PrayerObservances:
        """Calculate voluntary prayer windows for the day and following night."""
        result = _ffi.Observances()
        _check(_ffi.prayer_observances(self._location(), _text(day), _minutes(minutes_after_sunrise),
                                      _minutes(minutes_before_solar_noon), byref(result)))
        return PrayerObservances(
            _solar(result.solar), _window(result.duha), _window(result.awwabin_after_maghrib),
            _window(result.tahajjud), _window(result.preferred_tahajjud), _instant(result.middle_of_the_night),
            _instant(result.last_third_of_the_night), _instant(result.following_fajr),
        )

    def qibla_direction(self) -> float:
        """Return the bearing clockwise from true north in degrees."""
        result = c_double()
        _check(_ffi.qibla_direction(self.latitude, self.longitude, byref(result)))
        return result.value


def _lookup(times: PrayerTimes, instant: datetime, direction: int) -> PrayerEvent | None:
    result = _ffi.Event()
    status = _ffi.prayer_lookup(byref(_raw(times)), _milliseconds(instant), direction, byref(result))
    if status == Status.NO_PRAYER:
        return None
    _check(status)
    return PrayerEvent(Prayer(result.prayer), _instant(result.time))


def current_prayer(times: PrayerTimes, instant: datetime) -> PrayerEvent | None:
    return _lookup(times, instant, 0)


def next_prayer(times: PrayerTimes, instant: datetime) -> PrayerEvent | None:
    return _lookup(times, instant, 1)


def sunnah_times(today: PrayerTimes, following: PrayerTimes) -> NightTimes:
    result = _ffi.Night()
    _check(_ffi.sunnah_times(byref(_raw(today)), byref(_raw(following)), byref(result)))
    return NightTimes(_instant(result.middle_of_the_night), _instant(result.last_third_of_the_night))
