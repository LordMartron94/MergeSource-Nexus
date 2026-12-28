#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include "../nexus.h"

NexusError *nexus_strings_string_append(char *string, uint_large capacity, const char *text) {
  uint_large length;
  uint_large text_length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && text != NULL, "string_append: NULL arguments");
  NEXUS_PROGRAM_PRECONDITION(capacity > 0, "string_append: capacity must be positive");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  NEXUS_PROGRAM_PRECONDITION(length < capacity, "string_append: destination is not terminated within capacity");

  text_length = nexus_strings_string_length_get(text);

  if (text_length > capacity - length - 1) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string_append: capacity exceeded");
  }

  nexus_memory_bytes_move(text, string + length, text_length + 1);

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_append_formatted(char *string, uint_large capacity, const char *format, ...) {
  uint_large length;

  va_list args;
  int     required_length;
  int     written_length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && format != NULL, "string_append_formatted: NULL arguments");
  NEXUS_PROGRAM_PRECONDITION(capacity > 0, "string_append_formatted: capacity must be positive");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  NEXUS_PROGRAM_PRECONDITION(length < capacity, "string_append_formatted: destination is not terminated within capacity");

  NEXUS_PROGRAM_PRECONDITION((uintptr_t)format < (uintptr_t)string ? (uintptr_t)string - (uintptr_t)format > nexus_strings_string_length_get(format)
                                                                   : (uintptr_t)format - (uintptr_t)string >= capacity,
                             "string_append_formatted: format overlaps destination storage");

  va_start(args, format);
  required_length = stbsp_vsnprintf(NULL, 0, format, args);
  va_end(args);

  NEXUS_PROGRAM_PRECONDITION(required_length >= 0 && required_length < INT32_MAX_VAL, "string_append_formatted: formatted length is out of range");

  if ((uint_large)required_length > capacity - length - 1) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string_append_formatted: capacity exceeded");
  }

  va_start(args, format);
  written_length = stbsp_vsnprintf(string + length, required_length + 1, format, args);
  va_end(args);

  NEXUS_PROGRAM_POSTCONDITION(written_length == required_length, "string_append_formatted: formatted length changed between passes");
  (void)written_length;

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_append_character(char *string, uint_large capacity, char character) {
  uint_large length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "string_append_character: NULL string");
  NEXUS_PROGRAM_PRECONDITION(capacity > 0, "string_append_character: capacity must be positive");
  NEXUS_PROGRAM_PRECONDITION(character != '\0', "string_append_character: character must not be NUL");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  NEXUS_PROGRAM_PRECONDITION(length < capacity, "string_append_character: destination is not terminated within capacity");

  if (capacity - length <= 1) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string_append_character: capacity exceeded");
  }

  string[length]     = character;
  string[length + 1] = '\0';

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_replace_all(char *string, uint_large capacity, const char *substring, const char *replacement) {
  uint_large  length;
  uint_large  substring_length;
  uint_large  replacement_length;
  uint_large  match_count;
  uint_large  growth;
  uint_large  prefix_length;
  const char *read_cursor;
  const char *match;
  char       *write_cursor;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && substring != NULL && replacement != NULL, "string_replace_all: NULL arguments");
  NEXUS_PROGRAM_PRECONDITION(capacity > 0, "string_replace_all: capacity must be positive");
  NEXUS_PROGRAM_PRECONDITION(substring[0] != '\0', "string_replace_all: substring must not be empty");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  NEXUS_PROGRAM_PRECONDITION(length < capacity, "string_replace_all: destination is not terminated within capacity");

  substring_length   = nexus_strings_string_length_get(substring);
  replacement_length = nexus_strings_string_length_get(replacement);

  NEXUS_PROGRAM_PRECONDITION((uintptr_t)substring < (uintptr_t)string ? (uintptr_t)string - (uintptr_t)substring > substring_length
                                                                      : (uintptr_t)substring - (uintptr_t)string >= capacity,
                             "string_replace_all: substring overlaps destination storage");
  NEXUS_PROGRAM_PRECONDITION((uintptr_t)replacement < (uintptr_t)string ? (uintptr_t)string - (uintptr_t)replacement > replacement_length
                                                                        : (uintptr_t)replacement - (uintptr_t)string >= capacity,
                             "string_replace_all: replacement overlaps destination storage");

  match_count = 0;
  read_cursor = string;

  while ((match = nexus_strings_string_find(read_cursor, substring)) != NULL) {
    match_count++;
    read_cursor = match + substring_length;
  }

  if (match_count == 0) {
    return &nexus_program_errors_success;
  }

  growth = 0;

  if (replacement_length > substring_length) {
    growth = replacement_length - substring_length;

    /* Check before multiplying so the size calculation cannot wrap. */
    if (match_count > (capacity - length - 1) / growth) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string_replace_all: capacity exceeded");
    }

    growth *= match_count;
  }

  /* Shift once to make room for every expansion. Forward rewriting then never
     overtakes unread input, even when replacement contains substring itself. */
  if (growth > 0) {
    nexus_memory_bytes_move(string, string + growth, length + 1);
  }

  read_cursor  = string + growth;
  write_cursor = string;

  while ((match = nexus_strings_string_find(read_cursor, substring)) != NULL) {
    prefix_length = (uint_large)(match - read_cursor);
    nexus_memory_bytes_move(read_cursor, write_cursor, prefix_length);
    write_cursor += prefix_length;
    nexus_memory_bytes_copy(replacement, write_cursor, replacement_length);
    write_cursor += replacement_length;
    read_cursor = match + substring_length;
  }

  nexus_memory_bytes_move(read_cursor, write_cursor, nexus_strings_string_length_get(read_cursor) + 1);

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_replace_all_formatted(char *string, uint_large capacity, const char *substring, const char *format, ...) {
  uint_large  length;
  uint_large  substring_length;
  uint_large  replacement_length;
  uint_large  match_count;
  uint_large  growth;
  uint_large  prefix_length;
  const char *read_cursor;
  const char *match;
  const char *replacement;
  char       *write_cursor;
  char        next_character;

  va_list args;
  int     required_length;
  int     written_length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && substring != NULL && format != NULL, "string_replace_all_formatted: NULL arguments");
  NEXUS_PROGRAM_PRECONDITION(capacity > 0, "string_replace_all_formatted: capacity must be positive");
  NEXUS_PROGRAM_PRECONDITION(substring[0] != '\0', "string_replace_all_formatted: substring must not be empty");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  NEXUS_PROGRAM_PRECONDITION(length < capacity, "string_replace_all_formatted: destination is not terminated within capacity");

  substring_length = nexus_strings_string_length_get(substring);

  NEXUS_PROGRAM_PRECONDITION((uintptr_t)substring < (uintptr_t)string ? (uintptr_t)string - (uintptr_t)substring > substring_length
                                                                      : (uintptr_t)substring - (uintptr_t)string >= capacity,
                             "string_replace_all_formatted: substring overlaps destination storage");
  NEXUS_PROGRAM_PRECONDITION((uintptr_t)format < (uintptr_t)string ? (uintptr_t)string - (uintptr_t)format > nexus_strings_string_length_get(format)
                                                                   : (uintptr_t)format - (uintptr_t)string >= capacity,
                             "string_replace_all_formatted: format overlaps destination storage");

  match_count = 0;
  read_cursor = string;

  while ((match = nexus_strings_string_find(read_cursor, substring)) != NULL) {
    match_count++;
    read_cursor = match + substring_length;
  }

  if (match_count == 0) {
    return &nexus_program_errors_success;
  }

  va_start(args, format);
  required_length = stbsp_vsnprintf(NULL, 0, format, args);
  va_end(args);

  NEXUS_PROGRAM_PRECONDITION(required_length >= 0 && required_length < INT32_MAX_VAL,
                             "string_replace_all_formatted: formatted length is out of range");

  replacement_length = (uint_large)required_length;
  growth             = 0;

  if (replacement_length > substring_length) {
    growth = replacement_length - substring_length;

    if (match_count > (capacity - length - 1) / growth) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string_replace_all_formatted: capacity exceeded");
    }

    growth *= match_count;
  }

  if (growth > 0) {
    nexus_memory_bytes_move(string, string + growth, length + 1);
  }

  read_cursor   = string + growth;
  write_cursor  = string;
  match         = nexus_strings_string_find(read_cursor, substring);
  prefix_length = (uint_large)(match - read_cursor);
  nexus_memory_bytes_move(read_cursor, write_cursor, prefix_length);
  write_cursor += prefix_length;
  replacement    = write_cursor;
  read_cursor    = match + substring_length;
  next_character = *read_cursor;

  va_start(args, format);
  written_length = stbsp_vsnprintf(write_cursor, required_length + 1, format, args);
  va_end(args);

  NEXUS_PROGRAM_POSTCONDITION(written_length == required_length, "string_replace_all_formatted: formatted length changed between passes");
  (void)written_length;

  write_cursor += replacement_length;

  /* The formatter writes a terminator. Where output catches up with unread
     input, preserve that byte so the next search still sees the original. */
  if (write_cursor == read_cursor) {
    *write_cursor = next_character;
  }

  while ((match = nexus_strings_string_find(read_cursor, substring)) != NULL) {
    prefix_length = (uint_large)(match - read_cursor);
    nexus_memory_bytes_move(read_cursor, write_cursor, prefix_length);
    write_cursor += prefix_length;
    nexus_memory_bytes_copy(replacement, write_cursor, replacement_length);
    write_cursor += replacement_length;
    read_cursor = match + substring_length;
  }

  nexus_memory_bytes_move(read_cursor, write_cursor, nexus_strings_string_length_get(read_cursor) + 1);

  return &nexus_program_errors_success;
}

