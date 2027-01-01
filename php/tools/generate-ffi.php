<?php

declare(strict_types=1);

// PHP FFI accepts C declarations without the public header's preprocessor directives.
$header = file_get_contents(__DIR__ . '/../../c/include/quransource_adhan.h');
if ($header === false) {
    throw new RuntimeException('Cannot read the C ABI header.');
}
$header = str_replace("\r\n", "\n", $header);
$start = strpos($header, 'typedef int32_t qsa_status;');
$end = strpos($header, '#undef QSA_API');
if ($start === false || $end === false || $end <= $start) {
    throw new RuntimeException('Cannot locate the C ABI declarations.');
}
$body = str_replace('QSA_API ', '', trim(substr($header, $start, $end - $start)));
$declarations = "/* Generated from c/include/quransource_adhan.h by php/tools/generate-ffi.php. */\n" . $body . "\n";
$target = __DIR__ . '/../src/adhan.ffi.h';
if (in_array('--check', $argv, true)) {
    $existing = is_file($target) ? file_get_contents($target) : false;
    if ($existing === false || str_replace("\r\n", "\n", $existing) !== $declarations) {
        fwrite(STDERR, "FFI declarations are out of date. Run php php/tools/generate-ffi.php.\n");
        exit(1);
    }
} elseif (file_put_contents($target, $declarations) === false) {
    exit(1);
}
