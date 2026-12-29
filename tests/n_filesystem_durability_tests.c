#include <nexus.h>

static void n_filesystem_durability_require(const NexusError *error) {
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "unexpected failure: %s", error->message);
}

/* The durable write replaces a file whole, creates what is above it and leaves nothing beside it. */
static void n_filesystem_durability_write_check(void) {
  NexusPath  folder = nexus_filesystem_path_create("nexus_durable_write");
  NexusPath  path   = nexus_filesystem_path_create("nexus_durable_write/inner/state");
  NexusPath  left   = nexus_filesystem_path_create("nexus_durable_write/inner/state.tmp");
  byte       read_back[8];
  uint_large taken;

  n_filesystem_durability_require(nexus_filesystem_bytes_write_durable(&path, (const byte *)"first", 5U));
  n_filesystem_durability_require(nexus_filesystem_bytes_write_durable(&path, (const byte *)"next", 4U));
  n_filesystem_durability_require(nexus_filesystem_bytes_read_into(&path, read_back, NEXUS_SIZEOF(read_back), &taken));
  NEXUS_PROGRAM_ASSERT_ALWAYS(taken == 4U && nexus_memory_bytes_equal(read_back, "next", 4U), "the durable write did not replace the file");
  NEXUS_PROGRAM_ASSERT_ALWAYS(!nexus_filesystem_path_is_present(&left), "the durable write left its temporary file");
  n_filesystem_durability_require(nexus_filesystem_directory_delete(&folder, TRUE));
}

int main(void) {
  NexusFileHandle *first;
  NexusFileHandle *second;
  NexusPath        path;
  NexusPath        directory;
  byte             read_back[8];
  uint_large       taken;
  uint_large       size;
  boolean          acquired;

  n_filesystem_durability_write_check();

  path      = nexus_filesystem_path_create("nexus_durability_test.bin");
  directory = nexus_filesystem_path_create(".");

  n_filesystem_durability_require(nexus_filesystem_file_open(&path, NFM_WRITE_BINARY_PLUS, &first));
  n_filesystem_durability_require(nexus_filesystem_file_write_at(first, (const byte *)"tail", 4U, 4096U));
  n_filesystem_durability_require(nexus_filesystem_file_write_at(first, (const byte *)"head", 4U, 0U));
  n_filesystem_durability_require(nexus_filesystem_file_write_at(first, NULL, 0U, 0U));
  n_filesystem_durability_require(nexus_filesystem_file_sync(first));
  n_filesystem_durability_require(nexus_filesystem_directory_sync(&directory));
  n_filesystem_durability_require(nexus_filesystem_file_size_get(first, &size));
  NEXUS_PROGRAM_ASSERT_ALWAYS(size == 4100U, "write_at past the end did not extend the file");

  n_filesystem_durability_require(nexus_filesystem_file_read_at(first, read_back, 4U, 4096U, &taken));
  NEXUS_PROGRAM_ASSERT_ALWAYS(taken == 4U && nexus_memory_bytes_equal(read_back, "tail", 4U), "write_at lost bytes");

  /* A second open of the same file is a separate lock holder. */
  n_filesystem_durability_require(nexus_filesystem_file_open(&path, NFM_READ_BINARY, &second));
  n_filesystem_durability_require(nexus_filesystem_file_lock(first, TRUE, &acquired));
  NEXUS_PROGRAM_ASSERT_ALWAYS(acquired, "an unlocked file refused an exclusive lock");
  n_filesystem_durability_require(nexus_filesystem_file_lock(second, FALSE, &acquired));
  NEXUS_PROGRAM_ASSERT_ALWAYS(!acquired, "an exclusive lock admitted a shared one");
  n_filesystem_durability_require(nexus_filesystem_file_close(first));
  n_filesystem_durability_require(nexus_filesystem_file_lock(second, FALSE, &acquired));
  NEXUS_PROGRAM_ASSERT_ALWAYS(acquired, "closing did not release the lock");
  n_filesystem_durability_require(nexus_filesystem_file_close(second));
  n_filesystem_durability_require(nexus_filesystem_file_delete(&path));

  return 0;
}
