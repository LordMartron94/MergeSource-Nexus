/*
Filesystem behavior that differs between platforms: replacing rename, a directory link that must never be followed, and the pattern
matcher of nexus_filesystem_directory_collect_matching_allocated (the one Nexus carries itself where the C library has none; build this
file with NEXUS_FILESYSTEM_BUILTIN_REGEX to run it on any platform).
*/
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include <nexus.h>

#include <stdio.h>

#if NEXUS_PLATFORM_POSIX
#  include <errno.h>
#  include <unistd.h>
#endif

#if NEXUS_PLATFORM_LINUX
#  include <fcntl.h>
#  include <signal.h>
#  include <sys/types.h>
#  include <sys/wait.h>
#endif

static int nexus_filesystem_test_fail(int code) {
  (void)fprintf(stderr, "Nexus filesystem test failed: %d\n", code);

  return code;
}

static boolean nexus_filesystem_test_ok(NexusError *error) {
  return error->code == GLOBAL_NEXUS_ERROR_SUCCESS;
}

static boolean nexus_filesystem_test_exists(const NexusPath *path) {
  boolean exists;

  exists = FALSE;

  return nexus_filesystem_test_ok(nexus_filesystem_path_exists(path, &exists, FALSE)) && exists;
}

static boolean nexus_filesystem_test_write(const NexusPath *path, const char *text) {
  NexusFileHandle *handle;
  uint_large       written;

  if (!nexus_filesystem_test_ok(nexus_filesystem_file_open(path, NFM_WRITE_BINARY, &handle))) {
    return FALSE;
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_file_write(handle, (const byte *)text, nexus_strings_string_length_get(text), &written))) {
    (void)nexus_filesystem_file_close(handle);

    return FALSE;
  }

  return nexus_filesystem_test_ok(nexus_filesystem_file_close(handle)) && written == nexus_strings_string_length_get(text);
}

static boolean nexus_filesystem_test_read(const NexusPath *path, char *buffer, uint_large size) {
  NexusFileHandle *handle;
  uint_large       count;
  boolean          eof;

  if (!nexus_filesystem_test_ok(nexus_filesystem_file_open(path, NFM_READ_BINARY, &handle))) {
    return FALSE;
  }

  count = 0;
  eof   = FALSE;
  if (!nexus_filesystem_test_ok(nexus_filesystem_file_read(handle, (byte *)buffer, size - 1, &count, &eof))) {
    (void)nexus_filesystem_file_close(handle);

    return FALSE;
  }

  buffer[count] = '\0';

  return nexus_filesystem_test_ok(nexus_filesystem_file_close(handle));
}

/* A fresh directory per run: both builds of this suite, and any other run of it, may be at work at the same time. */
static boolean nexus_filesystem_test_scratch(NexusPath *out_root) {
  NexusPath temp;
  NexusUUID identifier;
  char      name[NEXUS_UUID_STRING_BUFFER_SIZE];

  if (!nexus_filesystem_test_ok(nexus_filesystem_special_directory_get(NSD_TEMP, &temp)) ||
      !nexus_filesystem_test_ok(nexus_identity_uuid_v4_generate(&identifier))) {
    return FALSE;
  }

  nexus_identity_uuid_format(identifier, name);
  nexus_filesystem_path_join(&temp, "nexus_filesystem_tests");
  nexus_filesystem_path_join(&temp, name);
  *out_root = temp;

  return nexus_filesystem_test_ok(nexus_filesystem_directory_create_parents(out_root));
}

static int nexus_filesystem_test_rename_replaces(const NexusPath *root) {
  NexusPath source;
  NexusPath destination;
  char      text[16];

  source = *root;
  nexus_filesystem_path_join(&source, "source.txt");
  destination = *root;
  nexus_filesystem_path_join(&destination, "destination.txt");

  if (!nexus_filesystem_test_write(&source, "new") || !nexus_filesystem_test_write(&destination, "old")) {
    return nexus_filesystem_test_fail(100);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_rename(&source, &destination))) {
    return nexus_filesystem_test_fail(101);
  }

  if (nexus_filesystem_test_exists(&source) || !nexus_filesystem_test_read(&destination, text, NEXUS_SIZEOF(text)) ||
      !nexus_strings_string_equals(text, "new")) {
    return nexus_filesystem_test_fail(102);
  }

  return 0;
}

#define NEXUS_FILESYSTEM_TEST_LOCKED        "locked"
#define NEXUS_FILESYSTEM_TEST_PATTERN_FILES 9U

