#include "../nexus.h"

#include <stb_sprintf.h>

#include <stdio.h>
#include <time.h>

#if NEXUS_PLATFORM_POSIX_API

static NexusTimePrecision _nexus_time_precision_from_nanoseconds(timestamp precision_nanoseconds) {
  if (precision_nanoseconds <= 1) {
    return NTP_NANO_SECOND;
  }

  if (precision_nanoseconds <= NEXUS_NANOSECONDS_PER_MICROSECOND) {
    return NTP_MICRO_SECOND;
  }

  if (precision_nanoseconds <= NEXUS_NANOSECONDS_PER_MILLISECOND) {
    return NTP_MILLI_SECOND;
  }

  return NTP_SECOND;
}

static NexusTime _nexus_time_from_clock(int clock_id, NexusClockOrigin clock_origin) {
  struct timespec current_clock;
  struct timespec clock_resolution;
  timestamp       precision_nanoseconds;

  timestamp current_time_ns;
  NexusTime current_time;

  NEXUS_PROGRAM_CONTEXT_PUSH("_nexus_time_from_clock");

  if (clock_getres(clock_id, &clock_resolution) != 0) {
    NEXUS_PROGRAM_PANIC("clock_getres failed");
  }

  precision_nanoseconds = ((uint64)clock_resolution.tv_sec * (uint64)NEXUS_NANOSECONDS_PER_SECOND) + (uint64)clock_resolution.tv_nsec;

  if (clock_gettime(clock_id, &current_clock) != 0) {
    NEXUS_PROGRAM_PANIC("clock_gettime failed");
  }

  current_time_ns = ((uint64)current_clock.tv_sec * (uint64)NEXUS_NANOSECONDS_PER_SECOND) + (uint64)current_clock.tv_nsec;

  current_time.time         = current_time_ns;
  current_time.precision    = _nexus_time_precision_from_nanoseconds(precision_nanoseconds);
  current_time.clock_origin = clock_origin;

  NEXUS_PROGRAM_CONTEXT_POP();
  return current_time;
}

NexusTime nexus_time_get_real(void) {
  return _nexus_time_from_clock(CLOCK_REALTIME, NCO_REAL);
}

NexusTime nexus_time_get_monotonic(void) {
  return _nexus_time_from_clock(CLOCK_MONOTONIC, NCO_MONOTONIC);
}

NexusTime nexus_time_from_timespec(struct timespec timespec_value, NexusClockOrigin clock_origin, NexusTimePrecision precision) {
  NexusTime result;

  result.time         = ((uint64)timespec_value.tv_sec * (uint64)NEXUS_NANOSECONDS_PER_SECOND) + (uint64)timespec_value.tv_nsec;
  result.precision    = precision;
  result.clock_origin = clock_origin;

  return result;
}

#else

NexusTime nexus_time_get_real(void) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_get_real");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("time_get_real");
}

NexusTime nexus_time_get_monotonic(void) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_get_monotonic");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("time_get_monotonic");
}

NexusTime nexus_time_from_timespec(struct timespec timespec_value, NexusClockOrigin clock_origin, NexusTimePrecision precision) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_from_timespec");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("time_from_timespec");
}

#endif

NexusDuration nexus_time_duration_from_nanoseconds(int64 nanoseconds) {
  NexusDuration duration;
  duration.nanoseconds = nanoseconds;
  duration.precision   = NTP_NANO_SECOND;
  return duration;
}

NexusDuration nexus_time_duration_from_microseconds(int64 microseconds) {
  NexusDuration duration;
  duration.nanoseconds = microseconds * (int64)NEXUS_NANOSECONDS_PER_MICROSECOND;
  duration.precision   = NTP_MICRO_SECOND;
  return duration;
}

NexusDuration nexus_time_duration_from_milliseconds(int64 milliseconds) {
  NexusDuration duration;
  duration.nanoseconds = milliseconds * (int64)NEXUS_NANOSECONDS_PER_MILLISECOND;
  duration.precision   = NTP_MILLI_SECOND;
  return duration;
}

NexusDuration nexus_time_duration_from_seconds(int64 seconds) {
  NexusDuration duration;
  duration.nanoseconds = seconds * (int64)NEXUS_NANOSECONDS_PER_SECOND;
  duration.precision   = NTP_SECOND;
  return duration;
}

