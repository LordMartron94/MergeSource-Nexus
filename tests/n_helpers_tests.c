/* The generic helpers Libraries built on: text and byte scans, timeouts, paths, descriptors and what the OS may refuse. */
#include <nexus.h>

#include <sys/resource.h>
#include <unistd.h>

static int n_helpers_tests_failures = 0;

#define CHECK(condition) n_helpers_tests_check(__LINE__, (condition) ? TRUE : FALSE, #condition)
#define OK(expression)   CHECK((expression)->code == GLOBAL_NEXUS_ERROR_SUCCESS)

static void n_helpers_tests_check(uint32 line, boolean held, const char *condition) {
  if (!held) {
    (void)nexus_stdio_stderr_write_formatted("line %u: %s\n", line, condition);
    n_helpers_tests_failures++;
  }
}

static void n_helpers_tests_text(void) {
  static const byte  valid[]     = {'a', 0xC3, 0xA9, 0xEF, 0xBF, 0xBD, 0x00, 0xF0, 0x9F, 0x99, 0x82};
  static const byte  surrogate[] = {0xED, 0xA0, 0x80};
  static const byte  cut[]       = {'a', 0xC3};
  NexusStringBuilder builder     = nexus_strings_string_builder_create_growable(0U);
  char               text[32];

  CHECK(nexus_strings_utf8_is_valid(valid, NEXUS_SIZEOF(valid)));
  CHECK(!nexus_strings_utf8_is_valid(surrogate, NEXUS_SIZEOF(surrogate)));
  CHECK(!nexus_strings_utf8_is_valid(cut, NEXUS_SIZEOF(cut)));
  CHECK(nexus_strings_utf8_is_valid(cut, 1U));

  CHECK(nexus_strings_bytes_equal_ignoring_case("ChUnKeD, rest", 7U, "chunked"));
  CHECK(!nexus_strings_bytes_equal_ignoring_case("chunked", 6U, "chunked"));
  CHECK(!nexus_strings_bytes_equal_ignoring_case("chunked", 7U, "chunk"));
  CHECK(!nexus_strings_bytes_equal_ignoring_case("a\0b", 3U, "a"));

  CHECK(nexus_memory_bytes_find("abc", 3U, (byte)'b') == 1U);
  CHECK(nexus_memory_bytes_find("abc", 3U, (byte)'z') == 3U);
  CHECK(nexus_memory_bytes_find(NULL, 0U, (byte)'z') == 0U);

  nexus_strings_string_builder_push_bytes(&builder, "ab", 2U);
  nexus_strings_string_builder_push_bytes(&builder, "cd", 2U);
  CHECK(nexus_strings_string_equals(nexus_strings_string_builder_string_get(&builder), "abcd"));
  nexus_strings_string_builder_destroy(&builder);

  /* The most negative int64, which stb_sprintf negates. */
  (void)nexus_strings_string_format_with_truncation(text, NEXUS_SIZEOF(text), "%lld", (long long)INT64_MIN_VAL);
  CHECK(nexus_strings_string_equals(text, "-9223372036854775808"));
}

static void n_helpers_tests_reals(void) {
  volatile real64 zero64 = 0.0;
  volatile real32 zero32 = 0.0F;

  CHECK(nexus_real64_is_finite(0.0));
  CHECK(nexus_real64_is_finite(REAL64_MAX_VAL));
  CHECK(nexus_real64_is_finite(-REAL64_MAX_VAL));
  CHECK(!nexus_real64_is_finite(1.0 / zero64));
  CHECK(!nexus_real64_is_finite(-1.0 / zero64));
  CHECK(!nexus_real64_is_finite(zero64 / zero64));

  CHECK(nexus_real32_is_finite(0.0F));
  CHECK(nexus_real32_is_finite(REAL32_MAX_VAL));
  CHECK(nexus_real32_is_finite(-REAL32_MAX_VAL));
  CHECK(!nexus_real32_is_finite(1.0F / zero32));
  CHECK(!nexus_real32_is_finite(-1.0F / zero32));
  CHECK(!nexus_real32_is_finite(zero32 / zero32));

  CHECK(nexus_real_is_finite((f_real)F_REAL_MAX));
  CHECK(!nexus_real_is_finite((f_real)(1.0 / zero64)));
}

static void n_helpers_tests_time_and_arena(void) {
  NexusDataArena arena;
  NexusTime      now = nexus_time_get_monotonic();
  int32          left;
  void          *first;
  void          *second;

  left = nexus_time_timeout_ms_get(nexus_time_add_duration(now, nexus_time_duration_from_milliseconds(5000)));
  CHECK(left > 4000 && left <= 5000);
  CHECK(nexus_time_timeout_ms_get(now) == 0);
  CHECK(nexus_time_timeout_ms_shorter(-1, 3) == 3);
  CHECK(nexus_time_timeout_ms_shorter(3, -1) == 3);
  CHECK(nexus_time_timeout_ms_shorter(2, 3) == 2);
  CHECK(nexus_time_timeout_ms_shorter(-1, -1) == -1);

  nexus_data_arena_initialize(&arena);
  first  = nexus_data_arena_allocate(&arena, 0U);
  second = nexus_data_arena_allocate(&arena, 0U);
  CHECK(first != NULL && second != NULL && first != second);
  nexus_data_arena_release(&arena);
}