static int nexus_filesystem_test_count(const NexusPath *directory, const char *pattern, uint64 expected, int code) {
  NexusPathList list;
  NexusError   *error;
  uint64        count;

  list.paths = NULL;
  list.count = 0;
  error      = nexus_filesystem_directory_collect_matching_allocated(directory, TRUE, pattern, &list);
  if (!nexus_filesystem_test_ok(error)) {
    (void)fprintf(stderr, "pattern %s: %s\n", pattern, error->message == NULL ? "error" : error->message);

    return nexus_filesystem_test_fail(code);
  }

  count = list.count;
  if (list.paths != NULL) {
    nexus_memory_deallocate(list.paths);
  }

  if (count != expected) {
    (void)fprintf(stderr, "pattern %s matched %lu, expected %lu\n", pattern, (unsigned long)count, (unsigned long)expected);

    return nexus_filesystem_test_fail(code);
  }

  return 0;
}

static int nexus_filesystem_test_patterns(const NexusPath *root) {
  static const char *names[NEXUS_FILESYSTEM_TEST_PATTERN_FILES] = {"abc", "abbbc", "ac", "xyz", "a1b22", "QbC", "foo.bar", "x", "aaaa"};
  NexusPath          directory;
  NexusPath          file;
  NexusPathList      list;
  uint32             i;
  int                result;

  directory = *root;
  nexus_filesystem_path_join(&directory, "patterns");
  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_create(&directory))) {
    return nexus_filesystem_test_fail(200);
  }

  for (i = 0; i < NEXUS_FILESYSTEM_TEST_PATTERN_FILES; i++) {
    file = directory;
    nexus_filesystem_path_join(&file, names[i]);
    if (!nexus_filesystem_test_write(&file, "x")) {
      return nexus_filesystem_test_fail(201);
    }
  }

  /* Every pattern is anchored to the last path component, so the scratch folder's own name cannot take part. The names differ by more than case: Windows file names are case-insensitive. */
  result = nexus_filesystem_test_count(&directory, "/ab+c$", 2, 210);                            /* abc abbbc */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/a(b|x)?c$", 2, 211); /* abc ac */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/[[:upper:]][a-z]C$", 1, 212);
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/a[0-9]{1,2}b[0-9]+$", 1, 213);
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/foo\\.bar$", 1, 214);
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/[^a-z/][^/]*$", 1, 215); /* QbC */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/a{4}$", 1, 216);         /* aaaa */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/a{3}$", 0, 216);         /* exactly three, from the slash */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/a{2,}$", 1, 217);
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/(abc|xyz|x)$", 3, 218);
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/[a-c]+$", 4, 219); /* abc abbbc ac aaaa */
  result = result != 0 ? result
                       : nexus_filesystem_test_count(&directory, "^[^/]*/", 9, 220); /* an anchor at the start: every path begins with something */
  result = result != 0 ? result : nexus_filesystem_test_count(&directory, "/nomatch$", 0, 221);
  if (result != 0) {
    return result;
  }

  /* A pattern that is wrong is refused with the invalid-pattern error, never matched against. */
  list.paths = NULL;
  list.count = 0;
  if (nexus_filesystem_test_ok(nexus_filesystem_directory_collect_matching_allocated(&directory, TRUE, "(", &list)) ||
      nexus_filesystem_test_ok(nexus_filesystem_directory_collect_matching_allocated(&directory, TRUE, "a{2,1}", &list)) ||
      nexus_filesystem_test_ok(nexus_filesystem_directory_collect_matching_allocated(&directory, TRUE, "[abc", &list)) ||
      nexus_filesystem_test_ok(nexus_filesystem_directory_collect_matching_allocated(&directory, TRUE, "*a", &list)) ||
      nexus_filesystem_test_ok(nexus_filesystem_directory_collect_matching_allocated(&directory, TRUE, "a\\", &list))) {
    return nexus_filesystem_test_fail(230);
  }

  return 0;
}

/* Makes link a directory link to target; FALSE when the platform or the privileges do not allow it (the test is then skipped). */
static boolean nexus_filesystem_test_link(const char *target, const char *link) {
#if NEXUS_PLATFORM_POSIX
  return symlink(target, link) == 0;
#elif defined(_WIN32)
  /* 0x2 is SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE, 0x1 SYMBOLIC_LINK_FLAG_DIRECTORY. */
  return CreateSymbolicLinkA(link, target, 0x3UL) != 0;
#else
  (void)target;
  (void)link;

  return FALSE;
#endif
}