NexusDuration nexus_time_duration_between(NexusTime start, NexusTime end) {
  NexusDuration result;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_duration_between");
  NEXUS_PROGRAM_ASSERT(start.clock_origin == end.clock_origin, "NexusTime clock origins must match for duration_between");

  /* Coarser (larger ordinal) of the two -- a combined value is only as trustworthy as its
     least precise input. */
  result.precision = start.precision > end.precision ? start.precision : end.precision;

  if (end.time >= start.time) {
    result.nanoseconds = (int64)(end.time - start.time);
  } else {
    result.nanoseconds = -((int64)(start.time - end.time));
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return result;
}

NexusTime nexus_time_add_duration(NexusTime time, NexusDuration duration) {
  NexusTime result;
  timestamp base_time;
  timestamp offset;
  timestamp new_time;

  result.clock_origin = time.clock_origin;
  result.precision    = (time.precision > duration.precision) ? time.precision : duration.precision;

  base_time = time.time;
  offset    = (timestamp)duration.nanoseconds;
  new_time  = base_time + offset;

  if (duration.nanoseconds > 0 && new_time < base_time) {
    result.time = TIMESTAMP_MAX_VAL;
  } else if (duration.nanoseconds < 0 && new_time > base_time) {
    result.time = 0;
  } else {
    result.time = new_time;
  }

  return result;
}

NexusTime nexus_time_sub_duration(NexusTime time, NexusDuration duration) {
  NexusDuration negated;
  negated.nanoseconds = -duration.nanoseconds;
  negated.precision   = duration.precision;
  return nexus_time_add_duration(time, negated);
}

NexusDuration nexus_time_duration_add(NexusDuration duration1, NexusDuration duration2) {
  NexusDuration result;
  result.nanoseconds = duration1.nanoseconds + duration2.nanoseconds;
  result.precision   = duration1.precision > duration2.precision ? duration1.precision : duration2.precision;
  return result;
}

NexusDuration nexus_time_duration_sub(NexusDuration duration1, NexusDuration duration2) {
  NexusDuration result;
  result.nanoseconds = duration1.nanoseconds - duration2.nanoseconds;
  result.precision   = duration1.precision > duration2.precision ? duration1.precision : duration2.precision;
  return result;
}

NexusDuration nexus_time_duration_mul(NexusDuration duration, int64 scalar) {
  NexusDuration result;
  result.nanoseconds = duration.nanoseconds * scalar;
  result.precision   = duration.precision;
  return result;
}

NexusDuration nexus_time_duration_mul_f(NexusDuration duration, f_real scalar) {
  NexusDuration result;

  /* Truncates precision for durations exceeding roughly 104 days -- f_real's mantissa can't
     represent a nanosecond count that large exactly. */
  result.nanoseconds = (int64)((f_real)duration.nanoseconds * scalar);
  result.precision   = duration.precision;

  return result;
}

NexusDuration nexus_time_duration_div(NexusDuration duration, int64 scalar) {
  NexusDuration result;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_duration_div");
  NEXUS_PROGRAM_ASSERT(scalar != 0, "duration_div: scalar must not be zero");

  result.nanoseconds = duration.nanoseconds / scalar;
  result.precision   = duration.precision;

  NEXUS_PROGRAM_CONTEXT_POP();
  return result;
}

#if NEXUS_PLATFORM_POSIX_API

NexusDateTime nexus_time_to_local_datetime(NexusTime utc_time) {
  NexusDateTime date_time;
  timestamp     seconds;
  uint32        nanoseconds;
  time_t        timer_seconds;
  struct tm     tm_info;
  int           conversion_ok;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_to_local_datetime");
  NEXUS_PROGRAM_ASSERT(utc_time.clock_origin == NCO_REAL, "nexus_time_to_local_datetime requires real clock time");

  date_time.year       = 0;
  date_time.month      = 0;
  date_time.day        = 0;
  date_time.hour       = 0;
  date_time.minute     = 0;
  date_time.second     = 0;
  date_time.nanosecond = 0;
  date_time.precision  = utc_time.precision;
  date_time.is_dst     = -1;

  seconds              = utc_time.time / NEXUS_NANOSECONDS_PER_SECOND;
  nanoseconds          = (uint32)(utc_time.time % NEXUS_NANOSECONDS_PER_SECOND);
  date_time.nanosecond = nanoseconds;

  if (seconds > (timestamp)0xFFFFFFFFFFFFULL) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return date_time;
  }

  timer_seconds = (time_t)seconds;
#  if defined(__MINGW32__)
  /* The Windows C runtime's localtime_s takes the arguments the other way round and returns an error code. */
  conversion_ok = (localtime_s(&tm_info, &timer_seconds) == 0);
#  else
  conversion_ok = (localtime_r(&timer_seconds, &tm_info) != NULL);
#  endif

  if (!conversion_ok) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return date_time;
  }

  date_time.year   = (int32)(tm_info.tm_year + 1900);
  date_time.month  = (uint8)(tm_info.tm_mon + 1);
  date_time.day    = (uint8)tm_info.tm_mday;
  date_time.hour   = (uint8)tm_info.tm_hour;
  date_time.minute = (uint8)tm_info.tm_min;
  date_time.second = (uint8)tm_info.tm_sec;
  date_time.is_dst = (int8)tm_info.tm_isdst;

  NEXUS_PROGRAM_CONTEXT_POP();
  return date_time;
}