boolean nexus_strings_string_starts_with(const char *string, const char *prefix) {
  return strncmp(string, prefix, strlen(prefix)) == 0;
}

boolean nexus_strings_string_ends_with(const char *string, const char *suffix) {
  uint64 string_length = nexus_strings_string_length_get(string);
  uint64 suffix_length = nexus_strings_string_length_get(suffix);

  if (suffix_length > string_length)

    return 0;

  return strcmp(string + (string_length - suffix_length), suffix) == 0;
}

boolean nexus_strings_string_contains(const char *string, const char *substring) {
  return strstr(string, substring) != NULL;
}

static char n_strings_ascii_lower(char character) {
  if (character >= 'A' && character <= 'Z') {
    return (char)(character + ('a' - 'A'));
  }

  return character;
}

boolean nexus_strings_string_contains_ignoring_case(const char *string, const char *substring) {
  uint_large start;

  NEXUS_PROGRAM_PRECONDITION(string != NULL && substring != NULL, "string_contains_ignoring_case: NULL arguments");

  for (start = 0; substring[0] == '\0' || string[start] != '\0'; start++) {
    uint_large index;

    for (index = 0; substring[index] != '\0' && n_strings_ascii_lower(string[start + index]) == n_strings_ascii_lower(substring[index]); index++) {
    }

    if (substring[index] == '\0') {
      return TRUE;
    }
  }

  return FALSE;
}

