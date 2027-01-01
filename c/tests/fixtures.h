#ifndef QSA_TEST_FIXTURES_H
#define QSA_TEST_FIXTURES_H

#include <quransource_adhan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline void require_fixture(int condition, const char *name) {
    if (condition) return;
    fprintf(stderr, "Failed fixture: %s\n", name);
    exit(1);
}

static inline FILE *open_fixture(const char *directory, const char *name) {
    char path[4096];
    const int length = snprintf(path, sizeof path, "%s/%s", directory, name);
    require_fixture(length > 0 && (size_t)length < sizeof path, name);
    FILE *file = fopen(path, "r");
    require_fixture(file != NULL, path);
    return file;
}

static inline FILE *open_csv(const char *directory, const char *name) {
    FILE *file = open_fixture(directory, name);
    char header[512];
    require_fixture(fgets(header, sizeof header, file) != NULL, name);
    return file;
}

enum { FIXTURE_NO_PRAYER = -1 };

typedef struct {
    char name[64];
    int32_t anchor, current, next;
    long long offset;
} lookup_fixture;

static inline int32_t fixture_prayer(const char *value) {
    const char *names[] = {"fajr", "dhuhr", "asr", "maghrib", "isha", "sunrise"};
    for (int32_t index = 0; index <= QSA_SUNRISE; ++index) {
        if (strcmp(value, names[index]) == 0) return index;
    }
    require_fixture(strcmp(value, "none") == 0, value);
    return FIXTURE_NO_PRAYER;
}

static inline int read_lookup(FILE *file, lookup_fixture *row) {
    char line[512], anchor[16], current[16], next[16];
    if (!fgets(line, sizeof line, file)) return 0;
    require_fixture(sscanf(line, "%63[^,],%15[^,],%lld,%15[^,],%15[^\r\n]",
        row->name, anchor, &row->offset, current, next) == 5, line);
    row->anchor = fixture_prayer(anchor);
    row->current = fixture_prayer(current);
    row->next = fixture_prayer(next);
    return 1;
}

typedef struct {
    char name[64];
    long long after, time;
    int32_t phase;
} quarter_fixture;

static inline int read_quarter(FILE *file, quarter_fixture *row) {
    char line[512], phase[16];
    if (!fgets(line, sizeof line, file)) return 0;
    require_fixture(sscanf(line, "%63[^,],%lld,%15[^,],%lld",
        row->name, &row->after, phase, &row->time) == 4, line);
    if (strcmp(phase, "newMoon") == 0) row->phase = QSA_NEW_MOON;
    else if (strcmp(phase, "firstQuarter") == 0) row->phase = QSA_FIRST_QUARTER;
    else if (strcmp(phase, "fullMoon") == 0) row->phase = QSA_FULL_MOON;
    else {
        require_fixture(strcmp(phase, "lastQuarter") == 0, row->name);
        row->phase = QSA_LAST_QUARTER;
    }
    return 1;
}

typedef struct {
    char name[100], zone[100], date[11], following_date[11];
    double latitude, longitude;
    unsigned after, before, duha_available, tahajjud_available;
    long long sunrise, noon, sunset;
} observance_fixture;

static inline int read_observance(FILE *file, observance_fixture *row) {
    char line[512];
    if (!fgets(line, sizeof line, file)) return 0;
    require_fixture(sscanf(line, "%99[^,],%lf,%lf,%99[^,],%10[^,],%10[^,],%u,%u,%lld,%lld,%lld,%u,%u",
        row->name, &row->latitude, &row->longitude, row->zone, row->date, row->following_date,
        &row->after, &row->before, &row->sunrise, &row->noon, &row->sunset,
        &row->duha_available, &row->tahajjud_available) == 13, line);
    return 1;
}

typedef struct {
    char name[100], zone[100], date[11];
    double latitude, longitude;
    int32_t method, madhab;
    long long expected[6];
} timetable_fixture;

static inline int read_timetable(FILE *file, timetable_fixture *row) {
    const char *methods[] = {
        "muslimWorldLeague", "egyptian", "karachi", "ummAlQura", "dubai", "moonsightingCommittee",
        "northAmerica", "kuwait", "qatar", "singapore", "tehran", "turkey"
    };
    char line[512], method[100], madhab[20];
    if (!fgets(line, sizeof line, file)) return 0;
    require_fixture(sscanf(line, "%99[^,],%lf,%lf,%10[^,],%99[^,],%99[^,],%19[^,],%lld,%lld,%lld,%lld,%lld,%lld",
        row->name, &row->latitude, &row->longitude, row->date, row->zone, method, madhab,
        &row->expected[0], &row->expected[1], &row->expected[2], &row->expected[3],
        &row->expected[4], &row->expected[5]) == 13, line);
    row->method = 0;
    while (row->method <= QSA_TURKEY && strcmp(method, methods[row->method]) != 0) ++row->method;
    require_fixture(row->method <= QSA_TURKEY, method);
    require_fixture(strcmp(madhab, "shafi") == 0 || strcmp(madhab, "hanafi") == 0, madhab);
    row->madhab = strcmp(madhab, "shafi") == 0 ? QSA_SHAFI : QSA_HANAFI;
    return 1;
}

static inline void check_timetable_reference(const timetable_fixture *row, const int64_t actual[6], int64_t tolerance) {
    const char *events[] = {"fajr", "sunrise", "dhuhr", "asr", "maghrib", "isha"};
    for (size_t i = 0; i < 6; ++i) {
        if (llabs(actual[i] - row->expected[i] * 1000) > tolerance) {
            fprintf(stderr, "%s: %s expected %lld s, got %lld ms\n",
                row->name, events[i], row->expected[i], (long long)actual[i]);
            exit(1);
        }
        if (i) require_fixture(actual[i - 1] < actual[i], row->name);
    }
}

#endif