NexusTime nexus_time_from_local_datetime(NexusDateTime date_time) {
  NexusTime utc_time;
  struct tm tm_info;
  time_t    timer_seconds;

  utc_time.time         = 0;
  utc_time.clock_origin = NCO_REAL;
  utc_time.precision    = date_time.precision;

  tm_info.tm_sec   = (int)date_time.second;
  tm_info.tm_min   = (int)date_time.minute;
  tm_info.tm_hour  = (int)date_time.hour;
  tm_info.tm_mday  = (int)date_time.day;
  tm_info.tm_mon   = (int)date_time.month - 1;
  tm_info.tm_year  = (int)date_time.year - 1900;
  tm_info.tm_wday  = 0;
  tm_info.tm_yday  = 0;
  tm_info.tm_isdst = -1;

  timer_seconds = mktime(&tm_info);
  if (timer_seconds == (time_t)-1) {
    return utc_time;
  }

  utc_time.time = ((uint64)timer_seconds * NEXUS_NANOSECONDS_PER_SECOND) + (uint64)date_time.nanosecond;
  return utc_time;
}

#else

NexusDateTime nexus_time_to_local_datetime(NexusTime utc_time) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_to_local_datetime");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("time_to_local_datetime");
}

NexusTime nexus_time_from_local_datetime(NexusDateTime date_time) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_from_local_datetime");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("time_from_local_datetime");
}

#endif

/* The days from 1970-01-01 to a date of the proleptic Gregorian calendar, counted from the start of a March-first year so that the leap day ends the year. */
static int64 _nexus_time_days_from_civil(int64 year, int64 month, int64 day) {
  int64 era;
  int64 year_of_era;
  int64 day_of_year;
  int64 day_of_era;

  year -= month <= 2 ? 1 : 0;
  era         = (year >= 0 ? year : year - 399) / 400;
  year_of_era = year - (era * 400);
  day_of_year = (((153 * (month + (month > 2 ? -3 : 9))) + 2) / 5) + day - 1;
  day_of_era  = (year_of_era * 365) + (year_of_era / 4) - (year_of_era / 100) + day_of_year;

  return (era * 146097) + day_of_era - 719468;
}

/* The inverse: the date of a count of days from 1970-01-01. */
static void _nexus_time_civil_from_days(int64 days, int64 *out_year, int64 *out_month, int64 *out_day) {
  int64 era;
  int64 day_of_era;
  int64 year_of_era;
  int64 day_of_year;
  int64 month_part;
  int64 year;
  int64 month;

  days += 719468;
  era         = (days >= 0 ? days : days - 146096) / 146097;
  day_of_era  = days - (era * 146097);
  year_of_era = (day_of_era - (day_of_era / 1460) + (day_of_era / 36524) - (day_of_era / 146096)) / 365;
  year        = year_of_era + (era * 400);
  day_of_year = day_of_era - ((365 * year_of_era) + (year_of_era / 4) - (year_of_era / 100));
  month_part  = ((5 * day_of_year) + 2) / 153;
  month       = month_part < 10 ? month_part + 3 : month_part - 9;

  *out_day   = day_of_year - (((153 * month_part) + 2) / 5) + 1;
  *out_month = month;
  *out_year  = year + (month <= 2 ? 1 : 0);
}

