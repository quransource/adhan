const radians = Math.PI / 180;
export const minutesPerDay = 1440;
export const millisecondsPerDay = 86400000;
function horizon(elevation: number): number {
  const altitude = -50 / 60 - 0.035333 * Math.sqrt(elevation);
  return altitude > -90 ? altitude * radians : NaN;
}

export function epochDay(year: number, month: number, day: number): number {
  const date = new Date(0);
  date.setUTCFullYear(year, month - 1, day);
  return date.getTime() / millisecondsPerDay;
}

/** NOAA solar coordinates and equation of time at the specified instant. */
function solarPosition(day: number, minute: number) {
  const t = (day + minute / minutesPerDay - 10957.5) / 36525;
  const longitude = (280.46646 + t * (36000.76983 + 0.0003032 * t)) * radians;
  const anomaly = (357.52911 + t * (35999.05029 - 0.0001537 * t)) * radians;
  const eccentricity = 0.016708634 - t * (0.000042037 + 0.0000001267 * t);
  const center = Math.sin(anomaly) * (1.914602 - t * (0.004817 + 0.000014 * t))
    + Math.sin(2 * anomaly) * (0.019993 - 0.000101 * t) + Math.sin(3 * anomaly) * 0.000289;
  const node = (125.04 - 1934.136 * t) * radians;
  const apparentLongitude = longitude + (center - 0.00569 - 0.00478 * Math.sin(node)) * radians;
  const obliquity = (23 + (26 + (21.448 - t * (46.815 + t * (0.00059 - t * 0.001813))) / 60) / 60
    + 0.00256 * Math.cos(node)) * radians;
  const y = Math.tan(obliquity / 2) ** 2;
  const equation = y * Math.sin(2 * longitude) - 2 * eccentricity * Math.sin(anomaly)
    + 4 * eccentricity * y * Math.sin(anomaly) * Math.cos(2 * longitude)
    - y * y / 2 * Math.sin(4 * longitude) - 1.25 * eccentricity ** 2 * Math.sin(2 * anomaly);
  return { declination: Math.asin(Math.sin(obliquity) * Math.sin(apparentLongitude)),
    correction: 4 * equation / radians };
}

export class SolarDay {
  readonly noon: number;
  readonly sunrise: number;
  readonly sunset: number;
  private readonly meanNoon: number;
  private readonly latitude: number;

  constructor(private readonly day: number, latitude: number, longitude: number, elevation = { sunrise: 0, sunset: 0 }) {
    this.latitude = latitude * radians;
    this.meanNoon = 720 - 4 * (longitude === -180 ? 180 : longitude);
    let noon = this.meanNoon;
    for (let i = 0; i < 4; i++) noon = this.meanNoon - solarPosition(day, noon).correction;
    this.noon = noon;
    this.sunrise = this.crossing(-1, horizon(elevation.sunrise));
    this.sunset = this.crossing(1, horizon(elevation.sunset));
  }

  twilight(degrees: number, direction: -1 | 1): number {
    return this.crossing(direction, -degrees * radians);
  }

  asr(shadow: number): number {
    const { declination } = solarPosition(this.day, this.noon);
    const zenith = Math.abs(this.latitude - declination);
    return zenith < Math.PI / 2
      ? this.crossing(1, Math.atan(1 / (shadow + Math.tan(zenith))))
      : NaN;
  }

  private crossing(direction: -1 | 1, altitude: number): number {
    // Bracket each crossing between transit and the adjoining solar midnight.
    const difference = (minute: number) => {
      const { declination, correction } = solarPosition(this.day, minute);
      const angle = (minute - this.meanNoon + correction) / 4 * radians;
      return Math.sin(this.latitude) * Math.sin(declination)
        + Math.cos(this.latitude) * Math.cos(declination) * Math.cos(angle)
        - Math.sin(altitude);
    };
    let above = this.noon;
    let below = this.noon + direction * 720;
    if (!(difference(above) >= 0 && difference(below) <= 0)) return NaN;

    for (let i = 0; i < 24; i++) {
      const midpoint = (above + below) / 2;
      if (difference(midpoint) > 0) above = midpoint;
      else below = midpoint;
    }
    return (above + below) / 2;
  }
}

/** Initial great-circle bearing to the Kaaba, clockwise from true north. */
export function bearing(latitude: number, longitude: number): number {
  const origin = latitude * radians;
  const target = 21.4225241 * radians;
  const delta = (39.8261818 - longitude) * radians;
  const degrees = Math.atan2(Math.sin(delta), Math.cos(origin) * Math.tan(target)
    - Math.sin(origin) * Math.cos(delta)) / radians;
  return (degrees + 360) % 360;
}
