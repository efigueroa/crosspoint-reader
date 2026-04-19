#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>

struct TimezoneEntry {
  const char* label;
  const char* posixTz;
};

// UTC-12 to UTC+14 (27 entries). Index 12 = UTC+0 (default).
// POSIX TZ sign is inverted: UTC+N display → "UTC-N" in POSIX.
static constexpr TimezoneEntry TIMEZONE_TABLE[] = {
    {"UTC-12", "UTC+12"},  // 0
    {"UTC-11", "UTC+11"},  // 1
    {"UTC-10", "UTC+10"},  // 2
    {"UTC-9", "UTC+9"},    // 3
    {"UTC-8", "UTC+8"},    // 4
    {"UTC-7", "UTC+7"},    // 5
    {"UTC-6", "UTC+6"},    // 6
    {"UTC-5", "UTC+5"},    // 7
    {"UTC-4", "UTC+4"},    // 8
    {"UTC-3", "UTC+3"},    // 9
    {"UTC-2", "UTC+2"},    // 10
    {"UTC-1", "UTC+1"},    // 11
    {"UTC+0", "UTC0"},     // 12  ← default
    {"UTC+1", "UTC-1"},    // 13
    {"UTC+2", "UTC-2"},    // 14
    {"UTC+3", "UTC-3"},    // 15
    {"UTC+4", "UTC-4"},    // 16
    {"UTC+5", "UTC-5"},    // 17
    {"UTC+6", "UTC-6"},    // 18
    {"UTC+7", "UTC-7"},    // 19
    {"UTC+8", "UTC-8"},    // 20
    {"UTC+9", "UTC-9"},    // 21
    {"UTC+10", "UTC-10"},  // 22
    {"UTC+11", "UTC-11"},  // 23
    {"UTC+12", "UTC-12"},  // 24
    {"UTC+13", "UTC-13"},  // 25
    {"UTC+14", "UTC-14"},  // 26
};

static constexpr uint8_t TIMEZONE_COUNT = sizeof(TIMEZONE_TABLE) / sizeof(TIMEZONE_TABLE[0]);
static_assert(TIMEZONE_COUNT == 27, "Expected 27 timezone entries");

namespace TimeUtils {

// Returns true if the system clock appears to be NTP-synced (epoch > 2020-01-01).
inline bool isTimeSynced() { return time(nullptr) > 1577836800L; }

// Apply timezone at index via setenv/tzset so localtime_r() uses the correct offset.
// Clamps to UTC+0 (index 12) if index is out of range.
inline void applyTimezone(uint8_t index) {
  if (index >= TIMEZONE_COUNT) index = 12;
  setenv("TZ", TIMEZONE_TABLE[index].posixTz, 1);
  tzset();
}

// Format current local time into buf (caller must supply >= 9 bytes).
// use12h=false → "HH:MM" (24-hour), use12h=true → "H:MM" (12-hour, no leading zero).
// Writes "--:--" when clock has not been synced.
// Returns pointer to buf.
inline const char* formatCurrentTime(char* buf, size_t bufSize, bool use12h = false) {
  if (!isTimeSynced()) {
    snprintf(buf, bufSize, "--:--");
    return buf;
  }
  time_t now = time(nullptr);
  struct tm tmNow;
  localtime_r(&now, &tmNow);
  if (use12h) {
    char tmp[9];
    strftime(tmp, sizeof(tmp), "%I:%M", &tmNow);
    // Strip leading zero for single-digit hours (e.g. "09:30" → "9:30")
    if (tmp[0] == '0') {
      memmove(buf, tmp + 1, bufSize > 1 ? bufSize - 1 : 0);
      buf[bufSize - 1] = '\0';
    } else {
      snprintf(buf, bufSize, "%s", tmp);
    }
  } else {
    strftime(buf, bufSize, "%H:%M", &tmNow);
  }
  return buf;
}

}  // namespace TimeUtils
