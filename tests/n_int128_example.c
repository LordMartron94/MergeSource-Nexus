#include <nexus.h>

/*
Summary: how a constant folder calls the NexusInt128 API, as one runnable program.
Description:
  A FIDL compiler folds integer constant expressions exactly and rejects a result that does not fit the declared
  type. Every fallible call is tested, and a failed call leaves its output as it was, so a rejected expression
  costs the caller one diagnostic and no re-initialisation. NexusInt128 is a two-word value: nothing here
  allocates, owns or releases anything. notes/plans/forma-fidl/api-examples.md section 8 describes the same cases.
*/

#define N_INT128_EXAMPLE_UNTOUCHED 7U

/* Success: (2^63 * 4) / 8 - 1 is exact although 2^63 * 4 needs 66 bits and would have wrapped a 64-bit evaluator. */
static void n_int128_example_fold(void) {
  NexusInt128 base     = nexus_int128_from_uint64(0x8000000000000000ULL);
  NexusInt128 product  = nexus_int128_make(0U, 0U);
  NexusInt128 quotient = nexus_int128_make(0U, 0U);
  NexusInt128 folded   = nexus_int128_make(0U, 0U);
  int64       narrow   = 0;
  char        text[NEXUS_INT128_TEXT_CAPACITY];
  uint_large  length = 0U;

  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_multiply(base, nexus_int128_from_int64(4), &product), "the product is representable");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_divide(product, nexus_int128_from_int64(8), &quotient), "the quotient is representable");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_subtract(quotient, nexus_int128_from_int64(1), &folded), "the difference is representable");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_write(folded, 10U, text, NEXUS_INT128_TEXT_CAPACITY, &length), "the capacity constant always suffices");
  NEXUS_PROGRAM_ASSERT_ALWAYS(length == 19U && nexus_memory_bytes_equal(text, "4611686018427387903", length), "the folded value is 2^62 - 1");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_to_int64(folded, &narrow) && narrow == 4611686018427387903LL, "the value fits the declared int64");
}

/* Failure and recovery: 2^127 - 1 plus one is not representable; the caller reports it and moves on with its state intact. */
static void n_int128_example_unrepresentable(void) {
  NexusInt128 maximum = nexus_int128_make(0xffffffffffffffffULL, 0x7fffffffffffffffULL);
  NexusInt128 sum     = nexus_int128_make(N_INT128_EXAMPLE_UNTOUCHED, 0U);
  boolean     fits;

  fits = nexus_int128_add(maximum, nexus_int128_from_int64(1), &sum);

  NEXUS_PROGRAM_ASSERT_ALWAYS(!fits, "one past the maximum must be refused, not wrapped");
  NEXUS_PROGRAM_ASSERT_ALWAYS(sum.lo == N_INT128_EXAMPLE_UNTOUCHED && sum.hi == 0U, "a refused operation must leave its output as it was");
}

/* Failure and recovery for literals: out-of-range and malformed text are refused, a good literal is read exactly. */
static void n_int128_example_literals(void) {
  const char  too_large[] = "170141183460469231731687303715884105728";
  NexusInt128 value       = nexus_int128_make(N_INT128_EXAMPLE_UNTOUCHED, 0U);
  int64       narrow      = 0;

  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_parse(too_large, NEXUS_SIZEOF(too_large) - 1U, 10U, &value), "2^127 is outside the range");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_parse("12x", 3U, 10U, &value), "a trailing letter is malformed in base 10");
  NEXUS_PROGRAM_ASSERT_ALWAYS(value.lo == N_INT128_EXAMPLE_UNTOUCHED && value.hi == 0U, "a refused literal must leave the output as it was");

  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_parse("-42", 3U, 10U, &value), "a signed decimal literal is accepted");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_to_int64(value, &narrow) && narrow == -42, "-42 narrows exactly");
}

/* Checked narrowing: 2^64 is a valid constant but fits neither 64-bit type, so the declaration that asks for one is diagnosed. */
static void n_int128_example_narrowing(void) {
  NexusInt128 wide        = nexus_int128_make(0U, 0U);
  int64       as_signed   = 0x5a5a;
  uint64      as_unsigned = 0x5a5a;

  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_int128_shift_left(nexus_int128_from_int64(1), 64U, &wide), "2^64 is representable in 128 bits");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_to_int64(wide, &as_signed) && as_signed == 0x5a5a, "2^64 does not fit an int64");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_int128_to_uint64(wide, &as_unsigned) && as_unsigned == 0x5a5a, "2^64 does not fit a uint64");
}

int main(void) {
  n_int128_example_fold();
  n_int128_example_unrepresentable();
  n_int128_example_literals();
  n_int128_example_narrowing();

  return 0;
}
