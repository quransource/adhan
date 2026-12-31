import { Temporal } from "@js-temporal/polyfill";

export function validateCoordinates(latitude: number, longitude: number): void {
  if (!Number.isFinite(latitude) || Math.abs(latitude) > 90 ||
      !Number.isFinite(longitude) || Math.abs(longitude) > 180) {
    throw new RangeError("Latitude or longitude is out of range.");
  }
}

export function calendarDate(date: string): Temporal.PlainDate {
  if (typeof date !== "string" || !/^\d{4}-\d{2}-\d{2}$/u.test(date)) {
    throw new RangeError("Use a calendar date in YYYY-MM-DD format.");
  }
  const day = Temporal.PlainDate.from(date);
  if (day.year < 100) {
    throw new RangeError("The year must be 0100 or later.");
  }
  return day;
}

export function localNoon(day: Temporal.PlainDate, timeZone: string): Temporal.ZonedDateTime {
  validateTimeZoneIdentifier(timeZone);
  const noon = day.toZonedDateTime({ timeZone, plainTime: "12:00" });
  if (!noon.toPlainDate().equals(day)) {
    throw new RangeError("This calendar date does not exist in the requested time zone.");
  }
  return noon;
}

export function localCalendarDate(at: Date, timeZone: string): string {
  validateInstant(at);
  validateTimeZoneIdentifier(timeZone);
  return Temporal.Instant.fromEpochMilliseconds(at.getTime()).toZonedDateTimeISO(timeZone)
    .toPlainDate().toString();
}

/** Advance to the following existing civil date in the location's time zone. */
export function followingLocalDate(date: string, timeZone: string): string {
  return localNoon(calendarDate(date), timeZone).add({ days: 1 }).toPlainDate().toString();
}

export function validateInstant(at: Date): void {
  if (!(at instanceof Date) || !Number.isFinite(at.getTime())) {
    throw new RangeError("Provide a valid instant.");
  }
}

function validateTimeZoneIdentifier(timeZone: string): void {
  if (typeof timeZone !== "string" || timeZone.length === 0 || /^[+-]/u.test(timeZone)) {
    throw new RangeError("Use an IANA time zone identifier.");
  }
}
