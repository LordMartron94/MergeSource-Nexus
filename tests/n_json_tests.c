#include <nexus.h>

/* Strict JSON reading: what is refused (with the fault and its byte) and what each accepted value holds. */

static int n_json_tests_failures = 0;

/* Expects a refusal saying message, with the out value cleared. */
static void n_json_tests_refused_sized(uint32 line, const char *text, uint_large size, const char *message) {
  NexusDataArena   arena;
  NexusJson        stale;
  const NexusJson *value;
  NexusError      *error;

  nexus_data_arena_initialize(&arena);
  value = &stale;
  error = nexus_json_parse(&arena, text, size, &value);

  if (error->code != GLOBAL_NEXUS_JSON_ERROR_REFUSED || value != NULL || !nexus_strings_string_equals(error->message, message)) {
    (void)nexus_stdio_stderr_write_formatted("line %u: expected refusal \"%s\", got \"%s\"\n", line, message,
                                             error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? "success" : error->message);
    n_json_tests_failures++;
  }

  nexus_data_arena_release(&arena);
  nexus_program_errors_pool_reset();
}

#define REFUSED(text, message) n_json_tests_refused_sized(__LINE__, (text), NEXUS_SIZEOF(text) - 1U, (message))

static void n_json_tests_structure(void) {
  REFUSED("[1] x", "trailing text at byte 4");
  REFUSED("{} {}", "trailing text at byte 3");
  REFUSED("", "expected a value at byte 0");
  REFUSED("[1,]", "expected a value at byte 3");
  REFUSED("tru", "expected a value at byte 0");
  REFUSED("{\"a\":}", "expected a value at byte 5");
  REFUSED("{1:2}", "expected a key at byte 1");
  REFUSED("{\"a\":1,}", "expected a key at byte 7");
  REFUSED("{\"a\" 1}", "expected ':' at byte 5");
  REFUSED("[1 2]", "expected ',' or ']' at byte 3");
  REFUSED("{\"a\":1 ", "expected ',' or '}' at byte 7");
}

/* Expects text to be one number holding integer, real and the text as written. */
static void n_json_tests_number(uint32 line, const char *text, int64 integer, real64 real) {
  NexusDataArena   arena;
  const NexusJson *value;
  NexusError      *error;

  nexus_data_arena_initialize(&arena);
  error = nexus_json_parse(&arena, text, nexus_strings_string_length_get(text), &value);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || value->kind != NJK_NUMBER || value->integer != integer ||
      !nexus_memory_bytes_equal(&value->real, &real, NEXUS_SIZEOF(real)) || !nexus_strings_string_equals(value->text, text)) {
    (void)nexus_stdio_stderr_write_formatted("line %u: number %s misread (%s)\n", line, text,
                                             error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? "value" : error->message);
    n_json_tests_failures++;
  }

  nexus_data_arena_release(&arena);
  nexus_program_errors_pool_reset();
}

#define NUMBER(text, integer, real) n_json_tests_number(__LINE__, (text), (integer), (real))

static void n_json_tests_numbers(void) {
  NexusDataArena   arena;
  const NexusJson *value;

  NUMBER("0", 0, 0.0);
  NUMBER("-0", 0, -0.0);
  NUMBER("1200", 1200, 1200.0);
  NUMBER("9223372036854775807", (int64)(~(uint64)0 >> 1), 9223372036854775807.0);
  NUMBER("-9223372036854775808", -(int64)(~(uint64)0 >> 1) - 1, -9223372036854775808.0);

  /* A fraction or an exponent leaves the integer field 0, also where the value is whole. */
  NUMBER("12.50", 0, 12.5);
  NUMBER("-0.1", 0, -0.1);
  NUMBER("1e3", 0, 1000.0);
  NUMBER("1E+03", 0, 1000.0);
  NUMBER("25e-1", 0, 2.5);
  NUMBER("1.0", 0, 1.0);
  NUMBER("123456789012345678901234567890.5", 0, 123456789012345678901234567890.5);
  NUMBER("0.1000000000000000055511151231257827021181583404541015625", 0, 0.1);
  NUMBER("9007199254740993.0", 0, 9007199254740992.0);
  NUMBER("1.7976931348623157e308", 0, 1.7976931348623157e308);
  NUMBER("4.9406564584124654e-324", 0, 4.9406564584124654e-324);
  NUMBER("0.000e999999999999999999999999", 0, 0.0);

  REFUSED("9223372036854775808", "integer overflow at byte 0");
  REFUSED("[-9223372036854775809]", "integer overflow at byte 1");
  REFUSED("1e309", "number out of range of a double at byte 0");
  REFUSED("-1e999999999999999999999999", "number out of range of a double at byte 0");
  REFUSED("[1e-400]", "number out of range of a double at byte 1");
  REFUSED("01", "leading zero at byte 0");
  REFUSED("[-007]", "leading zero at byte 2");
  REFUSED("00.5", "leading zero at byte 0");
  REFUSED("-", "expected a digit at byte 1");
  REFUSED("-a", "expected a digit at byte 1");
  REFUSED("1.", "expected a digit at byte 2");
  REFUSED("1.e3", "expected a digit at byte 2");
  REFUSED("1e", "expected a digit at byte 2");
  REFUSED("1e+", "expected a digit at byte 3");
  REFUSED(".5", "expected a value at byte 0");
  REFUSED("+1", "expected a value at byte 0");
  REFUSED("1.5.5", "trailing text at byte 3");

  /* The member lookup gives an integer only for a number written as one. */
  nexus_data_arena_initialize(&arena);

  if (nexus_json_parse(&arena, "{\"a\":12.5,\"b\":1e3,\"c\":-4}", 25U, &value)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
      nexus_json_member_int64_get(value, "a", 42) != 42 || nexus_json_member_int64_get(value, "b", 42) != 42 ||
      nexus_json_member_int64_get(value, "c", 42) != -4) {
    n_json_tests_failures++;
    (void)nexus_stdio_stderr_write_formatted("member integer lookup\n");
  }

  nexus_data_arena_release(&arena);
}