NexusDateTime nexus_time_to_utc_datetime(NexusTime utc_time) {
  NexusDateTime date_time;
  timestamp     seconds;
  int64         year;
  int64         month;
  int64         day;
  uint32        second_of_day;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_to_utc_datetime");
  NEXUS_PROGRAM_ASSERT(utc_time.clock_origin == NCO_REAL, "nexus_time_to_utc_datetime requires real clock time");

  date_time.year       = 0;
  date_time.month      = 0;
  date_time.day        = 0;
  date_time.hour       = 0;
  date_time.minute     = 0;
  date_time.second     = 0;
  date_time.nanosecond = 0;
  date_time.precision  = utc_time.precision;
  date_time.is_dst     = 0;

  seconds = utc_time.time / NEXUS_NANOSECONDS_PER_SECOND;

  _nexus_time_civil_from_days((int64)(seconds / 86400ULL), &year, &month, &day);

  second_of_day = (uint32)(seconds % 86400ULL);

  date_time.year       = (int32)year;
  date_time.month      = (uint8)month;
  date_time.day        = (uint8)day;
  date_time.hour       = (uint8)(second_of_day / 3600U);
  date_time.minute     = (uint8)((second_of_day % 3600U) / 60U);
  date_time.second     = (uint8)(second_of_day % 60U);
  date_time.nanosecond = (uint32)(utc_time.time % NEXUS_NANOSECONDS_PER_SECOND);

  NEXUS_PROGRAM_CONTEXT_POP();
  return date_time;
}

uint32 nexus_time_month_days(int32 year, uint32 month) {
  static const uint8 month_days[12] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};
  boolean            is_leap;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(month >= 1U && month <= 12U, "month_days: month is not 1 to 12");

  is_leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

  return (uint32)month_days[month - 1U] + (month == 2U && is_leap ? 1U : 0U);
}

NexusTime nexus_time_from_utc_datetime(NexusDateTime date_time) {
  NexusTime utc_time;
  int64     days;

  utc_time.time         = 0;
  utc_time.clock_origin = NCO_REAL;
  utc_time.precision    = date_time.precision;

  if (date_time.year < 1970 || date_time.year > 9999 || date_time.month < 1U || date_time.month > 12U || date_time.hour > 23U ||
      date_time.minute > 59U || date_time.second > 59U || (uint64)date_time.nanosecond >= NEXUS_NANOSECONDS_PER_SECOND) {
    return utc_time;
  }

  if (date_time.day < 1U || date_time.day > nexus_time_month_days(date_time.year, date_time.month)) {
    return utc_time;
  }

  days = _nexus_time_days_from_civil(date_time.year, date_time.month, date_time.day);

  /* A count of nanoseconds in 64 bits ends at 18446744073 seconds, which is in the year 2554. */
  if ((uint64)days > (18446744073ULL / 86400ULL)) {
    return utc_time;
  }

  utc_time.time = ((((uint64)days * 86400ULL) + ((uint64)date_time.hour * 3600ULL) + ((uint64)date_time.minute * 60ULL) + (uint64)date_time.second) *
                   NEXUS_NANOSECONDS_PER_SECOND) +
                  (uint64)date_time.nanosecond;

  return utc_time;
}