static int nexus_filesystem_test_links(const NexusPath *root) {
  NexusPath     target;
  NexusPath     keep;
  NexusPath     victim;
  NexusPath     link;
  boolean       is_link;
  NexusPathType type;

  target = *root;
  nexus_filesystem_path_join(&target, "target");
  keep = target;
  nexus_filesystem_path_join(&keep, "keep.txt");
  victim = *root;
  nexus_filesystem_path_join(&victim, "victim");
  link = victim;
  nexus_filesystem_path_join(&link, "link");

  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_create(&target)) || !nexus_filesystem_test_write(&keep, "keep") ||
      !nexus_filesystem_test_ok(nexus_filesystem_directory_create(&victim))) {
    return nexus_filesystem_test_fail(300);
  }

  if (!nexus_filesystem_test_link(target.buffer, link.buffer)) {
    (void)fprintf(stderr, "directory links are not available here; the link test is skipped\n");

    return 0;
  }

  is_link = FALSE;
  type    = NPT_FILE;
  if (!nexus_filesystem_test_ok(nexus_filesystem_path_is_symlink(&link, &is_link)) || !is_link ||
      !nexus_filesystem_test_ok(nexus_filesystem_path_type_get(&link, &type)) || type != NPT_SYMLINK) {
    return nexus_filesystem_test_fail(301);
  }

  /* Deleting the folder that holds the link removes the link and leaves what it points at alone. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_delete(&victim, TRUE))) {
    return nexus_filesystem_test_fail(302);
  }

  if (nexus_filesystem_test_exists(&victim) || !nexus_filesystem_test_exists(&keep)) {
    return nexus_filesystem_test_fail(303);
  }

  return 0;
}

/* A file, a folder with all in it and a link are each deleted as what they are; nothing at the path is success. */
static int nexus_filesystem_test_path_delete(const NexusPath *root) {
  NexusPath file;
  NexusPath folder;
  NexusPath inner;
  NexusPath link;

  file = *root;
  nexus_filesystem_path_join(&file, "doomed.txt");
  folder = *root;
  nexus_filesystem_path_join(&folder, "doomed");
  inner = folder;
  nexus_filesystem_path_join(&inner, "inner.txt");
  link = *root;
  nexus_filesystem_path_join(&link, "doomed_link");

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_delete(&file))) {
    return nexus_filesystem_test_fail(310);
  }

  if (!nexus_filesystem_test_write(&file, "doomed") || !nexus_filesystem_test_ok(nexus_filesystem_path_delete(&file)) ||
      nexus_filesystem_test_exists(&file)) {
    return nexus_filesystem_test_fail(311);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_create(&folder)) || !nexus_filesystem_test_write(&inner, "doomed")) {
    return nexus_filesystem_test_fail(312);
  }

  if (nexus_filesystem_test_link(folder.buffer, link.buffer)) {
    if (!nexus_filesystem_test_ok(nexus_filesystem_path_delete(&link)) || nexus_filesystem_test_exists(&link) ||
        !nexus_filesystem_test_exists(&inner)) {
      return nexus_filesystem_test_fail(313);
    }
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_delete(&folder)) || nexus_filesystem_test_exists(&folder)) {
    return nexus_filesystem_test_fail(314);
  }

  return 0;
}

