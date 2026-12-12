#include <nexus.h>

/* Reading reals at the edges of their range. */
int main(void) {
  real64 wide   = 0.0;
  real32 narrow = 0.0f;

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