boolean nexus_time_datetime_parse(const char *string, NexusDateTime *out_date_time) {
  int          parsed_fields;
  int          year;
  unsigned int month;
  unsigned int day;
  unsigned int hour;
  unsigned int minute;
  unsigned int second;
  unsigned int nanosecond;

  if (string == NULL || out_date_time == NULL) {
    return FALSE;
  }

  nanosecond = 0;

  /* parsed_fields < 6 rejects any input that did not match all required fields, which is the
     failure mode cert-err34-c warns about here. */
  parsed_fields = sscanf(string, "%d-%u-%u %u:%u:%u.%u", &year, &month, &day, &hour, &minute, &second, &nanosecond); /* NOLINT(cert-err34-c) */
  if (parsed_fields < 6) {
    return FALSE;
  }

  out_date_time->year       = (int32)year;
  out_date_time->month      = (uint8)month;
  out_date_time->day        = (uint8)day;
  out_date_time->hour       = (uint8)hour;
  out_date_time->minute     = (uint8)minute;
  out_date_time->second     = (uint8)second;
  out_date_time->nanosecond = nanosecond;
  out_date_time->precision  = NTP_NANO_SECOND;
  out_date_time->is_dst     = -1;
  return TRUE;
}

/* The years a date written "YYYY-MM-DD" can have, and the days from 1970-01-01 of the first and last date in them. */
#define N_TIME_DATE_YEAR_MAX 9999
#define N_TIME_DATE_DAYS_MIN (-719528)
#define N_TIME_DATE_DAYS_MAX 2932896

static const char n_time_date_text_format[] = "%04d-%02u-%02u";

static boolean n_time_date_exists(NexusDateTime date) {
  boolean year_fits    = date.year >= 0 && date.year <= N_TIME_DATE_YEAR_MAX;
  boolean month_exists = date.month >= 1U && date.month <= 12U;

  return year_fits && month_exists && date.day >= 1U && date.day <= nexus_time_month_days(date.year, date.month);
}

/* A date as nexus_time_date_parse gives it. */
static NexusDateTime n_time_date_make(int64 year, int64 month, int64 day) {
  NexusDateTime date;

  nexus_memory_object_clear(date);
  date.year      = (int32)year;
  date.month     = (uint8)month;
  date.day       = (uint8)day;
  date.precision = NTP_SECOND;
  date.is_dst    = -1;

  return date;
}

boolean nexus_time_date_parse(const char *string, NexusDateTime *out_date_time) {
  static const char shape[] = "0000-00-00";
  uint32            fields[3];
  uint32            field;
  uint32            index;
  NexusDateTime     date;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "date_parse: string is NULL");
  NEXUS_PROGRAM_PRECONDITION(out_date_time != NULL, "date_parse: out_date_time is NULL");

  nexus_memory_object_clear(fields);
  field = 0U;

  /* Where shape has a '0' a digit stands, and elsewhere its own character. A terminator is neither, so a shorter text ends here. */
  for (index = 0U; shape[index] != '\0'; index++) {
    if (shape[index] != '0') {
      if (string[index] != shape[index]) {
        return FALSE;
      }

      field++;
    } else if (nexus_strings_character_is_digit(string[index])) {
      fields[field] = (fields[field] * 10U) + (uint32)(string[index] - '0');
    } else {
      return FALSE;
    }
  }

  date = n_time_date_make(fields[0], fields[1], fields[2]);

  if (string[index] != '\0' || !n_time_date_exists(date)) {
    return FALSE;
  }

  *out_date_time = date;

  return TRUE;
}

int64 nexus_time_date_to_days(NexusDateTime date) {
  NEXUS_PROGRAM_PRECONDITION(n_time_date_exists(date), "date_to_days: not a date of the years 0000 to 9999");

  return _nexus_time_days_from_civil(date.year, date.month, date.day);
}

boolean nexus_time_date_from_days(int64 days, NexusDateTime *out_date) {
  int64 year;
  int64 month;
  int64 day;

  NEXUS_PROGRAM_PRECONDITION(out_date != NULL, "date_from_days: out_date is NULL");

  if (days < N_TIME_DATE_DAYS_MIN || days > N_TIME_DATE_DAYS_MAX) {
    return FALSE;
  }

  _nexus_time_civil_from_days(days, &year, &month, &day);
  *out_date = n_time_date_make(year, month, day);

  return TRUE;
}