/* Text goes to a file whole, under folders that did not exist, and over what was there; it comes back as it went. */
static int nexus_filesystem_test_text(const NexusPath *root) {
  static const char first[]  = "line one\nline two\n";
  static const char second[] = "replaced";
  NexusPath         path;
  NexusPath         leftover;
  char             *text;
  uint_large        length;

  path = *root;
  nexus_filesystem_path_join(&path, "deeper");
  nexus_filesystem_path_join(&path, "still");
  nexus_filesystem_path_join(&path, "note.txt");

  if (!nexus_filesystem_test_ok(nexus_filesystem_text_write(&path, first, NEXUS_SIZEOF(first) - 1U))) {
    return nexus_filesystem_test_fail(40);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_text_read_allocated(&path, &text, &length)) || length != NEXUS_SIZEOF(first) - 1U ||
      text[length] != '\0' || !nexus_memory_bytes_equal(text, first, length)) {
    return nexus_filesystem_test_fail(41);
  }

  nexus_memory_deallocate(text);

  if (!nexus_filesystem_test_ok(nexus_filesystem_text_write(&path, second, NEXUS_SIZEOF(second) - 1U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_text_read_allocated(&path, &text, NULL)) || !nexus_strings_string_equals(text, second)) {
    return nexus_filesystem_test_fail(42);
  }

  nexus_memory_deallocate(text);

  /* The file beside it is gone once the write is complete. */
  leftover = nexus_filesystem_path_create(path.buffer);
  (void)nexus_strings_string_format_with_truncation(leftover.buffer, NEXUS_SIZEOF(leftover.buffer), "%s.tmp", path.buffer);
  leftover.path_length = nexus_strings_string_length_get(leftover.buffer);

  if (nexus_filesystem_test_exists(&leftover)) {
    return nexus_filesystem_test_fail(43);
  }

  /* An empty text makes an empty file; a missing file is an error and leaves nothing to release. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_text_write(&path, "", 0U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_text_read_allocated(&path, &text, &length)) || length != 0U || text[0] != '\0') {
    return nexus_filesystem_test_fail(44);
  }

  nexus_memory_deallocate(text);
  path = *root;
  nexus_filesystem_path_join(&path, "missing.txt");

  if (nexus_filesystem_test_ok(nexus_filesystem_text_read_allocated(&path, &text, &length)) || text != NULL) {
    return nexus_filesystem_test_fail(45);
  }

  return 0;
}

/* A file of this size is larger than any stream buffer and is not a multiple of a page, so it checks the loops and the mapping tail. */
#define NEXUS_FILESYSTEM_TEST_PATTERN_SIZE 100000U

static byte nexus_filesystem_test_pattern[NEXUS_FILESYSTEM_TEST_PATTERN_SIZE];

/* Where a file written beside path would be left behind when a write did not finish. */
static NexusPath nexus_filesystem_test_beside(const NexusPath *path) {
  NexusPath beside;

  beside = nexus_filesystem_path_create(path->buffer);
  (void)nexus_strings_string_format_with_truncation(beside.buffer, NEXUS_SIZEOF(beside.buffer), "%s.tmp", path->buffer);
  beside.path_length = nexus_strings_string_length_get(beside.buffer);

  return beside;
}

static int nexus_filesystem_test_bytes(const NexusPath *root) {
  static const byte data[]    = {0x00U, 0xFFU, 0x7FU, 0x00U, 0x80U};
  static const byte shorter[] = {0x01U, 0x02U};
  NexusPath         path;
  NexusPath         beside;
  NexusPath         missing;
  NexusPath         blocked;
  NexusPath         too_long;
  byte             *bytes;
  uint_large        length;
  uint_large        index;
  char              name[NEXUS_FILESYSTEM_MAX_PATH_LENGTH];
  NexusError       *error;

  path = *root;
  nexus_filesystem_path_join(&path, "bytes");
  nexus_filesystem_path_join(&path, "deeper");
  nexus_filesystem_path_join(&path, "blob.bin");

  /* Bytes with zeros in them survive, in folders that did not exist, and the 0 after them is not counted. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, data, NEXUS_SIZEOF(data))) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&path, &bytes, &length)) || length != NEXUS_SIZEOF(data) ||
      !nexus_memory_bytes_equal(bytes, data, length) || bytes[length] != 0U) {
    return nexus_filesystem_test_fail(300);
  }

  nexus_memory_deallocate(bytes);

  /* A second write replaces the first whole, and no file is left beside it. */
  beside = nexus_filesystem_test_beside(&path);

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, shorter, NEXUS_SIZEOF(shorter))) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&path, &bytes, NULL)) ||
      !nexus_memory_bytes_equal(bytes, shorter, NEXUS_SIZEOF(shorter)) || nexus_filesystem_test_exists(&beside)) {
    return nexus_filesystem_test_fail(301);
  }

  nexus_memory_deallocate(bytes);

  /* An empty write makes an empty file, which reads as a block that can be released. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, NULL, 0U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&path, &bytes, &length)) || length != 0U || bytes == NULL || bytes[0] != 0U) {
    return nexus_filesystem_test_fail(302);
  }

  nexus_memory_deallocate(bytes);

  /* A missing file, and a directory where a file was expected, are errors that leave nothing to release. */
  missing = *root;
  nexus_filesystem_path_join(&missing, "missing.bin");
  length = 1U;

  if (nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&missing, &bytes, &length)) || bytes != NULL || length != 0U) {
    return nexus_filesystem_test_fail(303);
  }

  if (nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(root, &bytes, &length)) || bytes != NULL) {
    return nexus_filesystem_test_fail(304);
  }

  /* A write that cannot finish (a file cannot replace a directory) changes nothing and leaves no file beside it. */
  blocked = *root;
  nexus_filesystem_path_join(&blocked, "blocked");

  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_create(&blocked))) {
    return nexus_filesystem_test_fail(305);
  }

  error  = nexus_filesystem_bytes_write(&blocked, data, NEXUS_SIZEOF(data));
  beside = nexus_filesystem_test_beside(&blocked);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS || !nexus_filesystem_test_exists(&blocked) || nexus_filesystem_test_exists(&beside)) {
    return nexus_filesystem_test_fail(306);
  }

  /* A path with no room for .tmp behind it is refused before anything is touched. */
  for (index = 0U; index < NEXUS_SIZEOF(name) - 1U; index++) {
    name[index] = 'a';
  }

  name[index] = '\0';
  too_long    = nexus_filesystem_path_create(name);
  error       = nexus_filesystem_bytes_write(&too_long, data, NEXUS_SIZEOF(data));

  if (error->code != GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE) {
    return nexus_filesystem_test_fail(307);
  }

  return 0;
}

