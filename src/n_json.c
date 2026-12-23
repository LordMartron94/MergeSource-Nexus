#include "../nexus.h"

typedef struct NexusJsonParser {
  NexusDataArena *arena;
  const char     *text;
  uint_large      size;
  uint_large      position;
  uint32          depth;
  boolean         ok;
  const char     *fault;
  uint_large      fault_position;
} NexusJsonParser;

/* An object's key and the byte its opening quote is at. */
typedef struct NexusJsonKey {
  const char *text;
  uint_large  position;
} NexusJsonKey;

#define NEXUS_JSON_DEPTH_MAX          64
#define NEXUS_JSON_EXPONENT_LIMIT     ((int64)1000000000 * 100000000)
#define NEXUS_JSON_EXPONENT_TEXT_SIZE 32

/* Summary: records the first fault; later ones follow from it. */
static void n_json_refuse(NexusJsonParser *parser, uint_large position, const char *fault) {
  if (!parser->ok) {
    return;
  }

  parser->ok             = FALSE;
  parser->fault          = fault;
  parser->fault_position = position;
}

static void n_json_blank_skip(NexusJsonParser *parser) {
  while (parser->position < parser->size && (parser->text[parser->position] == ' ' || parser->text[parser->position] == '\t' ||
                                             parser->text[parser->position] == '\n' || parser->text[parser->position] == '\r')) {
    parser->position++;
  }
}

static NexusJson *n_json_new(NexusJsonParser *parser, NexusJsonKind kind) {
  NexusJson *value;

  value       = (NexusJson *)nexus_data_arena_allocate(parser->arena, NEXUS_SIZEOF(*value));
  value->kind = kind;

  return value;
}

/* Summary: refuses the first NUL byte or malformed UTF-8 sequence of the whole text, inside a string or not. */
static void n_json_encoding_check(NexusJsonParser *parser) {
  uint_large position;
  uint32     consumed;
  uint32     scalar;

  for (position = 0; position < parser->size; position += consumed) {
    const byte *at;
    uint_large  left;

    at   = (const byte *)parser->text + position;
    left = parser->size - position;

    if (*at == 0) {
      n_json_refuse(parser, position, "embedded NUL");

      return;
    }

    consumed = nexus_strings_utf8_decode(at, left, &scalar);

    /* The decoder answers U+FFFD for what is malformed; the character itself is written EF BF BD. */
    if (scalar == 0xFFFD && !(consumed == 3 && at[0] == 0xEF)) {
      n_json_refuse(parser, position, "invalid UTF-8");

      return;
    }
  }
}

static int32 n_json_hex(char value) {
  if (value >= '0' && value <= '9') {
    return value - '0';
  }

  if (value >= 'a' && value <= 'f') {
    return value - 'a' + 10;
  }

  if (value >= 'A' && value <= 'F') {
    return value - 'A' + 10;
  }

  return -1;
}

/* Summary: the UTF-16 unit of the \uXXXX escape whose backslash is at the position, which moves past it. */
static uint32 n_json_unit(NexusJsonParser *parser) {
  uint_large start;
  uint32     unit;
  uint32     i;

  start = parser->position;
  parser->position += 2;
  unit = 0;

  for (i = 0; i < 4; i++) {
    int32 digit;

    digit = parser->position < parser->size ? n_json_hex(parser->text[parser->position]) : -1;

    if (digit < 0) {
      n_json_refuse(parser, start, "unknown escape");

      return 0;
    }

    unit = (unit << 4) | (uint32)digit;
    parser->position++;
  }

  return unit;
}

/* Summary: the scalar of a \u escape, a surrogate pair taken together. */
static uint32 n_json_scalar(NexusJsonParser *parser) {
  uint_large start;
  uint32     scalar;
  uint32     low;

  start  = parser->position;
  scalar = n_json_unit(parser);

  if (!parser->ok) {
    return 0;
  }

  if (scalar == 0) {
    n_json_refuse(parser, start, "embedded NUL");

    return 0;
  }

  if (scalar < 0xD800 || scalar > 0xDFFF) {
    return scalar;
  }

  low = 0;

  if (scalar <= 0xDBFF && parser->position + 1 < parser->size && parser->text[parser->position] == '\\' &&
      parser->text[parser->position + 1] == 'u') {
    low = n_json_unit(parser);
  }

  if (low < 0xDC00 || low > 0xDFFF) {
    n_json_refuse(parser, start, "broken surrogate");

    return 0;
  }

  return 0x10000 + ((scalar - 0xD800) << 10) + (low - 0xDC00);
}

