#include <nexus.h>

/*
Summary: how a tool calls the whole-file wrappers of the Nexus filesystem API, as one runnable program.
Description:
  A tool keeps a small state file, a log and a larger data file under one folder. Every call is one NexusError* and does its own
  cleanup: the caller never opens, sizes, reads, closes or unmaps by hand, and holds nothing on a failed call except what the
  function documents. The failure cases show what a caller does with the error. The scratch folder is removed at the end.
*/

#define N_FILESYSTEM_EXAMPLE_DATA_SIZE 65536U

static byte n_filesystem_example_data[N_FILESYSTEM_EXAMPLE_DATA_SIZE];

/* Success: a state file is written whole, read back, changed and written again; a failed write never leaves it half written. */
static void n_filesystem_example_state(const NexusPath *folder) {
  static const byte first[] = {0x01U, 0x00U, 0x00U, 0xFFU};
  NexusPath         path;
  NexusError       *error;
  byte             *state;
  uint_large        length;

  path = *folder;
  nexus_filesystem_path_join(&path, "state.bin");

  error = nexus_filesystem_bytes_write(&path, first, NEXUS_SIZEOF(first));
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the state is written");

  error = nexus_filesystem_bytes_read_allocated(&path, &state, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && length == NEXUS_SIZEOF(first), "the state is read back whole");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_bytes_equal(state, first, length), "the bytes are the bytes that were written, zeros included");

  state[0] += 1U;
  error = nexus_filesystem_bytes_write(&path, state, length);
  nexus_memory_deallocate(state);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the changed state replaces the old one");
}

/* Success: a log grows one line per call, in a folder that did not exist, and is read back as text. */
static void n_filesystem_example_log(const NexusPath *folder) {
  NexusPath   path;
  NexusError *error;
  char       *text;
  uint_large  length;

  path = *folder;
  nexus_filesystem_path_join(&path, "logs");
  nexus_filesystem_path_join(&path, "events.log");

  error = nexus_filesystem_text_append(&path, "started\n", 8U);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the first line creates the folder and the file");

  error = nexus_filesystem_text_append(&path, "saved\n", 6U);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the next line is added to the end");

  error = nexus_filesystem_text_read_allocated(&path, &text, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && nexus_strings_string_equals(text, "started\nsaved\n"),
                              "the log reads back as text");
  (void)nexus_stdio_stdout_write_formatted("log of %llu bytes:\n%s", (unsigned long long)length, text);
  nexus_memory_deallocate(text);
}

/* Success: a data file is mapped, read in place without a copy, and released; the file is not needed while it is mapped. */
static void n_filesystem_example_map(const NexusPath *folder) {
  NexusPath        path;
  NexusError      *error;
  NexusFileMapping mapping;
  uint_large       index;
  uint_large       sum;
  uint_large       expected;

  path = *folder;
  nexus_filesystem_path_join(&path, "data.bin");

  for (index = 0U; index < N_FILESYSTEM_EXAMPLE_DATA_SIZE; index++) {
    n_filesystem_example_data[index] = (byte)(index & 0xFFU);
  }

  error = nexus_filesystem_bytes_write(&path, n_filesystem_example_data, N_FILESYSTEM_EXAMPLE_DATA_SIZE);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the data file is written");

  error = nexus_filesystem_file_map(&path, &mapping);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && mapping.size == N_FILESYSTEM_EXAMPLE_DATA_SIZE, "the file is mapped");

  sum      = 0U;
  expected = 0U;

  for (index = 0U; index < mapping.size; index++) {
    sum += mapping.data[index];
    expected += index & 0xFFU;
  }

  NEXUS_PROGRAM_ASSERT_ALWAYS(sum == expected, "the mapping holds the bytes of the file");
  (void)nexus_stdio_stdout_write_formatted("mapped %llu bytes, sum %llu\n", (unsigned long long)mapping.size, (unsigned long long)sum);

  error = nexus_filesystem_file_unmap(&mapping);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && mapping.data == NULL, "unmapping clears the mapping");
}

/* Failure and recovery: a state file that is not there is an error with nothing to release; the caller writes a default and goes on. */
static void n_filesystem_example_missing(const NexusPath *folder) {
  static const byte defaults[] = {0x00U, 0x00U, 0x00U, 0x00U};
  NexusPath         path;
  NexusError       *error;
  byte             *state;
  uint_large        length;

  path = *folder;
  nexus_filesystem_path_join(&path, "settings.bin");

  error = nexus_filesystem_bytes_read_allocated(&path, &state, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && state == NULL && length == 0U,
                              "a missing file is an error and leaves nothing to release");
  (void)nexus_stdio_stdout_write_formatted("no settings yet; writing defaults\n");

  error = nexus_filesystem_bytes_write(&path, defaults, NEXUS_SIZEOF(defaults));
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the defaults are written");

  error = nexus_filesystem_bytes_read_allocated(&path, &state, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && length == NEXUS_SIZEOF(defaults), "the second read succeeds");
  nexus_memory_deallocate(state);
}

/* Failure and recovery: a file that does not fit the caller's buffer is refused after the buffer is full, so a hostile file costs
   only the buffer; the caller then maps it instead of reading it whole. */
static void n_filesystem_example_bounded(const NexusPath *folder) {
  NexusPath        path;
  NexusError      *error;
  NexusFileMapping mapping;
  byte             buffer[256];
  uint_large       length;

  path = *folder;
  nexus_filesystem_path_join(&path, "data.bin");

  error = nexus_filesystem_bytes_read_into(&path, buffer, NEXUS_SIZEOF(buffer), &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE && length == 0U,
                              "a file larger than the buffer is refused");
  (void)nexus_stdio_stdout_write_formatted("the data file does not fit 256 bytes; mapping it instead\n");

  error = nexus_filesystem_file_map(&path, &mapping);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && mapping.size == N_FILESYSTEM_EXAMPLE_DATA_SIZE, "the mapping works");

  error = nexus_filesystem_file_unmap(&mapping);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the mapping is released");
}

int main(void) {
  NexusPath   folder;
  NexusUUID   identifier;
  NexusError *error;
  char        name[NEXUS_UUID_STRING_BUFFER_SIZE];

  error = nexus_filesystem_special_directory_get(NSD_TEMP, &folder);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the temporary directory is known");
  error = nexus_identity_uuid_v4_generate(&identifier);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "an identifier is generated");
  nexus_identity_uuid_format(identifier, name);
  nexus_filesystem_path_join(&folder, "nexus_filesystem_files_example");
  nexus_filesystem_path_join(&folder, name);
  error = nexus_filesystem_directory_create_parents(&folder);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the scratch folder is created");

  n_filesystem_example_state(&folder);
  n_filesystem_example_log(&folder);
  n_filesystem_example_map(&folder);
  n_filesystem_example_missing(&folder);
  n_filesystem_example_bounded(&folder);

  error = nexus_filesystem_directory_delete(&folder, TRUE);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "the scratch folder is removed");

  return 0;
}