static int nexus_filesystem_test_read_into(const NexusPath *root) {
  static const char ten[] = "0123456789";
  static byte       back[NEXUS_FILESYSTEM_TEST_PATTERN_SIZE + 1U];
  NexusPath         path;
  NexusPath         empty;
  NexusPath         missing;
  NexusError       *error;
  byte              small[16];
  uint_large        length;

  path = *root;
  nexus_filesystem_path_join(&path, "ten.txt");

  if (!nexus_filesystem_test_ok(nexus_filesystem_text_write(&path, ten, 10U))) {
    return nexus_filesystem_test_fail(310);
  }

  /* A file of ten bytes at capacities 10 (it fits exactly), 16 (room to spare), 9 (one short) and 0. */
  length = 7U;

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&path, small, 10U, &length)) || length != 10U ||
      !nexus_memory_bytes_equal(small, ten, 10U)) {
    return nexus_filesystem_test_fail(311);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&path, small, 16U, &length)) || length != 10U) {
    return nexus_filesystem_test_fail(312);
  }

  length = 7U;
  error  = nexus_filesystem_bytes_read_into(&path, small, 9U, &length);

  if (error->code != GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE || length != 0U) {
    return nexus_filesystem_test_fail(313);
  }

  error = nexus_filesystem_bytes_read_into(&path, NULL, 0U, &length);

  if (error->code != GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE) {
    return nexus_filesystem_test_fail(314);
  }

  /* An empty file fits a buffer of no size, and a missing file is an error with length 0. */
  empty = *root;
  nexus_filesystem_path_join(&empty, "empty.bin");
  missing = *root;
  nexus_filesystem_path_join(&missing, "missing.bin");
  length = 7U;

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&empty, NULL, 0U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&empty, NULL, 0U, &length)) || length != 0U) {
    return nexus_filesystem_test_fail(315);
  }

  length = 7U;

  if (nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&missing, small, NEXUS_SIZEOF(small), &length)) || length != 0U) {
    return nexus_filesystem_test_fail(316);
  }

  /* A file larger than any stream buffer, at capacity limit - 1, limit and limit + 1. */
  path = *root;
  nexus_filesystem_path_join(&path, "big.bin");

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, nexus_filesystem_test_pattern, NEXUS_FILESYSTEM_TEST_PATTERN_SIZE))) {
    return nexus_filesystem_test_fail(317);
  }

  error = nexus_filesystem_bytes_read_into(&path, back, NEXUS_FILESYSTEM_TEST_PATTERN_SIZE - 1U, &length);

  if (error->code != GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE || length != 0U) {
    return nexus_filesystem_test_fail(318);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&path, back, NEXUS_FILESYSTEM_TEST_PATTERN_SIZE, &length)) ||
      length != NEXUS_FILESYSTEM_TEST_PATTERN_SIZE || !nexus_memory_bytes_equal(back, nexus_filesystem_test_pattern, length)) {
    return nexus_filesystem_test_fail(319);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_read_into(&path, back, NEXUS_FILESYSTEM_TEST_PATTERN_SIZE + 1U, &length)) ||
      length != NEXUS_FILESYSTEM_TEST_PATTERN_SIZE) {
    return nexus_filesystem_test_fail(320);
  }

  return 0;
}