/* Summary: a quoted string, decoded to UTF-8 into the arena. */
static const char *n_json_string(NexusJsonParser *parser) {
  char      *out;
  uint_large length;
  uint_large end;

  parser->position++;

  /* The decoded text is never longer than the written one, so its own extent bounds it. */
  for (end = parser->position; end < parser->size && parser->text[end] != '"'; end++) {
    if (parser->text[end] == '\\') {
      end++;
    }
  }

  end    = end < parser->size ? end : parser->size;
  out    = (char *)nexus_data_arena_allocate(parser->arena, end - parser->position + 1);
  length = 0;

  for (; parser->ok && parser->position < parser->size && parser->text[parser->position] != '"';) {
    char value;

    value = parser->text[parser->position];

    if ((byte)value < 0x20) {
      n_json_refuse(parser, parser->position, "raw control character");
      break;
    }

    if (value != '\\') {
      out[length++] = value;
      parser->position++;
      continue;
    }

    if (parser->position + 1 >= parser->size) {
      parser->position = parser->size;
      break;
    }

    value = parser->text[parser->position + 1];

    if (value == 'u') {
      byte   encoded[4];
      uint32 encoded_length;
      uint32 scalar;

      scalar = n_json_scalar(parser);

      if (parser->ok) {
        encoded_length = nexus_strings_utf8_encode(scalar, encoded);
        nexus_memory_bytes_copy(encoded, out + length, encoded_length);
        length += encoded_length;
      }

      continue;
    }

    switch (value) {
    case '"':
    case '\\':
    case '/':
      out[length++] = value;
      break;
    case 'n':
      out[length++] = '\n';
      break;
    case 't':
      out[length++] = '\t';
      break;
    case 'r':
      out[length++] = '\r';
      break;
    case 'b':
      out[length++] = '\b';
      break;
    case 'f':
      out[length++] = '\f';
      break;
    default:
      n_json_refuse(parser, parser->position, "unknown escape");
      break;
    }

    parser->position += 2;
  }

  if (parser->position >= parser->size) {
    n_json_refuse(parser, parser->size, "unterminated string");
  }

  if (!parser->ok) {
    return out;
  }

  parser->position++;
  out[length] = '\0';

  return out;
}

/* Summary: moves past a run of digits and returns its length; an empty run is refused. */
static uint_large n_json_digits_skip(NexusJsonParser *parser) {
  uint_large start;

  start = parser->position;

  for (; parser->position < parser->size && parser->text[parser->position] >= '0' && parser->text[parser->position] <= '9';) {
    parser->position++;
  }

  if (parser->position == start) {
    n_json_refuse(parser, start, "expected a digit");
  }

  return parser->position - start;
}

