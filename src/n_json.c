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

#define NEXUS_JSON_TRUE               "true"
#define NEXUS_JSON_FALSE              "false"
#define NEXUS_JSON_NULL               "null"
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

/* Summary: a parser at the start of size bytes of text, with no fault. */
static NexusJsonParser n_json_parser_create(NexusDataArena *arena, const char *text, uint_large size) {
  NexusJsonParser parser;

  parser.arena          = arena;
  parser.text           = text;
  parser.size           = size;
  parser.position       = 0;
  parser.depth          = 0;
  parser.ok             = TRUE;
  parser.fault          = NULL;
  parser.fault_position = 0;

  return parser;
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

/* Summary: the bytes of the UTF-8 character that starts at at, or 0 when it is malformed. */
static uint32 n_json_utf8_length(const byte *at, uint_large left) {
  uint32 scalar;
  uint32 consumed = nexus_strings_utf8_decode(at, left, &scalar);

  return nexus_strings_utf8_is_valid(at, consumed) ? consumed : 0U;
}

/* Summary: refuses the first NUL byte or malformed UTF-8 sequence of the whole text, inside a string or not. */
static void n_json_encoding_check(NexusJsonParser *parser) {
  uint_large position;
  uint32     consumed;

  for (position = 0; position < parser->size; position += consumed) {
    const byte *at;
    uint_large  left;

    at   = (const byte *)parser->text + position;
    left = parser->size - position;

    if (*at == 0) {
      n_json_refuse(parser, position, "embedded NUL");

      return;
    }

    consumed = n_json_utf8_length(at, left);

    if (consumed == 0) {
      n_json_refuse(parser, position, "invalid UTF-8");

      return;
    }
  }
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

    digit = parser->position < parser->size ? nexus_strings_character_hex_value(parser->text[parser->position]) : -1;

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

  for (;;) {
    char value;

    if (!parser->ok || parser->position >= parser->size || parser->text[parser->position] == '"') {
      break;
    }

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

  for (;; parser->position++) {
    if (parser->position >= parser->size || !nexus_strings_character_is_digit(parser->text[parser->position])) {
      break;
    }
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

  uint_large start;
  uint_large integer_start;
  uint_large integer_length;
  uint_large fraction_start;
  uint_large fraction_length;
  uint_large length;

  int64   exponent;
  boolean negative_exponent;
  boolean written_as_integer;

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

  for (i = 0;; i++) {
    if (first->text[i] == '\0' || first->text[i] != second->text[i]) {
      break;
    }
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
    return n_json_word(parser, NEXUS_JSON_TRUE, NJK_BOOLEAN, TRUE);
  }

  if (first == 'f') {
    return n_json_word(parser, NEXUS_JSON_FALSE, NJK_BOOLEAN, FALSE);
  }

  if (first == 'n') {
    return n_json_word(parser, NEXUS_JSON_NULL, NJK_NULL, FALSE);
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

  parser = n_json_parser_create(arena, text, size);
  value  = NULL;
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

boolean nexus_json_number_is_integer(const NexusJson *value) {
  uint_large i;

  if (value == NULL || value->kind != NJK_NUMBER) {
    return FALSE;
  }

  for (i = 0U;; i++) {
    if (value->text[i] == '\0' || value->text[i] == '.' || value->text[i] == 'e' || value->text[i] == 'E') {
      break;
    }
  }

  return value->text[i] == '\0';
}

int64 nexus_json_member_int64_get(const NexusJson *object, const char *key, int64 fallback) {
  const NexusJson *value = nexus_json_member_get(object, key);

  return nexus_json_number_is_integer(value) ? value->integer : fallback;
}

boolean nexus_json_int64_read(const NexusJson *value, int64 minimum, int64 maximum, int64 *out_number) {
  NEXUS_PROGRAM_PRECONDITION(out_number != NULL, "json_int64_read: NULL out_number");
  NEXUS_PROGRAM_PRECONDITION(minimum <= maximum, "json_int64_read: minimum above maximum");

  if (!nexus_json_number_is_integer(value) || value->integer < minimum || value->integer > maximum) {
    return FALSE;
  }

  *out_number = value->integer;

  return TRUE;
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

/* ---------------------------------------------------------------------------- */
/* WRITER                                                                       */
/* ---------------------------------------------------------------------------- */

#define NEXUS_JSON_WRITER_NUMBER_SIZE 32

static void n_json_writer_refuse(NexusJsonWriter *writer, const char *fault) {
  writer->_error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_JSON_ERROR_REFUSED, "%s", fault);
}

/* Summary: appends text as it stands, unless a failure is kept. */
static void n_json_writer_put(NexusJsonWriter *writer, const char *text) {
  NexusError *error;

  if (writer->_error != NULL) {
    return;
  }

  error = nexus_strings_string_builder_append(writer->_builder, text);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    writer->_error = error;
  }
}

/* Summary: appends text as a string literal, unless a failure is kept or the text is not UTF-8. */
static void n_json_writer_quoted(NexusJsonWriter *writer, const char *text) {
  NexusError *error;
  uint_large  size;
  uint_large  position;
  uint32      consumed;

  if (writer->_error != NULL) {
    return;
  }

  size = nexus_strings_string_length_get(text);

  for (position = 0; position < size; position += consumed) {
    consumed = n_json_utf8_length((const byte *)text + position, size - position);

    if (consumed == 0) {
      n_json_writer_refuse(writer, "invalid UTF-8");

      return;
    }
  }

  error = nexus_json_quote_append(writer->_builder, text);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    writer->_error = error;
  }
}

/* Summary: TRUE when the writer still writes; asserts that it was created. */
static boolean n_json_writer_live(const NexusJsonWriter *writer) {
  NEXUS_PROGRAM_PRECONDITION(writer != NULL && writer->_builder != NULL, "the JSON writer must come from nexus_json_writer_create");

  return writer->_error == NULL;
}

/* Summary: the bit of the open container in the level sets; 1 at the top level, where it says the value is written. */
static uint64 n_json_writer_level(const NexusJsonWriter *writer) {
  return (uint64)1 << (writer->_depth > 0 ? writer->_depth - 1 : 0);
}

/* Summary: asserts that a value may come here and writes the comma before it; FALSE once a failure is kept. */
static boolean n_json_writer_item_begin(NexusJsonWriter *writer) {
  uint64 level;

  if (!n_json_writer_live(writer)) {
    return FALSE;
  }

  level = n_json_writer_level(writer);

  if (writer->_depth == 0) {
    NEXUS_PROGRAM_PRECONDITION((writer->_filled_levels & level) == 0, "a JSON text holds one top-level value");
  } else if ((writer->_object_levels & level) != 0) {
    NEXUS_PROGRAM_PRECONDITION(writer->_keyed, "a value inside a JSON object needs a key");
    writer->_keyed = FALSE;
  } else if ((writer->_filled_levels & level) != 0) {
    n_json_writer_put(writer, ",");
  }

  writer->_filled_levels |= level;

  return writer->_error == NULL;
}

static void n_json_writer_container_begin(NexusJsonWriter *writer, boolean is_object) {
  uint64 level;

  if (!n_json_writer_item_begin(writer)) {
    return;
  }

  if (writer->_depth == NEXUS_JSON_DEPTH_MAX) {
    n_json_writer_refuse(writer, "nesting too deep");

    return;
  }

  writer->_depth++;
  level                  = n_json_writer_level(writer);
  writer->_object_levels = is_object ? writer->_object_levels | level : writer->_object_levels & ~level;
  writer->_filled_levels &= ~level;
  n_json_writer_put(writer, is_object ? "{" : "[");
}

static void n_json_writer_container_end(NexusJsonWriter *writer, boolean is_object) {
  if (!n_json_writer_live(writer)) {
    return;
  }

  NEXUS_PROGRAM_PRECONDITION(writer->_depth > 0 && ((writer->_object_levels & n_json_writer_level(writer)) != 0) == (is_object != FALSE) &&
                                 !writer->_keyed,
                             "unbalanced end of a JSON object or array");

  writer->_depth--;

  /* The outermost container leaves its own level behind: from here the bit says that the top value is written. */
  if (writer->_depth == 0) {
    writer->_filled_levels |= n_json_writer_level(writer);
  }

  n_json_writer_put(writer, is_object ? "}" : "]");
}

NexusJsonWriter nexus_json_writer_create(NexusStringBuilder *builder) {
  NexusJsonWriter writer;

  NEXUS_PROGRAM_PRECONDITION(builder != NULL, "builder must not be NULL");

  writer._builder       = builder;
  writer._error         = NULL;
  writer._depth         = 0;
  writer._object_levels = 0;
  writer._filled_levels = 0;
  writer._keyed         = FALSE;

  return writer;
}

void nexus_json_writer_object_begin(NexusJsonWriter *writer) {
  n_json_writer_container_begin(writer, TRUE);
}

void nexus_json_writer_object_end(NexusJsonWriter *writer) {
  n_json_writer_container_end(writer, TRUE);
}

void nexus_json_writer_array_begin(NexusJsonWriter *writer) {
  n_json_writer_container_begin(writer, FALSE);
}

void nexus_json_writer_array_end(NexusJsonWriter *writer) {
  n_json_writer_container_end(writer, FALSE);
}

void nexus_json_writer_key(NexusJsonWriter *writer, const char *key) {
  uint64 level;

  NEXUS_PROGRAM_PRECONDITION(key != NULL, "key must not be NULL");

  if (!n_json_writer_live(writer)) {
    return;
  }

  level = n_json_writer_level(writer);

  NEXUS_PROGRAM_PRECONDITION(writer->_depth > 0 && (writer->_object_levels & level) != 0 && !writer->_keyed,
                             "a JSON key belongs inside an object, before its value");

  if ((writer->_filled_levels & level) != 0) {
    n_json_writer_put(writer, ",");
  }

  n_json_writer_quoted(writer, key);
  n_json_writer_put(writer, ":");
  writer->_keyed = TRUE;
}

void nexus_json_writer_string(NexusJsonWriter *writer, const char *text) {
  NEXUS_PROGRAM_PRECONDITION(text != NULL, "text must not be NULL");

  if (n_json_writer_item_begin(writer)) {
    n_json_writer_quoted(writer, text);
  }
}

void nexus_json_writer_int64(NexusJsonWriter *writer, int64 value) {
  char digits[NEXUS_JSON_WRITER_NUMBER_SIZE];

  if (n_json_writer_item_begin(writer)) {
    (void)stbsp_snprintf(digits, NEXUS_JSON_WRITER_NUMBER_SIZE, "%lld", value);
    n_json_writer_put(writer, digits);
  }
}

void nexus_json_writer_uint64(NexusJsonWriter *writer, uint64 value) {
  char digits[NEXUS_JSON_WRITER_NUMBER_SIZE];

  if (!n_json_writer_item_begin(writer)) {
    return;
  }

  if (value > (uint64)INT64_MAX_VAL) {
    n_json_writer_refuse(writer, "an integer outside int64");

    return;
  }

  (void)stbsp_snprintf(digits, NEXUS_JSON_WRITER_NUMBER_SIZE, "%llu", value);
  n_json_writer_put(writer, digits);
}

void nexus_json_writer_boolean(NexusJsonWriter *writer, boolean value) {
  if (n_json_writer_item_begin(writer)) {
    n_json_writer_put(writer, value ? NEXUS_JSON_TRUE : NEXUS_JSON_FALSE);
  }
}

void nexus_json_writer_null(NexusJsonWriter *writer) {
  if (n_json_writer_item_begin(writer)) {
    n_json_writer_put(writer, NEXUS_JSON_NULL);
  }
}

/* Summary: TRUE when the text reads back as value, bit for bit. */
static boolean n_json_writer_real_reads_back(const char *digits, real64 value) {
  real64      read;
  NexusError *error = nexus_strings_string_to_real64(digits, &read);

  return error->code == GLOBAL_NEXUS_ERROR_SUCCESS && nexus_memory_bytes_equal(&read, &value, NEXUS_SIZEOF(value)) ? TRUE : FALSE;
}

/*
Summary: tries the text of precision digits that is one step further from zero than the nearest.
Description: below a power of two the doubles lie twice as close as above it, so the nearest decimal can fall just
  outside on the narrow side while the next one reads back.
*/
static boolean n_json_writer_real_try_further(char *digits, real64 value, int32 precision) {
  uint_large last;

  (void)stbsp_snprintf(digits, NEXUS_JSON_WRITER_NUMBER_SIZE, "%.*e", (int)(precision - 1), value);
  last = nexus_memory_bytes_find(digits, nexus_strings_string_length_get(digits), (byte)'e') - 1U;

  /* Carry over the nines; past the first digit the shorter precision has already been tried. */
  for (;; last--) {
    if (digits[last] == '9') {
      digits[last] = '0';
    } else if (digits[last] != '.') {
      break;
    }

    if (last == 0U || digits[last - 1U] == '-') {
      return FALSE;
    }
  }

  digits[last]++;

  return n_json_writer_real_reads_back(digits, value);
}

/* Summary: rewrites an exponent such as "e+05" as "e5", which JSON reads the same. */
static void n_json_writer_exponent_compact(char *digits) {
  uint_large length = nexus_strings_string_length_get(digits);
  uint_large from   = nexus_memory_bytes_find(digits, length, (byte)'e');
  uint_large target;

  if (from == length) {
    return;
  }

  from++;
  target = from;

  if (digits[from] == '-') {
    from++;
    target++;
  } else if (digits[from] == '+') {
    from++;
  }

  for (; digits[from] == '0' && digits[from + 1U] != '\0'; from++) {
  }

  nexus_memory_bytes_move(digits + from, digits + target, length - from + 1U);
}

/* Summary: the shortest text of a finite value that reads back as it. */
static void n_json_writer_real_format(char *digits, real64 value) {
  char        plain[NEXUS_JSON_WRITER_NUMBER_SIZE];
  const char *exponent;
  int32       precision;
  int32       magnitude = 0;

  /* 17 significant digits tell every double apart. */
  for (precision = 1; precision < 17; precision++) {
    (void)stbsp_snprintf(digits, NEXUS_JSON_WRITER_NUMBER_SIZE, "%.*g", (int)precision, value);

    if (n_json_writer_real_reads_back(digits, value) || n_json_writer_real_try_further(digits, value, precision)) {
      break;
    }
  }

  if (precision == 17) {
    (void)stbsp_snprintf(digits, NEXUS_JSON_WRITER_NUMBER_SIZE, "%.17g", value);
  }

  n_json_writer_exponent_compact(digits);
  exponent = nexus_strings_string_find(digits, "e");

  if (exponent == NULL || exponent[1] == '-') {
    return;
  }

  for (exponent++; *exponent != '\0'; exponent++) {
    magnitude = (magnitude * 10) + (*exponent - '0');
  }

  /* With few digits %g writes 100 as 1e2: the digits that reach the decimal point can be no longer. */
  if (magnitude < 17) {
    (void)stbsp_snprintf(plain, NEXUS_JSON_WRITER_NUMBER_SIZE, "%.*g", (int)(magnitude + 1), value);

    if (n_json_writer_real_reads_back(plain, value) && nexus_strings_string_length_get(plain) <= nexus_strings_string_length_get(digits)) {
      nexus_memory_bytes_copy(plain, digits, NEXUS_SIZEOF(plain));
    }
  }
}

void nexus_json_writer_real64(NexusJsonWriter *writer, real64 value) {
  char digits[NEXUS_JSON_WRITER_NUMBER_SIZE];

  if (!n_json_writer_item_begin(writer)) {
    return;
  }

  if (value != value || value > REAL64_MAX_VAL || value < -REAL64_MAX_VAL) {
    n_json_writer_refuse(writer, "a number that is not finite");

    return;
  }

  n_json_writer_real_format(digits, value);
  n_json_writer_put(writer, digits);
}

/* Summary: writes a number's own text, refusing what nexus_json_parse would not read as one number. */
static void n_json_writer_number_text(NexusJsonWriter *writer, NexusDataArena *arena, const char *text) {
  NexusJsonParser parser;

  NEXUS_PROGRAM_PRECONDITION(text != NULL, "a JSON number value needs its text");

  if (!n_json_writer_item_begin(writer)) {
    return;
  }

  parser = n_json_parser_create(arena, text, nexus_strings_string_length_get(text));
  (void)n_json_number(&parser);

  if (!parser.ok || parser.position != parser.size) {
    n_json_writer_refuse(writer, "a number text that is not a JSON number");

    return;
  }

  n_json_writer_put(writer, text);
}

/* Summary: writes the tree; stops at the first failure, which also ends a tree that holds itself. */
static void n_json_writer_tree(NexusJsonWriter *writer, NexusDataArena *arena, const NexusJson *value) {
  uint32 i;

  NEXUS_PROGRAM_PRECONDITION(value != NULL, "value must not be NULL");

  if (!n_json_writer_live(writer)) {
    return;
  }

  switch (value->kind) {
  case NJK_NULL:
    nexus_json_writer_null(writer);
    break;
  case NJK_BOOLEAN:
    nexus_json_writer_boolean(writer, value->boolean_value);
    break;
  case NJK_NUMBER:
    n_json_writer_number_text(writer, arena, value->text);
    break;
  case NJK_STRING:
    nexus_json_writer_string(writer, value->text);
    break;
  case NJK_ARRAY:
  case NJK_OBJECT:
    n_json_writer_container_begin(writer, value->kind == NJK_OBJECT);

    for (i = 0; i < value->count && n_json_writer_live(writer); i++) {
      if (value->kind == NJK_OBJECT) {
        nexus_json_writer_key(writer, value->keys[i]);
      }

      n_json_writer_tree(writer, arena, value->items[i]);
    }

    n_json_writer_container_end(writer, value->kind == NJK_OBJECT);
    break;
  default:
    NEXUS_PROGRAM_PANIC("unknown JSON value kind");
    break;
  }
}

void nexus_json_writer_value(NexusJsonWriter *writer, const NexusJson *value) {
  NexusDataArena arena;

  /* Holds what the parser allocates while it checks the numbers. */
  nexus_data_arena_initialize(&arena);
  n_json_writer_tree(writer, &arena, value);
  nexus_data_arena_release(&arena);
}

NexusError *nexus_json_writer_finish(NexusJsonWriter *writer) {
  if (!n_json_writer_live(writer)) {
    return writer->_error;
  }

  NEXUS_PROGRAM_PRECONDITION(writer->_depth == 0 && (writer->_filled_levels & 1U) != 0,
                             "finish needs one complete JSON value: nothing open, something written");

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

void nexus_json_writer_member_int8_array(NexusJsonWriter *writer, const char *key, const int8 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_int8_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_int8(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_int16_array(NexusJsonWriter *writer, const char *key, const int16 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_int16_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_int16(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_int32_array(NexusJsonWriter *writer, const char *key, const int32 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_int32_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_int32(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_int64_array(NexusJsonWriter *writer, const char *key, const int64 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_int64_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_int64(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_uint8_array(NexusJsonWriter *writer, const char *key, const uint8 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_uint8_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_uint8(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_uint16_array(NexusJsonWriter *writer, const char *key, const uint16 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_uint16_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_uint16(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_uint32_array(NexusJsonWriter *writer, const char *key, const uint32 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_uint32_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_uint32(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_uint64_array(NexusJsonWriter *writer, const char *key, const uint64 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_uint64_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_uint64(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_real32_array(NexusJsonWriter *writer, const char *key, const real32 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_real32_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_real32(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_real64_array(NexusJsonWriter *writer, const char *key, const real64 *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_real64_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_real64(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_boolean_array(NexusJsonWriter *writer, const char *key, const boolean *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_boolean_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_boolean(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}

void nexus_json_writer_member_string_array(NexusJsonWriter *writer, const char *key, const char *const *values, uint_large count) {
  uint_large index;

  NEXUS_PROGRAM_PRECONDITION(values != NULL || count == 0U, "json_writer_member_string_array: NULL values");
  nexus_json_writer_key(writer, key);
  nexus_json_writer_array_begin(writer);

  for (index = 0U; index < count; index++) {
    nexus_json_writer_string(writer, values[index]);
  }

  nexus_json_writer_array_end(writer);
}