static int nexus_filesystem_test_append(const NexusPath *root) {
  static const byte zero[] = {0x00U};
  NexusPath         path;
  NexusPath         untouched;
  byte             *bytes;
  uint_large        length;

  path = *root;
  nexus_filesystem_path_join(&path, "appended");
  nexus_filesystem_path_join(&path, "log");
  nexus_filesystem_path_join(&path, "events.txt");

  /* The folders and the file are created, and each call adds to the end, text and bytes alike. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_text_append(&path, "ab", 2U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_text_append(&path, "cd", 2U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_append(&path, zero, 1U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&path, &bytes, &length)) || length != 5U ||
      !nexus_memory_bytes_equal(bytes, "abcd\0", 5U)) {
    return nexus_filesystem_test_fail(330);
  }

  nexus_memory_deallocate(bytes);

  /* Appending nothing creates a missing file and changes an existing one not at all. */
  untouched = *root;
  nexus_filesystem_path_join(&untouched, "appended");
  nexus_filesystem_path_join(&untouched, "none.txt");

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_append(&untouched, NULL, 0U)) || !nexus_filesystem_test_exists(&untouched) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_append(&path, NULL, 0U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&path, &bytes, &length)) || length != 5U) {
    return nexus_filesystem_test_fail(331);
  }

  nexus_memory_deallocate(bytes);

  /* An append continues a file that a write made. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_text_write(&untouched, "x", 1U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_text_append(&untouched, "y", 1U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_bytes_read_allocated(&untouched, &bytes, &length)) || length != 2U ||
      !nexus_memory_bytes_equal(bytes, "xy", 2U)) {
    return nexus_filesystem_test_fail(332);
  }

  nexus_memory_deallocate(bytes);

  return 0;
}

static int nexus_filesystem_test_map(const NexusPath *root) {
#if NEXUS_PLATFORM_POSIX
  static const byte five[] = {0x01U, 0x02U, 0x03U, 0x04U, 0x05U};
  NexusPath         path;
  NexusPath         missing;
  NexusFileMapping  mapping;

  path = *root;
  nexus_filesystem_path_join(&path, "mapped.bin");

  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, nexus_filesystem_test_pattern, NEXUS_FILESYSTEM_TEST_PATTERN_SIZE)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_map(&path, &mapping)) || mapping.data == NULL ||
      mapping.size != NEXUS_FILESYSTEM_TEST_PATTERN_SIZE || (const void *)mapping.base != (const void *)mapping.data ||
      !nexus_memory_bytes_equal(mapping.data, nexus_filesystem_test_pattern, mapping.size)) {
    return nexus_filesystem_test_fail(340);
  }

  /* The mapping does not need the file: it stays readable after the file is deleted. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_file_delete(&path)) ||
      !nexus_memory_bytes_equal(mapping.data, nexus_filesystem_test_pattern, mapping.size)) {
    return nexus_filesystem_test_fail(341);
  }

  /* Releasing clears it, and releasing a cleared mapping is harmless. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_file_unmap(&mapping)) || mapping.data != NULL || mapping.size != 0U || mapping.base != NULL ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_unmap(&mapping))) {
    return nexus_filesystem_test_fail(342);
  }

  /* A file shorter than a page. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, five, NEXUS_SIZEOF(five))) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_map(&path, &mapping)) || mapping.size != NEXUS_SIZEOF(five) ||
      !nexus_memory_bytes_equal(mapping.data, five, NEXUS_SIZEOF(five)) || !nexus_filesystem_test_ok(nexus_filesystem_file_unmap(&mapping))) {
    return nexus_filesystem_test_fail(343);
  }

  /* An empty file maps to nothing, and releasing that is harmless too. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_bytes_write(&path, NULL, 0U)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_map(&path, &mapping)) || mapping.data != NULL || mapping.size != 0U || mapping.base != NULL ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_unmap(&mapping))) {
    return nexus_filesystem_test_fail(344);
  }

  /* A missing file, and a directory, are errors, and the mapping is cleared whatever it held before the call. */
  missing = *root;
  nexus_filesystem_path_join(&missing, "missing.bin");
  mapping.data = five;
  mapping.size = NEXUS_SIZEOF(five);
  mapping.base = NULL;

  if (nexus_filesystem_test_ok(nexus_filesystem_file_map(&missing, &mapping)) || mapping.data != NULL || mapping.size != 0U) {
    return nexus_filesystem_test_fail(345);
  }

  if (nexus_filesystem_test_ok(nexus_filesystem_file_map(root, &mapping)) || mapping.data != NULL || mapping.size != 0U) {
    return nexus_filesystem_test_fail(346);
  }

  return 0;
#else
  (void)root;

  return 0;
#endif
}

