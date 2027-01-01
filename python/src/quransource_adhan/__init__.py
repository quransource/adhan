"""Timezone-aware Islamic prayer calculations."""

from __future__ import annotations

from ctypes import byref, c_double, c_size_t
from dataclasses import dataclass, field, fields
from datetime import date, datetime, timedelta, timezone
from enum import IntEnum

from . import _native as _ffi

__all__ = [
    "Calculator", "CalculationError", "Status", "Method", "Madhab", "Prayer", "PrayerTimes",
    "DatedPrayerTimes", "SolarMarkers", "PrayerWindow", "PrayerObservances", "NightTimes",
    "PrayerEvent", "current_prayer", "next_prayer", "sunnah_times",
    "CalculationParameters", "HorizonElevation", "PrayerAdjustments", "HighLatitudeRule", "PolarCircleResolution", "Rounding", "Shafaq",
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


class HighLatitudeRule(IntEnum):
    MIDDLE_OF_NIGHT = 0
    SEVENTH_OF_NIGHT = 1
    TWILIGHT_ANGLE = 2

    @classmethod
    def recommended(cls, latitude: float) -> HighLatitudeRule:
        """Recommend a night fraction based on latitude in decimal degrees."""
        result = _ffi.i32()
        _check(_ffi.recommended_rule(latitude, byref(result)))
        return cls(result.value)


class PolarCircleResolution(IntEnum):
    UNRESOLVED = 0
    NEAREST_LATITUDE = 1
    NEAREST_DATE = 2


class Rounding(IntEnum):
    NEAREST = 0
    UP = 1
    NONE = 2


class Shafaq(IntEnum):
    GENERAL = 0
    AHMER = 1
    ABYAD = 2


@dataclass(slots=True)
class PrayerAdjustments:
    """Minute offsets for each timetable event."""

    fajr: float = 0
    sunrise: float = 0
    dhuhr: float = 0
    asr: float = 0
    maghrib: float = 0
    isha: float = 0

    def _native(self) -> _ffi.Adjustments:
        return _ffi.Adjustments(*(getattr(self, item.name) for item in fields(self)))


@dataclass(slots=True)
class CalculationParameters:
    """Editable twilight angles in degrees, fixed interval in minutes, and prayer rules."""

    fajr_angle: float
    isha_angle: float
    maghrib_angle: float = 0
    isha_interval: float = 0
    madhab: Madhab = Madhab.HANAFI
    high_latitude_rule: HighLatitudeRule = HighLatitudeRule.MIDDLE_OF_NIGHT
    polar_circle_resolution: PolarCircleResolution = PolarCircleResolution.UNRESOLVED
    rounding: Rounding = Rounding.NEAREST
    shafaq: Shafaq = Shafaq.GENERAL
    adjustments: PrayerAdjustments = field(default_factory=PrayerAdjustments)
    method_adjustments: PrayerAdjustments = field(default_factory=PrayerAdjustments)
    method: Method | None = None

    @classmethod
    def for_method(cls, method: Method, madhab: Madhab = Madhab.HANAFI) -> CalculationParameters:
        """Create an independent editable copy of a named preset."""
        value = _ffi.Parameters()
        _check(_ffi.parameters_for_method(method, madhab, byref(value)))
        offsets = PrayerAdjustments(*(getattr(value.method_adjustments, item.name) for item in fields(PrayerAdjustments)))
        return cls(value.fajr_angle, value.isha_angle, value.maghrib_angle, value.isha_interval,
                   madhab=madhab, rounding=Rounding(value.rounding), method_adjustments=offsets, method=method)

    def night_portions(self) -> tuple[float, float]:
        """Return the Fajr and Isha fractions of the night, in order."""
        result = _ffi.NightPortions()
        _check(_ffi.night_portions(byref(self._native()), byref(result)))
        return result.fajr, result.isha

    def _native(self) -> _ffi.Parameters:
        return _ffi.Parameters(
            self.fajr_angle, self.isha_angle, self.maghrib_angle, self.isha_interval,
            self.adjustments._native(), self.method_adjustments._native(),
            -1 if self.method is None else self.method, self.madhab, self.high_latitude_rule,
            self.polar_circle_resolution, self.rounding, self.shafaq,
        )


class Prayer(IntEnum):
    FAJR = 0
    DHUHR = 1
    ASR = 2
    MAGHRIB = 3
    ISHA = 4
    SUNRISE = 5


@dataclass(frozen=True, slots=True)
class PrayerTimes:
    fajr: datetime
    sunrise: datetime
    dhuhr: datetime
    asr: datetime
    maghrib: datetime
    isha: datetime


    def time_for_prayer(self, prayer: Prayer) -> datetime:
        """Return a named daily prayer or sunrise as an aware UTC datetime."""
        result = _ffi.i64()
        _check(_ffi.time_for_prayer(byref(_raw(self)), prayer, byref(result)))
        return _instant(result.value)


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
class HorizonElevation:
    """Height above the eastern and western horizons, in meters."""

    sunrise_meters: float = 0
    sunset_meters: float = 0

    @classmethod
    def uniform(cls, meters: float) -> HorizonElevation:
        return cls(meters, meters)


@dataclass(frozen=True, slots=True)
class Calculator:
    """Calculate schedules at a location using a preset or editable parameters."""

    latitude: float
    longitude: float
    time_zone: str
    method: Method = Method.MUSLIM_WORLD_LEAGUE
    madhab: Madhab = Madhab.HANAFI
    parameters: CalculationParameters | None = field(default=None, kw_only=True)
    elevation_from_horizon: HorizonElevation = field(default_factory=HorizonElevation, kw_only=True)

    def _location(self) -> _ffi.Location:
        return _ffi.Location(self.latitude, self.longitude, _text(self.time_zone),
                             Method(self.method), Madhab(self.madhab))

    def _elevation(self) -> _ffi.Elevation:
        return _ffi.Elevation(self.elevation_from_horizon.sunrise_meters, self.elevation_from_horizon.sunset_meters)

    def prayer_times(self, day: date | str) -> PrayerTimes:
        """Calculate the timetable for the location's local date."""
        result = _ffi.Table()
        location, key = self._location(), _text(day)
        parameters = None if self.parameters is None else byref(self.parameters._native())
        _check(_ffi.times_with_elevation(location, key, parameters, self._elevation(), byref(result)))
        return _table(result)

    def prayer_times_at(self, instant: datetime) -> DatedPrayerTimes:
        """Calculate the location's timetable for a timezone-aware instant."""
        result = _ffi.Dated()
        location, at = self._location(), _milliseconds(instant)
        parameters = None if self.parameters is None else byref(self.parameters._native())
        _check(_ffi.times_at_with_elevation(location, at, parameters, self._elevation(), byref(result)))
        return _dated(result)

    def prayer_calendar(self, first: date | str, last: date | str) -> list[DatedPrayerTimes]:
        """Calculate each local date in the inclusive range."""
        location, start, end = self._location(), _text(first), _text(last)
        count = c_size_t()
        parameters = None if self.parameters is None else byref(self.parameters._native())
        elevation = self._elevation()
        _check(_ffi.calendar_with_elevation(location, start, end, parameters, elevation, None, 0, byref(count)))
        results = (_ffi.Dated * count.value)()
        _check(_ffi.calendar_with_elevation(location, start, end, parameters, elevation,
                                            results, len(results), byref(count)))
        return [_dated(value) for value in results]

    def solar_markers(self, day: date | str) -> SolarMarkers:
        """Calculate sunrise, solar noon, and sunset without prayer offsets."""
        result = _ffi.Solar()
        _check(_ffi.markers_with_elevation(self._location(), _text(day), self._elevation(), byref(result)))
        return _solar(result)

    def prayer_observances(self, day: date | str, *, minutes_after_sunrise: int = 20,
                           minutes_before_solar_noon: int = 10) -> PrayerObservances:
        """Calculate voluntary prayer windows for the day and following night."""
        result = _ffi.Observances()
        location, key = self._location(), _text(day)
        after, before = _minutes(minutes_after_sunrise), _minutes(minutes_before_solar_noon)
        parameters = None if self.parameters is None else byref(self.parameters._native())
        _check(_ffi.observances_with_elevation(location, key, parameters, self._elevation(), after, before, byref(result)))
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
    """Return the most recent prayer at or before the instant, excluding sunrise."""
    return _lookup(times, instant, 0)


def next_prayer(times: PrayerTimes, instant: datetime) -> PrayerEvent | None:
    """Return the first prayer strictly after the instant, excluding sunrise."""
    return _lookup(times, instant, 1)


def sunnah_times(today: PrayerTimes, following: PrayerTimes) -> NightTimes:
    """Divide the night from today’s Maghrib to the following Fajr."""
    result = _ffi.Night()
    _check(_ffi.sunnah_times(byref(_raw(today)), byref(_raw(following)), byref(result)))
    return NightTimes(_instant(result.middle_of_the_night), _instant(result.last_third_of_the_night))
