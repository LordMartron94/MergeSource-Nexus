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

#define REFUSED(text, message) n_json_tests_refused_sized(__LINE__, (text), sizeof(text) - 1U, (message))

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
      !nexus_memory_bytes_equal(&value->real, &real, sizeof(real)) || !nexus_strings_string_equals(value->text, text)) {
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
      nexus_json_member_integer_get(value, "a", 42) != 42 || nexus_json_member_integer_get(value, "b", 42) != 42 ||
      nexus_json_member_integer_get(value, "c", 42) != -4) {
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
    char             work[256];
    char            *text;
    uint_large       size;
    uint32           random[4];
    uint32           edits;
    uint32           edit;
    uint32           i;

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
      } else if (random[3] % 8U == 1U && size + 16U <= sizeof(work) && at + 16U <= size) {
        nexus_memory_bytes_copy(work + at, work + size, 16U);
        size += 16U;
      } else {
        work[at] = pieces[(random[3] >> 8) % (sizeof(pieces) - 1U)];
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
    }

    nexus_data_arena_release(&arena);

    if (text != NULL) {
      nexus_memory_deallocate(text);
    }

    nexus_program_errors_pool_reset();
  }
}

int main(void) {
  n_json_tests_structure();
  n_json_tests_numbers();
  n_json_tests_strings();
  n_json_tests_keys_and_depth();
  n_json_tests_damage();

  return n_json_tests_failures == 0 ? 0 : 1;
}
