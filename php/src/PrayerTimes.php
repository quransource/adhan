<?php

declare(strict_types=1);

namespace QuranSource\Adhan;

use DateTimeImmutable;
use DateTimeInterface;
use FFI;
use FFI\CData;

enum Prayer: int
{
    case Fajr = 0;
    case Dhuhr = 1;
    case Asr = 2;
    case Maghrib = 3;
    case Isha = 4;
    case Sunrise = 5;
}

final readonly class PrayerTimes
{
    public function __construct(
        public DateTimeImmutable $fajr,
        public DateTimeImmutable $sunrise,
        public DateTimeImmutable $dhuhr,
        public DateTimeImmutable $asr,
        public DateTimeImmutable $maghrib,
        public DateTimeImmutable $isha,
    ) {}

    public function timeForPrayer(Prayer $prayer): DateTimeImmutable
    {
        $ffi = Native::bindings();
        $times = $this->toNative();
        $result = $ffi->new('int64_t');
        Native::check($ffi->qsa_time_for_prayer(FFI::addr($times), $prayer->value, FFI::addr($result)));
        return Native::instant($result->cdata);
    }

    public function currentPrayer(DateTimeInterface $at): ?PrayerEvent
    {
        return $this->lookup($at, Native::bindings()->QSA_CURRENT_PRAYER);
    }

    public function nextPrayer(DateTimeInterface $at): ?PrayerEvent
    {
        return $this->lookup($at, Native::bindings()->QSA_NEXT_PRAYER);
    }

    public function sunnahTimes(PrayerTimes $following): NightTimes
    {
        $ffi = Native::bindings();
        $today = $this->toNative();
        $tomorrow = $following->toNative();
        $result = $ffi->new('qsa_night_times');
        Native::check($ffi->qsa_sunnah_times(FFI::addr($today), FFI::addr($tomorrow), FFI::addr($result)));
        return new NightTimes(
            Native::instant($result->middle_of_the_night),
            Native::instant($result->last_third_of_the_night),
        );
    }

    /** @internal */
    public static function fromNative(CData $value): self
    {
        return new self(
            Native::instant($value->fajr),
            Native::instant($value->sunrise),
            Native::instant($value->dhuhr),
            Native::instant($value->asr),
            Native::instant($value->maghrib),
            Native::instant($value->isha),
        );
    }

    private function toNative(): CData
    {
        $value = Native::bindings()->new('qsa_timetable');
        $value->fajr = Native::milliseconds($this->fajr);
        $value->sunrise = Native::milliseconds($this->sunrise);
        $value->dhuhr = Native::milliseconds($this->dhuhr);
        $value->asr = Native::milliseconds($this->asr);
        $value->maghrib = Native::milliseconds($this->maghrib);
        $value->isha = Native::milliseconds($this->isha);
        return $value;
    }

    private function lookup(DateTimeInterface $at, int $direction): ?PrayerEvent
    {
        $ffi = Native::bindings();
        $times = $this->toNative();
        $result = $ffi->new('qsa_prayer_event');
        $status = $ffi->qsa_prayer_lookup(
            FFI::addr($times),
            Native::milliseconds($at),
            $direction,
            FFI::addr($result),
        );
        if ($status === Status::NoPrayer->value) {
            return null;
        }
        Native::check($status);
        return new PrayerEvent(Prayer::from($result->prayer), Native::instant($result->time));
    }
}

final readonly class DatedPrayerTimes
{
    public function __construct(public string $date, public PrayerTimes $times) {}

    /** @internal */
    public static function fromNative(CData $value): self
    {
        $date = $value->date;
        return new self(
            sprintf('%04d-%02d-%02d', $date->year, $date->month, $date->day),
            PrayerTimes::fromNative($value->times),
        );
    }
}

final readonly class PrayerEvent
{
    public function __construct(public Prayer $prayer, public DateTimeImmutable $time) {}
}

final readonly class NightTimes
{
    public function __construct(
        public DateTimeImmutable $middleOfTheNight,
        public DateTimeImmutable $lastThirdOfTheNight,
    ) {}
}

final readonly class SolarMarkers
{
    public function __construct(
        public DateTimeImmutable $sunrise,
        public DateTimeImmutable $solarNoon,
        public DateTimeImmutable $sunset,
    ) {}

    /** @internal */
    public static function fromNative(CData $value): self
    {
        return new self(
            Native::instant($value->sunrise),
            Native::instant($value->solar_noon),
            Native::instant($value->sunset),
        );
    }
}

final readonly class PrayerWindow
{
    public function __construct(public DateTimeImmutable $start, public DateTimeImmutable $end) {}

    /** @internal */
    public static function fromNative(CData $value): ?self
    {
        return $value->available ? new self(Native::instant($value->start), Native::instant($value->end)) : null;
    }
}

final readonly class PrayerObservances
{
    public ?DateTimeImmutable $ishraq;
    public ?PrayerWindow $witr;

    public function __construct(
        public SolarMarkers $solar,
        public ?PrayerWindow $duha,
        public ?PrayerWindow $awwabinAfterMaghrib,
        public ?PrayerWindow $tahajjud,
        public ?PrayerWindow $preferredTahajjud,
        public DateTimeImmutable $middleOfTheNight,
        public DateTimeImmutable $lastThirdOfTheNight,
        public DateTimeImmutable $followingFajr,
    ) {
        $this->ishraq = $duha?->start;
        $this->witr = $tahajjud;
    }
}
