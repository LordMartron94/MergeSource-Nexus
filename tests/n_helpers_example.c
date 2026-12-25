/* A tool that lists a folder of packages, reads each one's JSON and binary, and sorts them by name. */
#include <nexus.h>

#include <sys/stat.h> /* chmod: Nexus sets no mode */

#define SEED_NAME    "author.seed"
#define PACKAGES     "packages"
#define PACKAGE_JSON "package.json"
#define BINARY_NAME  "plugin.bin"

typedef struct Package {
  const char *name; /* first, for nexus_strings_string_pointer_compare */
  const char *folder;
  const char *signer; /* optional */
  int64       version;
  byte        digest[NEXUS_HASH_SHA256_SIZE];
} Package;

static NexusPath example_path(NexusDataArena *arena, const NexusPath *root, const char *relative) {
  return nexus_filesystem_path_create(nexus_data_arena_string_format(arena, "%s/%s", root->buffer, relative));
}

static void example_text_write(NexusDataArena *arena, const NexusPath *root, const char *relative, const char *text) {
  NexusPath path = example_path(arena, root, relative);

  NEXUS_PROGRAM_CHECK(nexus_filesystem_text_write(&path, text, nexus_strings_string_length_get(text)));
}

int main(void) {
  NexusDataArena arena;
  NexusPath      root;
  NexusPath      packages_path;
  NexusPath      seed_path;
  NexusPath      link_path;
  NexusPath      link_target;

  byte  seed[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE];
  byte  written_seed[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE];
  byte  public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE];
  char *long_path;

  NexusFilesystemEntry *entries;
  uint32                entry_count;
  uint32                entry_index;

  Package       *packages;
  uint32         package_count;
  uint32         package_capacity;
  NexusDataArray package_view;
  const char    *wanted;
  uint_large     found;

  NexusError *error;
  byte       *bytes;
  uint_large  length;

  nexus_data_arena_initialize(&arena);
  NEXUS_PROGRAM_CHECK(nexus_filesystem_directory_temporary_create("nexus-example", &root));

  packages_path = example_path(&arena, &root, PACKAGES);
  seed_path     = example_path(&arena, &root, SEED_NAME);

  nexus_memory_bytes_set(written_seed, NEXUS_SIZEOF(written_seed), 7);
  NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_write(&seed_path, written_seed, NEXUS_SIZEOF(written_seed)));
  NEXUS_PROGRAM_ASSERT_ALWAYS(chmod(seed_path.buffer, 0600) == 0, "the seed could not be made private");

  example_text_write(&arena, &root, PACKAGES "/a_zeta/" PACKAGE_JSON, "{\"name\":\"com.acme.zeta\",\"version\":2,\"signer\":\"com.acme.*\"}");
  example_text_write(&arena, &root, PACKAGES "/a_zeta/" BINARY_NAME, "zeta image");
  example_text_write(&arena, &root, PACKAGES "/b_alpha/" PACKAGE_JSON, "{\"name\":\"com.acme.alpha\",\"version\":1}");
  example_text_write(&arena, &root, PACKAGES "/b_alpha/" BINARY_NAME, "alpha image");

  link_path   = example_path(&arena, &root, PACKAGES "/c_link");
  link_target = example_path(&arena, &root, PACKAGES "/a_zeta");
  NEXUS_PROGRAM_CHECK(nexus_filesystem_symlink_create(&link_target, &link_path));

  NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_private(&seed_path, seed, NEXUS_SIZEOF(seed)));
  NEXUS_PROGRAM_CHECK(nexus_signature_ed25519_public_key_get(seed, public_key));
  nexus_memory_bytes_clear_secure(seed, NEXUS_SIZEOF(seed));

  NEXUS_PROGRAM_CHECK(nexus_filesystem_directory_entries_collect(&arena, &packages_path, FALSE, &entries, &entry_count));
  NEXUS_PROGRAM_ASSERT_ALWAYS(entry_count == 3, "expected two packages and a link");

  packages         = NULL;
  package_count    = 0;
  package_capacity = 0;

  for (entry_index = 0; entry_index < entry_count; entry_index += 1) {
    const NexusJson *json;
    const NexusJson *version;
    const char      *relative;
    Package          package;

    if (entries[entry_index].type != NPT_DIRECTORY) {
      continue;
    }

    relative = nexus_data_arena_string_format(&arena, "%s/%s", entries[entry_index].path, PACKAGE_JSON);
    NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_beneath(&arena, &packages_path, relative, &bytes, &length));
    NEXUS_PROGRAM_CHECK(nexus_json_parse(&arena, (const char *)bytes, length, &json));

    version = nexus_json_member_get(json, "version");
    NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_json_number_is_integer(version), "version must be an integer");

    nexus_memory_object_clear(package);
    package.name    = nexus_data_arena_string_copy(&arena, nexus_json_member_text_get(json, "name"));
    package.folder  = entries[entry_index].path;
    package.signer  = nexus_data_arena_string_copy(&arena, nexus_json_member_text_get(json, "signer"));
    package.version = version->integer;
    NEXUS_PROGRAM_ASSERT_ALWAYS(package.name != NULL, "a package needs a name");

    relative = nexus_data_arena_string_format(&arena, "%s/%s", package.folder, BINARY_NAME);
    NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_beneath(&arena, &packages_path, relative, &bytes, &length));
    NEXUS_PROGRAM_CHECK(nexus_hash_sha256(bytes, length, package.digest));

    packages = (Package *)nexus_data_arena_array_append(&arena, packages, &package_count, &package_capacity, &package, NEXUS_SIZEOF(Package));
  }

  package_view = nexus_data_array_view_create(packages, NEXUS_SIZEOF(Package), package_count);
  nexus_data_array_sort(&package_view, nexus_strings_string_pointer_compare, NULL);

  NEXUS_PROGRAM_ASSERT_ALWAYS(package_count == 2, "expected two packages");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_strings_string_compare(packages[0].name, packages[1].name) < 0, "names are not sorted");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_strings_string_equals_nullable(packages[0].signer, NULL), "alpha names no signer");
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_strings_string_equals_nullable(packages[1].signer, "com.acme.*"), "zeta names a signer");

  wanted = "com.acme.zeta";
  NEXUS_PROGRAM_ASSERT_ALWAYS(
      nexus_data_array_binary_search(&package_view, (const void *)&wanted, nexus_strings_string_pointer_compare, NULL, &found) && found == 1,
      "zeta not found by name");

  error = nexus_filesystem_bytes_read_beneath(&arena, &packages_path, "c_link/" PACKAGE_JSON, &bytes, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS, "a link was followed");

  long_path = (char *)nexus_data_arena_allocate(&arena, NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 2);
  nexus_memory_bytes_set(long_path, NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 1, 'x');
  error = nexus_filesystem_bytes_read_beneath(&arena, &packages_path, long_path, &bytes, &length);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG, "expected PATH_TOO_LONG");

  NEXUS_PROGRAM_CHECK(nexus_filesystem_directory_delete(&root, TRUE));
  nexus_data_arena_release(&arena);

  return 0;
}
