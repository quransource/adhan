<?php

declare(strict_types=1);

use QuranSource\Adhan\Astronomy;
use QuranSource\Adhan\CalculationError;
use QuranSource\Adhan\CalculationParameters;
use QuranSource\Adhan\Calculator;
use QuranSource\Adhan\HighLatitudeRule;
use QuranSource\Adhan\HorizonElevation;
use QuranSource\Adhan\Madhab;
use QuranSource\Adhan\Method;
use QuranSource\Adhan\MoonQuarterName;
use QuranSource\Adhan\PolarCircleResolution;
use QuranSource\Adhan\Prayer;
use QuranSource\Adhan\PrayerTimes;
use QuranSource\Adhan\Rounding;
use QuranSource\Adhan\SkyBody;
use QuranSource\Adhan\SkyObserver;
use QuranSource\Adhan\Status;

require $argv[1] ?? __DIR__ . '/../vendor/autoload.php';

date_default_timezone_set('America/Los_Angeles');

function check(bool $condition, string $message): void
{
    if (!$condition) {
        throw new RuntimeException($message);
    }
}

function failsWith(Status $status, callable $operation): void
{
    try {
        $operation();
    } catch (CalculationError $error) {
        check($error->status === $status, "Expected {$status->name}, received {$error->status->name}");
        check($error->getMessage() !== '', 'Calculation errors include a message');
        return;
    }
    throw new RuntimeException("Expected {$status->name}");
}

function near(float $actual, float $expected, float $tolerance, string $label): void
{
    check(abs($actual - $expected) <= $tolerance, "{$label}: expected {$expected} ± {$tolerance}, got {$actual}");
}

function epoch(DateTimeImmutable $time): float
{
    return $time->getTimestamp() + (int) $time->format('v') / 1000;
}

/** @return Generator<array<string, string>> */
function fixture(string $file): Generator
{
    $handle = fopen(__DIR__ . '/../../test-fixtures/' . $file, 'rb');
    check($handle !== false, "Cannot open {$file}");
    try {
        $columns = fgetcsv($handle, escape: '');
        while (($values = fgetcsv($handle, escape: '')) !== false) {
            yield array_combine($columns, $values);
        }
    } finally {
        fclose($handle);
    }
}

function calculator(array $row, Method $method = Method::MuslimWorldLeague, Madhab $madhab = Madhab::Hanafi): Calculator
{
    return new Calculator((float) $row['latitude'], (float) $row['longitude'], $row['timeZone'], $method, $madhab);
}

