#include <nexus.h>

static boolean n_random_range_error_has_code(const NexusError *error, NexusErrorCode code) {
  while (error != NULL) {
    if (error->code == code) {
      return TRUE;
    }

    error = error->contained_error;
  }

  return FALSE;
}

static void n_random_range_test_endpoints(void) {
  NexusRandomGenerator generator;
  NexusError          *error;
  byte                 tape[24];
  real32               value32;
  real64               value64;
  uint32               index;

  /* The first draw is zero, the second one half, and the last the top grid point. */
  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  tape[7] = 0x80U;
  for (index = 8U; index < 12U; index++) {
    tape[index] = 0xffU;
  }

  nexus_random_generator_initialize_tape(&generator, tape, 12U);
  error = nexus_random_generator_real32_range_get(&generator, -2.0F, 2.0F, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value32 == -2.0F, "real32 range excluded minimum");
  error = nexus_random_generator_real32_range_get(&generator, -2.0F, 2.0F, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value32 == 0.0F, "real32 midpoint is incorrect");
  error = nexus_random_generator_real32_range_get(&generator, 0.0F, 1.0F, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value32 == 1.0F - (REAL32_EPSILON / 2.0F),
                              "real32 range included maximum");
  value32 = 123.0F;
  error   = nexus_random_generator_real32_range_get(&generator, -2.0F, 2.0F, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED) && value32 == 123.0F,
                              "real32 range exhaustion changed output");

  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  tape[15] = 0x80U;
  for (index = 16U; index < 24U; index++) {
    tape[index] = 0xffU;
  }

  nexus_random_generator_initialize_tape(&generator, tape, 24U);
  error = nexus_random_generator_real64_range_get(&generator, -2.0, 2.0, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value64 == -2.0, "real64 range excluded minimum");
  error = nexus_random_generator_real64_range_get(&generator, -2.0, 2.0, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value64 == 0.0, "real64 midpoint is incorrect");
  error = nexus_random_generator_real64_range_get(&generator, 0.0, 1.0, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value64 == 1.0 - (REAL64_EPSILON / 2.0), "real64 range included maximum");
  value64 = 123.0;
  error   = nexus_random_generator_real64_range_get(&generator, -2.0, 2.0, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED) && value64 == 123.0,
                              "real64 range exhaustion changed output");
}

static void n_random_range_test_rounding(void) {
  NexusRandomGenerator generator;
  NexusError          *error;
  byte                 tape[16];
  real32               value32;
  real64               value64;
  uint32               discarded32;
  uint64               discarded64;

  /* A top-grid draw rounds to the adjacent upper bound and must be redrawn. */
  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  nexus_memory_bytes_set(tape, 4U, 0xffU);
  nexus_random_generator_initialize_tape(&generator, tape, 8U);
  error = nexus_random_generator_real32_range_get(&generator, 1.0F, 1.0F + REAL32_EPSILON, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value32 == 1.0F, "real32 upper-bound rejection failed");
  error = nexus_random_generator_uint32_get(&generator, &discarded32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED),
                              "real32 rejection did not consume two draws");
  value32 = 123.0F;
  nexus_random_generator_initialize_tape(&generator, tape, 4U);
  error = nexus_random_generator_real32_range_get(&generator, 1.0F, 1.0F + REAL32_EPSILON, &value32);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED) && value32 == 123.0F,
                              "real32 rejection exhaustion changed output");

  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  nexus_memory_bytes_set(tape, 8U, 0xffU);
  nexus_random_generator_initialize_tape(&generator, tape, 16U);
  error = nexus_random_generator_real64_range_get(&generator, 1.0, 1.0 + REAL64_EPSILON, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value64 == 1.0, "real64 upper-bound rejection failed");
  error = nexus_random_generator_uint64_get(&generator, &discarded64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED),
                              "real64 rejection did not consume two draws");
  value64 = 123.0;
  nexus_random_generator_initialize_tape(&generator, tape, 8U);
  error = nexus_random_generator_real64_range_get(&generator, 1.0, 1.0 + REAL64_EPSILON, &value64);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_random_range_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED) && value64 == 123.0,
                              "real64 rejection exhaustion changed output");
}