int32 nexus_strings_string_compare(const char *left, const char *right) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(left != NULL && right != NULL, "string_compare: NULL arguments");

  for (index = 0U;; index++) {
    if (left[index] == '\0' || left[index] != right[index]) {
      break;
    }
  }

  return (int32)(byte)left[index] - (int32)(byte)right[index];
}

uint_large nexus_strings_string_array_find(const char *const *strings, uint_large count, const char *string) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(strings != NULL || count == 0U, "strings_string_array_find: NULL strings");
  NEXUS_PROGRAM_PRECONDITION(string != NULL, "strings_string_array_find: NULL string");

  for (index = 0U; index < count; index++) {
    if (nexus_strings_string_equals(strings[index], string)) {
      break;
    }
  }

  return index;
}

int32 nexus_strings_string_pointer_compare(const void *left, const void *right, void *user_data) {
  (void)user_data;

  return nexus_strings_string_compare(*(const char *const *)left, *(const char *const *)right);
}

boolean nexus_strings_string_equals_nullable(const char *left, const char *right) {
  if (left == NULL || right == NULL) {
    return left == right;
  }

  return nexus_strings_string_equals(left, right);
}

int32 nexus_strings_string_compare_ignoring_case(const char *left, const char *right) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(left != NULL && right != NULL, "string_compare_ignoring_case: NULL arguments");

  for (index = 0; left[index] != '\0' && right[index] != '\0'; index++) {
    char first;
    char second;

    first  = n_strings_ascii_lower(left[index]);
    second = n_strings_ascii_lower(right[index]);

    if (first != second) {
      return (byte)first < (byte)second ? -1 : 1;
    }
  }

  if (left[index] == right[index]) {
    return 0;
  }

  return left[index] == '\0' ? -1 : 1;
}