function sharedFixtures(): void
{
    $methods = array_column(Method::cases(), null, 'name');
    foreach (['prayer-times.csv' => 60, 'preset-timetables.csv' => 0] as $file => $tolerance) {
        foreach (fixture($file) as $row) {
            $method = $methods[ucfirst($row['method'])];
            $madhab = match ($row['madhab']) {
                'shafi' => Madhab::Shafi,
                'hanafi' => Madhab::Hanafi,
            };
            $times = calculator($row, $method, $madhab)->prayerTimes($row['date']);
            foreach (Prayer::cases() as $prayer) {
                $field = lcfirst($prayer->name);
                near(epoch($times->timeForPrayer($prayer)), (float) $row[$field], $tolerance, "{$file} {$row['name']} {$field}");
            }
        }
    }

    foreach (fixture('instant-dates.csv') as $row) {
        $calculator = calculator($row);
        $dated = $calculator->prayerTimesAt(new DateTime($row['instant']));
        check($dated->date === $row['date'], "{$row['name']} local date");
        check($dated->times == $calculator->prayerTimes($row['date']), "{$row['name']} timetable");
    }

    foreach (fixture('calendar-ranges.csv') as $row) {
        $calculator = calculator($row);
        $entries = $calculator->prayerCalendar($row['startDate'], $row['endDate']);
        check(count($entries) === (int) $row['expectedCount'], "{$row['name']} calendar count");
        $date = new DateTimeImmutable($row['startDate'], new DateTimeZone('UTC'));
        foreach ($entries as $entry) {
            $key = $date->format('Y-m-d');
            check($entry->date === $key && $entry->times == $calculator->prayerTimes($key), "{$row['name']} {$key}");
            $date = $date->modify('+1 day');
        }
    }

    $count = 0;
    foreach (fixture('solar-reference.csv') as $row) {
        $solar = calculator($row)->solarMarkers($row['date']);
        foreach (['sunrise', 'solarNoon', 'sunset'] as $field) {
            near(epoch($solar->$field), (float) $row[$field], 60, "{$row['name']} {$row['date']} {$field}");
        }
        ++$count;
    }
    check($count === 48, 'Solar reference case count');

    foreach (fixture('observances.csv') as $row) {
        $calculator = calculator($row, Method::Karachi);
        $after = (int) $row['minutesAfterSunrise'];
        $before = (int) $row['minutesBeforeSolarNoon'];
        $windows = $calculator->prayerObservances($row['date'], $after, $before);
        $times = $calculator->prayerTimes($row['date']);
        $fajr = $calculator->prayerTimes($row['followingDate'])->fajr;
        $solar = $windows->solar;
        $label = $row['name'];
        foreach (['sunrise', 'solarNoon', 'sunset'] as $field) {
            near(epoch($solar->$field), (float) $row[$field], 60, "{$label} {$field}");
        }
        check($solar == $calculator->solarMarkers($row['date']), "{$label} unadjusted markers");
        if ($row['duhaAvailable'] === '1') {
            check($windows->ishraq == $solar->sunrise->modify("+{$after} minutes"), "{$label} Ishraq");
            check($windows->duha?->start == $windows->ishraq, "{$label} Duha start");
            check($windows->duha?->end == $solar->solarNoon->modify("-{$before} minutes"), "{$label} Duha end");
        } else {
            check($windows->ishraq === null && $windows->duha === null, "{$label} no morning window");
        }
        check($windows->awwabinAfterMaghrib?->start == max($solar->sunset, $times->maghrib), "{$label} Awwabin start");
        check($windows->awwabinAfterMaghrib?->end == $times->isha, "{$label} Awwabin end");
        check($windows->followingFajr == $fajr, "{$label} following Fajr");
        $night = epoch($fajr) - epoch($solar->sunset);
        near(epoch($windows->middleOfTheNight), epoch($solar->sunset) + $night / 2, 0.001, "{$label} midnight");
        near(epoch($windows->lastThirdOfTheNight), epoch($solar->sunset) + $night * 2 / 3, 0.001, "{$label} last third");
        if ($row['tahajjudAvailable'] === '1') {
            check($windows->tahajjud?->start == $times->isha && $windows->tahajjud?->end == $fajr, "{$label} Tahajjud");
            check(
                $windows->preferredTahajjud?->start == max($times->isha, $windows->lastThirdOfTheNight)
                    && $windows->preferredTahajjud?->end == $fajr,
                "{$label} preferred Tahajjud",
            );
        } else {
            check($windows->tahajjud === null && $windows->preferredTahajjud === null, "{$label} no late-night window");
        }
    }
}

function horizonCases(): void
{
    $methods = array_column(Method::cases(), null, 'name');
    foreach (fixture('horizon-elevation.csv') as $row) {
        $elevation = new HorizonElevation((float) $row['sunriseMeters'], (float) $row['sunsetMeters']);
        $calculator = new Calculator(
            (float) $row['latitude'], (float) $row['longitude'], $row['timeZone'], $methods[$row['method']],
            elevationFromHorizon: $elevation,
        );
        $date = $row['date'];
        $times = $calculator->prayerTimes($date);
        $solar = $calculator->solarMarkers($date);
        foreach ([...get_object_vars($times), 'sunset' => $solar->sunset] as $event => $instant) {
            near(epoch($instant), (float) $row[$event], 0, "{$row['name']} {$event}");
        }
        check($calculator->prayerCalendar($date, $date)[0]->times == $times, 'Horizon calendar');
        check($calculator->prayerTimesAt($times->dhuhr)->times == $times, 'Horizon instant');
        check($calculator->prayerObservances($date)->solar == $solar, 'Horizon observances');
    }
}