boolean nexus_time_date_add_days(NexusDateTime date, int64 days, NexusDateTime *out_date) {
  int64 start = nexus_time_date_to_days(date);

  NEXUS_PROGRAM_PRECONDITION(out_date != NULL, "date_add_days: out_date is NULL");

  /* Compared against what is left on either side, so that no count overflows. */
  if (days < N_TIME_DATE_DAYS_MIN - start || days > N_TIME_DATE_DAYS_MAX - start) {
    return FALSE;
  }

  return nexus_time_date_from_days(start + days, out_date);
}

boolean nexus_time_date_add_months(NexusDateTime date, int64 months, NexusDateTime *out_date) {
  int64  start;
  int64  last;
  int64  year;
  int64  month;
  uint32 month_days;

  NEXUS_PROGRAM_PRECONDITION(n_time_date_exists(date), "date_add_months: not a date of the years 0000 to 9999");
  NEXUS_PROGRAM_PRECONDITION(out_date != NULL, "date_add_months: out_date is NULL");

  /* Months are counted from January of year 0000. */
  start = ((int64)date.year * 12) + date.month - 1;
  last  = (N_TIME_DATE_YEAR_MAX * 12) + 11;

  if (months < -start || months > last - start) {
    return FALSE;
  }

  year       = (start + months) / 12;
  month      = ((start + months) % 12) + 1;
  month_days = nexus_time_month_days((int32)year, (uint32)month);
  *out_date  = n_time_date_make(year, month, date.day < month_days ? date.day : month_days);

  return TRUE;
}

NexusWeekday nexus_time_date_weekday(NexusDateTime date) {
  /* 1970-01-01 was a Thursday, three days after a Monday; the first date of year 0000 is 719528 days before it. */
  int64 days_from_a_monday = nexus_time_date_to_days(date) + 3 + ((int64)NWD_COUNT * 102791);

  return (NexusWeekday)(days_from_a_monday % NWD_COUNT);
}

uint_large nexus_time_date_format(char *string, uint_large max_string_length, NexusDateTime date) {
  NEXUS_PROGRAM_PRECONDITION(string != NULL, "date_format: string is NULL");
  NEXUS_PROGRAM_PRECONDITION(max_string_length > 0U, "date_format: max_string_length is zero");
  NEXUS_PROGRAM_PRECONDITION(n_time_date_exists(date), "date_format: not a date of the years 0000 to 9999");

  return (uint_large)stbsp_snprintf(string, (int)max_string_length, n_time_date_text_format, (int)date.year, (unsigned int)date.month,
                                    (unsigned int)date.day);
}

static const char *const n_time_month_names[] = {"January", "February", "March",     "April",   "May",      "June",
                                                 "July",    "August",   "September", "October", "November", "December"};

uint_large nexus_time_date_shape_format(char *string, uint_large max_string_length, NexusDateTime date, NexusDateShape shape) {
  const char             *month_name;
  uint32                  day;
  uint32                  month;
  int32                   year;
  NexusStringFormatResult written = {0};

  NEXUS_PROGRAM_PRECONDITION(string != NULL && max_string_length > 0U, "date_shape_format: no room to write");
  NEXUS_PROGRAM_PRECONDITION(n_time_date_exists(date), "date_shape_format: not a date of the years 0000 to 9999");

  day        = (uint32)date.day;
  month      = (uint32)date.month;
  year       = date.year;
  month_name = n_time_month_names[month - 1U];

  switch (shape) {
  case NDS_DAY_SHORT_MONTH_YEAR:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%u %.3s %04d", day, month_name, year);
    break;
  case NDS_DAY_MONTH_NAME_YEAR:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%u %s %04d", day, month_name, year);
    break;
  case NDS_DAY_FIRST_DASHES:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%02u-%02u-%04d", day, month, year);
    break;
  case NDS_DAY_FIRST_SLASHES:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%02u/%02u/%04d", day, month, year);
    break;
  case NDS_DAY_FIRST_DOTS:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%02u.%02u.%04d", day, month, year);
    break;
  case NDS_MONTH_FIRST_SLASHES:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, "%02u/%02u/%04d", month, day, year);
    break;
  case NDS_ISO:
    written = nexus_strings_string_format_with_truncation(string, max_string_length, n_time_date_text_format, year, month, day);
    break;
  case NDS_COUNT:
  default:
    NEXUS_PROGRAM_PANIC("date_shape_format: not a shape");
  }

  return written.required_length;
}