/*
Summary: a number: its text as written, the nearest double, and the integer when it has neither fraction nor exponent.
Description: the double is read from the digits with the point moved into the exponent ("12.50" as "1250e-2"), so the
  conversion does not depend on the numeric locale's decimal separator.
*/
static NexusJson *n_json_number(NexusJsonParser *parser) {
  NexusJson  *value;
  NexusError *error;
  char       *normalized;
  uint_large  start;
  uint_large  integer_start;
  uint_large  integer_length;
  uint_large  fraction_start;
  uint_large  fraction_length;
  uint_large  length;
  int64       exponent;
  boolean     negative_exponent;
  boolean     written_as_integer;

  value              = n_json_new(parser, NJK_NUMBER);
  start              = parser->position;
  fraction_start     = 0;
  fraction_length    = 0;
  exponent           = 0;
  negative_exponent  = FALSE;
  written_as_integer = TRUE;

  if (parser->text[parser->position] == '-') {
    parser->position++;
  }

  integer_start  = parser->position;
  integer_length = n_json_digits_skip(parser);

  if (integer_length > 1 && parser->text[integer_start] == '0') {
    n_json_refuse(parser, integer_start, "leading zero");
  }

  if (parser->ok && parser->position < parser->size && parser->text[parser->position] == '.') {
    parser->position++;
    written_as_integer = FALSE;
    fraction_start     = parser->position;
    fraction_length    = n_json_digits_skip(parser);
  }

  if (parser->ok && parser->position < parser->size && (parser->text[parser->position] == 'e' || parser->text[parser->position] == 'E')) {
    uint_large digit_start;
    uint_large i;

    parser->position++;
    written_as_integer = FALSE;

    if (parser->position < parser->size && (parser->text[parser->position] == '+' || parser->text[parser->position] == '-')) {
      negative_exponent = parser->text[parser->position] == '-';
      parser->position++;
    }

    digit_start = parser->position;
    (void)n_json_digits_skip(parser);

    /* Saturates far past the range of a double and far below the range of int64. */
    for (i = digit_start; i < parser->position; i++) {
      if (exponent < NEXUS_JSON_EXPONENT_LIMIT) {
        exponent = (exponent * 10) + (parser->text[i] - '0');
      }
    }
  }

  if (!parser->ok) {
    return value;
  }

  value->text = nexus_data_arena_text_copy(parser->arena, parser->text + start, parser->position - start);

  if (written_as_integer) {
    error = nexus_strings_string_to_int64(value->text, &value->integer);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      n_json_refuse(parser, start, "integer overflow");

      return value;
    }
  }

  if (negative_exponent) {
    exponent = -exponent;
  }

  length     = integer_start - start + integer_length;
  normalized = (char *)nexus_data_arena_allocate(parser->arena, length + fraction_length + NEXUS_JSON_EXPONENT_TEXT_SIZE);
  nexus_memory_bytes_copy(parser->text + start, normalized, length);

  if (fraction_length > 0) {
    nexus_memory_bytes_copy(parser->text + fraction_start, normalized + length, fraction_length);
    length += fraction_length;
  }

  (void)stbsp_snprintf(normalized + length, NEXUS_JSON_EXPONENT_TEXT_SIZE, "e%lld", exponent - (int64)fraction_length);

  error = nexus_strings_string_to_real64(normalized, &value->real);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    n_json_refuse(parser, start, "number out of range of a double");
  }

  return value;
}

static NexusJson *n_json_value(NexusJsonParser *parser);

/* Summary: keys by their bytes, equal keys by where they are written. */
static int32 n_json_key_compare(const void *left, const void *right, void *user_data) {
  const NexusJsonKey *first;
  const NexusJsonKey *second;
  uint_large          i;

  (void)user_data;
  first  = (const NexusJsonKey *)left;
  second = (const NexusJsonKey *)right;

  for (i = 0; first->text[i] != '\0' && first->text[i] == second->text[i]; i++) {
  }

  if (first->text[i] != second->text[i]) {
    return (byte)first->text[i] < (byte)second->text[i] ? -1 : 1;
  }

  if (first->position == second->position) {
    return 0;
  }

  return first->position < second->position ? -1 : 1;
}

/* Summary: refuses the earliest key that repeats one before it. Sorts the list, so its order is lost. */
static void n_json_keys_check(NexusJsonParser *parser, NexusDataList *keys) {
  const NexusJsonKey *sorted;
  uint_large          count;
  uint_large          repeated;
  uint_large          i;

  nexus_data_list_sort(keys, n_json_key_compare, NULL);
  sorted   = (const NexusJsonKey *)nexus_data_list_data_get_const(keys);
  count    = nexus_data_list_length_get(keys);
  repeated = parser->size;

  for (i = 1; i < count; i++) {
    if (sorted[i].position < repeated && nexus_strings_string_equals(sorted[i - 1].text, sorted[i].text)) {
      repeated = sorted[i].position;
    }
  }

  if (repeated < parser->size) {
    n_json_refuse(parser, repeated, "duplicate key");
  }
}