/* Expects text to be one string decoding to decoded. */
static void n_json_tests_string(uint32 line, const char *text, const char *decoded) {
  NexusDataArena   arena;
  const NexusJson *value;
  NexusError      *error;

  nexus_data_arena_initialize(&arena);
  error = nexus_json_parse(&arena, text, nexus_strings_string_length_get(text), &value);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || value->kind != NJK_STRING || !nexus_strings_string_equals(value->text, decoded)) {
    (void)nexus_stdio_stderr_write_formatted("line %u: string misread (%s)\n", line,
                                             error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? "value" : error->message);
    n_json_tests_failures++;
  }

  nexus_data_arena_release(&arena);
  nexus_program_errors_pool_reset();
}

#define STRING(text, decoded) n_json_tests_string(__LINE__, (text), (decoded))

static void n_json_tests_strings(void) {
  STRING("\"\"", "");
  STRING("\"a\\\"b\\\\c\\/d\\b\\f\\n\\r\\t\"", "a\"b\\c/d\b\f\n\r\t");
  STRING("\"\\u0041\\u00E9\\u20ac\\uFFFD\\uD83D\\uDE00\"", "A\xc3\xa9\xe2\x82\xac\xef\xbf\xbd\xf0\x9f\x98\x80");
  STRING("\"\xc3\xa9\xe2\x82\xac\xef\xbf\xbd\xf4\x8f\xbf\xbf\x7f\"", "\xc3\xa9\xe2\x82\xac\xef\xbf\xbd\xf4\x8f\xbf\xbf\x7f");

  REFUSED("\"a\\qb\"", "unknown escape at byte 2");
  REFUSED("\"\\'\"", "unknown escape at byte 1");
  REFUSED("\"\\u12g4\"", "unknown escape at byte 1");
  REFUSED("\"\\u12\"", "unknown escape at byte 1");
  REFUSED("\"\\u12", "unknown escape at byte 1");
  REFUSED("\"a\nb\"", "raw control character at byte 2");
  REFUSED("{\"\t\":1}", "raw control character at byte 2");
  REFUSED("\"\x1f\"", "raw control character at byte 1");

  REFUSED("\"\\uD800\"", "broken surrogate at byte 1");
  REFUSED("\"\\uDC00\"", "broken surrogate at byte 1");
  REFUSED("\"\\uD800x\"", "broken surrogate at byte 1");
  REFUSED("\"\\uD800\\n\"", "broken surrogate at byte 1");
  REFUSED("\"\\uD800\\u0041\"", "broken surrogate at byte 1");
  REFUSED("\"\\uD800\\uD800\"", "broken surrogate at byte 1");
  REFUSED("\"\\uD800\\uDC\"", "unknown escape at byte 7");

  /* Lone continuation, overlong forms, an encoded surrogate, past U+10FFFF, a cut sequence, inside and outside strings. */
  REFUSED("\"\x80\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xc0\xaf\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xe0\x80\xaf\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xed\xa0\x80\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xf4\x90\x80\x80\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xef\xbf\"", "invalid UTF-8 at byte 1");
  REFUSED("\"\xc3", "invalid UTF-8 at byte 1");
  REFUSED("\"\xff\"", "invalid UTF-8 at byte 1");
  REFUSED("[\xff]", "invalid UTF-8 at byte 1");

  REFUSED("\"a\0b\"", "embedded NUL at byte 2");
  REFUSED("[1,\0]", "embedded NUL at byte 3");
  REFUSED("1\0", "embedded NUL at byte 1");
  REFUSED("\"a\\u0000b\"", "embedded NUL at byte 2");

  REFUSED("\"abc", "unterminated string at byte 4");
  REFUSED("\"abc\\", "unterminated string at byte 5");
  REFUSED("\"abc\\\"", "unterminated string at byte 6");
}

static boolean n_json_tests_accepts(const char *text, uint_large size) {
  NexusDataArena   arena;
  const NexusJson *value;
  boolean          accepted;

  nexus_data_arena_initialize(&arena);
  accepted = nexus_json_parse(&arena, text, size, &value)->code == GLOBAL_NEXUS_ERROR_SUCCESS && value != NULL;
  nexus_data_arena_release(&arena);
  nexus_program_errors_pool_reset();

  return accepted;
}

static void n_json_tests_keys_and_depth(void) {
  NexusStringBuilder builder;
  char               text[200];
  uint32             i;

  REFUSED("{\"a\":1,\"a\":2}", "duplicate key at byte 7");
  REFUSED("{\"a\":1,\"\\u0061\":2}", "duplicate key at byte 7");
  REFUSED("{\"b\":1,\"a\":2,\"c\":3,\"a\":4,\"b\":5}", "duplicate key at byte 19");
  REFUSED("{\"\":1,\"\":2}", "duplicate key at byte 6");
  REFUSED("[{\"x\":{\"k\":1,\"k\":1}}]", "duplicate key at byte 13");

  /* The same key in different objects, and keys that only share a prefix, are not duplicates. */
  if (!n_json_tests_accepts("{\"a\":{\"a\":1},\"aa\":[{\"a\":1},{\"a\":2}],\"A\":0}", 42U)) {
    (void)nexus_stdio_stderr_write_formatted("distinct keys refused\n");
    n_json_tests_failures++;
  }

  /* 64 levels are read, the 65th bracket is refused. */
  for (i = 0; i < 64U; i++) {
    text[i]       = '[';
    text[64U + i] = ']';
  }

  if (!n_json_tests_accepts(text, 128U)) {
    (void)nexus_stdio_stderr_write_formatted("64 levels refused\n");
    n_json_tests_failures++;
  }

  for (i = 0; i < 65U; i++) {
    text[i]       = '[';
    text[65U + i] = ']';
  }

  n_json_tests_refused_sized(__LINE__, text, 130U, "nesting too deep at byte 64");

  /* Many members: the duplicate is still found, at its own byte. */
  builder = nexus_strings_string_builder_create_growable(16U);

  if (nexus_strings_string_builder_append(&builder, "{")->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    n_json_tests_failures++;
  }

  for (i = 0; i < 100000U; i++) {
    if (nexus_strings_string_builder_append_formatted(&builder, "\"k%06u\":\"v\",", i)->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      n_json_tests_failures++;
    }
  }

  if (nexus_strings_string_builder_append(&builder, "\"k000007\":0}")->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    n_json_tests_failures++;
  }

  n_json_tests_refused_sized(__LINE__, nexus_strings_string_builder_string_get(&builder),
                             nexus_strings_string_length_get(nexus_strings_string_builder_string_get(&builder)), "duplicate key at byte 1400001");
  nexus_strings_string_builder_destroy(&builder);
}

