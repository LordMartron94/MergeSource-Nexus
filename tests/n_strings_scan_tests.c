#include <nexus.h>

/* Scanning text: bounded length, whitespace and identifier runs. */
int main(void) {
  static const char unterminated[3] = {'a', 'b', 'c'};
  const char       *text            = " \t\n\v\f\rx ";

  if (nexus_strings_string_length_get_bounded(unterminated, 3U) != 3U || nexus_strings_string_length_get_bounded("ab", 8U) != 2U ||
      nexus_strings_string_length_get_bounded("", 0U) != 0U) {
    return 1;
  }

  if (nexus_strings_string_whitespace_skip(text) != text + 6 || *nexus_strings_string_whitespace_skip("  ") != '\0') {
    return 2;
  }

  if (!nexus_strings_string_equals_ignoring_whitespace("const char *", "const  char*") || !nexus_strings_string_equals_ignoring_whitespace("", " ") ||
      nexus_strings_string_equals_ignoring_whitespace("int", "int *") || nexus_strings_string_equals_ignoring_whitespace("ab", "ac")) {
    return 3;
  }

  if (nexus_strings_string_identifier_length_get("a_Z09 b") != 5U || nexus_strings_string_identifier_length_get("*a") != 0U ||
      nexus_strings_string_identifier_length_get("") != 0U) {
    return 4;
  }

  if (NEXUS_SIZEOF_OR_ZERO(void) != 0U || NEXUS_SIZEOF_OR_ZERO(void *) != NEXUS_SIZEOF(void *) || NEXUS_SIZEOF_OR_ZERO(uint32) != 4U) {
    return 5;
  }

  return 0;
}