uint_large nexus_strings_string_length_get_bounded(const char *string, uint_large capacity) {
  uint_large length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "string_length_get_bounded: NULL string");

  for (length = 0; length < capacity && string[length] != '\0'; length++) {
  }

  return length;
}

const char *nexus_strings_string_whitespace_skip(const char *string) {
  NEXUS_PROGRAM_PRECONDITION(string != NULL, "string_whitespace_skip: NULL string");

  for (; *string == ' ' || (*string >= '\t' && *string <= '\r'); string++) {
  }

  return string;
}

boolean nexus_strings_string_equals_ignoring_whitespace(const char *left, const char *right) {
  NEXUS_PROGRAM_PRECONDITION(left != NULL && right != NULL, "string_equals_ignoring_whitespace: NULL arguments");

  for (;; left++, right++) {
    left  = nexus_strings_string_whitespace_skip(left);
    right = nexus_strings_string_whitespace_skip(right);

    if (*left != *right) {
      return FALSE;
    }

    if (*left == '\0') {
      return TRUE;
    }
  }
}

uint_large nexus_strings_string_identifier_length_get(const char *string) {
  uint_large length;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "string_identifier_length_get: NULL string");

  for (length = 0;; length++) {
    char character = string[length];

    if (character != '_' && !(character >= 'a' && character <= 'z') && !(character >= 'A' && character <= 'Z') &&
        !(character >= '0' && character <= '9')) {
      return length;
    }
  }
}

const char *nexus_strings_string_find(const char *string, const char *substring) {
  return strstr(string, substring);
}

const char *nexus_strings_string_find_last(const char *string, const char *substring) {
  const char *cursor     = string;
  const char *last_match = NULL;

  if (*substring == '\0')

    return string + nexus_strings_string_length_get(string);

  while ((cursor = strstr(cursor, substring)) != NULL) {
    last_match = cursor;
    ++cursor;
  }

  return last_match;
}

static NexusError *_nexus_strings_string_builder_ensure_capacity(NexusStringBuilder *builder, uint_large additional_length) {
  uint_large  required_capacity;
  uint_large  new_capacity;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("_nexus_strings_string_builder_ensure_capacity");

  required_capacity = builder->length + additional_length + 1; /* +1 for the null terminator. */

  /* A growable builder starts with no buffer and its capacity is only the hint for the first allocation, so a missing buffer always needs one. */
  if (builder->buffer != NULL && required_capacity <= builder->capacity) {
    NEXUS_PROGRAM_CONTEXT_POP();

    return &nexus_program_errors_success;
  }

  if (builder->mode == NSBM_FIXED) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "string builder capacity exceeded: need %llu, have %llu",
                                        (unsigned long long)required_capacity, (unsigned long long)builder->capacity);
    NEXUS_PROGRAM_CONTEXT_POP();

    return error;
  }

  new_capacity = (builder->capacity == 0) ? 64 : builder->capacity;

  while (new_capacity < required_capacity) {
    NEXUS_PROGRAM_PRECONDITION_ALWAYS(new_capacity <= UINT_LARGE_MAX_VAL / 2, "string builder capacity growth overflowed");
    new_capacity *= 2;
  }

  if (builder->buffer == NULL) {
    builder->buffer = (char *)nexus_memory_allocate(new_capacity);
  } else {
    builder->buffer = (char *)nexus_memory_reallocate(builder->buffer, new_capacity);
  }

  builder->capacity = new_capacity;

  NEXUS_PROGRAM_CONTEXT_POP();

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_builder_append(NexusStringBuilder *builder, const char *text) {
  uint_large  text_length;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_strings_string_builder_append");

  text_length = nexus_strings_string_length_get(text);

  error = _nexus_strings_string_builder_ensure_capacity(builder, text_length);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();

    return error;
  }

  nexus_memory_bytes_copy(text, builder->buffer + builder->length, text_length);
  builder->length += text_length;
  builder->buffer[builder->length] = '\0';

  NEXUS_PROGRAM_CONTEXT_POP();

  return &nexus_program_errors_success;
}