/* Summary: reads every field the value reaches, so the sanitizers see a wrong one; FALSE when a field is not as documented. */
static boolean n_json_tests_sound(const NexusJson *value) {
  uint32 i;

  if (value->kind == NJK_STRING) {
    return value->text != NULL && nexus_strings_string_length_get(value->text) < 256U;
  }

  if (value->kind == NJK_NUMBER) {
    return value->text != NULL && value->text[0] != '\0' && nexus_real_is_finite((f_real)value->real);
  }

  for (i = 0; i < value->count; i++) {
    if (value->kind == NJK_OBJECT && nexus_strings_string_length_get(value->keys[i]) >= 256U) {
      return FALSE;
    }

    if (!n_json_tests_sound(value->items[i])) {
      return FALSE;
    }
  }

  return TRUE;
}

/* Summary: finishes the writer and expects the builder to hold exactly expected, which the parser reads. */
static void n_json_tests_written(uint32 line, NexusJsonWriter *writer, NexusStringBuilder *builder, const char *expected) {
  NexusError *error;
  const char *text;

  error = nexus_json_writer_finish(writer);
  text  = nexus_strings_string_builder_string_get(builder);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || !nexus_strings_string_equals(text, expected) ||
      !n_json_tests_accepts(text, nexus_strings_string_length_get(text))) {
    (void)nexus_stdio_stderr_write_formatted("line %u: expected %s, wrote %s\n", line, expected, text);
    n_json_tests_failures++;
  }

  nexus_strings_string_builder_destroy(builder);
  nexus_program_errors_pool_reset();
}

#define WRITTEN(writer, builder, expected) n_json_tests_written(__LINE__, (writer), (builder), (expected))

static void n_json_tests_writer_shapes(void) {
  NexusStringBuilder builder;
  NexusJsonWriter    writer;

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_object_begin(&writer);
  nexus_json_writer_key(&writer, "s");
  nexus_json_writer_string(&writer, "a\"b\\c\n\x01\xc3\xa9");
  nexus_json_writer_key(&writer, "i\t");
  nexus_json_writer_array_begin(&writer);
  nexus_json_writer_int64(&writer, -(int64)(~(uint64)0 >> 1) - 1);
  nexus_json_writer_int64(&writer, (int64)(~(uint64)0 >> 1));
  nexus_json_writer_boolean(&writer, TRUE);
  nexus_json_writer_boolean(&writer, FALSE);
  nexus_json_writer_null(&writer);
  nexus_json_writer_object_begin(&writer);
  nexus_json_writer_object_end(&writer);
  nexus_json_writer_array_begin(&writer);
  nexus_json_writer_array_end(&writer);
  nexus_json_writer_array_end(&writer);
  nexus_json_writer_key(&writer, "o");
  nexus_json_writer_object_begin(&writer);
  nexus_json_writer_key(&writer, "");
  nexus_json_writer_int64(&writer, 0);
  nexus_json_writer_object_end(&writer);
  nexus_json_writer_object_end(&writer);
  WRITTEN(&writer, &builder,
          "{\"s\":\"a\\\"b\\\\c\\n\\u0001\xc3\xa9\",\"i\\t\":[-9223372036854775808,9223372036854775807,true,false,null,{},[]],"
          "\"o\":{\"\":0}}");

  /* A scalar is a whole document; what the builder already held stays in front of it. */
  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_string(&writer, "");
  WRITTEN(&writer, &builder, "\"\"");

  builder = nexus_strings_string_builder_create_growable(0U);

  if (nexus_strings_string_builder_append(&builder, " ")->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    n_json_tests_failures++;
  }

  writer = nexus_json_writer_create(&builder);
  nexus_json_writer_array_begin(&writer);
  nexus_json_writer_array_end(&writer);
  WRITTEN(&writer, &builder, " []");
}

/* Summary: the same value: kinds, every scalar field, the doubles bit for bit, and the members in order. */
static boolean n_json_tests_equal(const NexusJson *left, const NexusJson *right) {
  uint32 i;

  if (left->kind != right->kind || left->count != right->count || left->boolean_value != right->boolean_value || left->integer != right->integer ||
      !nexus_memory_bytes_equal(&left->real, &right->real, NEXUS_SIZEOF(left->real))) {
    return FALSE;
  }

  if (left->kind == NJK_STRING || left->kind == NJK_NUMBER) {
    return nexus_strings_string_equals(left->text, right->text);
  }

  for (i = 0; i < left->count; i++) {
    if (left->kind == NJK_OBJECT && !nexus_strings_string_equals(left->keys[i], right->keys[i])) {
      return FALSE;
    }

    if (!n_json_tests_equal(left->items[i], right->items[i])) {
      return FALSE;
    }
  }

  return TRUE;
}

/* Summary: TRUE when the value is written, read again and equal to itself. */
static boolean n_json_tests_round_trips(NexusDataArena *arena, const NexusJson *value) {
  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  const NexusJson   *again;
  const char        *text;
  boolean            same;

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_value(&writer, value);
  same = nexus_json_writer_finish(&writer)->code == GLOBAL_NEXUS_ERROR_SUCCESS;
  text = nexus_strings_string_builder_string_get(&builder);
  same = same && nexus_json_parse(arena, text, nexus_strings_string_length_get(text), &again)->code == GLOBAL_NEXUS_ERROR_SUCCESS &&
         n_json_tests_equal(value, again);
  nexus_strings_string_builder_destroy(&builder);

  return same;
}

