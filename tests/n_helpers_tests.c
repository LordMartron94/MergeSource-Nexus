/* The generic helpers Libraries built on: text and byte scans, timeouts, paths, descriptors and what the OS may refuse. */
#include <nexus.h>

#include <sys/resource.h>
#include <sys/stat.h>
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

static void n_helpers_tests_strings(void) {
  static const char *const names[] = {"b", "a\xc3\xa9", "a", "B"};
  const char              *sorted[4];
  char                     long_text[5000];
  NexusDataArray           view;
  NexusDataArena           arena;
  const NexusJson         *number = NULL;
  uint32                   i;

  CHECK(nexus_strings_string_compare("a", "a") == 0);
  CHECK(nexus_strings_string_compare("a", "b") < 0);
  CHECK(nexus_strings_string_compare("ab", "a") > 0);
  CHECK(nexus_strings_string_compare("B", "a") < 0);
  CHECK(nexus_strings_string_compare("\xc3\xa9", "z") > 0);

  CHECK(nexus_strings_string_equals_nullable(NULL, NULL));
  CHECK(!nexus_strings_string_equals_nullable(NULL, ""));
  CHECK(!nexus_strings_string_equals_nullable("", NULL));
  CHECK(nexus_strings_string_equals_nullable("x", "x"));
  CHECK(!nexus_strings_string_equals_nullable("x", "y"));

  for (i = 0U; i < 4U; i++) {
    sorted[i] = names[i];
  }

  view = nexus_data_array_view_create((void *)sorted, NEXUS_SIZEOF(sorted[0]), 4U);
  nexus_data_array_sort(&view, nexus_strings_string_pointer_compare, NULL);
  CHECK(sorted[0] == names[3] && sorted[1] == names[2] && sorted[2] == names[1] && sorted[3] == names[0]);

  nexus_data_arena_initialize(&arena);
  CHECK(nexus_data_arena_string_copy(&arena, NULL) == NULL);
  CHECK(nexus_strings_string_equals(nexus_data_arena_string_copy(&arena, "copy"), "copy"));
  CHECK(nexus_strings_string_equals(nexus_data_arena_string_format(&arena, "\"%s\" %u", "a", 7U), "\"a\" 7"));
  CHECK(nexus_strings_string_equals(nexus_data_arena_string_format(&arena, "%s", ""), ""));

  /* Longer than a block of the arena would have to hold at once. */
  for (i = 0U; i < 4999U; i++) {
    long_text[i] = 'x';
  }

  long_text[4999] = '\0';
  CHECK(nexus_strings_string_length_get(nexus_data_arena_string_format(&arena, "%s%s", long_text, long_text)) == 9998U);

  OK(nexus_json_parse(&arena, "12", 2U, &number));
  CHECK(nexus_json_number_is_integer(number));
  OK(nexus_json_parse(&arena, "1.0", 3U, &number));
  CHECK(!nexus_json_number_is_integer(number));
  OK(nexus_json_parse(&arena, "1E2", 3U, &number));
  CHECK(!nexus_json_number_is_integer(number));
  OK(nexus_json_parse(&arena, "\"1\"", 3U, &number));
  CHECK(!nexus_json_number_is_integer(number));
  CHECK(!nexus_json_number_is_integer(NULL));
  nexus_data_arena_release(&arena);
}

static void n_helpers_tests_arena_list(void) {
  NexusDataArena arena;
  NexusDataList *numbers;
  NexusDataList *reserved;
  const uint32  *first = NULL;
  uint32         zero  = 0U;
  uint32         i;

  nexus_data_arena_initialize(&arena);
  numbers = nexus_data_list_create_in_arena(&arena, NEXUS_SIZEOF(i), 0U);
  CHECK(nexus_data_list_length_get(numbers) == 0U && nexus_data_list_capacity_get(numbers) == 0U);

  for (i = 0U; i < 100U; i++) {
    (void)nexus_data_list_append(numbers, &i);
    first = first == NULL ? (const uint32 *)nexus_data_list_data_get(numbers) : first;
  }

  CHECK(nexus_data_list_length_get(numbers) == 100U);

  for (i = 0U; i < 100U; i++) {
    CHECK(*(const uint32 *)nexus_data_list_at(numbers, i) == i);
  }

  /* What was handed out stays readable. */
  CHECK(first[0] == 0U && first != (const uint32 *)nexus_data_list_data_get(numbers));

  nexus_data_list_insert(numbers, 1U, &zero);
  CHECK(nexus_data_list_length_get(numbers) == 101U && *(const uint32 *)nexus_data_list_at(numbers, 2U) == 1U);

  /* Destroy leaves an arena list to its arena. */
  nexus_data_list_destroy(numbers);
  CHECK(nexus_data_list_length_get(numbers) == 101U);

  reserved = nexus_data_list_create_in_arena(&arena, NEXUS_SIZEOF(i), 8U);
  nexus_data_list_reserve(reserved, 32U);
  CHECK(nexus_data_list_length_get(reserved) == 0U && nexus_data_list_capacity_get(reserved) >= 32U);
  nexus_data_arena_release(&arena);
}