static NexusJson *n_json_container(NexusJsonParser *parser, boolean is_object) {
  NexusJson     *value;
  NexusDataList *items;
  NexusDataList *keys;
  char           close;
  uint_large     i;
  NexusJson    **item_array;
  const char   **key_array;

  value = n_json_new(parser, is_object ? NJK_OBJECT : NJK_ARRAY);
  items = nexus_data_list_create(NEXUS_EFFECTIVE_POINTER_SIZE_BYTES, 8);
  keys  = nexus_data_list_create(NEXUS_SIZEOF(NexusJsonKey), 8);
  close = is_object ? '}' : ']';
  parser->depth++;

  if (parser->depth > NEXUS_JSON_DEPTH_MAX) {
    n_json_refuse(parser, parser->position, "nesting too deep");
  }

  parser->position++;
  n_json_blank_skip(parser);

  if (parser->ok && parser->position < parser->size && parser->text[parser->position] == close) {
    parser->position++;
  } else {
    while (parser->ok) {
      NexusJsonKey key;

      n_json_blank_skip(parser);
      key.text     = NULL;
      key.position = parser->position;

      if (is_object) {
        if (parser->position >= parser->size || parser->text[parser->position] != '"') {
          n_json_refuse(parser, parser->position, "expected a key");
          break;
        }

        key.text = n_json_string(parser);
        n_json_blank_skip(parser);

        if (parser->position >= parser->size || parser->text[parser->position] != ':') {
          n_json_refuse(parser, parser->position, "expected ':'");
          break;
        }

        parser->position++;
        (void)nexus_data_list_append(keys, &key);
      }

      (void)nexus_data_list_append_pointer(items, n_json_value(parser));
      n_json_blank_skip(parser);

      if (parser->position < parser->size && parser->text[parser->position] == ',') {
        parser->position++;
        continue;
      }

      if (parser->position < parser->size && parser->text[parser->position] == close) {
        parser->position++;
        break;
      }

      n_json_refuse(parser, parser->position, is_object ? "expected ',' or '}'" : "expected ',' or ']'");
    }
  }

  parser->depth--;
  value->count = (uint32)nexus_data_list_length_get(items);
  item_array   = (NexusJson **)nexus_data_arena_allocate(parser->arena, (value->count + 1) * NEXUS_EFFECTIVE_POINTER_SIZE_BYTES);
  key_array    = (const char **)nexus_data_arena_allocate(parser->arena, (value->count + 1) * NEXUS_EFFECTIVE_POINTER_SIZE_BYTES);

  for (i = 0; i < nexus_data_list_length_get(items); i++) {
    item_array[i] = (NexusJson *)nexus_data_list_pointer_at(items, i);
  }

  for (i = 0; i < nexus_data_list_length_get(keys); i++) {
    key_array[i] = ((const NexusJsonKey *)nexus_data_list_data_get_const(keys))[i].text;
  }

  if (parser->ok && is_object) {
    n_json_keys_check(parser, keys);
  }

  value->items = item_array;
  value->keys  = key_array;
  nexus_data_list_destroy(items);
  nexus_data_list_destroy(keys);

  return value;
}

static NexusJson *n_json_word(NexusJsonParser *parser, const char *word, NexusJsonKind kind, boolean boolean_value) {
  uint_large length;
  NexusJson *value;

  length = nexus_strings_string_length_get(word);

  if (parser->position + length > parser->size || !nexus_memory_bytes_equal(parser->text + parser->position, word, length)) {
    n_json_refuse(parser, parser->position, "expected a value");

    return n_json_new(parser, NJK_NULL);
  }

  parser->position += length;
  value                = n_json_new(parser, kind);
  value->boolean_value = boolean_value;

  return value;
}