boolean nexus_time_from_local_datetime_string(const char *string, NexusTime *out_time) {
  NexusDateTime date_time;

  if (string == NULL || out_time == NULL) {
    return FALSE;
  }

  if (nexus_time_datetime_parse(string, &date_time) == FALSE) {
    return FALSE;
  }

  *out_time = nexus_time_from_local_datetime(date_time);
  return TRUE;
}

uint_large nexus_time_duration_format_f64(char *string, uint_large max_string_length, real64 nanoseconds) {
  real64     absolute_nanoseconds;
  real64     scaled_value;
  uint_large written;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_duration_format_f64");
  NEXUS_PROGRAM_ASSERT(string != NULL, "duration format: string must not be NULL");
  NEXUS_PROGRAM_ASSERT(max_string_length > 0, "duration format: max_string_length must be > 0");

  absolute_nanoseconds = nanoseconds >= 0.0 ? nanoseconds : -nanoseconds;

  if (absolute_nanoseconds < (real64)NEXUS_NANOSECONDS_PER_MICROSECOND) {
    written = (uint_large)stbsp_snprintf(string, (int)max_string_length, "%.3f ns", nanoseconds);
  } else if (absolute_nanoseconds < (real64)NEXUS_NANOSECONDS_PER_MILLISECOND) {
    scaled_value = nanoseconds / (real64)NEXUS_NANOSECONDS_PER_MICROSECOND;
    written      = (uint_large)stbsp_snprintf(string, (int)max_string_length, "%.3f us", scaled_value);
  } else if (absolute_nanoseconds < (real64)NEXUS_NANOSECONDS_PER_SECOND) {
    scaled_value = nanoseconds / (real64)NEXUS_NANOSECONDS_PER_MILLISECOND;
    written      = (uint_large)stbsp_snprintf(string, (int)max_string_length, "%.3f ms", scaled_value);
  } else {
    scaled_value = nanoseconds / (real64)NEXUS_NANOSECONDS_PER_SECOND;
    written      = (uint_large)stbsp_snprintf(string, (int)max_string_length, "%.3f s", scaled_value);
  }

  NEXUS_PROGRAM_CONTEXT_POP();

  return written;
}

uint_large nexus_time_duration_format(char *string, uint_large max_string_length, NexusDuration duration) {
  return nexus_time_duration_format_f64(string, max_string_length, (real64)duration.nanoseconds);
}

uint_large nexus_time_datetime_format(char *string, uint_large max_string_length, NexusDateTime date_time) {
  uint_large written;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_time_datetime_format");
  NEXUS_PROGRAM_ASSERT(string != NULL, "datetime format: string must not be NULL");
  NEXUS_PROGRAM_ASSERT(max_string_length > 0, "datetime format: max_string_length must be > 0");

  written = (uint_large)stbsp_snprintf(string, (int)max_string_length, "%04d-%02d-%02d %02d:%02d:%02d.%09u", (int)date_time.year,
                                       (unsigned int)date_time.month, (unsigned int)date_time.day, (unsigned int)date_time.hour,
                                       (unsigned int)date_time.minute, (unsigned int)date_time.second, (unsigned int)date_time.nanosecond);

  NEXUS_PROGRAM_CONTEXT_POP();
  return written;
}

int32 nexus_time_timeout_ms_get(NexusTime deadline) {
  int64 remaining = nexus_time_duration_between(nexus_time_get_monotonic(), deadline).nanoseconds;
  int64 milliseconds;

  if (remaining <= 0) {
    return 0;
  }

  milliseconds = ((remaining - 1) / nexus_time_duration_from_milliseconds(1).nanoseconds) + 1;

  return milliseconds > (int64)INT32_MAX_VAL ? INT32_MAX_VAL : (int32)milliseconds;
}

/* ---------------------------------------------------------------------------- */
/* ISO 8601                                                                      */
/* ---------------------------------------------------------------------------- */

#define N_TIME_ISO8601_FORMAT         "%04d-%02u-%02uT%02u:%02u:%02u.%03uZ"
#define N_TIME_ISO8601_DATE_LENGTH    10U
#define N_TIME_ISO8601_PARTS          3U
#define N_TIME_ISO8601_PART_LENGTH    3U /* a separator and two digits */
#define N_TIME_ISO8601_FRACTION_LIMIT 9U
#define N_TIME_ISO8601_EPOCH_YEAR     1970

