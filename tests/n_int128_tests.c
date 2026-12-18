#include <nexus.h>

#include "int128_vectors.h"

#define N_INT128_TEST_SENTINEL_LO     0x5a5a5a5a5a5a5a5aULL
#define N_INT128_TEST_SENTINEL_HI     0xa5a5a5a5a5a5a5a5ULL
#define N_INT128_TEST_PROPERTY_ROUNDS 4000U
#define N_INT128_TEST_ZEROS_LENGTH    100000U

static char n_int128_test_zeros[N_INT128_TEST_ZEROS_LENGTH + 1U];

/* Every vector comes from Python integers; a failing operation must leave its output as it was. */
static void n_int128_test_vectors(void) {
  uint_large index;

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(int128_vectors); index++) {
    const Int128Vector *vector = &int128_vectors[index];
    NexusInt128         left   = nexus_int128_make(vector->left_lo, vector->left_hi);
    NexusInt128         right  = nexus_int128_make(vector->right_lo, vector->right_hi);
    NexusInt128         actual = nexus_int128_make(N_INT128_TEST_SENTINEL_LO, N_INT128_TEST_SENTINEL_HI);
    NexusInt128         other  = nexus_int128_make(N_INT128_TEST_SENTINEL_LO, N_INT128_TEST_SENTINEL_HI);
    int64               narrow = 0x5a5a5a5a;
    uint64              wide   = N_INT128_TEST_SENTINEL_LO;
    boolean             ok     = FALSE;
    boolean             modulo_ok;
    int32               ordering;

    switch (vector->operation) {
    case INT128_OPERATION_ADD:
      ok = nexus_int128_add(left, right, &actual);
      break;
    case INT128_OPERATION_SUBTRACT:
      ok = nexus_int128_subtract(left, right, &actual);
      break;
    case INT128_OPERATION_MULTIPLY:
      ok = nexus_int128_multiply(left, right, &actual);
      break;
    case INT128_OPERATION_DIVIDE:
      ok = nexus_int128_divide(left, right, &actual);
      break;
    case INT128_OPERATION_MODULO:
      ok = nexus_int128_modulo(left, right, &actual);
      break;
    case INT128_OPERATION_DIVIDE_MODULO:
      ok = nexus_int128_divide_modulo(left, right, &actual, &other);
      break;
    case INT128_OPERATION_NEGATE:
      ok = nexus_int128_negate(left, &actual);
      break;
    case INT128_OPERATION_SHIFT_LEFT:
      ok = nexus_int128_shift_left(left, vector->shift, &actual);
      break;
    case INT128_OPERATION_SHIFT_RIGHT:
      ok = nexus_int128_shift_right(left, vector->shift, &actual);
      break;
    case INT128_OPERATION_AND:
      ok     = TRUE;
      actual = nexus_int128_and(left, right);
      break;
    case INT128_OPERATION_OR:
      ok     = TRUE;
      actual = nexus_int128_or(left, right);
      break;
    case INT128_OPERATION_XOR:
      ok     = TRUE;
      actual = nexus_int128_xor(left, right);
      break;
    case INT128_OPERATION_COMPARE:
      ok        = TRUE;
      ordering  = nexus_int128_compare(left, right);
      actual.hi = 0U;

      if (ordering < 0) {
        actual.lo = 0U;
      } else if (ordering == 0) {
        actual.lo = 1U;
      } else {
        actual.lo = 2U;
      }

      break;
    case INT128_OPERATION_TO_INT64:
      ok = nexus_int128_to_int64(left, &narrow);
      NEXUS_PROGRAM_ASSERT_ALWAYS(ok == vector->ok, "int128 vector %u: wrong to_int64 status", (uint32)index);
      NEXUS_PROGRAM_ASSERT_ALWAYS(ok ? (uint64)narrow == vector->result_lo : narrow == 0x5a5a5a5a, "int128 vector %u: wrong to_int64 value",
                                  (uint32)index);
      continue;
    case INT128_OPERATION_TO_UINT64:
      ok = nexus_int128_to_uint64(left, &wide);
      NEXUS_PROGRAM_ASSERT_ALWAYS(ok == vector->ok, "int128 vector %u: wrong to_uint64 status", (uint32)index);
      NEXUS_PROGRAM_ASSERT_ALWAYS(ok ? wide == vector->result_lo : wide == N_INT128_TEST_SENTINEL_LO, "int128 vector %u: wrong to_uint64 value",
                                  (uint32)index);
      continue;
    default:
      NEXUS_PROGRAM_ASSERT_ALWAYS(FALSE, "int128 vector %u: unknown operation %u", (uint32)index, vector->operation);
      break;
    }

    NEXUS_PROGRAM_ASSERT_ALWAYS(ok == vector->ok, "int128 vector %u (operation %u): wrong status", (uint32)index, vector->operation);

    if (ok) {
      NEXUS_PROGRAM_ASSERT_ALWAYS(actual.lo == vector->result_lo && actual.hi == vector->result_hi, "int128 vector %u (operation %u): wrong result",
                                  (uint32)index, vector->operation);

      if (vector->operation == INT128_OPERATION_DIVIDE_MODULO) {
        NEXUS_PROGRAM_ASSERT_ALWAYS(other.lo == vector->other_lo && other.hi == vector->other_hi, "int128 vector %u: wrong remainder", (uint32)index);
      }
    } else {
      NEXUS_PROGRAM_ASSERT_ALWAYS(actual.lo == N_INT128_TEST_SENTINEL_LO && actual.hi == N_INT128_TEST_SENTINEL_HI &&
                                      other.lo == N_INT128_TEST_SENTINEL_LO && other.hi == N_INT128_TEST_SENTINEL_HI,
                                  "int128 vector %u (operation %u): failure wrote its output", (uint32)index, vector->operation);
    }

    /* The remainder alone succeeds even where the quotient does not: -2^127 modulo -1 is exactly zero. */
    if (vector->operation == INT128_OPERATION_DIVIDE_MODULO && !vector->ok && (right.lo != 0U || right.hi != 0U)) {
      modulo_ok = nexus_int128_modulo(left, right, &other);
      NEXUS_PROGRAM_ASSERT_ALWAYS(modulo_ok && other.lo == 0U && other.hi == 0U, "int128 vector %u: modulo disagrees with the quotient limit",
                                  (uint32)index);
    }
  }
}