function schedulesAndSettings(): void
{
    $date = '2027-01-01';
    $location = [24.8607, 67.0011, 'Asia/Karachi'];
    $calculator = new Calculator(...[...$location, Method::Karachi]);
    $times = $calculator->prayerTimes($date);
    check($times->fajr->format('Y-m-d H:i:s e') === '2027-01-01 00:55:00 UTC', 'UTC Fajr');
    check($calculator->prayerTimesAt(new DateTimeImmutable('2026-12-31T19:00:00Z'))->date === $date, 'Exact local midnight');
    check($times->timeForPrayer(Prayer::Sunrise) == $times->sunrise, 'Sunrise lookup');
    check($times->currentPrayer($times->fajr->modify('-1 millisecond')) === null, 'Before Fajr');
    check($times->currentPrayer($times->fajr)?->prayer === Prayer::Fajr, 'Current includes exact Fajr');
    check($times->nextPrayer($times->fajr)?->prayer === Prayer::Dhuhr, 'Next skips exact Fajr and sunrise');
    check($times->currentPrayer($times->sunrise)?->prayer === Prayer::Fajr, 'Current excludes sunrise');
    check($times->nextPrayer($times->sunrise)?->time == $times->dhuhr, 'Next at sunrise');
    check($times->currentPrayer($times->isha)?->prayer === Prayer::Isha, 'Current includes exact Isha');
    check($times->nextPrayer($times->isha) === null, 'Next at Isha');

    $following = $calculator->prayerTimes('2027-01-02');
    $night = $times->sunnahTimes($following);
    $duration = epoch($following->fajr) - epoch($times->maghrib);
    near(epoch($night->middleOfTheNight), epoch($times->maghrib) + $duration / 2, 0.001, 'Sunnah middle');
    near(epoch($night->lastThirdOfTheNight), epoch($times->maghrib) + $duration * 2 / 3, 0.001, 'Sunnah last third');
    near((new Calculator(40.7128, -74.006, 'UTC'))->qiblaDirection(), 58.48, 0.1, 'New York Qibla');

    $shafi = new Calculator(...[...$location, Method::Karachi, Madhab::Shafi]);
    check($shafi->prayerTimes($date)->asr < $times->asr, 'Hanafi default');

    foreach (Method::cases() as $method) {
        $preset = new Calculator(...[...$location, $method, Madhab::Shafi]);
        $settings = CalculationParameters::forMethod($method, Madhab::Shafi);
        $editable = new Calculator(...$location, parameters: $settings);
        check($preset->prayerTimes($date) == $editable->prayerTimes($date), "Editable preset {$method->name}");
    }

    $settings = CalculationParameters::forMethod(Method::Karachi);
    $settings->adjustments->fajr = 3;
    $settings->methodAdjustments->fajr = 1;
    $editable = new Calculator(...$location, parameters: $settings);
    $adjusted = $editable->prayerTimes($date);
    check($adjusted->fajr == $times->fajr->modify('+4 minutes'), 'User and method adjustments add');
    check($editable->prayerTimesAt($times->dhuhr)->times == $adjusted, 'Adjusted instant');
    check($editable->prayerCalendar($date, $date)[0]->times == $adjusted, 'Adjusted calendar');
    check($editable->solarMarkers($date) == $calculator->solarMarkers($date), 'Markers ignore adjustments');
    check($editable->prayerObservances($date)->followingFajr == $following->fajr->modify('+4 minutes'), 'Adjusted observances');
    check($editable->prayerObservances($date, 720)->ishraq === null, 'Overlapping Duha buffers');
    check(HighLatitudeRule::recommended(-60) === HighLatitudeRule::SeventhOfNight, 'Southern high latitude rule');
    check(HighLatitudeRule::recommended(48) === HighLatitudeRule::MiddleOfNight, '48-degree threshold');
    check($settings->nightPortions() === ['fajr' => 0.5, 'isha' => 0.5], 'Default night portions');

    $custom = new CalculationParameters(18, 17, ishaInterval: 90, rounding: Rounding::None);
    $custom->highLatitudeRule = HighLatitudeRule::TwilightAngle;
    near($custom->nightPortions()['fajr'], 0.3, 0.000001, 'Twilight night portion');
    $customTimes = (new Calculator(...$location, parameters: $custom))->prayerTimes($date);
    near(epoch($customTimes->isha) - epoch($customTimes->maghrib), 5400, 0, 'Fixed Isha interval');

    $polar = CalculationParameters::forMethod(Method::Karachi);
    $polar->polarCircleResolution = PolarCircleResolution::NearestLatitude;
    $arctic = new Calculator(78, 15, 'Arctic/Longyearbyen', parameters: $polar);
    check($arctic->prayerTimes('2027-06-21')->isha > $arctic->prayerTimes('2027-06-21')->maghrib, 'Polar fallback');

    $preEpoch = new DateTimeImmutable('1969-12-31T23:59:59.999Z');
    $table = new PrayerTimes($preEpoch, ...array_map(
        static fn (int $seconds) => $preEpoch->modify("+{$seconds} seconds"),
        range(1, 5),
    ));
    check($table->timeForPrayer(Prayer::Fajr) == $preEpoch, 'Negative fractional Unix timestamp round trip');
    check($table->currentPrayer($preEpoch->modify('-1 microsecond')) === null, 'Negative sub-millisecond instant floors');
    check($table->currentPrayer($preEpoch)?->time == $preEpoch, 'Negative fractional lookup');
}