/* Each member call writes what nexus_json_writer_key and the value call after it write. */
static void n_json_tests_writer_members(void) {
  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  NexusDataArena     arena;
  const NexusJson   *value;
  static const char  document[] = "[1,\"two\"]";

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_object_begin(&writer);
  nexus_json_writer_member_string(&writer, "text", "a\"b");
  nexus_json_writer_member_int8(&writer, "i8", -127);
  nexus_json_writer_member_int16(&writer, "i16", -32767);
  nexus_json_writer_member_int32(&writer, "i32", -2147483647);
  nexus_json_writer_member_int64(&writer, "i64", -(int64)(~(uint64)0 >> 1) - 1);
  nexus_json_writer_member_uint8(&writer, "u8", 255U);
  nexus_json_writer_member_uint16(&writer, "u16", 65535U);
  nexus_json_writer_member_uint32(&writer, "u32", 4294967295U);
  nexus_json_writer_member_uint64(&writer, "u64", ~(uint64)0 >> 1);
  nexus_json_writer_member_boolean(&writer, "yes", TRUE);
  nexus_json_writer_member_null(&writer, "none");
  nexus_json_writer_member_real32(&writer, "r32", 0.5F);
  nexus_json_writer_member_real64(&writer, "r64", -2.25);

  nexus_data_arena_initialize(&arena);

  if (nexus_json_parse(&arena, document, NEXUS_SIZEOF(document) - 1U, &value)->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    nexus_json_writer_member_value(&writer, "tree", value);
  }

  nexus_json_writer_object_end(&writer);
  WRITTEN(&writer, &builder,
          "{\"text\":\"a\\\"b\",\"i8\":-127,\"i16\":-32767,\"i32\":-2147483647,\"i64\":-9223372036854775808,\"u8\":255,"
          "\"u16\":65535,\"u32\":4294967295,\"u64\":9223372036854775807,\"yes\":true,\"none\":null,\"r32\":0.5,"
          "\"r64\":-2.25,\"tree\":[1,\"two\"]}");
  nexus_data_arena_release(&arena);
}

static void n_json_tests_writer_values(void) {
  static const char *documents[] = {
      "null",
      "true",
      "-0",
      "-0.0",
      "12.50",
      "1E+03",
      "123456789012345678901234567890.5",
      "0.1000000000000000055511151231257827021181583404541015625",
      "4.9406564584124654e-324",
      "1.7976931348623157e308",
      "[-9223372036854775808,9223372036854775807,[],{}]",
      "{\"z\":1,\"a\":{\"\\u00e9\":[\"\\ud83d\\ude00\\b\\f\\u001f\",false,null]},\"\":\"\"}",
  };
  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  NexusDataArena     arena;
  const NexusJson   *value;
  uint32             i;

  for (i = 0; i < NEXUS_SIZEOF(documents) / NEXUS_SIZEOF(documents[0]); i++) {
    nexus_data_arena_initialize(&arena);

    if (nexus_json_parse(&arena, documents[i], nexus_strings_string_length_get(documents[i]), &value)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
        !n_json_tests_round_trips(&arena, value)) {
      (void)nexus_stdio_stderr_write_formatted("no round trip: %s\n", documents[i]);
      n_json_tests_failures++;
    }

    nexus_data_arena_release(&arena);
    nexus_program_errors_pool_reset();
  }

  /* Numbers keep their digits, and a value goes wherever a scalar does. */
  nexus_data_arena_initialize(&arena);
  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);

  if (nexus_json_parse(&arena, "[ 12.50 , 1E+03 ]", 17U, &value)->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    n_json_tests_failures++;
  } else {
    nexus_json_writer_object_begin(&writer);
    nexus_json_writer_key(&writer, "a");
    nexus_json_writer_value(&writer, value);
    nexus_json_writer_key(&writer, "b");
    nexus_json_writer_value(&writer, value->items[0]);
    nexus_json_writer_object_end(&writer);
    WRITTEN(&writer, &builder, "{\"a\":[12.50,1E+03],\"b\":12.50}");
  }

  nexus_data_arena_release(&arena);
}

/* Summary: the writer's text for the real reads back as the same double, bit for bit. */
static boolean n_json_tests_real_round_trips(real64 real) {
  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  NexusDataArena     arena;
  const NexusJson   *value;
  char               text[64];
  boolean            same;

  nexus_data_arena_initialize(&arena);
  builder = nexus_strings_string_builder_create_fixed(text, NEXUS_SIZEOF(text));
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_real64(&writer, real);
  same = nexus_json_writer_finish(&writer)->code == GLOBAL_NEXUS_ERROR_SUCCESS &&
         nexus_json_parse(&arena, text, nexus_strings_string_length_get(text), &value)->code == GLOBAL_NEXUS_ERROR_SUCCESS &&
         value->kind == NJK_NUMBER && nexus_memory_bytes_equal(&value->real, &real, NEXUS_SIZEOF(real));
  nexus_data_arena_release(&arena);
  nexus_program_errors_pool_reset();

  return same;
}

static void n_json_tests_writer_reals(void) {
  static const real64 edges[] = {
      0.0, -0.0, 0.1, -2.5, 1e16, 1e17, 9223372036854775807.0, 1.7976931348623157e308, 2.2250738585072014e-308, 4.9406564584124654e-324};
  NexusStringBuilder   builder;
  NexusJsonWriter      writer;
  NexusRandomGenerator generator;
  uint32               i;

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_array_begin(&writer);
  nexus_json_writer_real64(&writer, 0.1);
  nexus_json_writer_real64(&writer, 2.0);
  nexus_json_writer_real64(&writer, -2.5);
  nexus_json_writer_real64(&writer, 1e300);
  nexus_json_writer_array_end(&writer);
  WRITTEN(&writer, &builder, "[0.1,2,-2.5,1e300]");

  /* At a power of two the nearest 16 digits do not read back, and the next ones up do. */
  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_real64(&writer, 7.120236347223045e-307);
  WRITTEN(&writer, &builder, "7.120236347223045e-307");

  for (i = 0; i < NEXUS_SIZEOF(edges) / NEXUS_SIZEOF(edges[0]); i++) {
    if (!n_json_tests_real_round_trips(edges[i])) {
      (void)nexus_stdio_stderr_write_formatted("real %u changed\n", i);
      n_json_tests_failures++;
    }
  }

  /* Every bit pattern that is a number, with denormals made common. */
  nexus_random_generator_initialize_lcg64(&generator, 2U);

  for (i = 0; i < 100000U; i++) {
    uint32 high;
    uint32 low;
    uint64 bits;
    real64 real;

    if (nexus_random_generator_uint32_get(&generator, &high)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
        nexus_random_generator_uint32_get(&generator, &low)->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      n_json_tests_failures++;

      return;
    }

    bits = ((uint64)(i % 4U == 0U ? high & 0x800fffffU : high) << 32) | low;
    nexus_memory_bytes_copy(&bits, &real, NEXUS_SIZEOF(real));

    if (nexus_real_is_finite((f_real)real) && !n_json_tests_real_round_trips(real)) {
      (void)nexus_stdio_stderr_write_formatted("real round %u changed\n", i);
      n_json_tests_failures++;

      return;
    }
  }
}

