/* A tool that lists a folder of packages, reads each one's JSON and binary, and sorts them by name. */
#include <nexus.h>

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

static void example_text_write(const NexusPath *root, const char *relative, const char *text) {
  NexusPath path = nexus_filesystem_path_create_joined(root, relative);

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

  NexusDataList *entries;
  uint_large     entry_index;

  NexusDataList *package_list;
  const Package *packages;
  NexusDataArray package_view;
  const char    *wanted;
  uint_large     found;

  NexusError *error;
  byte       *bytes;
  uint_large  length;

  nexus_data_arena_initialize(&arena);
  NEXUS_PROGRAM_CHECK(nexus_filesystem_directory_temporary_create("nexus-example", &root));

  packages_path = nexus_filesystem_path_create_joined(&root, PACKAGES);
  seed_path     = nexus_filesystem_path_create_joined(&root, SEED_NAME);

  nexus_memory_bytes_set(written_seed, NEXUS_SIZEOF(written_seed), 7);
  NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_write_private(&seed_path, written_seed, NEXUS_SIZEOF(written_seed)));

  example_text_write(&root, PACKAGES "/a_zeta/" PACKAGE_JSON, "{\"name\":\"com.acme.zeta\",\"version\":2,\"signer\":\"com.acme.*\"}");
  example_text_write(&root, PACKAGES "/a_zeta/" BINARY_NAME, "zeta image");
  example_text_write(&root, PACKAGES "/b_alpha/" PACKAGE_JSON, "{\"name\":\"com.acme.alpha\",\"version\":1}");
  example_text_write(&root, PACKAGES "/b_alpha/" BINARY_NAME, "alpha image");

  link_path   = nexus_filesystem_path_create_joined(&root, PACKAGES "/c_link");
  link_target = nexus_filesystem_path_create_joined(&root, PACKAGES "/a_zeta");
  NEXUS_PROGRAM_CHECK(nexus_filesystem_symlink_create(&link_target, &link_path));

  NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_private(&seed_path, seed, NEXUS_SIZEOF(seed)));
  NEXUS_PROGRAM_CHECK(nexus_signature_ed25519_public_key_get(seed, public_key));
  nexus_memory_bytes_clear_secure(seed, NEXUS_SIZEOF(seed));

  NEXUS_PROGRAM_CHECK(nexus_filesystem_directory_entries_collect(&arena, &packages_path, FALSE, &entries));
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_list_length_get(entries) == 3, "expected two packages and a link");

  package_list = nexus_data_list_create_in_arena(&arena, NEXUS_SIZEOF(Package), 0);

  for (entry_index = 0; entry_index < nexus_data_list_length_get(entries); entry_index += 1) {
    const NexusFilesystemEntry *entry = (const NexusFilesystemEntry *)nexus_data_list_at_const(entries, entry_index);

    const NexusJson *json;
    const NexusJson *version;
    const char      *relative;
    Package          package;

    if (entry->type != NPT_DIRECTORY) {
      continue;
    }

    relative = nexus_data_arena_string_format(&arena, "%s/%s", entry->path, PACKAGE_JSON);
    NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_beneath(&arena, &packages_path, relative, &bytes, &length));
    NEXUS_PROGRAM_CHECK(nexus_json_parse(&arena, (const char *)bytes, length, &json));

    version = nexus_json_member_get(json, "version");
    NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_json_number_is_integer(version), "version must be an integer");

    nexus_memory_object_clear(package);
    package.name    = nexus_data_arena_string_copy(&arena, nexus_json_member_text_get(json, "name"));
    package.folder  = entry->path;
    package.signer  = nexus_data_arena_string_copy(&arena, nexus_json_member_text_get(json, "signer"));
    package.version = version->integer;
    NEXUS_PROGRAM_ASSERT_ALWAYS(package.name != NULL, "a package needs a name");

    relative = nexus_data_arena_string_format(&arena, "%s/%s", package.folder, BINARY_NAME);
    NEXUS_PROGRAM_CHECK(nexus_filesystem_bytes_read_beneath(&arena, &packages_path, relative, &bytes, &length));
    NEXUS_PROGRAM_CHECK(nexus_hash_sha256(bytes, length, package.digest));

    (void)nexus_data_list_append(package_list, &package);
  }

  nexus_data_list_sort(package_list, nexus_strings_string_pointer_compare, NULL);
  NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_list_length_get(package_list) == 2, "expected two packages");

  packages     = (const Package *)nexus_data_list_data_get_const(package_list);
  package_view = nexus_data_array_view_create(nexus_data_list_data_get(package_list), NEXUS_SIZEOF(Package), 2);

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
