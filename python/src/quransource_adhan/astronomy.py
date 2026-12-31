"""Local Sun and Moon events, apparent sky positions, and lunar phases."""

from ctypes import byref
from dataclasses import dataclass, fields
from datetime import date, datetime
from enum import IntEnum

from . import _check, _instant, _milliseconds, _text
from . import _native as _ffi

__all__ = [
    "SkyObserver", "SkyBody", "SunTimes", "MoonTimes", "SkyPosition", "MoonPhase",
    "MoonQuarter", "MoonQuarterName", "sun_times", "moon_times", "sky_position",
    "moon_phase", "next_moon_quarter",
]


@dataclass(frozen=True, slots=True)
class SkyObserver:
    """Observer coordinates in decimal degrees and elevation in meters above sea level."""

    latitude: float
    longitude: float
    elevation_meters: float = 0

    def _native(self) -> _ffi.Observer:
        return _ffi.Observer(self.latitude, self.longitude, self.elevation_meters)


class SkyBody(IntEnum):
    """Bodies supported by the horizontal position calculation."""

    SUN = 0
    MOON = 1


class MoonQuarterName(IntEnum):
    """Principal lunar phases."""

    NEW_MOON = 0
    FIRST_QUARTER = 1
    FULL_MOON = 2
    LAST_QUARTER = 3


@dataclass(frozen=True, slots=True)
class SunTimes:
    """Solar events in UTC. A missing event is None."""

    astronomical_dawn: datetime | None
    nautical_dawn: datetime | None
    civil_dawn: datetime | None
    sunrise: datetime | None
    solar_noon: datetime | None
    sunset: datetime | None
    civil_dusk: datetime | None
    nautical_dusk: datetime | None
    astronomical_dusk: datetime | None


@dataclass(frozen=True, slots=True)
class MoonTimes:
    """First lunar rise and set in UTC. A missing event is None."""

    moonrise: datetime | None
    moonset: datetime | None


@dataclass(frozen=True, slots=True)
class SkyPosition:
    """Apparent altitude and azimuth clockwise from true north, in degrees."""

    altitude_degrees: float
    azimuth_degrees: float


@dataclass(frozen=True, slots=True)
class MoonPhase:
    """Geocentric phase angle in degrees and illuminated fraction from zero to one."""

    angle_degrees: float
    illuminated_fraction: float


@dataclass(frozen=True, slots=True)
class MoonQuarter:
    """A principal lunar phase and its absolute UTC instant."""

    phase: MoonQuarterName
    time: datetime


def _event(result: _ffi.SkyEvent) -> datetime | None:
    return _instant(result.time) if result.available else None


def sun_times(observer: SkyObserver, day: date | str, time_zone: str) -> SunTimes:
    """Calculate sunrise, solar transit, sunset, and twilight on a local civil date."""
    result = _ffi.SunTimes()
    _check(_ffi.sun_times(observer._native(), _text(day), _text(time_zone), byref(result)))
    return SunTimes(*(_event(getattr(result, field.name)) for field in fields(SunTimes)))


def moon_times(observer: SkyObserver, day: date | str, time_zone: str) -> MoonTimes:
    """Calculate the first lunar rise and set on a local civil date."""
    result = _ffi.MoonTimes()
    _check(_ffi.moon_times(observer._native(), _text(day), _text(time_zone), byref(result)))
    return MoonTimes(_event(result.moonrise), _event(result.moonset))


def sky_position(body: SkyBody, at: datetime, observer: SkyObserver) -> SkyPosition:
    """Calculate the apparent position of the Sun or Moon from an aware datetime."""
    result = _ffi.SkyPosition()
    _check(_ffi.sky_position(body, _milliseconds(at), observer._native(), byref(result)))
    return SkyPosition(result.altitude_degrees, result.azimuth_degrees)


def moon_phase(at: datetime) -> MoonPhase:
    """Calculate the Moon's phase angle and illuminated fraction from an aware datetime."""
    result = _ffi.MoonPhase()
    _check(_ffi.moon_phase(_milliseconds(at), byref(result)))
    return MoonPhase(result.angle_degrees, result.illuminated_fraction)


def next_moon_quarter(after: datetime) -> MoonQuarter:
    """Find the next principal lunar phase after an aware datetime."""
    result = _ffi.MoonQuarter()
    _check(_ffi.next_moon_quarter(_milliseconds(after), byref(result)))
    return MoonQuarter(MoonQuarterName(result.phase), _instant(result.time))
