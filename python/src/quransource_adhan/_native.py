"""C ABI declarations. Field order matches quransource_adhan.h."""

import ctypes as c
import sys
from pathlib import Path

i64 = c.c_int64
i32 = c.c_int32
u32 = c.c_uint32
usize = c.c_size_t
text = c.c_char_p
pointer = c.POINTER


class Location(c.Structure):
    _fields_ = [("latitude", c.c_double), ("longitude", c.c_double), ("time_zone", text),
                ("method", i32), ("madhab", i32)]


class Table(c.Structure):
    _fields_ = [(name, i64) for name in ("fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha")]


class Date(c.Structure):
    _fields_ = [("year", i32), ("month", u32), ("day", u32)]


class Dated(c.Structure):
    _fields_ = [("date", Date), ("times", Table)]


class Solar(c.Structure):
    _fields_ = [("sunrise", i64), ("solar_noon", i64), ("sunset", i64)]


class Window(c.Structure):
    _fields_ = [("start", i64), ("end", i64), ("available", u32)]


class Night(c.Structure):
    _fields_ = [("middle_of_the_night", i64), ("last_third_of_the_night", i64)]


class Observances(c.Structure):
    _fields_ = [("solar", Solar), ("duha", Window), ("awwabin_after_maghrib", Window),
                ("tahajjud", Window), ("preferred_tahajjud", Window),
                ("middle_of_the_night", i64), ("last_third_of_the_night", i64), ("following_fajr", i64)]


class Event(c.Structure):
    _fields_ = [("time", i64), ("prayer", i32)]


if sys.platform == "win32":
    filename = "quransource_adhan_native.dll"
else:
    suffix = "dylib" if sys.platform == "darwin" else "so"
    filename = f"libquransource_adhan_native.{suffix}"

try:
    library = c.CDLL(str(Path(__file__).with_name(filename)))
except OSError as error:
    raise ImportError("The QuranSource Adhan native library could not be loaded") from error


def bind(name: str, result, *arguments):
    function = getattr(library, "qsa_" + name)
    function.argtypes = list(arguments)
    function.restype = result
    return function


if bind("abi_version", u32)() != 1:
    raise ImportError("Incompatible QuranSource Adhan native ABI")

status_message = bind("status_message", text, i32)
prayer_times = bind("prayer_times", i32, Location, text, pointer(Table))
prayer_times_at = bind("prayer_times_at", i32, Location, i64, pointer(Dated))
solar_markers = bind("solar_markers", i32, Location, text, pointer(Solar))
prayer_observances = bind("prayer_observances", i32, Location, text, u32, u32, pointer(Observances))
qibla_direction = bind("qibla_direction", i32, c.c_double, c.c_double, pointer(c.c_double))
sunnah_times = bind("sunnah_times", i32, pointer(Table), pointer(Table), pointer(Night))
prayer_lookup = bind("prayer_lookup", i32, pointer(Table), i64, i32, pointer(Event))
prayer_calendar = bind("prayer_calendar", i32, Location, text, text, pointer(Dated), usize, pointer(usize))


class Observer(c.Structure):
    _fields_ = [("latitude", c.c_double), ("longitude", c.c_double), ("elevation_meters", c.c_double)]


class SkyEvent(c.Structure):
    _fields_ = [("time", i64), ("available", u32)]


class SunTimes(c.Structure):
    _fields_ = [(name, SkyEvent) for name in (
        "astronomical_dawn", "nautical_dawn", "civil_dawn", "sunrise", "solar_noon",
        "sunset", "civil_dusk", "nautical_dusk", "astronomical_dusk")]


class MoonTimes(c.Structure):
    _fields_ = [("moonrise", SkyEvent), ("moonset", SkyEvent)]


class SkyPosition(c.Structure):
    _fields_ = [("altitude_degrees", c.c_double), ("azimuth_degrees", c.c_double)]


class MoonPhase(c.Structure):
    _fields_ = [("angle_degrees", c.c_double), ("illuminated_fraction", c.c_double)]


class MoonQuarter(c.Structure):
    _fields_ = [("time", i64), ("phase", i32)]


sun_times = bind("sun_times", i32, Observer, text, text, pointer(SunTimes))
moon_times = bind("moon_times", i32, Observer, text, text, pointer(MoonTimes))
sky_position = bind("sky_position", i32, i32, i64, Observer, pointer(SkyPosition))
moon_phase = bind("moon_phase", i32, i64, pointer(MoonPhase))
next_moon_quarter = bind("next_moon_quarter", i32, i64, pointer(MoonQuarter))


class Adjustments(c.Structure):
    _fields_ = [(name, c.c_double) for name, _ in Table._fields_]


class Parameters(c.Structure):
    _fields_ = [(name, c.c_double) for name in ("fajr_angle", "isha_angle", "maghrib_angle", "isha_interval")] + [
        ("adjustments", Adjustments), ("method_adjustments", Adjustments),
    ] + [(name, i32) for name in ("method", "madhab", "high_latitude", "polar", "rounding", "shafaq")]


parameters_for_method = bind("parameters_for_method", i32, i32, i32, pointer(Parameters))
times_with_parameters = bind("prayer_times_with_parameters", i32, Location, text, pointer(Parameters), pointer(Table))
times_at_with_parameters = bind("prayer_times_at_with_parameters", i32, Location, i64, pointer(Parameters), pointer(Dated))
calendar_with_parameters = bind("prayer_calendar_with_parameters", i32, Location, text, text, pointer(Parameters),
                                pointer(Dated), usize, pointer(usize))
observances_with_parameters = bind("prayer_observances_with_parameters", i32, Location, text, pointer(Parameters),
                                   u32, u32, pointer(Observances))


class NightPortions(c.Structure):
    _fields_ = [("fajr", c.c_double), ("isha", c.c_double)]


time_for_prayer = bind("time_for_prayer", i32, pointer(Table), i32, pointer(i64))
recommended_rule = bind("recommended_high_latitude_rule", i32, c.c_double, pointer(i32))
night_portions = bind("night_portions", i32, pointer(Parameters), pointer(NightPortions))
