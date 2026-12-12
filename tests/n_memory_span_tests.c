#include <nexus.h>

int main(void) {
  byte   storage[16];
  size_t bytes;

  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_ranges_overlap(storage, 8U, storage + 7, 1U), "%s", "a shared last byte was missed");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_ranges_overlap(storage + 7, 1U, storage, 8U), "%s", "overlap depends on argument order");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_memory_ranges_overlap(storage, 8U, storage + 8, 8U), "%s", "adjacent ranges overlap");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_memory_ranges_overlap(storage, 0U, storage, 8U), "%s", "an empty range overlaps");

  bytes = 0U;
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_span_validate(storage, 4U, 4U, &bytes) && bytes == 16U, "%s", "a valid span was refused");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_span_validate(NULL, 0U, 8U, &bytes) && bytes == 0U, "%s", "an empty absent array was refused");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_memory_span_validate(NULL, 1U, 8U, &bytes), "%s", "an absent array was accepted");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_memory_span_validate(storage, ((size_t)-1 / 2U), 4U, &bytes), "%s", "a wrapping size was accepted");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_memory_span_validate(storage, (size_t)-1, 1U, &bytes), "%s", "a wrapping end address was accepted");

  return 0;
}
