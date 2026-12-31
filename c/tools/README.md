# Bundled time-zone data

The C library compiles `src/time_zone/data.inc` into its binary. The table contains IANA zone names and links, UTC-offset transitions, and recurring DST rules. Generated data comes from the public-domain IANA tzdb data release. [IANA time-zone database](https://www.iana.org/time-zones)

To update the tables, extract an IANA tzdata release and run the generator from the repository root with Python 3.10+ and `zic` on your path. Use the version of the release you extracted.

```sh
python3 c/tools/generate_time_zones.py /path/to/tzdata c/src/time_zone/data.inc --version 2025b
```

Update the version in the [C guide](../README.md), then run the C tests. The generator uses the 64-bit records and recurring rules from the TZif format. [RFC 9636](https://www.rfc-editor.org/rfc/rfc9636.html)
