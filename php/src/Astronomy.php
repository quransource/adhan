<?php

declare(strict_types=1);

namespace QuranSource\Adhan;

use DateTimeImmutable;
use DateTimeInterface;
use FFI;
use FFI\CData;

final readonly class SkyObserver
{
    public function __construct(
        public float $latitude,
        public float $longitude,
        public float $elevationMeters = 0,
    ) {}

    /** @internal */
    public function toNative(): CData
    {
        $value = Native::bindings()->new('qsa_observer');
        $value->latitude = $this->latitude;
        $value->longitude = $this->longitude;
        $value->elevation_meters = $this->elevationMeters;
        return $value;
    }
}

enum SkyBody: int
{
    case Sun = 0;
    case Moon = 1;
}

enum MoonQuarterName: int
{
    case NewMoon = 0;
    case FirstQuarter = 1;
    case FullMoon = 2;
    case LastQuarter = 3;
}

final readonly class SunTimes
{
    public function __construct(
        public ?DateTimeImmutable $astronomicalDawn,
        public ?DateTimeImmutable $nauticalDawn,
        public ?DateTimeImmutable $civilDawn,
        public ?DateTimeImmutable $sunrise,
        public ?DateTimeImmutable $solarNoon,
        public ?DateTimeImmutable $sunset,
        public ?DateTimeImmutable $civilDusk,
        public ?DateTimeImmutable $nauticalDusk,
        public ?DateTimeImmutable $astronomicalDusk,
    ) {}
}

final readonly class MoonTimes
{
    public function __construct(public ?DateTimeImmutable $moonrise, public ?DateTimeImmutable $moonset) {}
}

final readonly class SkyPosition
{
    public function __construct(public float $altitudeDegrees, public float $azimuthDegrees) {}
}

final readonly class MoonPhase
{
    public function __construct(public float $angleDegrees, public float $illuminatedFraction) {}
}

final readonly class MoonQuarter
{
    public function __construct(public MoonQuarterName $phase, public DateTimeImmutable $time) {}
}

final class Astronomy
{
    private function __construct() {}

    public static function sunTimes(SkyObserver $observer, string $date, string $timeZone): SunTimes
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_sun_times_result');
        Native::check($ffi->qsa_sun_times(
            $observer->toNative(), Native::text($date), Native::text($timeZone), FFI::addr($result),
        ));
        return new SunTimes(
            self::event($result->astronomical_dawn),
            self::event($result->nautical_dawn),
            self::event($result->civil_dawn),
            self::event($result->sunrise),
            self::event($result->solar_noon),
            self::event($result->sunset),
            self::event($result->civil_dusk),
            self::event($result->nautical_dusk),
            self::event($result->astronomical_dusk),
        );
    }

    public static function moonTimes(SkyObserver $observer, string $date, string $timeZone): MoonTimes
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_moon_times_result');
        Native::check($ffi->qsa_moon_times(
            $observer->toNative(), Native::text($date), Native::text($timeZone), FFI::addr($result),
        ));
        return new MoonTimes(self::event($result->moonrise), self::event($result->moonset));
    }

    public static function skyPosition(SkyBody $body, DateTimeInterface $at, SkyObserver $observer): SkyPosition
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_sky_position_result');
        Native::check($ffi->qsa_sky_position(
            $body->value, Native::milliseconds($at), $observer->toNative(), FFI::addr($result),
        ));
        return new SkyPosition($result->altitude_degrees, $result->azimuth_degrees);
    }

    public static function moonPhase(DateTimeInterface $at): MoonPhase
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_moon_phase_result');
        Native::check($ffi->qsa_moon_phase(Native::milliseconds($at), FFI::addr($result)));
        return new MoonPhase($result->angle_degrees, $result->illuminated_fraction);
    }

    public static function nextMoonQuarter(DateTimeInterface $after): MoonQuarter
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_moon_quarter');
        Native::check($ffi->qsa_next_moon_quarter(Native::milliseconds($after), FFI::addr($result)));
        return new MoonQuarter(MoonQuarterName::from($result->phase), Native::instant($result->time));
    }

    private static function event(CData $value): ?DateTimeImmutable
    {
        return $value->available ? Native::instant($value->time) : null;
    }
}