static void n_int128_test_parse_and_write(void) {
  uint_large  index;
  NexusInt128 value;
  char        text[NEXUS_INT128_TEXT_CAPACITY];
  char        tight[NEXUS_INT128_TEXT_CAPACITY];
  uint_large  length;
  boolean     ok;

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(int128_parse_vectors); index++) {
    const Int128ParseVector *vector = &int128_parse_vectors[index];

    value = nexus_int128_make(N_INT128_TEST_SENTINEL_LO, N_INT128_TEST_SENTINEL_HI);
    ok    = nexus_int128_parse(vector->text, nexus_strings_string_length_get(vector->text), vector->base, &value);

    NEXUS_PROGRAM_ASSERT_ALWAYS(ok == vector->ok, "int128 parse vector %u: wrong status", (uint32)index);
    NEXUS_PROGRAM_ASSERT_ALWAYS(ok ? (value.lo == vector->lo && value.hi == vector->hi)
                                   : (value.lo == N_INT128_TEST_SENTINEL_LO && value.hi == N_INT128_TEST_SENTINEL_HI),
                                "int128 parse vector %u: wrong value or output written on failure", (uint32)index);
  }

  /* The length bounds the text: it need not be NUL terminated, and an embedded NUL is malformed. */
  value = nexus_int128_make(0U, 0U);
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_parse("12345", 2U, 10U, &value) && value.lo == 12U && value.hi == 0U, "int128 parse ignored its length");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_parse("1\0"
                                                  "2",
                                                  3U, 10U, &value),
                              "int128 parse accepted an embedded NUL");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_parse(NULL, 0U, 10U, &value), "int128 parse accepted empty text");

  /* Leading zeros carry no value and no length limit: 100,000 of them still parse in one pass. */
  nexus_memory_bytes_set(n_int128_test_zeros, N_INT128_TEST_ZEROS_LENGTH, '0');
  n_int128_test_zeros[N_INT128_TEST_ZEROS_LENGTH] = '7';
  value                                           = nexus_int128_make(0U, 0U);
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_parse(n_int128_test_zeros, N_INT128_TEST_ZEROS_LENGTH + 1U, 10U, &value) && value.lo == 7U &&
                                  value.hi == 0U,
                              "int128 parse rejected leading zeros");

  for (index = 0U; index < NEXUS_ARRAY_SIZE_ELEMENTS(int128_write_vectors); index++) {
    const Int128WriteVector *vector = &int128_write_vectors[index];

    value = nexus_int128_make(vector->lo, vector->hi);

    length = 0U;
    ok     = nexus_int128_write(value, 10U, text, NEXUS_INT128_TEXT_CAPACITY, &length);
    NEXUS_PROGRAM_ASSERT_ALWAYS(ok && nexus_strings_string_equals(text, vector->decimal) && length == nexus_strings_string_length_get(text),
                                "int128 write vector %u: wrong decimal text", (uint32)index);

    length = 0U;
    ok     = nexus_int128_write(value, 16U, text, NEXUS_INT128_TEXT_CAPACITY, &length);
    NEXUS_PROGRAM_ASSERT_ALWAYS(ok && nexus_strings_string_equals(text, vector->hexadecimal) && length == nexus_strings_string_length_get(text),
                                "int128 write vector %u: wrong hexadecimal text", (uint32)index);

    /* One byte for the NUL is part of the capacity; one byte short must fail and leave the buffer alone. */
    ok = nexus_int128_write(value, 10U, tight, length + 1U, NULL);
    NEXUS_PROGRAM_ASSERT_ALWAYS(ok || length < nexus_strings_string_length_get(vector->decimal), "int128 write needed more than length + 1");

    nexus_memory_bytes_set(tight, NEXUS_SIZEOF(tight), 'x');
    length = nexus_strings_string_length_get(vector->decimal);
    ok     = nexus_int128_write(value, 10U, tight, length, NULL);
    NEXUS_PROGRAM_ASSERT_ALWAYS(!ok && tight[0] == 'x', "int128 write vector %u: short capacity wrote or succeeded", (uint32)index);
    ok = nexus_int128_write(value, 10U, tight, length + 1U, NULL);
    NEXUS_PROGRAM_ASSERT_ALWAYS(ok && nexus_strings_string_equals(tight, vector->decimal), "int128 write vector %u: exact capacity failed",
                                (uint32)index);
  }
}

