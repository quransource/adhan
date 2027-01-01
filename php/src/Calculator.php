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
        private HorizonElevation $elevationFromHorizon = new HorizonElevation(),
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
        $parameters = $this->parameters?->toNative();
        Native::check($ffi->qsa_prayer_times_with_elevation(
            $this->location, $date, $parameters === null ? null : FFI::addr($parameters),
            $this->elevationFromHorizon->toNative(), FFI::addr($result),
        ));
        return PrayerTimes::fromNative($result);
    }

    public function prayerTimesAt(DateTimeInterface $at): DatedPrayerTimes
    {
        $ffi = Native::bindings();
        $result = $ffi->new('qsa_dated_timetable');
        $instant = Native::milliseconds($at);
        $parameters = $this->parameters?->toNative();
        Native::check($ffi->qsa_prayer_times_at_with_elevation(
            $this->location, $instant, $parameters === null ? null : FFI::addr($parameters),
            $this->elevationFromHorizon->toNative(), FFI::addr($result),
        ));
        return DatedPrayerTimes::fromNative($result);
    }

    /** @return list<DatedPrayerTimes> */
    public function prayerCalendar(string $first, string $last): array
    {
        $ffi = Native::bindings();
        $parameters = $this->parameters?->toNative();
        $arguments = [
            $this->location, Native::text($first), Native::text($last),
            $parameters === null ? null : FFI::addr($parameters),
            $this->elevationFromHorizon->toNative(),
        ];
        $count = $ffi->new('size_t');
        Native::check($ffi->qsa_prayer_calendar_with_elevation(...[...$arguments, null, 0, FFI::addr($count)]));
        $capacity = $count->cdata;
        $buffer = $ffi->new("qsa_dated_timetable[{$capacity}]");
        Native::check($ffi->qsa_prayer_calendar_with_elevation(
            ...[...$arguments, FFI::addr($buffer[0]), $capacity, FFI::addr($count)],
        ));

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
        Native::check($ffi->qsa_solar_markers_with_elevation(
            $this->location, Native::text($date), $this->elevationFromHorizon->toNative(), FFI::addr($result),
        ));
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
        $parameters = $this->parameters?->toNative();
        Native::check($ffi->qsa_prayer_observances_with_elevation(
            $this->location, $date, $parameters === null ? null : FFI::addr($parameters),
            $this->elevationFromHorizon->toNative(), $after, $before, FFI::addr($result),
        ));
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
