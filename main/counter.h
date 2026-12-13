#pragma once

// Whole days elapsed since `since` ("YYYY-MM-DD"), using the local date at `tz_min`
// minutes east of UTC. Returns -1 while the clock has not been set (no internet time yet)
// or when the date text is invalid. A future date counts as 0.
int counter_days(const char *since, int tz_min);

enum Occasion { OCCASION_NONE, OCCASION_BIRTHDAY, OCCASION_ANNIVERSARY };

// Is today (local date at `tz_min`) one of the special days? `birthday` and `anniversary` are "MM-DD".
// Also sets *years to the number of years since the year of `since` ("YYYY-MM-DD").
Occasion counter_occasion(const char *birthday, const char *anniversary, const char *since, int tz_min, int *years);
