#include <nexus.h>

/* The ends of int64, spelled without a long long literal. */
#define DECIMAL_TEST_MAX ((int64)(((uint64)1U << 63U) - 1U))
#define DECIMAL_TEST_MIN (-DECIMAL_TEST_MAX - 1)

/* A sum that does not fit is refused and leaves the result alone. */
static int checked_add_test(void) {
  int64 sum = 7;

  if (!nexus_int64_add(2, -5, &sum) || sum != -3) {
    return 102;
  }

  if (!nexus_int64_add(INT64_MAX_VAL, INT64_MIN_VAL, &sum) || sum != -1) {
    return 103;
  }

  if (nexus_int64_add(INT64_MAX_VAL, 1, &sum) || nexus_int64_add(INT64_MIN_VAL, -1, &sum) || sum != -1) {
    return 104;
  }

  return 0;
}

/* Decimal amounts as whole units of 10^-scale: what is read, what is refused and why, and what is written. */
static int decimal_amounts_test(void) {
  static const char  *texts[]  = {"12.34", "12.5", "12", "-0.05", "0", "007.10", "-0", "1.234", "5", "92233720368547758.07", "-92233720368547758.08"};
  static const uint32 scales[] = {2U, 2U, 2U, 2U, 0U, 2U, 2U, 3U, 18U, 2U, 2U};
  static const int64  units[]  = {1234, 1250, 1200, -5, 0, 710, 0, 1234, (int64)1000000000 * 1000000000 * 5, DECIMAL_TEST_MAX, DECIMAL_TEST_MIN};
  static const char  *others[] = {"", "-", ".5", "5.", "+5", " 5", "5 ", "1,50", "1 000", "1e3", "--1", "1.2.3", "12.345", "12.340"};
  static const char  *large[]  = {"92233720368547758.08", "-92233720368547758.09", "99999999999999999999999999"};
  char                text[NEXUS_STRINGS_DECIMAL_TEXT_CAPACITY];
  int64               value;
  uint32              index;

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(texts); index++) {
    value = 7;

    if (nexus_strings_decimal_parse(texts[index], scales[index], &value)->code != GLOBAL_NEXUS_ERROR_SUCCESS || value != units[index]) {
      return 20;
    }
  }

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(others); index++) {
    value = 7;

    if (nexus_strings_decimal_parse(others[index], 2U, &value)->code != GLOBAL_NEXUS_STRINGS_ERROR_INVALID_NUMBER || value != 7) {
      return 21;
    }
  }

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(large); index++) {
    value = 7;

    if (nexus_strings_decimal_parse(large[index], 2U, &value)->code != GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE || value != 7) {
      return 22;
    }
  }

  if (nexus_strings_decimal_format(text, NEXUS_SIZEOF(text), 1234, 2U) != 5U || !nexus_strings_string_equals_nullable(text, "12.34")) {
    return 23;
  }

  if (nexus_strings_decimal_format(text, NEXUS_SIZEOF(text), -5, 2U) != 5U || !nexus_strings_string_equals_nullable(text, "-0.05")) {
    return 24;
  }

  if (nexus_strings_decimal_format(text, NEXUS_SIZEOF(text), -120, 0U) != 4U || !nexus_strings_string_equals_nullable(text, "-120")) {
    return 25;
  }

  if (nexus_strings_decimal_format(text, NEXUS_SIZEOF(text), DECIMAL_TEST_MIN, 18U) != 21U ||
      !nexus_strings_string_equals_nullable(text, "-9.223372036854775808")) {
    return 26;
  }

  /* A short buffer holds what fits, and the length needed is given. */
  if (nexus_strings_decimal_format(text, 4U, 1234, 2U) != 5U || !nexus_strings_string_equals_nullable(text, "12.")) {
    return 27;
  }

  if (nexus_strings_decimal_unit(0U) != 1U || nexus_strings_decimal_unit(18U) != (uint64)1000000000U * 1000000000U) {
    return 100;
  }

  if (nexus_int64_magnitude(-5) != 5U || nexus_int64_magnitude(INT64_MIN_VAL) != (uint64)1U << 63U) {
    return 101;
  }

  return checked_add_test();
}

/* Reading reals at the edges of their range. */
int main(void) {
  real64 wide    = 0.0;
  real32 narrow  = 0.0f;
  int    decimal = decimal_amounts_test();

  if (decimal != 0) {
    return decimal;
  }

  /* The smallest denormals are values, though the C library reports a range error for them. */
  if (nexus_strings_string_to_real64("4.9406564584124654e-324", &wide)->code != GLOBAL_NEXUS_ERROR_SUCCESS || !(wide > 0.0)) {
    return 1;
  }

  if (nexus_strings_string_to_real64("-4.9406564584124654e-324", &wide)->code != GLOBAL_NEXUS_ERROR_SUCCESS || !(wide < 0.0)) {
    return 2;
  }

  if (nexus_strings_string_to_real32("1.40129846e-45", &narrow)->code != GLOBAL_NEXUS_ERROR_SUCCESS || !(narrow > 0.0f)) {
    return 3;
  }

  /* A value lost to zero, or past the largest, is not. */
  if (nexus_strings_string_to_real64("1e-999", &wide)->code != GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE) {
    return 4;
  }

  if (nexus_strings_string_to_real64("1e999", &wide)->code != GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE) {
    return 5;
  }

  if (nexus_strings_string_to_real32("1e39", &narrow)->code != GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE) {
    return 6;
  }

  return 0;
}
