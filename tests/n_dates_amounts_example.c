#include <nexus.h>

/* Calendar dates and decimal amounts, from the common case to finer control. */

/* The easy path: a date and two amounts in cents. */
static int example_read_and_write(void) {
  NexusDateTime date;
  int64         rent = 0;
  int64         fee  = 0;
  char          date_text[NEXUS_TIME_DATE_TEXT_CAPACITY];
  char          sum_text[NEXUS_STRINGS_DECIMAL_TEXT_CAPACITY];

  if (!nexus_time_date_parse("2026-01-31", &date) || nexus_strings_decimal_parse("1250.5", 2U, &rent)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
      nexus_strings_decimal_parse("0.45", 2U, &fee)->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return 1;
  }

  if (nexus_time_date_format(date_text, NEXUS_SIZEOF(date_text), date) != 10U ||
      nexus_strings_decimal_format(sum_text, NEXUS_SIZEOF(sum_text), rent + fee, 2U) != 7U) {
    return 2;
  }

  return nexus_strings_string_equals_nullable(sum_text, "1250.95") ? 0 : 3;
}

/* A payment on the last day of every month, moved back to Friday from a weekend. */
static int example_schedule(void) {
  static const char *expected[] = {"2026-01-30", "2026-02-27", "2026-03-31", "2026-04-30"};
  NexusDateTime      first;
  NexusDateTime      due;
  NexusWeekday       weekday;
  char               text[NEXUS_TIME_DATE_TEXT_CAPACITY];
  int64              weekend_days;
  uint32             month;

  if (!nexus_time_date_parse("2026-01-31", &first)) {
    return 10;
  }

  for (month = 0U; month < NEXUS_ARRAY_SIZE_ELEMENTS(expected); month++) {
    /* Counted from the first date, so that a short month does not pull the later ones back. */
    if (!nexus_time_date_add_months(first, (int64)month, &due)) {
      return 11;
    }

    due.day = (uint8)nexus_time_month_days(due.year, due.month);
    weekday = nexus_time_date_weekday(due);

    weekend_days = weekday >= NWD_SATURDAY ? (int64)weekday - (int64)NWD_FRIDAY : 0;

    if (!nexus_time_date_from_days(nexus_time_date_to_days(due) - weekend_days, &due) ||
        nexus_time_date_format(text, NEXUS_SIZEOF(text), due) != 10U || !nexus_strings_string_equals_nullable(text, expected[month])) {
      return 12;
    }
  }

  return 0;
}

/* Dates compare as day numbers, and an amount says why it was refused. */
static int example_fine_control(void) {
  NexusDateTime start;
  NexusDateTime end;
  NexusError   *error;
  int64         dinars = 0;

  if (!nexus_time_date_parse("2026-12-25", &start) || !nexus_time_date_from_days(nexus_time_date_to_days(start) + 14, &end)) {
    return 20;
  }

  if (end.year != 2027 || end.month != 1U || end.day != 8U) {
    return 21;
  }

  error = nexus_strings_decimal_parse("450.1255", 3U, &dinars);

  if (!nexus_program_errors_is_error(error, GLOBAL_NEXUS_STRINGS_ERROR_INVALID_NUMBER)) {
    return 22;
  }

  return 0;
}

/* A date written the ways people write one, as for the choices of a setting. */
static int example_shapes(void) {
  static const char *patterns[] = {"d mmm yyyy", "d mmmm yyyy", "dd-mm-yyyy", "dd/mm/yyyy", "dd.mm.yyyy", "mm/dd/yyyy", "yyyy-mm-dd"};
  static const char *texts[]    = {"6 Sep 2026", "6 September 2026", "06-09-2026", "06/09/2026", "06.09.2026", "09/06/2026", "2026-09-06"};
  NexusDateTime      date;
  char               text[NEXUS_TIME_DATE_SHAPE_TEXT_CAPACITY];
  uint32             shape;

  if (!nexus_time_date_parse("2026-09-06", &date) || NEXUS_ARRAY_SIZE_ELEMENTS(patterns) != (uint_large)NDS_COUNT) {
    return 30;
  }

  for (shape = 0U; shape < (uint32)NDS_COUNT; shape++) {
    if (nexus_time_date_shape_format(text, NEXUS_SIZEOF(text), date, (NexusDateShape)shape) != nexus_strings_string_length_get(texts[shape]) ||
        !nexus_strings_string_equals_nullable(text, texts[shape]) ||
        !nexus_strings_string_equals_nullable(nexus_time_date_shape_pattern((NexusDateShape)shape), patterns[shape])) {
      return 31;
    }
  }

  return 0;
}

/* The English name of a weekday, as for the choices of a setting. */
static int example_weekdays(void) {
  static const char *names[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
  uint32             weekday;

  if (NEXUS_ARRAY_SIZE_ELEMENTS(names) != (uint_large)NWD_COUNT) {
    return 40;
  }

  for (weekday = 0U; weekday < (uint32)NWD_COUNT; weekday++) {
    if (!nexus_strings_string_equals_nullable(nexus_time_weekday_name((NexusWeekday)weekday), names[weekday])) {
      return 41;
    }
  }

  return 0;
}

int main(void) {
  int result = example_read_and_write();

  if (result == 0) {
    result = example_schedule();
  }

  if (result == 0) {
    result = example_fine_control();
  }

  if (result == 0) {
    result = example_shapes();
  }

  if (result == 0) {
    result = example_weekdays();
  }

  return result;
}