/* Identities over random operands of every bit length; the expectations are algebra, the vectors above carry the reference values. */
static void n_int128_test_properties(void) {
  NexusRandomGenerator generator;
  NexusInt128          operand[2];
  NexusInt128          zero;
  NexusInt128          minus_one;
  NexusInt128          sum;
  NexusInt128          back;
  NexusInt128          product;
  NexusInt128          reversed;
  NexusInt128          quotient;
  NexusInt128          remainder;
  NexusInt128          rebuilt;
  NexusInt128          shifted;
  NexusInt128          parsed;
  char                 text[NEXUS_INT128_TEXT_CAPACITY];
  uint64               draw_lo;
  uint64               draw_hi;
  uint64               draw_bits;
  uint64               draw_shift;
  uint32               bits;
  uint32               shift;
  uint32               round;
  uint32               side;
  uint32               base;
  uint_large           length;
  boolean              forward_ok;
  boolean              reverse_ok;

  zero      = nexus_int128_make(0U, 0U);
  minus_one = nexus_int128_from_int64(-1);
  nexus_random_generator_initialize_splitmix64(&generator, 0x1285EEDULL);

  for (round = 0U; round < N_INT128_TEST_PROPERTY_ROUNDS; round++) {
    for (side = 0U; side < 2U; side++) {
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_random_generator_uint64_get(&generator, &draw_lo)->code == GLOBAL_NEXUS_ERROR_SUCCESS &&
                                      nexus_random_generator_uint64_get(&generator, &draw_hi)->code == GLOBAL_NEXUS_ERROR_SUCCESS &&
                                      nexus_random_generator_uint64_get(&generator, &draw_bits)->code == GLOBAL_NEXUS_ERROR_SUCCESS,
                                  "int128 property draw failed");

      /* A magnitude of 0 to 127 bits, then a sign, so small and huge operands both occur. */
      bits = (uint32)(draw_bits % 128U);

      if (bits == 0U) {
        operand[side] = zero;
      } else if (bits <= 64U) {
        operand[side] = nexus_int128_make((bits == 64U) ? draw_lo : (draw_lo & (((uint64)1U << bits) - 1U)), 0U);
      } else {
        operand[side] = nexus_int128_make(draw_lo, draw_hi & (((uint64)1U << (bits - 64U)) - 1U));
      }

      if (((draw_bits >> 8U) & 1U) != 0U) {
        NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_negate(operand[side], &operand[side]), "int128 negation of a magnitude below 2^127 failed");
      }
    }

    /* addition and subtraction undo each other whenever the sum is representable */
    if (nexus_int128_add(operand[0], operand[1], &sum)) {
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_subtract(sum, operand[1], &back) && nexus_int128_compare(back, operand[0]) == 0,
                                  "int128 round %u: subtract did not undo add", round);
    }

    /* multiplication commutes, including whether it fits */
    forward_ok = nexus_int128_multiply(operand[0], operand[1], &product);
    reverse_ok = nexus_int128_multiply(operand[1], operand[0], &reversed);
    NEXUS_PROGRAM_ASSERT_ALWAYS(forward_ok == reverse_ok && (!forward_ok || nexus_int128_compare(product, reversed) == 0),
                                "int128 round %u: multiply does not commute", round);

    /* left == quotient * right + remainder, and the remainder takes the dividend's sign */
    if (operand[1].lo != 0U || operand[1].hi != 0U) {
      if (nexus_int128_divide_modulo(operand[0], operand[1], &quotient, &remainder)) {
        NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_multiply(quotient, operand[1], &rebuilt) && nexus_int128_add(rebuilt, remainder, &rebuilt) &&
                                        nexus_int128_compare(rebuilt, operand[0]) == 0,
                                    "int128 round %u: quotient * divisor + remainder is not the dividend", round);
        NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_compare(remainder, zero) == 0 ||
                                        (nexus_int128_compare(remainder, zero) < 0) == (nexus_int128_compare(operand[0], zero) < 0),
                                    "int128 round %u: remainder sign differs from the dividend", round);
      } else {
        /* The only quotient that cannot be represented is -2^127 / -1. */
        NEXUS_PROGRAM_ASSERT_ALWAYS(operand[0].lo == 0U && operand[0].hi == ((uint64)1U << 63U) && nexus_int128_compare(operand[1], minus_one) == 0,
                                    "int128 round %u: division failed for a representable quotient", round);
      }
    }

    /* a representable left shift is undone by the arithmetic right shift */
    NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_random_generator_uint64_get(&generator, &draw_shift)->code == GLOBAL_NEXUS_ERROR_SUCCESS,
                                "int128 shift draw failed");
    shift = (uint32)(draw_shift % 128U);

    if (nexus_int128_shift_left(operand[0], shift, &shifted)) {
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_shift_right(shifted, shift, &back) && nexus_int128_compare(back, operand[0]) == 0,
                                  "int128 round %u: right shift did not undo left shift", round);
    }

    /* writing then parsing returns the value in both bases */
    for (base = 10U; base <= 16U; base += 6U) {
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_write(operand[0], base, text, NEXUS_INT128_TEXT_CAPACITY, &length) &&
                                      length < NEXUS_INT128_TEXT_CAPACITY && nexus_int128_parse(text, length, base, &parsed) &&
                                      nexus_int128_compare(parsed, operand[0]) == 0,
                                  "int128 round %u: text round trip failed in base %u", round, base);
    }
  }
}

/* The edges of the conversions to and from 64-bit integers. */
static void n_int128_test_conversions(void) {
  int64       narrow;
  uint64      wide;
  NexusInt128 value;

  value = nexus_int128_from_int64(INT64_MIN_VAL);
  NEXUS_PROGRAM_ASSERT_ALWAYS(value.hi == UINT64_MAX_VAL && value.lo == ((uint64)1U << 63U), "int128 from_int64 did not sign-extend");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_to_int64(value, &narrow) && narrow == INT64_MIN_VAL, "int128 lost INT64_MIN");

  value = nexus_int128_from_uint64(UINT64_MAX_VAL);
  NEXUS_PROGRAM_ASSERT_ALWAYS(value.hi == 0U && value.lo == UINT64_MAX_VAL, "int128 from_uint64 did not zero-extend");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_to_uint64(value, &wide) && wide == UINT64_MAX_VAL, "int128 lost UINT64_MAX");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_to_int64(value, &narrow), "int128 UINT64_MAX fits int64");
}

int main(void) {
  n_int128_test_vectors();
  n_int128_test_parse_and_write();
  n_int128_test_properties();
  n_int128_test_conversions();

  return 0;
}
