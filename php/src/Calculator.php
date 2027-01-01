<?php

declare(strict_types=1);

namespace QuranSource\Adhan;

use DateTimeInterface;
use FFI;
use FFI\CData;

final readonly class Calculator
{
    private CData $location;
    // The C location borrows this buffer for the lifetime of the calculator.
    private CData $zoneBuffer;

    public function __construct(
        float $latitude,
        float $longitude,
        string $timeZone,
        Method $method = Method::MuslimWorldLeague,
        Madhab $madhab = Madhab::Hanafi,
        private ?CalculationParameters $parameters = null,
    ) {
        $ffi = Native::bindings();
        Native::text($timeZone);
        $size = strlen($timeZone) + 1;
        $this->zoneBuffer = $ffi->new("char[{$size}]");
        FFI::memcpy($this->zoneBuffer, $timeZone . "\0", $size);

        $this->location = $ffi->new('qsa_location');
        $this->location->latitude = $latitude;
        $this->location->longitude = $longitude;
        $this->location->time_zone = $ffi->cast('char *', FFI::addr($this->zoneBuffer));
        $this->location->method = $method->value;
        $this->location->madhab = $madhab->value;
    }

    public function prayerTimes(string $date): PrayerTimes
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_timetable');
        $date = Native::text($date);
        if ($this->parameters === null) {
            Native::check($ffi->qsa_prayer_times($this->location, $date, FFI::addr($result)));
        } else {
            $parameters = $this->parameters->toNative();
            Native::check($ffi->qsa_prayer_times_with_parameters(
                $this->location, $date, FFI::addr($parameters), FFI::addr($result),
            ));
        }
        return PrayerTimes::fromNative($result);
    }

    public function prayerTimesAt(DateTimeInterface $at): DatedPrayerTimes
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_dated_timetable');
        $instant = Native::milliseconds($at);
        if ($this->parameters === null) {
            Native::check($ffi->qsa_prayer_times_at($this->location, $instant, FFI::addr($result)));
        } else {
            $parameters = $this->parameters->toNative();
            Native::check($ffi->qsa_prayer_times_at_with_parameters(
                $this->location, $instant, FFI::addr($parameters), FFI::addr($result),
            ));
        }
        return DatedPrayerTimes::fromNative($result);
    }

    /** @return list<DatedPrayerTimes> */
    public function prayerCalendar(string $first, string $last): array
    {
        $ffi = Native::bindings();
        $arguments = [$this->location, Native::text($first), Native::text($last)];
        $calculate = 'qsa_prayer_calendar';
        if ($this->parameters !== null) {
            $parameters = $this->parameters->toNative();
            $arguments[] = FFI::addr($parameters);
            $calculate = 'qsa_prayer_calendar_with_parameters';
        }

        $count = $ffi->new('size_t');
        Native::check($ffi->$calculate(...[...$arguments, null, 0, FFI::addr($count)]));
        $capacity = $count->cdata;
        $buffer = $ffi->new("qsa_dated_timetable[{$capacity}]");
        Native::check($ffi->$calculate(...[...$arguments, FFI::addr($buffer[0]), $capacity, FFI::addr($count)]));

        $results = [];
        for ($i = 0; $i < $count->cdata; ++$i) {
            $results[] = DatedPrayerTimes::fromNative($buffer[$i]);
        }
        return $results;
    }

    public function solarMarkers(string $date): SolarMarkers
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_solar_times');
        Native::check($ffi->qsa_solar_markers($this->location, Native::text($date), FFI::addr($result)));
        return SolarMarkers::fromNative($result);
    }

    public function prayerObservances(
        string $date,
        int $minutesAfterSunrise = 20,
        int $minutesBeforeSolarNoon = 10,
    ): PrayerObservances {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_observances');
        $date = Native::text($date);
        $after = Native::minutes($minutesAfterSunrise);
        $before = Native::minutes($minutesBeforeSolarNoon);
        if ($this->parameters === null) {
            Native::check($ffi->qsa_prayer_observances($this->location, $date, $after, $before, FFI::addr($result)));
        } else {
            $parameters = $this->parameters->toNative();
            Native::check($ffi->qsa_prayer_observances_with_parameters(
                $this->location, $date, FFI::addr($parameters), $after, $before, FFI::addr($result),
            ));
        }
        return new PrayerObservances(
            SolarMarkers::fromNative($result->solar),
            PrayerWindow::fromNative($result->duha),
            PrayerWindow::fromNative($result->awwabin_after_maghrib),
            PrayerWindow::fromNative($result->tahajjud),
            PrayerWindow::fromNative($result->preferred_tahajjud),
            Native::instant($result->middle_of_the_night),
            Native::instant($result->last_third_of_the_night),
            Native::instant($result->following_fajr),
        );
    }

    public function qiblaDirection(): float
    {
        $ffi = Native::bindings();
        $result = $ffi->new('double');
        Native::check($ffi->qsa_qibla_direction(
            $this->location->latitude, $this->location->longitude, FFI::addr($result),
        ));
        return $result->cdata;
    }
}