NexusError *nexus_strings_string_builder_append_formatted(NexusStringBuilder *builder, const char *format, ...) {
  va_list     args;
  int         required_length;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_strings_string_builder_append_formatted");

  /* Two independent va_start/va_end pairs on this function's own "..." -- not a reuse of one
     va_list, so no va_copy is needed (see nexus.h's STRINGS section note on why a shared
     va_list can't be walked twice under this project's -std=c89). */
  va_start(args, format);
  required_length = stbsp_vsnprintf(NULL, 0, format, args);
  va_end(args);

  NEXUS_PROGRAM_PRECONDITION(required_length >= 0, "string_builder_append_formatted: stbsp_vsnprintf reported a negative required length");

  error = _nexus_strings_string_builder_ensure_capacity(builder, (uint_large)required_length);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();

    return error;
  }

  va_start(args, format);
  (void)stbsp_vsnprintf(builder->buffer + builder->length, (int)((uint_large)required_length + 1), format, args);
  va_end(args);

  builder->length += (uint_large)required_length;

  NEXUS_PROGRAM_CONTEXT_POP();

  return &nexus_program_errors_success;
}

static const char *const n_strings_bytes_units[]    = {"B", "KiB", "MiB", "GiB", "TiB"};
static const char *const n_strings_quantity_units[] = {"", "K", "M", "G", "T"};

/*
Summary: internal -- shared tiered-unit scaling behind bytes_format/quantity_format's f_real variants (dividing by base until magnitude fits one digit group, or the last unit is reached).
*/
static NexusStringFormatResult _nexus_strings_scaled_quantity_format(char *string, uint_large max_string_length, f_real value, uint32 decimal_places,
                                                                     real64 base, const char *const *unit_suffixes, uint32 unit_count) {
  real64  magnitude;
  uint32  tier;
  boolean is_negative;

  if (decimal_places > 9) {
    decimal_places = 9;
  }

  if (!nexus_real_is_finite(value)) {
    if (value != value) {
      return nexus_strings_string_format_with_truncation(string, max_string_length, "NaN");
    }

    return nexus_strings_string_format_with_truncation(string, max_string_length, (value > 0) ? "Inf" : "-Inf");
  }

  is_negative = value < 0;
  magnitude   = is_negative ? -(real64)value : (real64)value;

  tier = 0;

  while (magnitude >= base && tier + 1 < unit_count) {
    magnitude /= base;
    tier++;
  }

  return nexus_strings_string_format_with_truncation(string, max_string_length, "%s%.*f%s", is_negative ? "-" : "", (int)decimal_places, magnitude,
                                                     unit_suffixes[tier]);
}

NexusStringFormatResult nexus_strings_bytes_format(char *string, uint_large max_string_length, uint64 byte_count) {
  return _nexus_strings_scaled_quantity_format(string, max_string_length, (f_real)byte_count, 2, 1024.0, n_strings_bytes_units,
                                               NEXUS_SIZEOF(n_strings_bytes_units) / NEXUS_SIZEOF(n_strings_bytes_units[0]));
}

NexusStringFormatResult nexus_strings_bytes_format_f_real(char *string, uint_large max_string_length, f_real byte_count) {
  return _nexus_strings_scaled_quantity_format(string, max_string_length, byte_count, 2, 1024.0, n_strings_bytes_units,
                                               NEXUS_SIZEOF(n_strings_bytes_units) / NEXUS_SIZEOF(n_strings_bytes_units[0]));
}

NexusStringFormatResult nexus_strings_quantity_format(char *string, uint_large max_string_length, uint64 value) {
  return _nexus_strings_scaled_quantity_format(string, max_string_length, (f_real)value, 3, 1000.0, n_strings_quantity_units,
                                               NEXUS_SIZEOF(n_strings_quantity_units) / NEXUS_SIZEOF(n_strings_quantity_units[0]));
}

NexusStringFormatResult nexus_strings_quantity_format_f_real(char *string, uint_large max_string_length, f_real value, uint32 decimal_places) {
  return _nexus_strings_scaled_quantity_format(string, max_string_length, value, decimal_places, 1000.0, n_strings_quantity_units,
                                               NEXUS_SIZEOF(n_strings_quantity_units) / NEXUS_SIZEOF(n_strings_quantity_units[0]));
}

NexusStringFormatResult nexus_strings_percent_format_f_real(char *string, uint_large max_string_length, f_real percent_value, uint32 decimal_places) {
  if (decimal_places > 9) {
    decimal_places = 9;
  }

  if (!nexus_real_is_finite(percent_value)) {
    if (percent_value != percent_value) {
      return nexus_strings_string_format_with_truncation(string, max_string_length, "NaN%%");
    }

    return nexus_strings_string_format_with_truncation(string, max_string_length, (percent_value > 0) ? "Inf%%" : "-Inf%%");
  }

  return nexus_strings_string_format_with_truncation(string, max_string_length, "%.*f%%", (int)decimal_places, (real64)percent_value);
}