static int nexus_filesystem_test_resolve(const NexusPath *root) {
#if NEXUS_PLATFORM_LINUX
  NexusPath   directory;
  NexusPath   target;
  NexusPath   absolute_link;
  NexusPath   relative_link;
  NexusPath   chain;
  NexusPath   input;
  NexusPath   resolved;
  NexusPath   nested_target;
  NexusError *error;
  char        text[16];
  long        name_limit;

  /* Resolve an ordinary directory first, including any alias in TMPDIR. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(root, &directory)) || !nexus_filesystem_path_is_absolute(&directory) ||
      directory.buffer[directory.path_length] != '\0') {
    return nexus_filesystem_test_fail(400);
  }

  target = directory;
  nexus_filesystem_path_join(&target, "resolve-target.txt");
  absolute_link = directory;
  nexus_filesystem_path_join(&absolute_link, "absolute-link");
  relative_link = directory;
  nexus_filesystem_path_join(&relative_link, "relative-link");
  chain = directory;
  nexus_filesystem_path_join(&chain, "link-chain");

  if (!nexus_filesystem_test_write(&target, "resolved") || symlink(target.buffer, absolute_link.buffer) != 0 ||
      symlink("resolve-target.txt", relative_link.buffer) != 0 || symlink("relative-link", chain.buffer) != 0) {
    return nexus_filesystem_test_fail(401);
  }

  /* Public clients own only NexusPath values, with no handle to release. */
  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&target, &resolved)) || !nexus_strings_string_equals(resolved.buffer, target.buffer) ||
      resolved.path_length != target.path_length || !nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&absolute_link, &resolved)) ||
      !nexus_strings_string_equals(resolved.buffer, target.buffer) ||
      !nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&relative_link, &resolved)) ||
      !nexus_strings_string_equals(resolved.buffer, target.buffer) || !nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&chain, &chain)) ||
      !nexus_strings_string_equals(chain.buffer, target.buffer) || chain.path_length != target.path_length ||
      !nexus_filesystem_test_read(&chain, text, NEXUS_SIZEOF(text)) || !nexus_strings_string_equals(text, "resolved")) {
    return nexus_filesystem_test_fail(402);
  }

  /* Directory links are resolved even when they are not the final component. */
  input = directory;
  nexus_filesystem_path_join(&input, "directory-link");

  if (symlink(".", input.buffer) != 0) {
    return nexus_filesystem_test_fail(403);
  }

  nexus_filesystem_path_join(&input, ".//resolve-target.txt");

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&input, &resolved)) || !nexus_strings_string_equals(resolved.buffer, target.buffer)) {
    return nexus_filesystem_test_fail(404);
  }

  input = directory;
  nexus_filesystem_path_join(&input, "child/deeper");

  if (!nexus_filesystem_test_ok(nexus_filesystem_directory_create_parents(&input))) {
    return nexus_filesystem_test_fail(405);
  }

  nested_target = directory;
  nexus_filesystem_path_join(&nested_target, "child/resolve-target.txt");

  if (!nexus_filesystem_test_write(&nested_target, "nested")) {
    return nexus_filesystem_test_fail(415);
  }

  input = directory;
  nexus_filesystem_path_join(&input, "child-link");

  if (symlink("child/deeper", input.buffer) != 0) {
    return nexus_filesystem_test_fail(406);
  }

  /* Removing child-link/.. lexically would incorrectly name the root file. */
  nexus_filesystem_path_join(&input, "../resolve-target.txt");

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&input, &resolved)) ||
      !nexus_strings_string_equals(resolved.buffer, nested_target.buffer)) {
    return nexus_filesystem_test_fail(407);
  }

  /* Dangling links empty the output; the caller explicitly recovers. */
  input = directory;
  nexus_filesystem_path_join(&input, "dangling-link");

  if (symlink("missing-target", input.buffer) != 0) {
    return nexus_filesystem_test_fail(408);
  }

  error = nexus_filesystem_path_resolve(&input, &resolved);

  if (error->code != NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ENOENT)) ||
      resolved.path_length != 0U || resolved.buffer[0] != '\0' || !nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&target, &resolved)) ||
      !nexus_strings_string_equals(resolved.buffer, target.buffer)) {
    return nexus_filesystem_test_fail(409);
  }

  input = directory;
  nexus_filesystem_path_join(&input, "cycle");

  if (symlink("cycle", input.buffer) != 0) {
    return nexus_filesystem_test_fail(410);
  }

  error = nexus_filesystem_path_resolve(&input, &input);

  if (error->code != NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ELOOP)) ||
      input.path_length != 0U || input.buffer[0] != '\0') {
    return nexus_filesystem_test_fail(411);
  }

  input = target;
  nexus_filesystem_path_join(&input, "not-a-directory");
  error = nexus_filesystem_path_resolve(&input, &resolved);

  if (error->code !=
          NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ENOTDIR)) ||
      resolved.path_length != 0U || resolved.buffer[0] != '\0') {
    return nexus_filesystem_test_fail(412);
  }

  input = nexus_filesystem_path_create("");
  error = nexus_filesystem_path_resolve(&input, &resolved);

  if (error->code != NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ENOENT)) ||
      resolved.path_length != 0U || resolved.buffer[0] != '\0') {
    return nexus_filesystem_test_fail(413);
  }

  input = nexus_filesystem_path_create(".");

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&input, &resolved)) || !nexus_filesystem_path_is_absolute(&resolved) ||
      resolved.buffer[resolved.path_length] != '\0') {
    return nexus_filesystem_test_fail(414);
  }

  input = nexus_filesystem_path_create("/");

  if (!nexus_filesystem_test_ok(nexus_filesystem_path_resolve(&input, &resolved)) || resolved.path_length != 1U ||
      !nexus_strings_string_equals(resolved.buffer, "/")) {
    return nexus_filesystem_test_fail(416);
  }

  input = directory;
  nexus_filesystem_path_join(&input, "missing-component/child");
  error = nexus_filesystem_path_resolve(&input, &resolved);

  if (error->code != NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ENOENT)) ||
      resolved.path_length != 0U || resolved.buffer[0] != '\0') {
    return nexus_filesystem_test_fail(417);
  }

  /* Exercise the filesystem's actual component limit without assuming NAME_MAX. */
  name_limit = pathconf(directory.buffer, _PC_NAME_MAX);

  if (name_limit > 0 && (uint64)name_limit + directory.path_length + 2U <= NEXUS_FILESYSTEM_MAX_PATH_LENGTH) {
    input = directory;
    nexus_filesystem_path_join(&input, "");
    nexus_memory_bytes_set(input.buffer + input.path_length, (uint_large)name_limit + 1U, 'x');
    input.path_length += (uint64)name_limit + 1U;
    input.buffer[input.path_length] = '\0';
    error                           = nexus_filesystem_path_resolve(&input, &resolved);

    if (error->code !=
            NEXUS_PROGRAM_ERROR_CODE_MAKE(NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_OS_FACILITY, NEXUS_ERROR_LOCAL(NPOEC_ERRNO, ENAMETOOLONG)) ||
        resolved.path_length != 0U || resolved.buffer[0] != '\0') {
      return nexus_filesystem_test_fail(418);
    }
  }