/* Summary: any byte string is either written and read back unchanged, or refused. */
static void n_json_tests_writer_strings(void) {
  static const char    pieces[] = "a\"\\/\b\f\n\r\t\x01\x1f\x7f\x80\xbf\xc3\xa9\xed\xa0\xef\xf0\x9f\x98\xf4";
  NexusRandomGenerator generator;
  uint32               round;
  uint32               written;

  written = 0;
  nexus_random_generator_initialize_lcg64(&generator, 3U);

  for (round = 0; round < 40000U; round++) {
    NexusStringBuilder builder;
    NexusJsonWriter    writer;
    NexusDataArena     arena;
    const NexusJson   *value;
    NexusError        *error;
    const char        *text;

    char   raw[8];
    uint32 random;
    uint32 i;

    for (i = 0; i < NEXUS_SIZEOF(raw); i++) {
      if (nexus_random_generator_uint32_get(&generator, &random)->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        n_json_tests_failures++;

        return;
      }

      raw[i] = i + 1U == NEXUS_SIZEOF(raw) || random % 8U == 0U ? '\0' : pieces[(random >> 8) % (NEXUS_SIZEOF(pieces) - 1U)];
    }

    nexus_data_arena_initialize(&arena);
    builder = nexus_strings_string_builder_create_growable(0U);
    writer  = nexus_json_writer_create(&builder);
    nexus_json_writer_object_begin(&writer);
    nexus_json_writer_key(&writer, raw);
    nexus_json_writer_string(&writer, raw);
    nexus_json_writer_object_end(&writer);
    error = nexus_json_writer_finish(&writer);
    text  = nexus_strings_string_builder_string_get(&builder);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      written++;

      if (nexus_json_parse(&arena, text, nexus_strings_string_length_get(text), &value)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
          !nexus_strings_string_equals(value->keys[0], raw) || !nexus_strings_string_equals(value->items[0]->text, raw)) {
        (void)nexus_stdio_stderr_write_formatted("string round %u changed\n", round);
        n_json_tests_failures++;
      }
    } else if (error->code != GLOBAL_NEXUS_JSON_ERROR_REFUSED) {
      n_json_tests_failures++;
    }

    nexus_strings_string_builder_destroy(&builder);
    nexus_data_arena_release(&arena);
    nexus_program_errors_pool_reset();
  }

  /* Both ways were taken. */
  if (written == 0U || written == round) {
    (void)nexus_stdio_stderr_write_formatted("string rounds: %u of %u written\n", written, round);
    n_json_tests_failures++;
  }
}

/* Summary: writes one of everything; fourteen calls, so a failure anywhere has later calls after it. */
static void n_json_tests_writer_fill(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_key(writer, "s\n");
  nexus_json_writer_string(writer, "a\"\x01");
  nexus_json_writer_key(writer, "l");
  nexus_json_writer_array_begin(writer);
  nexus_json_writer_int64(writer, -12);
  nexus_json_writer_real64(writer, 0.5);
  nexus_json_writer_boolean(writer, TRUE);
  nexus_json_writer_null(writer);
  nexus_json_writer_array_end(writer);
  nexus_json_writer_key(writer, "n");
  nexus_json_writer_int64(writer, 7);
  nexus_json_writer_object_end(writer);
}

/* Summary: finish reports code, again when asked again, and a call after the failure changes nothing. */
static void n_json_tests_writer_failed(uint32 line, NexusJsonWriter *writer, const NexusStringBuilder *builder, NexusErrorCode code) {
  NexusError *first;
  uint_large  length;

  length = nexus_strings_string_builder_length_get(builder);
  nexus_json_writer_null(writer);
  nexus_json_writer_key(writer, "later");
  nexus_json_writer_object_end(writer);
  nexus_json_writer_array_end(writer);
  nexus_json_writer_array_begin(writer);

  first = nexus_json_writer_finish(writer);

  if (first->code != code || nexus_json_writer_finish(writer) != first || nexus_strings_string_builder_length_get(builder) != length) {
    (void)nexus_stdio_stderr_write_formatted("line %u: failure not kept\n", line);
    n_json_tests_failures++;
  }

  nexus_program_errors_pool_reset();
}

#define FAILED(writer, builder, code) n_json_tests_writer_failed(__LINE__, (writer), (builder), (code))