function astronomy(): void
{
    $observer = new SkyObserver(24.8607, 67.0011);
    $date = '2027-01-01';
    $zone = 'Asia/Karachi';
    $at = new DateTimeImmutable('2027-01-01T12:00:00Z');
    $sun = Astronomy::sunTimes($observer, $date, $zone);
    near(epoch($sun->sunrise), 1798769796.439, 2, 'Karachi astronomy sunrise');
    $last = null;
    foreach (get_object_vars($sun) as $event) {
        check($event instanceof DateTimeImmutable && ($last === null || $event > $last), 'Ordered solar events and twilight');
        $last = $event;
    }
    $moon = Astronomy::moonTimes($observer, $date, $zone);
    near(epoch($moon->moonrise), 1798749211.813, 2, 'Karachi moonrise');
    check($moon->moonset?->setTimezone(new DateTimeZone($zone))->format('Y-m-d') === $date, 'Moonset local date');
    $position = Astronomy::skyPosition(SkyBody::Moon, $at, $observer);
    near($position->altitudeDegrees, -52.83878, 0.03, 'Lunar altitude');
    check($position->azimuthDegrees >= 0 && $position->azimuthDegrees < 360, 'Lunar azimuth range');
    check(Astronomy::skyPosition(SkyBody::Sun, $at, $observer)->altitudeDegrees > 0, 'Solar position');
    $phase = Astronomy::moonPhase($at);
    near($phase->illuminatedFraction, 0.33021, 0.001, 'Lunar illumination');
    check($phase->angleDegrees >= 0 && $phase->angleDegrees < 360, 'Lunar phase angle');
    $quarter = Astronomy::nextMoonQuarter($at);
    check($quarter->phase === MoonQuarterName::NewMoon && $quarter->time > $at, 'Next lunar quarter');
    near(epoch($quarter->time), 1799353505.910, 2, 'Next lunar quarter instant');
    $polar = Astronomy::sunTimes(new SkyObserver(78.22, 15.64), '2027-06-21', 'Arctic/Longyearbyen');
    check($polar->sunrise === null && $polar->sunset === null && $polar->solarNoon !== null, 'Absent polar solar events');

    $elevated = Astronomy::sunTimes(new SkyObserver(24.8607, 67.0011, 2000), $date, $zone);
    check($elevated->sunrise !== null && $elevated->sunrise != $sun->sunrise, 'Elevated observer sunrise');
}