/* ---------------------------------------------------------------------------- */
/* EDIT DISTANCE AND SUGGESTIONS                                                 */
/* ---------------------------------------------------------------------------- */

#define NEXUS_STRINGS_DISTANCE_LENGTH_MAX 255

uint32 nexus_strings_string_edit_distance(const char *left, const char *right) {
  uint32    *matrix;
  uint_large width;
  uint_large left_length;
  uint_large right_length;
  uint_large i;
  uint_large j;
  uint32     cost;
  uint32     best;

  NEXUS_PROGRAM_PRECONDITION(left != NULL && right != NULL, "strings must not be NULL");

  left_length  = nexus_strings_string_length_get(left);
  right_length = nexus_strings_string_length_get(right);

  if (left_length > NEXUS_STRINGS_DISTANCE_LENGTH_MAX || right_length > NEXUS_STRINGS_DISTANCE_LENGTH_MAX) {
    return 0xFFFFFFFFU;
  }

  width  = right_length + 1;
  matrix = (uint32 *)nexus_memory_allocate((left_length + 1) * width * NEXUS_SIZEOF(uint32));

  for (i = 0; i <= left_length; i++) {
    matrix[i * width] = (uint32)i;
  }

  for (j = 0; j <= right_length; j++) {
    matrix[j] = (uint32)j;
  }

  for (i = 1; i <= left_length; i++) {
    for (j = 1; j <= right_length; j++) {
      cost = left[i - 1] == right[j - 1] ? 0 : 1;
      best = matrix[(i - 1) * width + (j - 1)] + cost;

      if (matrix[(i - 1) * width + (j)] + 1 < best) {
        best = matrix[(i - 1) * width + (j)] + 1;
      }

      if (matrix[(i)*width + (j - 1)] + 1 < best) {
        best = matrix[(i)*width + (j - 1)] + 1;
      }

      if (i > 1 && j > 1 && left[i - 1] == right[j - 2] && left[i - 2] == right[j - 1] && matrix[(i - 2) * width + (j - 2)] + 1 < best) {
        best = matrix[(i - 2) * width + (j - 2)] + 1;
      }

      matrix[(i)*width + (j)] = best;
    }
  }

  best = matrix[left_length * width + right_length];
  nexus_memory_deallocate(matrix);

  return best;
}

const char *nexus_strings_string_closest(const char *name, const char *const *candidates, uint_large count) {
  const char *best;
  uint32      best_distance;
  uint32      distance;
  uint32      limit;
  uint_large  length;
  uint_large  i;

  NEXUS_PROGRAM_PRECONDITION(name != NULL && (candidates != NULL || count == 0), "arguments must not be NULL");

  length = nexus_strings_string_length_get(name);
  limit  = (uint32)(length / 3);

  if (limit < 1) {
    limit = 1;
  } else if (limit > 3) {
    limit = 3;
  }

  best          = NULL;
  best_distance = limit + 1;

  for (i = 0; i < count; i++) {
    if (length >= 3 && nexus_strings_string_length_get(candidates[i]) > length && nexus_strings_string_starts_with(candidates[i], name)) {
      distance = 1;
    } else {
      distance = nexus_strings_string_edit_distance(name, candidates[i]);
    }

    if (distance <= limit && distance < best_distance) {
      best          = candidates[i];
      best_distance = distance;
    }
  }

  return best;
}

uint32 nexus_strings_utf8_encode(uint32 value, byte *out) {
  NEXUS_PROGRAM_PRECONDITION(out != NULL, "out must not be NULL");

  if (value < 0x80) {
    out[0] = (byte)value;

    return 1;
  }

  if (value < 0x800) {
    out[0] = (byte)(0xC0 | (value >> 6));
    out[1] = (byte)(0x80 | (value & 0x3F));

    return 2;
  }

  if (value < 0x10000) {
    out[0] = (byte)(0xE0 | (value >> 12));
    out[1] = (byte)(0x80 | ((value >> 6) & 0x3F));
    out[2] = (byte)(0x80 | (value & 0x3F));

    return 3;
  }

  out[0] = (byte)(0xF0 | (value >> 18));
  out[1] = (byte)(0x80 | ((value >> 12) & 0x3F));
  out[2] = (byte)(0x80 | ((value >> 6) & 0x3F));
  out[3] = (byte)(0x80 | (value & 0x3F));

  return 4;
}