static void n_json_tests_writer_failures(void) {
  static const char  expected[] = "{\"s\\n\":\"a\\\"\\u0001\",\"l\":[-12,0.5,true,null],\"n\":7}";
  static const char *numbers[]  = {"", "1,5", "01", "1.", "+1", " 1", "1 ", "1}", "NaN", "Infinity", "1e999", "9223372036854775808"};

  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  NexusJson          number;
  NexusJson          holder;
  NexusJson         *items[1];

  char      *text;
  real64     zero;
  real64     bad[3];
  uint_large capacity;
  uint32     i;

  /* Every fixed buffer too small, each in an allocation of its own size so a write past it is seen. */
  for (capacity = 1; capacity <= NEXUS_SIZEOF(expected); capacity++) {
    text    = (char *)nexus_memory_allocate(capacity);
    builder = nexus_strings_string_builder_create_fixed(text, capacity);
    writer  = nexus_json_writer_create(&builder);
    n_json_tests_writer_fill(&writer);

    if (capacity < NEXUS_SIZEOF(expected)) {
      FAILED(&writer, &builder, GLOBAL_NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED);
    } else if (nexus_json_writer_finish(&writer)->code != GLOBAL_NEXUS_ERROR_SUCCESS || !nexus_strings_string_equals(text, expected)) {
      (void)nexus_stdio_stderr_write_formatted("exact capacity wrote %s\n", text);
      n_json_tests_failures++;
    }

    nexus_memory_deallocate(text);
  }

  zero   = 0.0;
  bad[0] = 1.0 / zero;
  bad[1] = -1.0 / zero;
  bad[2] = bad[0] + bad[1];

  for (i = 0; i < 3U; i++) {
    builder = nexus_strings_string_builder_create_growable(0U);
    writer  = nexus_json_writer_create(&builder);
    nexus_json_writer_array_begin(&writer);
    nexus_json_writer_real64(&writer, bad[i]);
    FAILED(&writer, &builder, GLOBAL_NEXUS_JSON_ERROR_REFUSED);
    nexus_strings_string_builder_destroy(&builder);
  }

  /* A hand-built number the parser would not read. */
  nexus_memory_bytes_clear(&number, NEXUS_SIZEOF(number));
  number.kind = NJK_NUMBER;

  for (i = 0; i < NEXUS_SIZEOF(numbers) / NEXUS_SIZEOF(numbers[0]); i++) {
    builder     = nexus_strings_string_builder_create_growable(0U);
    writer      = nexus_json_writer_create(&builder);
    number.text = numbers[i];
    nexus_json_writer_value(&writer, &number);
    FAILED(&writer, &builder, GLOBAL_NEXUS_JSON_ERROR_REFUSED);
    nexus_strings_string_builder_destroy(&builder);
  }

  /* 64 open containers are written and read, the 65th is refused, from a call or from a value. */
  nexus_memory_bytes_clear(&holder, NEXUS_SIZEOF(holder));
  holder.kind  = NJK_ARRAY;
  holder.items = items;
  items[0]     = &holder;

  for (capacity = 63; capacity <= 65U; capacity++) {
    builder = nexus_strings_string_builder_create_growable(0U);
    writer  = nexus_json_writer_create(&builder);

    for (i = 0; i < capacity; i++) {
      nexus_json_writer_array_begin(&writer);
    }

    if (capacity > 64U) {
      FAILED(&writer, &builder, GLOBAL_NEXUS_JSON_ERROR_REFUSED);
    } else {
      for (i = 0; i < capacity; i++) {
        nexus_json_writer_array_end(&writer);
      }

      if (nexus_json_writer_finish(&writer)->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
          !n_json_tests_accepts(nexus_strings_string_builder_string_get(&builder), nexus_strings_string_builder_length_get(&builder))) {
        n_json_tests_failures++;
      }
    }

    nexus_strings_string_builder_destroy(&builder);
  }

  /* A tree that holds itself ends at the same limit. */
  holder.count = 1;
  builder      = nexus_strings_string_builder_create_growable(0U);
  writer       = nexus_json_writer_create(&builder);
  nexus_json_writer_value(&writer, &holder);
  FAILED(&writer, &builder, GLOBAL_NEXUS_JSON_ERROR_REFUSED);
  nexus_strings_string_builder_destroy(&builder);
}

static void n_json_tests_misuse_value_without_key(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_int64(writer, 1);
}

static void n_json_tests_misuse_container_without_key(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_array_begin(writer);
}

static void n_json_tests_misuse_key_outside_object(NexusJsonWriter *writer) {
  nexus_json_writer_array_begin(writer);
  nexus_json_writer_key(writer, "a");
}

static void n_json_tests_misuse_key_at_top(NexusJsonWriter *writer) {
  nexus_json_writer_key(writer, "a");
}

static void n_json_tests_misuse_key_after_key(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_key(writer, "a");
  nexus_json_writer_key(writer, "b");
}

static void n_json_tests_misuse_end_of_nothing(NexusJsonWriter *writer) {
  nexus_json_writer_array_end(writer);
}

static void n_json_tests_misuse_end_after_end(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_object_end(writer);
  nexus_json_writer_object_end(writer);
}

static void n_json_tests_misuse_wrong_end(NexusJsonWriter *writer) {
  nexus_json_writer_array_begin(writer);
  nexus_json_writer_object_end(writer);
}

static void n_json_tests_misuse_end_after_key(NexusJsonWriter *writer) {
  nexus_json_writer_object_begin(writer);
  nexus_json_writer_key(writer, "a");
  nexus_json_writer_object_end(writer);
}

static void n_json_tests_misuse_second_value(NexusJsonWriter *writer) {
  nexus_json_writer_null(writer);
  nexus_json_writer_null(writer);
}

static void n_json_tests_misuse_second_container(NexusJsonWriter *writer) {
  nexus_json_writer_array_begin(writer);
  nexus_json_writer_array_end(writer);
  nexus_json_writer_array_begin(writer);
}

static void n_json_tests_misuse_finish_open(NexusJsonWriter *writer) {
  nexus_json_writer_array_begin(writer);
  (void)nexus_json_writer_finish(writer)->code;
}

static void n_json_tests_misuse_finish_empty(NexusJsonWriter *writer) {
  (void)nexus_json_writer_finish(writer)->code;
}

static void n_json_tests_misuse_not_created(NexusJsonWriter *writer) {
  nexus_memory_bytes_clear(writer, NEXUS_SIZEOF(*writer));
  nexus_json_writer_null(writer);
}

typedef void NJsonTestsMisuse(NexusJsonWriter *writer);

static void n_json_tests_writer_misuse(void) {
  static NJsonTestsMisuse *const cases[] = {n_json_tests_misuse_value_without_key,  n_json_tests_misuse_container_without_key,
                                            n_json_tests_misuse_key_outside_object, n_json_tests_misuse_key_at_top,
                                            n_json_tests_misuse_key_after_key,      n_json_tests_misuse_end_of_nothing,
                                            n_json_tests_misuse_end_after_end,      n_json_tests_misuse_wrong_end,
                                            n_json_tests_misuse_end_after_key,      n_json_tests_misuse_second_value,
                                            n_json_tests_misuse_second_container,   n_json_tests_misuse_finish_open,
                                            n_json_tests_misuse_finish_empty,       n_json_tests_misuse_not_created};
  static uint32                  i;
  /* NOLINTNEXTLINE(misc-include-cleaner): <nexus.h> provides what the recovery API needs. */
  jmp_buf recovery_point;

  /* Contract checks exist in developer mode only. */
  if (!NEXUS_DEVELOPER_MODE) {
    return;
  }

  for (i = 0; i < NEXUS_SIZEOF(cases) / NEXUS_SIZEOF(cases[0]); i++) {
    static char        text[64];
    NexusStringBuilder builder;
    NexusJsonWriter    writer;

    builder = nexus_strings_string_builder_create_fixed(text, NEXUS_SIZEOF(text));
    writer  = nexus_json_writer_create(&builder);

    if (setjmp(recovery_point) == 0) { /* NOLINT(misc-include-cleaner) */
      nexus_program_recovery_arm(&recovery_point);
      cases[i](&writer);
      nexus_program_recovery_disarm();
      (void)nexus_stdio_stderr_write_formatted("misuse %u did not assert\n", i);
      n_json_tests_failures++;
    }

    nexus_program_recovery_disarm();
    nexus_program_errors_pool_reset();
  }
}