static const char   n_time_iso8601_separators[N_TIME_ISO8601_PARTS] = {'T', ':', ':'};
static const uint32 n_time_iso8601_limits[N_TIME_ISO8601_PARTS]     = {24U, 60U, 60U};

uint_large nexus_time_iso8601_format(char *string, uint_large max_string_length, NexusTime utc_time) {
  NexusDateTime date;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && max_string_length > 0U, "nexus_time_iso8601_format: no room to write");

  date = nexus_time_to_utc_datetime(utc_time);

  return nexus_strings_string_format_with_truncation(string, max_string_length, N_TIME_ISO8601_FORMAT, date.year, (uint32)date.month,
                                                     (uint32)date.day, (uint32)date.hour, (uint32)date.minute, (uint32)date.second,
                                                     date.nanosecond / (uint32)NEXUS_NANOSECONDS_PER_MILLISECOND)
      .required_length;
}

boolean nexus_time_iso8601_parse(const char *string, NexusTime *out_utc_time) {
  char          date_text[N_TIME_ISO8601_DATE_LENGTH + 1U];
  NexusDateTime date;
  NexusTime     time;
  uint32        parts[N_TIME_ISO8601_PARTS];
  uint32        nanosecond = 0U;
  uint32        scale      = (uint32)NEXUS_NANOSECONDS_PER_SECOND;
  const char   *cursor;
  boolean       at_epoch;
  uint32        index;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && out_utc_time != NULL, "nexus_time_iso8601_parse: NULL argument");

  if (nexus_strings_string_length_get(string) <= N_TIME_ISO8601_DATE_LENGTH) {
    return FALSE;
  }

  nexus_memory_bytes_copy(string, date_text, N_TIME_ISO8601_DATE_LENGTH);
  date_text[N_TIME_ISO8601_DATE_LENGTH] = '\0';

  if (!nexus_time_date_parse(date_text, &date) || date.year < N_TIME_ISO8601_EPOCH_YEAR) {
    return FALSE;
  }

  cursor = string + N_TIME_ISO8601_DATE_LENGTH;

  /* Each test stops at the NUL, so none reads past the text. */
  for (index = 0U; index < N_TIME_ISO8601_PARTS; index += 1U) {
    if (cursor[0] != n_time_iso8601_separators[index] || !nexus_strings_character_is_digit(cursor[1]) ||
        !nexus_strings_character_is_digit(cursor[2])) {
      return FALSE;
    }

    parts[index] = ((uint32)(cursor[1] - '0') * 10U) + (uint32)(cursor[2] - '0');

    if (parts[index] >= n_time_iso8601_limits[index]) {
      return FALSE;
    }

    cursor += N_TIME_ISO8601_PART_LENGTH;
  }

  if (cursor[0] == '.') {
    cursor += 1;

    for (index = 0U; index < N_TIME_ISO8601_FRACTION_LIMIT && nexus_strings_character_is_digit(cursor[0]); index += 1U) {
      scale /= 10U;
      nanosecond += (uint32)(cursor[0] - '0') * scale;
      cursor += 1;
    }

    if (index == 0U) {
      return FALSE;
    }
  }

  if (cursor[0] != 'Z' || cursor[1] != '\0') {
    return FALSE;
  }

  date.hour       = (uint8)parts[0];
  date.minute     = (uint8)parts[1];
  date.second     = (uint8)parts[2];
  date.nanosecond = nanosecond;
  time            = nexus_time_from_utc_datetime(date);

  /* A time past what the count holds comes back zeroed, which only the epoch itself may be. */
  at_epoch = date.year == N_TIME_ISO8601_EPOCH_YEAR && date.month == 1 && date.day == 1 && date.hour == 0 && date.minute == 0 && date.second == 0 &&
                     date.nanosecond == 0U
                 ? TRUE
                 : FALSE;

  if (time.time == 0U && !at_epoch) {
    return FALSE;
  }

  *out_utc_time = time;

  return TRUE;
}