static void n_helpers_tests_files(void) {
  NexusPath        directory;
  NexusPath        other;
  NexusPath        file;
  NexusPath        link;
  NexusPath        outside;
  NexusPathInfo    info;
  NexusFileHandle *handle = NULL;

  OK(nexus_filesystem_directory_temporary_create("nexus-helpers-", &directory));
  OK(nexus_filesystem_directory_temporary_create("nexus-helpers-", &other));
  CHECK(!nexus_strings_string_equals(directory.buffer, other.buffer));
  OK(nexus_filesystem_path_resolve(&directory, &directory));

  CHECK(nexus_filesystem_path_is_inside(&directory, &directory));
  CHECK(!nexus_filesystem_path_is_inside(&directory, &other));
  file = nexus_filesystem_path_create("/");
  CHECK(nexus_filesystem_path_is_inside(&file, &directory));

  file = directory;
  nexus_filesystem_path_join(&file, "file");
  CHECK(nexus_filesystem_path_is_inside(&directory, &file));
  CHECK(!nexus_filesystem_path_is_inside(&file, &directory));
  OK(nexus_filesystem_bytes_write(&file, (const byte *)"text", 4U));

  OK(nexus_filesystem_file_open_beneath(&directory, &file, &handle, &info));
  CHECK(handle != NULL && info.type == NPT_FILE && info.size == 4U);
  OK(nexus_filesystem_file_close(handle));

  /* A link put where the file was, and one put where a directory was, are both refused. */
  outside = other;
  nexus_filesystem_path_join(&outside, "secret");
  OK(nexus_filesystem_bytes_write(&outside, (const byte *)"secret", 6U));
  link = directory;
  nexus_filesystem_path_join(&link, "link");
  CHECK(symlink(outside.buffer, link.buffer) == 0);
  CHECK(nexus_filesystem_file_open_beneath(&directory, &link, &handle, &info)->code != GLOBAL_NEXUS_ERROR_SUCCESS && handle == NULL);
  link = directory;
  nexus_filesystem_path_join(&link, "sub");
  CHECK(symlink(other.buffer, link.buffer) == 0);
  nexus_filesystem_path_join(&link, "secret");
  CHECK(nexus_filesystem_file_open_beneath(&directory, &link, &handle, &info)->code != GLOBAL_NEXUS_ERROR_SUCCESS && handle == NULL);
  CHECK(nexus_filesystem_file_open_beneath(&directory, &outside, &handle, &info)->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_filesystem_file_open_beneath(&directory, &directory, &handle, &info)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE);

  OK(nexus_filesystem_directory_delete(&directory, TRUE));
  OK(nexus_filesystem_directory_delete(&other, TRUE));
  nexus_program_errors_pool_reset();
}

static void n_helpers_tests_wait(void) {
  NexusNetworkWaitSet  *set = NULL;
  NexusNetworkWaitEntry entry;
  struct rlimit         limit;
  struct rlimit         none;
  uint_large            given;
  uint32                ready;
  int32                 reader;
  int32                 writer;

  OK(nexus_network_wait_set_create(1U, &set));
  OK(nexus_platform_descriptor_pipe_create(&reader, &writer));
  entry.socket     = NULL;
  entry.descriptor = reader;
  entry.events     = (uint32)NNE_READABLE;
  OK(nexus_network_wait(set, &entry, 1U, 0, &ready));
  CHECK(ready == 0U);
  OK(nexus_platform_descriptor_write(writer, (const byte *)"x", 1U, &given));
  OK(nexus_network_wait(set, &entry, 1U, 1000, &ready));
  CHECK(ready == 1U && (entry.ready_events & (uint32)NNE_READABLE) != 0U);
  OK(nexus_platform_descriptor_close(reader));
  OK(nexus_platform_descriptor_close(writer));
  nexus_network_wait_set_destroy(&set);

  /* No descriptor may be opened: the wake handle is refused. */
  CHECK(getrlimit(RLIMIT_NOFILE, &limit) == 0);
  none          = limit;
  none.rlim_cur = 0;
  CHECK(setrlimit(RLIMIT_NOFILE, &none) == 0);
  CHECK(nexus_network_wait_set_create(1U, &set)->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(set == NULL);
  CHECK(setrlimit(RLIMIT_NOFILE, &limit) == 0);
  nexus_program_errors_pool_reset();
}

int main(void) {
  n_helpers_tests_text();
  n_helpers_tests_reals();
  n_helpers_tests_time_and_arena();
  n_helpers_tests_files();
  n_helpers_tests_wait();

  return n_helpers_tests_failures == 0 ? 0 : 1;
}