/* Summary: damaged documents, the same ones on every run; each is read or refused, never half of both. */
static void n_json_tests_damage(void) {
  static const char   *seeds[]  = {"{\"a\":[1,-2.5e+3,true,false,null],\"b\":{\"c\":\"x\\n\\u00e9\\ud83d\\ude00\"}}",
                                   "[\"\xc3\xa9\xf0\x9f\x98\x80\",9223372036854775807,1e308,0.000001,{}]",
                                   " { \"k\" : \"\\\"\\\\\\/\" , \"l\" : [ [ [ ] ] ] } "};
  static const char    pieces[] = "{}[]\",:\\u0123456789abcdefDtrn.eE+- \n\x00\x1f\x7f\x80\xbf\xc0\xc3\xed\xa0\xf0\xf4\xff";
  NexusRandomGenerator generator;
  uint32               round;

  nexus_random_generator_initialize_lcg64(&generator, 1U);

  for (round = 0; round < 40000U; round++) {
    NexusDataArena   arena;
    const NexusJson *value;
    NexusError      *error;

    char       work[256];
    char      *text;
    uint_large size;
    uint32     random[4];
    uint32     edits;
    uint32     edit;
    uint32     i;

    for (i = 0; i < 3U; i++) {
      if (nexus_random_generator_uint32_get(&generator, &random[i])->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        n_json_tests_failures++;

        return;
      }
    }

    size = nexus_strings_string_length_get(seeds[random[0] % 3U]);
    nexus_memory_bytes_copy(seeds[random[0] % 3U], work, size);
    edits = 1U + (random[1] % 4U);

    /* Overwrite a byte, cut the end off, or repeat a stretch. */
    for (edit = 0; edit < edits && size > 0U; edit++) {
      uint_large at;

      if (nexus_random_generator_uint32_get(&generator, &random[2])->code != GLOBAL_NEXUS_ERROR_SUCCESS ||
          nexus_random_generator_uint32_get(&generator, &random[3])->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        n_json_tests_failures++;

        return;
      }

      at = random[2] % size;

      if (random[3] % 8U == 0U) {
        size = at;
      } else if (random[3] % 8U == 1U && size + 16U <= NEXUS_SIZEOF(work) && at + 16U <= size) {
        nexus_memory_bytes_copy(work + at, work + size, 16U);
        size += 16U;
      } else {
        work[at] = pieces[(random[3] >> 8) % (NEXUS_SIZEOF(pieces) - 1U)];
      }
    }

    /* A buffer of exactly the text's size, so reading past it is seen. */
    text = size > 0U ? (char *)nexus_memory_allocate(size) : NULL;

    if (size > 0U) {
      nexus_memory_bytes_copy(work, text, size);
    }

    nexus_data_arena_initialize(&arena);
    error = nexus_json_parse(&arena, text, size, &value);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? value == NULL || !n_json_tests_sound(value)
                                                  : error->code != GLOBAL_NEXUS_JSON_ERROR_REFUSED || value != NULL) {
      (void)nexus_stdio_stderr_write_formatted("damage round %u: inconsistent result\n", round);
      n_json_tests_failures++;
    } else if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && !n_json_tests_round_trips(&arena, value)) {
      (void)nexus_stdio_stderr_write_formatted("damage round %u: no round trip\n", round);
      n_json_tests_failures++;
    }

    nexus_data_arena_release(&arena);

    if (text != NULL) {
      nexus_memory_deallocate(text);
    }

    nexus_program_errors_pool_reset();
  }
}

static void n_json_tests_that(uint32 line, boolean held, const char *condition) {
  if (!held) {
    (void)nexus_stdio_stderr_write_formatted("line %u: %s\n", (unsigned int)line, condition);
    n_json_tests_failures++;
  }
}

#define CHECK(condition) n_json_tests_that(__LINE__, (condition) ? TRUE : FALSE, #condition)

static void n_json_tests_typed(void) {
  static const char  text[] = "{\"low\":-129,\"byte\":255,\"wide\":4294967296,\"real\":2.5,\"huge\":1e300,\"yes\":true}";
  NexusDataArena     arena;
  NexusStringBuilder builder;
  NexusJsonWriter    writer;
  const NexusJson   *value;
  NexusError        *error;

  nexus_data_arena_initialize(&arena);
  error = nexus_json_parse(&arena, text, NEXUS_SIZEOF(text) - 1U, &value);
  CHECK(error->code == GLOBAL_NEXUS_ERROR_SUCCESS);

  CHECK(nexus_json_member_int8_get(value, "low", 7) == 7);
  CHECK(nexus_json_member_int16_get(value, "low", 7) == -129);
  CHECK(nexus_json_member_int32_get(value, "wide", 7) == 7);
  CHECK(nexus_json_member_uint8_get(value, "byte", 7U) == 255U);
  CHECK(nexus_json_member_uint16_get(value, "low", 7U) == 7U);
  CHECK(nexus_json_member_uint32_get(value, "wide", 7U) == 7U);
  CHECK(nexus_json_member_uint64_get(value, "wide", 7U) == (uint64)65536 * 65536);
  CHECK(nexus_json_member_uint64_get(value, "absent", ~(uint64)0) == ~(uint64)0);
  CHECK(nexus_json_member_real64_get(value, "real", 0.0) == 2.5);
  CHECK(nexus_json_member_real32_get(value, "real", 0.0F) == 2.5F);
  CHECK(nexus_json_member_real32_get(value, "huge", 1.0F) == 1.0F);
  CHECK(nexus_json_member_boolean_get(value, "yes", FALSE));
  CHECK(!nexus_json_member_boolean_get(value, "byte", FALSE));

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_array_begin(&writer);
  nexus_json_writer_int8(&writer, -128);
  nexus_json_writer_int16(&writer, -32768);
  nexus_json_writer_int32(&writer, 7);
  nexus_json_writer_uint8(&writer, 255U);
  nexus_json_writer_uint16(&writer, 65535U);
  nexus_json_writer_uint32(&writer, 4294967295U);
  nexus_json_writer_uint64(&writer, (uint64)INT64_MAX_VAL);
  nexus_json_writer_real32(&writer, 0.5F);
  nexus_json_writer_array_end(&writer);
  WRITTEN(&writer, &builder, "[-128,-32768,7,255,65535,4294967295,9223372036854775807,0.5]");
  nexus_strings_string_builder_destroy(&builder);

  builder = nexus_strings_string_builder_create_growable(0U);
  writer  = nexus_json_writer_create(&builder);
  nexus_json_writer_uint64(&writer, (uint64)INT64_MAX_VAL + 1U);
  error = nexus_json_writer_finish(&writer);
  CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  nexus_strings_string_builder_destroy(&builder);
  nexus_data_arena_release(&arena);

  CHECK(nexus_strings_character_hex_value('f') == 15);
  CHECK(nexus_strings_character_hex_value('F') == 15);
  CHECK(nexus_strings_character_hex_value('g') == -1);
  CHECK(nexus_strings_character_is_alphanumeric('Z'));
  CHECK(!nexus_strings_character_is_alphanumeric('_'));
}