function sharedLookupAndLunarCases(): void
{
    $times = (new Calculator(24.8607, 67.0011, 'Asia/Karachi', Method::Karachi))->prayerTimes('2027-01-01');
    foreach (fixture('prayer-lookups.csv') as $row) {
        $offset = sprintf('%+d milliseconds', (int) $row['offsetMillis']);
        $at = $times->{$row['anchor']}->modify($offset);
        foreach (['current' => $times->currentPrayer($at), 'next' => $times->nextPrayer($at)] as $direction => $event) {
            $expected = $row[$direction];
            $label = $row['name'] . ' ' . $direction;
            if ($expected === 'none') {
                check($event === null, $label);
            } else {
                check($event !== null && lcfirst($event->prayer->name) === $expected, $label);
                check($event->time == $times->$expected, $label);
            }
        }
    }
    $epoch = new DateTimeImmutable('@0');
    foreach (fixture('moon-quarters.csv') as $row) {
        $after = $epoch->modify(sprintf('%+d milliseconds', (int) $row['afterMillis']));
        $event = Astronomy::nextMoonQuarter($after);
        check(lcfirst($event->phase->name) === $row['phase'] && $event->time > $after, $row['name']);
        near(epoch($event->time), (int) $row['timeMillis'] / 1000, 2, $row['name']);
    }
}

function invalidInputs(): void
{
    $date = '2027-01-01';
    $calculator = new Calculator(24.8607, 67.0011, 'Asia/Karachi');
    $apia = new Calculator(-13.8333, -171.75, 'Pacific/Apia');
    $polar = new Calculator(78, 15, 'Arctic/Longyearbyen');
    $observer = new SkyObserver(24.8607, 67.0011);

    failsWith(Status::InvalidDate, fn () => $calculator->prayerTimes('2027-02-29'));
    failsWith(Status::InvalidDate, fn () => $calculator->prayerTimes('2027-1-1'));
    failsWith(Status::InvalidDate, fn () => $calculator->prayerTimesAt(new DateTimeImmutable('0099-01-01T00:00Z')));
    failsWith(Status::InvalidArgument, fn () => $calculator->prayerTimes("2027-01-01\0extra"));
    failsWith(Status::InvalidTimeZone, fn () => (new Calculator(0, 0, 'Bad/Zone'))->prayerTimes($date));
    failsWith(Status::InvalidArgument, fn () => new Calculator(0, 0, "UTC\0extra"));
    failsWith(Status::InvalidCoordinates, fn () => (new Calculator(INF, 0, 'UTC'))->qiblaDirection());
    failsWith(Status::InvalidCoordinates, fn () => HighLatitudeRule::recommended(91));
    failsWith(Status::InvalidDate, fn () => $calculator->prayerCalendar('2027-01-02', $date));
    failsWith(Status::InvalidDate, fn () => $apia->prayerCalendar('2011-12-29', '2011-12-31'));
    failsWith(Status::InvalidArgument, fn () => $calculator->prayerObservances($date, -1));
    failsWith(Status::InvalidArgument, fn () => $calculator->prayerObservances($date, 20, 0x100000000));
    failsWith(Status::Unavailable, fn () => $polar->prayerTimes('2027-06-21'));
    failsWith(Status::Unavailable, fn () => $polar->solarMarkers('2027-06-21'));
    $invalidSettings = new Calculator(0, 0, 'UTC', parameters: new CalculationParameters(91, 18));
    failsWith(Status::InvalidArgument, fn () => $invalidSettings->prayerTimes($date));
    failsWith(Status::InvalidDate, fn () => Astronomy::moonTimes($observer, '2011-12-30', 'Pacific/Apia'));
    failsWith(Status::InvalidTimeZone, fn () => Astronomy::sunTimes($observer, $date, 'Bad/Zone'));
    failsWith(Status::InvalidArgument, fn () => Astronomy::sunTimes(new SkyObserver(0, 0, NAN), $date, 'UTC'));

    $today = $calculator->prayerTimes($date);
    $invalid = new PrayerTimes($today->fajr, $today->fajr, $today->dhuhr, $today->asr, $today->maghrib, $today->isha);
    failsWith(Status::InvalidArgument, fn () => $invalid->currentPrayer($today->fajr));
    failsWith(Status::Unavailable, fn () => $today->sunnahTimes($today));
}

foreach (['sharedFixtures', 'horizonCases', 'schedulesAndSettings', 'astronomy', 'sharedLookupAndLunarCases', 'invalidInputs'] as $test) {
    $test();
    echo "PASS {$test}\n";
}