uint32 nexus_strings_utf8_decode(const byte *text, uint_large length, uint32 *out_value) {
  uint32 value;
  uint32 continuations;
  uint32 low;
  uint32 high;
  uint32 index;
  byte   lead;

  NEXUS_PROGRAM_PRECONDITION(text != NULL && out_value != NULL, "text and out_value must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(length > 0U, "length must be at least 1");

  lead       = text[0];
  *out_value = 0xFFFDU;

  if (lead < 0x80U) {
    *out_value = lead;

    return 1U;
  }

  /* The lead byte fixes the length, and narrows the second byte against overlong forms, surrogates and values too large. */
  low  = 0x80U;
  high = 0xBFU;

  if (lead >= 0xC2U && lead <= 0xDFU) {
    continuations = 1U;
    value         = lead & 0x1FU;
  } else if (lead >= 0xE0U && lead <= 0xEFU) {
    continuations = 2U;
    value         = lead & 0x0FU;
    low           = lead == 0xE0U ? 0xA0U : low;
    high          = lead == 0xEDU ? 0x9FU : high;
  } else if (lead >= 0xF0U && lead <= 0xF4U) {
    continuations = 3U;
    value         = lead & 0x07U;
    low           = lead == 0xF0U ? 0x90U : low;
    high          = lead == 0xF4U ? 0x8FU : high;
  } else {
    return 1U;
  }

  for (index = 1U; index <= continuations; index++) {
    if ((uint_large)index >= length || text[index] < low || text[index] > high) {
      return index;
    }

    value = (value << 6U) | (text[index] & 0x3FU);
    low   = 0x80U;
    high  = 0xBFU;
  }

  *out_value = value;

  return continuations + 1U;
}

NexusError *nexus_strings_string_builder_append_bytes(NexusStringBuilder *builder, const byte *bytes, uint_large size) {
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(builder != NULL && (bytes != NULL || size == 0U), "builder and nonempty source are required");

  if (size >= UINT_LARGE_MAX_VAL - builder->length) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, "String builder length overflow");
  }

  error = _nexus_strings_string_builder_ensure_capacity(builder, size);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return NEXUS_PROGRAM_ERRORS_FORWARD(error);
  }

  if (size != 0U) {
    nexus_memory_bytes_copy(bytes, builder->buffer + builder->length, size);
  }

  builder->length += size;
  builder->buffer[builder->length] = '\0';

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

char *nexus_strings_string_duplicate(const char *string) {
  uint_large size;
  char      *copy;

  if (string == NULL) {
    return NULL;
  }

  size = nexus_strings_string_length_get(string) + 1U;
  copy = (char *)nexus_memory_allocate(size);

  nexus_memory_bytes_copy(string, copy, size);

  return copy;
}

boolean nexus_strings_utf8_is_valid(const void *text, uint_large size) {
  const byte *bytes = (const byte *)text;
  uint_large  position;
  uint32      consumed;

  NEXUS_PROGRAM_PRECONDITION(text != NULL || size == 0U, "text must not be NULL");

  for (position = 0U; position < size; position += consumed) {
    const byte *at = bytes + position;
    uint32      scalar;

    consumed = nexus_strings_utf8_decode(at, size - position, &scalar);

    /* The decoder answers U+FFFD for what is malformed; the character itself is written EF BF BD. */
    if (scalar == 0xFFFDU && !(consumed == 3U && at[0] == 0xEFU)) {
      return FALSE;
    }
  }

  return TRUE;
}

boolean nexus_strings_bytes_equal_ignoring_case(const char *text, uint_large size, const char *string) {
  uint_large i;

  NEXUS_PROGRAM_PRECONDITION((text != NULL || size == 0U) && string != NULL, "text and string must not be NULL");

  for (i = 0U; i < size; i++) {
    if (string[i] == '\0' || tolower((unsigned char)text[i]) != tolower((unsigned char)string[i])) {
      return FALSE;
    }
  }

  return string[size] == '\0' ? TRUE : FALSE;
}

void nexus_strings_string_builder_push_bytes(NexusStringBuilder *builder, const void *bytes, uint_large size) {
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(builder != NULL && builder->mode == NSBM_GROWABLE, "a growable builder is needed");

  error = nexus_strings_string_builder_append_bytes(builder, (const byte *)bytes, size);
  NEXUS_PROGRAM_CHECK(error);
}

