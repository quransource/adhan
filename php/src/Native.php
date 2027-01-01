<?php

declare(strict_types=1);

namespace QuranSource\Adhan;

use DateTimeImmutable;
use DateTimeInterface;
use DateTimeZone;
use FFI;
use RuntimeException;

/** @internal */
final class Native
{
    private static ?FFI $bindings = null;

    public static function bindings(): FFI
    {
        if (self::$bindings !== null) {
            return self::$bindings;
        }

        $configured = getenv('QURANSOURCE_ADHAN_LIBRARY');
        $library = ($configured !== false && $configured !== '') ? $configured : match (PHP_OS_FAMILY) {
            'Windows' => 'quransource_adhan_native.dll',
            'Darwin' => 'libquransource_adhan_native.dylib',
            default => 'libquransource_adhan_native.so',
        };
        $declarations = file_get_contents(__DIR__ . '/adhan.ffi.h');
        if ($declarations === false) {
            throw new RuntimeException('Cannot read the QuranSource Adhan FFI declarations.');
        }
        try {
            $ffi = FFI::cdef($declarations, $library);
        } catch (FFI\Exception $exception) {
            throw new RuntimeException(
                "Cannot load QuranSource Adhan from {$library}. Enable PHP FFI and configure QURANSOURCE_ADHAN_LIBRARY.",
                previous: $exception,
            );
        }
        if ($ffi->qsa_abi_version() !== 1) {
            throw new RuntimeException('QuranSource Adhan requires native ABI version 1.');
        }
        return self::$bindings = $ffi;
    }

    public static function check(int $status): void
    {
        if ($status !== 0) {
            throw new CalculationError(Status::from($status));
        }
    }

    public static function text(string $value): string
    {
        if (str_contains($value, "\0")) {
            throw new CalculationError(Status::InvalidArgument);
        }
        return $value;
    }

    public static function minutes(int $value): int
    {
        if ($value < 0 || $value > 0xffffffff) {
            throw new CalculationError(Status::InvalidArgument);
        }
        return $value;
    }

    public static function milliseconds(DateTimeInterface $instant): int
    {
        $seconds = $instant->getTimestamp();
        // Keep multiplication in integer range even for expanded PHP years.
        $limit = intdiv(PHP_INT_MAX, 1000);
        if ($seconds < -$limit || $seconds >= $limit) {
            throw new CalculationError(Status::InvalidDate);
        }
        return $seconds * 1000 + (int) $instant->format('v');
    }

    public static function instant(int $milliseconds): DateTimeImmutable
    {
        $fraction = ($milliseconds % 1000 + 1000) % 1000;
        $seconds = intdiv($milliseconds - $fraction, 1000);
        return (new DateTimeImmutable('@' . $seconds))
            ->modify("+{$fraction} milliseconds")
            ->setTimezone(new DateTimeZone('UTC'));
    }
}