/* Summary: path with name joined to it, levels times. */
static void n_helpers_tests_path_deepen(NexusPath *path, const char *name, uint32 levels) {
  uint32 i;

  for (i = 0U; i < levels; i++) {
    nexus_filesystem_path_join(path, name);
    OK(nexus_filesystem_directory_create(path));
  }
}

static NexusError *n_helpers_tests_entry_pass(const NexusPath *entry_path, NexusPathType entry_type, void *user_data) {
  (void)entry_path;
  (void)entry_type;
  (void)user_data;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

static NexusError *n_helpers_tests_child_pass(const NexusPath *entry_path, void *user_data) {
  (void)entry_path;
  (void)user_data;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

/*
A tree whose deepest path does not fit a NexusPath, which only a rename can make: both halves are created within it.
*/
static void n_helpers_tests_deep_paths(void) {
  NexusDataList *entries = NULL;
  NexusDataArena arena;

  NexusPath root;
  NexusPath deep;
  NexusPath half;
  NexusPath grafted;
  NexusPath moved;

  char   name[251];
  uint32 i;

  for (i = 0U; i < 250U; i++) {
    name[i] = 'n';
  }

  name[250] = '\0';
  OK(nexus_filesystem_directory_temporary_create("nexus-deep", &root));
  deep = root;
  n_helpers_tests_path_deepen(&deep, name, 14U);
  half = root;
  n_helpers_tests_path_deepen(&half, "half", 1U);
  moved = half;
  n_helpers_tests_path_deepen(&half, name, 4U);
  grafted = deep;
  nexus_filesystem_path_join(&grafted, "half");
  OK(nexus_filesystem_path_rename(&moved, &grafted));

  nexus_data_arena_initialize(&arena);
  CHECK(nexus_filesystem_directory_walk(&root, TRUE, n_helpers_tests_entry_pass, NULL)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG);
  CHECK(nexus_filesystem_directory_entries_collect(&arena, &root, TRUE, &entries)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG);
  CHECK(entries == NULL);
  nexus_data_arena_release(&arena);

  /* The visit and the delete join the same way. */
  for (i = 0U; i < 2U; i++) {
    nexus_filesystem_path_join(&grafted, name);
  }

  CHECK(nexus_filesystem_directory_visit(&grafted, n_helpers_tests_child_pass, NULL)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG);
  CHECK(nexus_filesystem_directory_delete(&root, TRUE)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG);

  grafted = deep;
  nexus_filesystem_path_join(&grafted, "half");
  OK(nexus_filesystem_path_rename(&grafted, &moved));
  OK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_program_errors_pool_reset();
}

static void n_helpers_tests_folder_reading(void) {
  const NexusFilesystemEntry *found;
  NexusDataList              *entries = NULL;
  NexusDataArena              arena;

  NexusPath root;
  NexusPath path;
  NexusPath link;

  byte      *bytes = NULL;
  uint_large size  = 0U;
  char       deep[5000];
  uint32     i;

  OK(nexus_filesystem_directory_temporary_create("nexus-folder", &root));
  path = root;
  nexus_filesystem_path_join(&path, "b/inner");
  OK(nexus_filesystem_bytes_write(&path, (const byte *)"inner", 5U));
  path = root;
  nexus_filesystem_path_join(&path, "a");
  OK(nexus_filesystem_bytes_write(&path, (const byte *)"", 0U));
  link = root;
  nexus_filesystem_path_join(&link, "c");
  OK(nexus_filesystem_symlink_create(&path, &link));
  CHECK(nexus_filesystem_symlink_create(&path, &link)->code != GLOBAL_NEXUS_ERROR_SUCCESS);

  nexus_data_arena_initialize(&arena);
  OK(nexus_filesystem_directory_entries_collect(&arena, &root, TRUE, &entries));
  CHECK(nexus_data_list_length_get(entries) == 4U);

  if (nexus_data_list_length_get(entries) == 4U) {
    found = (const NexusFilesystemEntry *)nexus_data_list_data_get_const(entries);
    CHECK(nexus_strings_string_equals(found[0].path, "a") && found[0].type == NPT_FILE);
    CHECK(nexus_strings_string_equals(found[1].path, "b") && found[1].type == NPT_DIRECTORY);
    CHECK(nexus_strings_string_equals(found[2].path, "b/inner") && found[2].type == NPT_FILE);
    CHECK(nexus_strings_string_equals(found[3].path, "c") && found[3].type == NPT_SYMLINK);
  }

  OK(nexus_filesystem_directory_entries_collect(&arena, &root, FALSE, &entries));
  CHECK(nexus_data_list_length_get(entries) == 3U);

  OK(nexus_filesystem_bytes_read_beneath(&arena, &root, "b/inner", &bytes, &size));
  CHECK(size == 5U && nexus_strings_string_equals((const char *)bytes, "inner"));
  OK(nexus_filesystem_bytes_read_beneath(&arena, &root, "a", &bytes, &size));
  CHECK(size == 0U && bytes != NULL && bytes[0] == '\0');
  CHECK(nexus_filesystem_bytes_read_beneath(&arena, &root, "c", &bytes, &size)->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(bytes == NULL && size == 0U);
  CHECK(nexus_filesystem_bytes_read_beneath(&arena, &root, "absent", &bytes, &size)->code != GLOBAL_NEXUS_ERROR_SUCCESS);

  for (i = 0U; i < 4999U; i++) {
    deep[i] = i % 2U == 0U ? 'x' : '/';
  }

  deep[4999] = '\0';
  CHECK(nexus_filesystem_bytes_read_beneath(&arena, &root, deep, &bytes, &size)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG);
  nexus_data_arena_release(&arena);
  OK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_program_errors_pool_reset();
}

#define N_HELPERS_TESTS_KEY_SIZE 32U

static void n_helpers_tests_private_key(void) {
  byte      seed[N_HELPERS_TESTS_KEY_SIZE + 1U];
  byte      read[N_HELPERS_TESTS_KEY_SIZE];
  NexusPath root;
  NexusPath path;
  NexusPath other;
  uint32    i;

  for (i = 0U; i < NEXUS_SIZEOF(seed); i++) {
    seed[i] = (byte)(i + 1U);
  }

  nexus_memory_bytes_clear(read, NEXUS_SIZEOF(read));
  OK(nexus_filesystem_directory_temporary_create("nexus-key", &root));
  path = root;
  nexus_filesystem_path_join(&path, "seed");
  OK(nexus_filesystem_bytes_write(&path, seed, N_HELPERS_TESTS_KEY_SIZE));

  /* Others may read it: refused, and the key is left as it was. */
  CHECK(chmod(path.buffer, 0644) == 0);
  CHECK(nexus_filesystem_bytes_read_private(&path, read, N_HELPERS_TESTS_KEY_SIZE)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_PRIVATE_FILE);
  CHECK(read[0] == 0U);

  CHECK(chmod(path.buffer, 0600) == 0);
  OK(nexus_filesystem_bytes_read_private(&path, read, N_HELPERS_TESTS_KEY_SIZE));
  CHECK(nexus_memory_bytes_equal(read, seed, NEXUS_SIZEOF(read)));

  other = root;
  nexus_filesystem_path_join(&other, "long");
  OK(nexus_filesystem_bytes_write(&other, seed, NEXUS_SIZEOF(seed)));
  CHECK(chmod(other.buffer, 0600) == 0);
  CHECK(nexus_filesystem_bytes_read_private(&other, read, N_HELPERS_TESTS_KEY_SIZE)->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_PRIVATE_FILE);
  CHECK(nexus_filesystem_bytes_read_private(&root, read, N_HELPERS_TESTS_KEY_SIZE)->code != GLOBAL_NEXUS_ERROR_SUCCESS);

  OK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_program_errors_pool_reset();
}

static void n_helpers_tests_path_joined(void) {
  NexusPath base = nexus_filesystem_path_create("a");
  NexusPath path = nexus_filesystem_path_create_joined(&base, "b.txt");

  CHECK(nexus_strings_string_equals(path.buffer, "a/b.txt"));
  CHECK(path.path_length == 7U);
  CHECK(nexus_strings_string_equals(base.buffer, "a"));
}

static void n_helpers_tests_private_write(void) {
  static const byte secret[] = {1U, 2U, 3U, 4U};
  byte              read[NEXUS_SIZEOF(secret)];
  struct stat       info;
  NexusPath         root;
  NexusPath         path;
  NexusPath         temporary;
  NexusPath         bystander;
  byte             *bytes;
  uint_large        length;

  OK(nexus_filesystem_directory_temporary_create("nexus-secret", &root));
  path      = nexus_filesystem_path_create_joined(&root, "keys/seed");
  temporary = nexus_filesystem_path_create_joined(&root, "keys/seed.tmp");
  bystander = nexus_filesystem_path_create_joined(&root, "bystander");

  /* The missing folder is made, and what is written is what a private read accepts. */
  OK(nexus_filesystem_bytes_write_private(&path, secret, NEXUS_SIZEOF(secret)));
  CHECK(stat(path.buffer, &info) == 0 && (info.st_mode & 07777) == 0600);
  OK(nexus_filesystem_bytes_read_private(&path, read, NEXUS_SIZEOF(read)));
  CHECK(nexus_memory_bytes_equal(read, secret, NEXUS_SIZEOF(read)));

  /* A file that others could read is replaced by a private one; a link left beside it is not written through. */
  CHECK(chmod(path.buffer, 0644) == 0);
  OK(nexus_filesystem_bytes_write(&bystander, secret, 1U));
  OK(nexus_filesystem_symlink_create(&bystander, &temporary));
  OK(nexus_filesystem_bytes_write_private(&path, secret, NEXUS_SIZEOF(secret)));
  CHECK(stat(path.buffer, &info) == 0 && (info.st_mode & 07777) == 0600);
  OK(nexus_filesystem_bytes_read_allocated(&bystander, &bytes, &length));
  CHECK(length == 1U);
  nexus_memory_deallocate(bytes);

  /* A directory is not replaced, and nothing is left beside it. */
  path      = nexus_filesystem_path_create_joined(&root, "keys");
  temporary = nexus_filesystem_path_create_joined(&root, "keys.tmp");
  CHECK(nexus_filesystem_bytes_write_private(&path, secret, NEXUS_SIZEOF(secret))->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(stat(temporary.buffer, &info) != 0);

  OK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_program_errors_pool_reset();
}

#define N_HELPERS_TESTS_LARGE_SIZE 100000U

static void n_helpers_tests_file_digest(void) {
  static const byte abc_digest[] = {0xBA, 0x78, 0x16, 0xBF, 0x8F, 0x01, 0xCF, 0xEA, 0x41, 0x41, 0x40, 0xDE, 0x5D, 0xAE, 0x22, 0x23,
                                    0xB0, 0x03, 0x61, 0xA3, 0x96, 0x17, 0x7A, 0x9C, 0xB4, 0x10, 0xFF, 0x61, 0xF2, 0x00, 0x15, 0xAD};
  static byte       large[N_HELPERS_TESTS_LARGE_SIZE];
  byte              digest[NEXUS_HASH_SHA256_SIZE];
  byte              expected[NEXUS_HASH_SHA256_SIZE];
  NexusPath         root;
  NexusPath         path;
  uint32            i;

  for (i = 0U; i < N_HELPERS_TESTS_LARGE_SIZE; i++) {
    large[i] = (byte)(i * 7U);
  }

  OK(nexus_filesystem_directory_temporary_create("nexus-digest", &root));
  path = nexus_filesystem_path_create_joined(&root, "file");
  OK(nexus_filesystem_text_write(&path, "abc", 3U));
  OK(nexus_filesystem_file_digest(NHA_SHA256, &path, digest, NEXUS_SIZEOF(digest)));
  CHECK(nexus_memory_bytes_equal(digest, abc_digest, NEXUS_SIZEOF(digest)));

  /* A file larger than one read. */
  OK(nexus_filesystem_bytes_write(&path, large, NEXUS_SIZEOF(large)));
  OK(nexus_hash_sha256(large, NEXUS_SIZEOF(large), expected));
  OK(nexus_filesystem_file_digest(NHA_SHA256, &path, digest, NEXUS_SIZEOF(digest)));
  CHECK(nexus_memory_bytes_equal(digest, expected, NEXUS_SIZEOF(digest)));

  /* A failure leaves the output as it was. */
  path = nexus_filesystem_path_create_joined(&root, "missing");
  CHECK(nexus_filesystem_file_digest(NHA_SHA256, &path, digest, NEXUS_SIZEOF(digest))->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_filesystem_file_digest(NHA_SHA256, &root, digest, NEXUS_SIZEOF(digest))->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  CHECK(nexus_memory_bytes_equal(digest, expected, NEXUS_SIZEOF(digest)));

  OK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_program_errors_pool_reset();
}

static void n_helpers_tests_iso8601(void) {
  static const char *const refused[] = {"2026-01-02T03:04:05",   "2026-01-02 03:04:05Z",
                                        "2026-01-02T03:04:05.Z", "2026-01-02T03:04:05+01:00",
                                        "2026-02-29T00:00:00Z",  "2026-01-02T24:00:00Z",
                                        "2026-01-02T03:60:00Z",  "1969-12-31T23:59:59Z",
                                        "2600-01-01T00:00:00Z",  "2026-01-02T03:04:05.1234567890Z",
                                        "2026-01-02T03:04:05Zx", "2026-01-02",
                                        "2026-01-02T3:04:05Z",   ""};
  NexusTime                time;
  char                     text[NEXUS_TIME_ISO8601_SIZE];
  uint32                   index;

  CHECK(nexus_time_iso8601_parse("2026-01-02T03:04:05.678Z", &time));
  CHECK(nexus_time_iso8601_format(text, NEXUS_SIZEOF(text), time) == NEXUS_TIME_ISO8601_SIZE - 1U);
  CHECK(nexus_strings_string_equals(text, "2026-01-02T03:04:05.678Z"));

  CHECK(nexus_time_iso8601_parse("2026-01-02T03:04:05Z", &time));
  (void)nexus_time_iso8601_format(text, NEXUS_SIZEOF(text), time);
  CHECK(nexus_strings_string_equals(text, "2026-01-02T03:04:05.000Z"));

  CHECK(nexus_time_iso8601_parse("1970-01-01T00:00:00Z", &time) && time.time == 0U);

  for (index = 0U; index < NEXUS_SIZEOF(refused) / NEXUS_SIZEOF(refused[0]); index += 1U) {
    time.time = 7U;
    CHECK(!nexus_time_iso8601_parse(refused[index], &time));
    CHECK(time.time == 7U);
  }
}

static void n_helpers_tests_names(void) {
  char *copy = nexus_strings_string_duplicate("abc");

  CHECK(nexus_strings_string_equals(copy, "abc"));
  CHECK(nexus_strings_string_duplicate(NULL) == NULL);
  nexus_memory_deallocate(copy);

  /* "a", then a two-byte and a four-byte character. */
  CHECK(nexus_strings_utf8_prefix_size_get("a\xC3\xA9\xF0\x9F\x99\x82", 7U, 7U) == 7U);
  CHECK(nexus_strings_utf8_prefix_size_get("a\xC3\xA9\xF0\x9F\x99\x82", 7U, 6U) == 3U);
  CHECK(nexus_strings_utf8_prefix_size_get("a\xC3\xA9\xF0\x9F\x99\x82", 7U, 3U) == 3U);
  CHECK(nexus_strings_utf8_prefix_size_get("a\xC3\xA9\xF0\x9F\x99\x82", 7U, 2U) == 1U);
  CHECK(nexus_strings_utf8_prefix_size_get("abc", 3U, 0U) == 0U);
}

/* The shell starts a child of its own: only a group signal reaches both. */
static void n_helpers_tests_group_signal(void) {
  static const char *const argv[]  = {"setsid", "--", "sh", "-c", "sleep 30 & wait", NULL};
  static const char *const alone[] = {"sleep", "30", NULL};
  NexusProcessSpawnOptions options;
  NexusProcess            *process = NULL;
  NexusProcessExitStatus   status;
  boolean                  exited = FALSE;
  byte                     output[1];
  uint_large               taken = 0U;
  boolean                  ended = FALSE;

  options.argv              = argv;
  options.envp              = NULL;
  options.working_directory = NULL;
  options.stdin_mode        = NEXUS_PROCESS_STREAM_DISCARD;
  options.stdout_mode       = NEXUS_PROCESS_STREAM_PIPE;
  options.stderr_mode       = NEXUS_PROCESS_STREAM_DISCARD;
  OK(nexus_process_spawn(&options, &process));

  /* At once, whether or not setsid has made the group yet. */
  OK(nexus_process_group_signal(process, NEXUS_PROCESS_SIGNAL_TERMINATE));
  OK(nexus_process_wait(process, 5000, &status, &exited));
  CHECK(exited);

  /* The pipe ends only once the sleeping child, which holds it too, is gone. */
  OK(nexus_platform_descriptor_read(nexus_process_stdout_fd_get(process), output, NEXUS_SIZEOF(output), &taken, &ended));
  CHECK(ended);
  nexus_process_destroy(process);

  /* A child that leads no group is signalled itself. */
  options.argv = alone;
  OK(nexus_process_spawn(&options, &process));
  OK(nexus_process_group_signal(process, NEXUS_PROCESS_SIGNAL_KILL));
  OK(nexus_process_wait(process, 5000, &status, &exited));
  CHECK(exited);
  nexus_process_destroy(process);
}

/* Summary: a captured signal that arrives while a child is polled, waited for or read fails none of the three. */
static void n_helpers_tests_signalled_process(void) {
  static const char *const once[]    = {"sh", "-c", "sleep 0.2; kill -TERM $PPID; sleep 0.2", NULL};
  static const char *const lasting[] = {"sh", "-c", "sleep 0.2; kill -TERM $PPID; exec sleep 30", NULL};
  static const char *const often[]   = {"sh", "-c", "sleep 0.2; i=0; while [ $i -lt 20000 ]; do kill -TERM $PPID; i=$((i + 1)); done", NULL};

  NexusProcessSpawnOptions options;
  NexusProcess            *process = NULL;
  NexusProcessExitStatus   status;
  NexusDataList           *said   = nexus_data_list_create(1U, 16U);
  boolean                  exited = FALSE;
  boolean                  polled = TRUE;
  NexusTime                started;

  OK(nexus_signals_capture(NEXUS_SIGNAL_TERMINATE));
  options.argv              = once;
  options.envp              = NULL;
  options.working_directory = NULL;
  options.stdin_mode        = NEXUS_PROCESS_STREAM_DISCARD;
  options.stdout_mode       = NEXUS_PROCESS_STREAM_DISCARD;
  options.stderr_mode       = NEXUS_PROCESS_STREAM_DISCARD;

  OK(nexus_process_spawn(&options, &process));
  OK(nexus_process_wait(process, 5000, &status, &exited));
  CHECK(exited);
  CHECK(nexus_signals_received_get(NEXUS_SIGNAL_TERMINATE));
  nexus_process_destroy(process);

  options.stdout_mode = NEXUS_PROCESS_STREAM_PIPE;
  exited              = FALSE;
  OK(nexus_process_spawn(&options, &process));
  OK(nexus_process_communicate(process, NULL, 0U, said, NULL, 5000, &status, &exited));
  CHECK(exited);
  nexus_process_destroy(process);

  /* The wait that goes on still ends at its limit. */
  options.argv        = lasting;
  options.stdout_mode = NEXUS_PROCESS_STREAM_DISCARD;
  OK(nexus_process_spawn(&options, &process));
  started = nexus_time_get_monotonic();
  OK(nexus_process_wait(process, 600, &status, &exited));
  CHECK(!exited);
  CHECK(nexus_time_elapsed_get(started).nanoseconds >= 600 * (int64)NEXUS_NANOSECONDS_PER_MILLISECOND);
  CHECK(nexus_time_elapsed_get(started).nanoseconds < 5 * (int64)NEXUS_NANOSECONDS_PER_SECOND);
  OK(nexus_process_signal(process, NEXUS_PROCESS_SIGNAL_KILL));
  OK(nexus_process_wait(process, 5000, &status, &exited));
  nexus_process_destroy(process);

  options.argv = often;
  exited       = FALSE;
  OK(nexus_process_spawn(&options, &process));

  for (;;) {
    polled = nexus_process_poll(process, &status, &exited)->code == GLOBAL_NEXUS_ERROR_SUCCESS ? TRUE : FALSE;

    if (!polled || exited) {
      break;
    }
  }

  CHECK(polled);
  OK(nexus_process_wait(process, 5000, &status, &exited));
  nexus_process_destroy(process);
  nexus_data_list_destroy(said);
  OK(nexus_signals_release(NEXUS_SIGNAL_TERMINATE));
}

static void n_helpers_tests_shared_small(void) {
  static const char *const json_text = "{\"a\":\"b\",\"n\":1}";
  NexusDataArena           arena;
  const NexusJson         *json     = NULL;
  int32                    read_end = -1;
  int32                    end      = -1;
  boolean                  writable = FALSE;
  NexusTime                start;

  nexus_data_arena_initialize(&arena);
  OK(nexus_json_parse(&arena, json_text, nexus_strings_string_length_get(json_text), &json));
  CHECK(nexus_json_member_text_equals(json, "a", "b"));
  CHECK(!nexus_json_member_text_equals(json, "a", "c"));
  CHECK(!nexus_json_member_text_equals(json, "n", "1"));
  CHECK(!nexus_json_member_text_equals(NULL, "a", "b"));
  nexus_data_arena_release(&arena);

  start = nexus_time_get_monotonic();
  nexus_threads_sleep(nexus_time_duration_from_milliseconds(2));
  CHECK(nexus_time_elapsed_get(start).nanoseconds >= nexus_time_duration_from_milliseconds(2).nanoseconds);

  OK(nexus_platform_descriptor_pipe_create(&read_end, &end));
  OK(nexus_platform_descriptor_wait_writable(end, 0, &writable));
  CHECK(writable);
  OK(nexus_platform_descriptor_close(read_end));
  OK(nexus_platform_descriptor_close(end));
}

static void n_helpers_tests_numbers(void) {
  uint32 values[]   = {7U, 3U, 9U, 3U};
  int8   signed8[]  = {5, -1};
  uint8  bytes[]    = {5U, 200U};
  int16  signed16[] = {4, -2};
  uint16 words[]    = {4U, 65000U};
  int32  signed32[] = {4, -2};
  int64  signed64[] = {4, -2};
  uint64 wide[]     = {4U, 6U};

  volatile real64 zero   = 0.0;
  volatile real64 nought = 0.0;
  real64          reals[4];
  real32          floats[2] = {2.0F, -2.0F};
  int32           same      = -2;

  const char *const names[] = {"one", "two", "two"};
  NexusDataArray    array   = nexus_data_array_view_create(values, NEXUS_SIZEOF(uint32), 4U);
  NexusDataArena    arena;
  const uint32     *copy;

  CHECK(nexus_data_uint32_find(values, 4U, 3U) == 1U);
  CHECK(nexus_data_uint32_find(values, 4U, 4U) == 4U);
  CHECK(nexus_data_uint32_find(NULL, 0U, 4U) == 0U);
  CHECK(nexus_data_int8_find(signed8, 2U, -1) == 1U);
  CHECK(nexus_data_uint8_find(bytes, 2U, 200U) == 1U);
  CHECK(nexus_data_int16_find(signed16, 2U, -2) == 1U);
  CHECK(nexus_data_uint16_find(words, 2U, 65000U) == 1U);
  CHECK(nexus_data_int32_find(signed32, 2U, -2) == 1U);
  CHECK(nexus_data_int64_find(signed64, 2U, -2) == 1U);
  CHECK(nexus_data_uint64_find(wide, 2U, 6U) == 1U);

  CHECK(nexus_strings_string_array_find(names, 3U, "two") == 1U);
  CHECK(nexus_strings_string_array_find(names, 3U, "three") == 3U);
  CHECK(nexus_strings_string_array_find(NULL, 0U, "one") == 0U);

  nexus_data_arena_initialize(&arena);
  copy = (const uint32 *)nexus_data_arena_bytes_copy(&arena, values, NEXUS_SIZEOF(values));
  CHECK(copy != values && nexus_memory_bytes_equal(copy, values, NEXUS_SIZEOF(values)));
  CHECK(nexus_data_arena_bytes_copy(&arena, NULL, 0U) != NULL);
  nexus_data_arena_release(&arena);

  nexus_data_array_sort(&array, nexus_data_uint32_compare, NULL);
  CHECK(values[0] == 3U && values[1] == 3U && values[2] == 7U && values[3] == 9U);
  CHECK(nexus_data_int8_compare(&signed8[1], &signed8[0], NULL) < 0);
  CHECK(nexus_data_uint8_compare(&bytes[1], &bytes[0], NULL) > 0);
  CHECK(nexus_data_int16_compare(&signed16[1], &signed16[0], NULL) < 0);
  CHECK(nexus_data_uint16_compare(&words[1], &words[0], NULL) > 0);
  CHECK(nexus_data_int32_compare(&signed32[1], &signed32[0], NULL) < 0);
  CHECK(nexus_data_int32_compare(&signed32[1], &same, NULL) == 0);
  CHECK(nexus_data_int64_compare(&signed64[1], &signed64[0], NULL) < 0);
  CHECK(nexus_data_uint64_compare(&wide[1], &wide[0], NULL) > 0);
  CHECK(nexus_data_real32_compare(&floats[1], &floats[0], NULL) < 0);

  reals[0] = zero / nought;
  reals[1] = 1.0 / zero;
  reals[2] = -0.0;
  reals[3] = 0.0;
  CHECK(nexus_data_real64_compare(&reals[0], &reals[1], NULL) > 0);
  CHECK(nexus_data_real64_compare(&reals[1], &reals[0], NULL) < 0);
  CHECK(nexus_data_real64_compare(&reals[0], &reals[0], NULL) == 0);
  CHECK(nexus_data_real64_compare(&reals[2], &reals[3], NULL) == 0);
}

static void n_helpers_tests_path_names(void) {
  NexusPath path = nexus_filesystem_path_create("a/b/card.png");

  CHECK(nexus_strings_string_equals(nexus_filesystem_path_name_get(&path), "card.png"));
  path = nexus_filesystem_path_create("card");
  CHECK(nexus_strings_string_equals(nexus_filesystem_path_name_get(&path), "card"));
  path = nexus_filesystem_path_create("a/b/");
  CHECK(nexus_strings_string_equals(nexus_filesystem_path_name_get(&path), ""));

  path = nexus_filesystem_path_create(".");
  CHECK(nexus_filesystem_path_is_present(&path));
  path = nexus_filesystem_path_create("./n_helpers_tests_nothing_here");
  CHECK(!nexus_filesystem_path_is_present(&path));
  /* A path through a file is not present either. */
  path = nexus_filesystem_path_create("/dev/null/below");
  CHECK(!nexus_filesystem_path_is_present(&path));
}

int main(void) {
  n_helpers_tests_iso8601();
  n_helpers_tests_names();
  n_helpers_tests_group_signal();
  n_helpers_tests_signalled_process();
  n_helpers_tests_shared_small();
  n_helpers_tests_text();
  n_helpers_tests_reals();
  n_helpers_tests_numbers();
  n_helpers_tests_path_names();
  n_helpers_tests_time_and_arena();
  n_helpers_tests_files();
  n_helpers_tests_wait();
  n_helpers_tests_strings();
  n_helpers_tests_arena_list();
  n_helpers_tests_deep_paths();
  n_helpers_tests_folder_reading();
  n_helpers_tests_private_key();
  n_helpers_tests_path_joined();
  n_helpers_tests_private_write();
  n_helpers_tests_file_digest();

  return n_helpers_tests_failures == 0 ? 0 : 1;
}