/* A decimal amount with no decimals, and one with a point: the sign, the whole part, then the decimals at their count. */
static const char n_strings_decimal_minus[]        = "-";
static const char n_strings_decimal_whole_format[] = "%s%llu";
static const char n_strings_decimal_point_format[] = "%s%llu.%0*llu";

uint64 nexus_strings_decimal_unit(uint32 scale) {
  uint64 unit = 1U;
  uint32 index;

  NEXUS_PROGRAM_PRECONDITION(scale <= NEXUS_STRINGS_DECIMAL_SCALE_MAX, "decimal_unit: scale is above the maximum");

  for (index = 0U; index < scale; index++) {
    unit *= 10U;
  }

  return unit;
}

NexusError *nexus_strings_decimal_parse(const char *string, uint32 scale, int64 *out_units) {
  const char *digits;

  uint64 magnitude = 0U;
  uint64 limit;
  uint64 digit;
  uint32 decimals = 0U;
  uint32 missing;
  uint32 index;

  boolean is_negative;
  boolean is_past_limit = FALSE;
  boolean has_point     = FALSE;
  boolean has_digits;
  boolean has_decimals;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "decimal_parse: string is NULL");
  NEXUS_PROGRAM_PRECONDITION(out_units != NULL, "decimal_parse: out_units is NULL");
  NEXUS_PROGRAM_PRECONDITION(scale <= NEXUS_STRINGS_DECIMAL_SCALE_MAX, "decimal_parse: scale is above the maximum");

  is_negative = string[0] == '-';
  digits      = string + (is_negative ? 1 : 0);
  limit       = ((uint64)1U << 63U) - (is_negative ? 0U : 1U);

  /* The whole text is read even past the limit, so that a malformed one is reported as malformed. */
  for (index = 0U; digits[index] != '\0'; index++) {
    if (digits[index] == '.' && !has_point && index > 0U) {
      has_point = TRUE;
      continue;
    }

    if (!nexus_strings_character_is_digit(digits[index])) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_INVALID_NUMBER, "decimal_parse: not a decimal amount");
    }

    decimals += has_point ? 1U : 0U;
    digit = (uint64)(digits[index] - '0');

    if (is_past_limit || magnitude > (limit - digit) / 10U) {
      is_past_limit = TRUE;
    } else {
      magnitude = (magnitude * 10U) + digit;
    }
  }

  has_digits   = index > 0U;
  has_decimals = !has_point || decimals > 0U;

  if (!has_digits || !has_decimals || decimals > scale) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_INVALID_NUMBER, "decimal_parse: not a decimal amount of this scale");
  }

  missing = scale - decimals;

  if (is_past_limit || magnitude > limit / nexus_strings_decimal_unit(missing)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE, "decimal_parse: the amount does not fit int64");
  }

  magnitude *= nexus_strings_decimal_unit(missing);

  /* -2^63 has no positive int64, so a negative magnitude is negated one short and then lowered. */
  *out_units = is_negative && magnitude > 0U ? -(int64)(magnitude - 1U) - 1 : (int64)magnitude;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

uint_large nexus_strings_decimal_format(char *string, uint_large max_string_length, int64 units, uint32 scale) {
  uint64      magnitude;
  uint64      unit;
  const char *sign;
  int         written;

  NEXUS_PROGRAM_PRECONDITION(string != NULL, "decimal_format: string is NULL");
  NEXUS_PROGRAM_PRECONDITION(max_string_length > 0U, "decimal_format: max_string_length is zero");
  NEXUS_PROGRAM_PRECONDITION(scale <= NEXUS_STRINGS_DECIMAL_SCALE_MAX, "decimal_format: scale is above the maximum");

  sign      = units < 0 ? n_strings_decimal_minus : "";
  magnitude = nexus_int64_magnitude(units);
  unit      = nexus_strings_decimal_unit(scale);

  if (scale == 0U) {
    written = stbsp_snprintf(string, (int)max_string_length, n_strings_decimal_whole_format, sign, magnitude);
  } else {
    written = stbsp_snprintf(string, (int)max_string_length, n_strings_decimal_point_format, sign, magnitude / unit, (int)scale, magnitude % unit);
  }

  return (uint_large)written;
}