static NexusJson *n_json_value(NexusJsonParser *parser) {
  NexusJson *value;
  char       first;

  n_json_blank_skip(parser);

  if (!parser->ok || parser->position >= parser->size) {
    n_json_refuse(parser, parser->position, "expected a value");

    return n_json_new(parser, NJK_NULL);
  }

  first = parser->text[parser->position];

  if (first == '{' || first == '[') {
    return n_json_container(parser, first == '{');
  }

  if (first == '"') {
    value       = n_json_new(parser, NJK_STRING);
    value->text = n_json_string(parser);

    return value;
  }

  if (first == 't') {
    return n_json_word(parser, "true", NJK_BOOLEAN, TRUE);
  }

  if (first == 'f') {
    return n_json_word(parser, "false", NJK_BOOLEAN, FALSE);
  }

  if (first == 'n') {
    return n_json_word(parser, "null", NJK_NULL, FALSE);
  }

  if (first == '-' || (first >= '0' && first <= '9')) {
    return n_json_number(parser);
  }

  n_json_refuse(parser, parser->position, "expected a value");

  return n_json_new(parser, NJK_NULL);
}

NexusError *nexus_json_parse(NexusDataArena *arena, const char *text, uint_large size, const NexusJson **out_value) {
  NexusJsonParser parser;
  NexusJson      *value;

  NEXUS_PROGRAM_PRECONDITION(arena != NULL && out_value != NULL, "arena and out_value must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(text != NULL || size == 0U, "nonempty text must not be NULL");

  *out_value = NULL;

  parser.arena          = arena;
  parser.text           = text;
  parser.size           = size;
  parser.position       = 0;
  parser.depth          = 0;
  parser.ok             = TRUE;
  parser.fault          = NULL;
  parser.fault_position = 0;

  value = NULL;
  n_json_encoding_check(&parser);

  if (parser.ok) {
    value = n_json_value(&parser);
    n_json_blank_skip(&parser);
  }

  if (parser.ok && parser.position != parser.size) {
    n_json_refuse(&parser, parser.position, "trailing text");
  }

  if (!parser.ok) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_JSON_ERROR_REFUSED, "%s at byte %llu", parser.fault, (uint64)parser.fault_position);
  }

  *out_value = value;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

const NexusJson *nexus_json_member_get(const NexusJson *object, const char *key) {
  uint32 i;

  if (object == NULL || object->kind != NJK_OBJECT) {
    return NULL;
  }

  for (i = 0; i < object->count; i++) {
    if (nexus_strings_string_equals(object->keys[i], key)) {
      return object->items[i];
    }
  }

  return NULL;
}

const char *nexus_json_member_text_get(const NexusJson *object, const char *key) {
  const NexusJson *value;

  value = nexus_json_member_get(object, key);

  return value != NULL && value->kind == NJK_STRING ? value->text : NULL;
}

int64 nexus_json_member_integer_get(const NexusJson *object, const char *key, int64 fallback) {
  const NexusJson *value;
  uint_large       i;

  value = nexus_json_member_get(object, key);

  if (value == NULL || value->kind != NJK_NUMBER) {
    return fallback;
  }

  for (i = 0; value->text[i] != '\0'; i++) {
    if (value->text[i] == '.' || value->text[i] == 'e' || value->text[i] == 'E') {
      return fallback;
    }
  }

  return value->integer;
}

NexusError *nexus_json_quote_append(NexusStringBuilder *builder, const char *text) {
  NexusError *error;
  char        one[2];

  one[1] = '\0';
  error  = nexus_strings_string_builder_append(builder, "\"");

  for (; error == NEXUS_PROGRAM_ERROR_SUCCESS() && *text != '\0'; text++) {
    switch (*text) {
    case '"':
      error = nexus_strings_string_builder_append(builder, "\\\"");
      break;
    case '\\':
      error = nexus_strings_string_builder_append(builder, "\\\\");
      break;
    case '\n':
      error = nexus_strings_string_builder_append(builder, "\\n");
      break;
    case '\r':
      error = nexus_strings_string_builder_append(builder, "\\r");
      break;
    case '\t':
      error = nexus_strings_string_builder_append(builder, "\\t");
      break;
    default:
      if ((byte)*text < 0x20) {
        error = nexus_strings_string_builder_append_formatted(builder, "\\u%04x", (unsigned)(byte)*text);
      } else {
        one[0] = *text;
        error  = nexus_strings_string_builder_append(builder, one);
      }
      break;
    }
  }

  return error == NEXUS_PROGRAM_ERROR_SUCCESS() ? nexus_strings_string_builder_append(builder, "\"") : error;
}