#else
  (void)root;
#endif

  return 0;
}

/*
A lock ends when its handle is closed, even while a process forked meanwhile still holds the descriptor,
and a program started from here inherits no open file.
*/
static int nexus_filesystem_test_lock_ends_on_close(const NexusPath *root) {
#if NEXUS_PLATFORM_LINUX
  NexusPath        path = *root;
  NexusFileHandle *handle;
  boolean          acquired;
  int              flags;

  pid_t child; /* the forked copy that keeps the descriptor */

  nexus_filesystem_path_join(&path, NEXUS_FILESYSTEM_TEST_LOCKED);

  if (!nexus_filesystem_test_write(&path, NEXUS_FILESYSTEM_TEST_LOCKED) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_open(&path, NFM_READ_BINARY, &handle))) {
    return nexus_filesystem_test_fail(500);
  }

  flags = fcntl((int)nexus_filesystem_file_descriptor_get(handle), F_GETFD);

  if (flags < 0 || (flags & FD_CLOEXEC) == 0) {
    return nexus_filesystem_test_fail(501);
  }

  if (!nexus_filesystem_test_ok(nexus_filesystem_file_lock(handle, TRUE, &acquired)) || !acquired) {
    return nexus_filesystem_test_fail(502);
  }

  child = fork();

  if (child == 0) {
    for (;;) {
      (void)pause();
    }
  }

  if (child < 0 || !nexus_filesystem_test_ok(nexus_filesystem_file_close(handle)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_open(&path, NFM_READ_BINARY, &handle)) ||
      !nexus_filesystem_test_ok(nexus_filesystem_file_lock(handle, TRUE, &acquired))) {
    return nexus_filesystem_test_fail(503);
  }

  (void)kill(child, SIGKILL);
  (void)waitpid(child, NULL, 0);

  if (!nexus_filesystem_test_ok(nexus_filesystem_file_close(handle))) {
    return nexus_filesystem_test_fail(504);
  }

  return acquired ? 0 : nexus_filesystem_test_fail(505);
#else
  (void)root;

  return 0;
#endif
}

int main(void) {
  NexusPath  root;
  int        result;
  uint_large index;

  if (!nexus_filesystem_test_scratch(&root)) {
    return nexus_filesystem_test_fail(1);
  }

  for (index = 0U; index < NEXUS_FILESYSTEM_TEST_PATTERN_SIZE; index++) {
    nexus_filesystem_test_pattern[index] = (byte)((index * 7U) & 0xFFU);
  }

  result = nexus_filesystem_test_rename_replaces(&root);
  result = result != 0 ? result : nexus_filesystem_test_patterns(&root);
  result = result != 0 ? result : nexus_filesystem_test_links(&root);
  result = result != 0 ? result : nexus_filesystem_test_path_delete(&root);
  result = result != 0 ? result : nexus_filesystem_test_text(&root);
  result = result != 0 ? result : nexus_filesystem_test_bytes(&root);
  result = result != 0 ? result : nexus_filesystem_test_read_into(&root);
  result = result != 0 ? result : nexus_filesystem_test_append(&root);
  result = result != 0 ? result : nexus_filesystem_test_map(&root);
  result = result != 0 ? result : nexus_filesystem_test_resolve(&root);
  result = result != 0 ? result : nexus_filesystem_test_lock_ends_on_close(&root);

  (void)nexus_filesystem_directory_delete(&root, TRUE);

  return result;
}