static void n_random_range_test_intervals(void) {
  static const real32  intervals32[][2] = {{-REAL32_MAX_VAL, REAL32_MAX_VAL},
                                           {REAL32_MAX_VAL * (1.0F - REAL32_EPSILON), REAL32_MAX_VAL},
                                           {-REAL32_MAX_VAL, -REAL32_MAX_VAL * (1.0F - REAL32_EPSILON)},
                                           {-10.0F, -2.0F},
                                           {2.0F, 10.0F},
                                           {0.0F, REAL32_MIN_VAL * REAL32_EPSILON},
                                           {REAL32_MIN_VAL * REAL32_EPSILON, 2.0F * REAL32_MIN_VAL * REAL32_EPSILON},
                                           {-REAL32_MIN_VAL * REAL32_EPSILON, 0.0F}};
  static const real64  intervals64[][2] = {{-REAL64_MAX_VAL, REAL64_MAX_VAL},
                                           {REAL64_MAX_VAL * (1.0 - REAL64_EPSILON), REAL64_MAX_VAL},
                                           {-REAL64_MAX_VAL, -REAL64_MAX_VAL * (1.0 - REAL64_EPSILON)},
                                           {-10.0, -2.0},
                                           {2.0, 10.0},
                                           {0.0, REAL64_MIN_VAL * REAL64_EPSILON},
                                           {REAL64_MIN_VAL * REAL64_EPSILON, 2.0 * REAL64_MIN_VAL * REAL64_EPSILON},
                                           {-REAL64_MIN_VAL * REAL64_EPSILON, 0.0}};
  NexusRandomGenerator generator;
  NexusRandomGenerator replay;
  NexusError          *error;
  real32               value32;
  real32               replay32;
  real64               value64;
  real64               replay64;
  uint_large           interval;
  uint_large           draw;

  nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
  nexus_random_generator_initialize_pcg32(&replay, 42U, 54U);
  for (interval = 0; interval < NEXUS_SIZEOF(intervals32) / NEXUS_SIZEOF(intervals32[0]); interval++) {
    for (draw = 0; draw < 128U; draw++) {
      error = nexus_random_generator_real32_range_get(&generator, intervals32[interval][0], intervals32[interval][1], &value32);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value32 >= intervals32[interval][0] &&
                                      value32 < intervals32[interval][1],
                                  "real32 range escaped finite interval");
      error = nexus_random_source_real32_range_get(nexus_random_generator_source_get(&replay), intervals32[interval][0], intervals32[interval][1],
                                                   &replay32);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && replay32 == value32, "real32 range replay mismatch");
    }
  }

  nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
  nexus_random_generator_initialize_pcg32(&replay, 42U, 54U);
  for (interval = 0; interval < NEXUS_SIZEOF(intervals64) / NEXUS_SIZEOF(intervals64[0]); interval++) {
    for (draw = 0; draw < 128U; draw++) {
      error = nexus_random_generator_real64_range_get(&generator, intervals64[interval][0], intervals64[interval][1], &value64);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && value64 >= intervals64[interval][0] &&
                                      value64 < intervals64[interval][1],
                                  "real64 range escaped finite interval");
      error = nexus_random_source_real64_range_get(nexus_random_generator_source_get(&replay), intervals64[interval][0], intervals64[interval][1],
                                                   &replay64);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && replay64 == value64, "real64 range replay mismatch");
    }
  }
}

static void n_random_range_test_checkpoint(void) {
  NexusRandomGenerator       generator;
  NexusRandomGenerator       restored;
  NexusRandomPcg32Checkpoint checkpoint;
  NexusRandomPcg32Checkpoint unchanged;
  byte                       left[73];
  byte                       right[73];
  uint32                     offset;
  NexusError                *error;

  for (offset = 0U; offset <= 8U; offset++) {
    nexus_random_generator_initialize_pcg32(&generator, UINT64_MAX_VAL, 54U);

    error = nexus_random_generator_fill(&generator, left, offset);

    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "PCG prefix must be available");

    nexus_random_generator_pcg32_checkpoint_get(&generator, &checkpoint);

    error = nexus_random_generator_pcg32_checkpoint_set(&restored, &checkpoint);

    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "Valid PCG checkpoint must restore");

    error = nexus_random_generator_fill(&generator, left, NEXUS_SIZEOF(left));

    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "PCG continuation must succeed");

    error = nexus_random_generator_fill(&restored, right, NEXUS_SIZEOF(right));

    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && nexus_memory_bytes_equal(left, right, NEXUS_SIZEOF(left)),
                                "Checkpoint must preserve every buffered byte");

    nexus_random_generator_pcg32_checkpoint_get(&restored, &unchanged);

    checkpoint.increment = 2U;
    error                = nexus_random_generator_pcg32_checkpoint_set(&restored, &checkpoint);

    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_RANDOM_ERROR_CHECKPOINT, "Even PCG increment must be rejected");

    nexus_random_generator_pcg32_checkpoint_get(&restored, &checkpoint);

    NEXUS_PROGRAM_ASSERT_ALWAYS(checkpoint.state == unchanged.state && checkpoint.increment == unchanged.increment &&
                                    checkpoint.next_byte == unchanged.next_byte,
                                "Rejected restore must preserve state");
  }
}

int main(void) {
  n_random_range_test_checkpoint();
  n_random_range_test_endpoints();
  n_random_range_test_rounding();
  n_random_range_test_intervals();

  return 0;
}
