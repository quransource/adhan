package com.quransource.adhan;

import java.time.Instant;

/** Solar reference times on the location's civil date. */
public record SolarMarkers(Instant sunrise, Instant solarNoon, Instant sunset) {}
