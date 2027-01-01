<?php

declare(strict_types=1);

namespace QuranSource\Adhan;

use FFI;
use FFI\CData;
use RuntimeException;

enum Status: int
{
    case InvalidArgument = 1;
    case InvalidCoordinates = 2;
    case InvalidDate = 3;
    case InvalidTimeZone = 4;
    case Unavailable = 5;
    case BufferTooSmall = 6;
    case NoPrayer = 7;
    case InternalError = 8;
}

final class CalculationError extends RuntimeException
{
    public function __construct(public readonly Status $status)
    {
        parent::__construct(Native::bindings()->qsa_status_message($status->value), $status->value);
    }
}

enum Method: int
{
    case MuslimWorldLeague = 0;
    case Egyptian = 1;
    case Karachi = 2;
    case UmmAlQura = 3;
    case Dubai = 4;
    case MoonsightingCommittee = 5;
    case NorthAmerica = 6;
    case Kuwait = 7;
    case Qatar = 8;
    case Singapore = 9;
    case Tehran = 10;
    case Turkey = 11;
}

enum Madhab: int
{
    case Shafi = 0;
    case Hanafi = 1;
}

enum HighLatitudeRule: int
{
    case MiddleOfNight = 0;
    case SeventhOfNight = 1;
    case TwilightAngle = 2;

    public static function recommended(float $latitude): self
    {
        $ffi = Native::bindings();
        $result = $ffi->new('int32_t');
        Native::check($ffi->qsa_recommended_high_latitude_rule($latitude, FFI::addr($result)));
        return self::from($result->cdata);
    }
}

enum PolarCircleResolution: int
{
    case Unresolved = 0;
    case NearestLatitude = 1;
    case NearestDate = 2;
}

enum Rounding: int
{
    case Nearest = 0;
    case Up = 1;
    case None = 2;
}

enum Shafaq: int
{
    case General = 0;
    case Ahmer = 1;
    case Abyad = 2;
}

final class PrayerAdjustments
{
    public function __construct(
        public float $fajr = 0,
        public float $sunrise = 0,
        public float $dhuhr = 0,
        public float $asr = 0,
        public float $maghrib = 0,
        public float $isha = 0,
    ) {}

    /** @internal */
    public static function fromNative(CData $value): self
    {
        return new self($value->fajr, $value->sunrise, $value->dhuhr, $value->asr, $value->maghrib, $value->isha);
    }

    /** @internal */
    public function writeNative(CData $value): void
    {
        $value->fajr = $this->fajr;
        $value->sunrise = $this->sunrise;
        $value->dhuhr = $this->dhuhr;
        $value->asr = $this->asr;
        $value->maghrib = $this->maghrib;
        $value->isha = $this->isha;
    }
}

final readonly class HorizonElevation
{
    public function __construct(public float $sunriseMeters = 0, public float $sunsetMeters = 0) {}

    public static function uniform(float $meters): self
    {
        return new self($meters, $meters);
    }

    /** @internal */
    public function toNative(): CData
    {
        $value = Native::bindings()->new('qsa_horizon_elevation');
        $value->sunrise_meters = $this->sunriseMeters;
        $value->sunset_meters = $this->sunsetMeters;
        return $value;
    }
}

final class CalculationParameters
{
    public function __construct(
        public float $fajrAngle,
        public float $ishaAngle,
        public float $maghribAngle = 0,
        public float $ishaInterval = 0,
        public Madhab $madhab = Madhab::Hanafi,
        public HighLatitudeRule $highLatitudeRule = HighLatitudeRule::MiddleOfNight,
        public PolarCircleResolution $polarCircleResolution = PolarCircleResolution::Unresolved,
        public Rounding $rounding = Rounding::Nearest,
        public Shafaq $shafaq = Shafaq::General,
        public PrayerAdjustments $adjustments = new PrayerAdjustments(),
        public PrayerAdjustments $methodAdjustments = new PrayerAdjustments(),
        public ?Method $method = null,
    ) {}

    public static function forMethod(Method $method, Madhab $madhab = Madhab::Hanafi): self
    {
        $ffi = Native::bindings();
        $value = $ffi->new('qsa_parameters');
        Native::check($ffi->qsa_parameters_for_method($method->value, $madhab->value, FFI::addr($value)));
        return new self(
            $value->fajr_angle,
            $value->isha_angle,
            $value->maghrib_angle,
            $value->isha_interval,
            Madhab::from($value->madhab),
            HighLatitudeRule::from($value->high_latitude),
            PolarCircleResolution::from($value->polar),
            Rounding::from($value->rounding),
            Shafaq::from($value->shafaq),
            PrayerAdjustments::fromNative($value->adjustments),
            PrayerAdjustments::fromNative($value->method_adjustments),
            $method,
        );
    }

    /** @return array{fajr: float, isha: float} */
    public function nightPortions(): array
    {
        $ffi = Native::bindings();
        $parameters = $this->toNative();
        $result = $ffi->new('qsa_night_portions_result');
        Native::check($ffi->qsa_night_portions(FFI::addr($parameters), FFI::addr($result)));
        return ['fajr' => $result->fajr, 'isha' => $result->isha];
    }

    /** @internal */
    public function toNative(): CData
    {
        $ffi = Native::bindings();
        $value = $ffi->new('qsa_parameters');
        $value->fajr_angle = $this->fajrAngle;
        $value->isha_angle = $this->ishaAngle;
        $value->maghrib_angle = $this->maghribAngle;
        $value->isha_interval = $this->ishaInterval;
        $this->adjustments->writeNative($value->adjustments);
        $this->methodAdjustments->writeNative($value->method_adjustments);
        $value->method = $this->method?->value ?? $ffi->QSA_CUSTOM;
        $value->madhab = $this->madhab->value;
        $value->high_latitude = $this->highLatitudeRule->value;
        $value->polar = $this->polarCircleResolution->value;
        $value->rounding = $this->rounding->value;
        $value->shafaq = $this->shafaq->value;
        return $value;
    }
}