static void n_json_tests_checked_reads(void) {
  static const char *const text = "[5,-5,5.0,\"5\",-0,300]";
  NexusDataArena           arena;
  const NexusJson         *value = NULL;
  int64                    wide  = 77;

  int8  i8  = 0;
  int16 i16 = 0;
  int32 i32 = 0;

  uint8  u8      = 9U;
  uint16 u16     = 0U;
  uint32 u32     = 0U;
  uint64 u64     = 0U;
  uint64 highest = ~(uint64)0;

  nexus_data_arena_initialize(&arena);
  NEXUS_PROGRAM_CHECK(nexus_json_parse(&arena, text, nexus_strings_string_length_get(text), &value));

  CHECK(nexus_json_int64_read(value->items[0], 5, 5, &wide) && wide == 5);
  CHECK(!nexus_json_int64_read(value->items[0], 6, 10, &wide) && !nexus_json_int64_read(value->items[0], 0, 4, &wide) && wide == 5);
  CHECK(!nexus_json_int64_read(value->items[2], 0, 10, &wide) && !nexus_json_int64_read(value->items[3], 0, 10, &wide));
  CHECK(!nexus_json_int64_read(NULL, 0, 10, &wide) && !nexus_json_int64_read(value, 0, 10, &wide));
  CHECK(nexus_json_int64_read(value->items[4], 0, 10, &wide) && wide == 0);
  CHECK(nexus_json_int8_read(value->items[1], -5, 5, &i8) && i8 == -5);
  CHECK(nexus_json_int16_read(value->items[5], 0, 300, &i16) && i16 == 300);
  CHECK(nexus_json_int32_read(value->items[1], -10, 0, &i32) && i32 == -5);
  CHECK(!nexus_json_uint8_read(value->items[5], 0U, 255U, &u8) && !nexus_json_uint8_read(value->items[1], 0U, 255U, &u8) && u8 == 9U);
  CHECK(nexus_json_uint16_read(value->items[5], 0U, 65535U, &u16) && u16 == 300U);
  CHECK(nexus_json_uint32_read(value->items[0], 1U, 5U, &u32) && u32 == 5U);
  CHECK(nexus_json_uint64_read(value->items[0], 0U, highest, &u64) && u64 == 5U);
  CHECK(!nexus_json_uint64_read(value->items[0], highest - 1U, highest, &u64));
  CHECK(!nexus_json_uint64_read(value->items[1], 0U, highest, &u64));

  nexus_data_arena_release(&arena);
}

static void n_json_tests_writer_arrays(void) {
  const int8  i8[]  = {-1};
  const int16 i16[] = {-2};
  const int32 i32[] = {-3};
  const int64 i64[] = {-4};

  const uint8  u8[]  = {1U};
  const uint16 u16[] = {2U};
  const uint32 u32[] = {3U, 4U};
  const uint64 u64[] = {5U};

  const char *const strings[]  = {"a", "b"};
  const real32      r32[]      = {0.5F};
  const real64      r64[]      = {1.5};
  const boolean     booleans[] = {TRUE, FALSE};

  NexusStringBuilder builder = nexus_strings_string_builder_create_growable(0U);
  NexusJsonWriter    writer  = nexus_json_writer_create(&builder);

  nexus_json_writer_object_begin(&writer);
  nexus_json_writer_member_int8_array(&writer, "a", i8, 1U);
  nexus_json_writer_member_int16_array(&writer, "b", i16, 1U);
  nexus_json_writer_member_int32_array(&writer, "c", i32, 1U);
  nexus_json_writer_member_int64_array(&writer, "d", i64, 1U);
  nexus_json_writer_member_uint8_array(&writer, "e", u8, 1U);
  nexus_json_writer_member_uint16_array(&writer, "f", u16, 1U);
  nexus_json_writer_member_uint32_array(&writer, "g", u32, 2U);
  nexus_json_writer_member_uint64_array(&writer, "h", u64, 1U);
  nexus_json_writer_member_real32_array(&writer, "i", r32, 1U);
  nexus_json_writer_member_real64_array(&writer, "j", r64, 1U);
  nexus_json_writer_member_boolean_array(&writer, "k", booleans, 2U);
  nexus_json_writer_member_string_array(&writer, "l", strings, 2U);
  nexus_json_writer_member_uint32_array(&writer, "m", NULL, 0U);
  nexus_json_writer_object_end(&writer);

  n_json_tests_written(__LINE__, &writer, &builder,
                       "{\"a\":[-1],\"b\":[-2],\"c\":[-3],\"d\":[-4],\"e\":[1],\"f\":[2],\"g\":[3,4],\"h\":[5],\"i\":[0.5],\"j\":[1.5],"
                       "\"k\":[true,false],\"l\":[\"a\",\"b\"],\"m\":[]}");
}

int main(void) {
  n_json_tests_typed();
  n_json_tests_checked_reads();
  n_json_tests_writer_arrays();
  n_json_tests_writer_shapes();
  n_json_tests_writer_members();
  n_json_tests_writer_values();
  n_json_tests_writer_reals();
  n_json_tests_writer_strings();
  n_json_tests_writer_failures();
  n_json_tests_writer_misuse();
  n_json_tests_structure();
  n_json_tests_numbers();
  n_json_tests_strings();
  n_json_tests_keys_and_depth();
  n_json_tests_damage();

  return n_json_tests_failures == 0 ? 0 : 1;
}
