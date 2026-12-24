#include "../nexus.h"

#ifdef NEXUS_PLATFORM_LINUX
#  include <errno.h>
#  include <fcntl.h>
#  include <linux/limits.h>
#  include <linux/openat2.h>
#  include <stdio.h>
#  include <stdlib.h>
#  include <sys/file.h>
#  include <sys/stat.h>
#  include <sys/syscall.h>
#  include <sys/types.h>
#  include <unistd.h>

NexusError *nexus_filesystem_file_sync(NexusFileHandle *file_handle) {
  NexusError *error;
  int         descriptor;

  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "nexus_filesystem_file_sync: file_handle must not be NULL");

  error = nexus_filesystem_file_flush(file_handle);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  descriptor = (int)nexus_filesystem_file_descriptor_get(file_handle);

  while (fdatasync(descriptor) != 0) {
    if (errno != EINTR) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_sync: fdatasync failed");
    }
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_file_write_at(NexusFileHandle *file_handle, const byte *bytes, uint_large length, uint_large offset) {
  uint_large written;
  int        descriptor;

  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "nexus_filesystem_file_write_at: file_handle must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(bytes != NULL || length == 0U, "nexus_filesystem_file_write_at: bytes must not be NULL");

  /* off_t is signed: the last byte written must still be addressable. */
  if (length > (uint_large)INT64_MAX_VAL || offset > (uint_large)INT64_MAX_VAL - length || (uint_large)(off_t)(offset + length) != offset + length) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE,
                                       "nexus_filesystem_file_write_at: the range exceeds the file offset type");
  }

  descriptor = (int)nexus_filesystem_file_descriptor_get(file_handle);
  written    = 0U;

  while (written < length) {
    const ssize_t taken = pwrite(descriptor, bytes + written, (size_t)(length - written), (off_t)(offset + written));

    if (taken < 0) {
      if (errno == EINTR) {
        continue;
      }

      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_write_at: pwrite failed");
    }

    written += (uint_large)taken;
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_file_lock(NexusFileHandle *file_handle, boolean exclusive, boolean *out_acquired) {
  int descriptor;

  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "nexus_filesystem_file_lock: file_handle must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_acquired != NULL, "nexus_filesystem_file_lock: out_acquired must not be NULL");

  *out_acquired = FALSE;
  descriptor    = (int)nexus_filesystem_file_descriptor_get(file_handle);

  while (flock(descriptor, (exclusive ? LOCK_EX : LOCK_SH) | LOCK_NB) != 0) {
    if (errno == EWOULDBLOCK) {
      return NEXUS_PROGRAM_ERROR_SUCCESS();
    }

    if (errno != EINTR) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_lock: flock failed");
    }
  }

  *out_acquired = TRUE;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_directory_sync(const NexusPath *directory_path) {
  NexusError *error;
  int         descriptor;

  NEXUS_PROGRAM_PRECONDITION(directory_path != NULL, "nexus_filesystem_directory_sync: directory_path must not be NULL");

  descriptor = open(directory_path->buffer, O_RDONLY | O_DIRECTORY);

  if (descriptor < 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_directory_sync: cannot open the directory");
  }

  error = NEXUS_PROGRAM_ERROR_SUCCESS();

  while (fsync(descriptor) != 0) {
    if (errno != EINTR) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_directory_sync: fsync failed");

      break;
    }
  }

  (void)close(descriptor);

  return error;
}

NexusError *nexus_filesystem_directory_temporary_create(const char *prefix, NexusPath *out_path) {
  NexusPath   path;
  NexusError *error;
  char        name[NAME_MAX + 1];

  NEXUS_PROGRAM_PRECONDITION(prefix != NULL && out_path != NULL && !nexus_strings_string_contains(prefix, "/"),
                             "nexus_filesystem_directory_temporary_create: NULL argument or '/' in the prefix");

  error = nexus_filesystem_special_directory_get(NSD_TEMP, &path);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  (void)nexus_strings_string_format_with_truncation(name, NEXUS_SIZEOF(name), "%.200sXXXXXX", prefix);
  nexus_filesystem_path_join(&path, name);

  if (mkdtemp(path.buffer) == NULL) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_directory_temporary_create: mkdtemp '%s'", path.buffer);
  }

  /* The temporary directory itself may be reached through a link. */
  return nexus_filesystem_path_resolve(&path, out_path);
}

NexusError *nexus_filesystem_file_open_beneath(const NexusPath *directory, const NexusPath *path, NexusFileHandle **out_handle,
                                               NexusPathInfo *out_info) {
  struct open_how  how;
  struct stat      opened;
  const char      *relative;
  NexusFileHandle *file;
  NexusError      *error;
  int              root;
  int              descriptor;

  NEXUS_PROGRAM_PRECONDITION(directory != NULL && path != NULL && out_handle != NULL, "nexus_filesystem_file_open_beneath: NULL argument");

  *out_handle = NULL;

  if (!nexus_filesystem_path_is_inside(directory, path)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE, "'%s' is not below '%s'", path->buffer, directory->buffer);
  }

  relative = path->buffer + directory->path_length;

  for (; *relative == '/';) {
    relative++;
  }

  if (*relative == '\0') {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE, "'%s' is a directory", path->buffer);
  }

  root = open(directory->buffer, O_PATH | O_DIRECTORY | O_CLOEXEC);

  if (root < 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_open_beneath: open '%s'", directory->buffer);
  }

  nexus_memory_bytes_clear(&how, NEXUS_SIZEOF(how));
  /* O_NONBLOCK: opening a pipe would wait for its other end. */
  how.flags   = O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOCTTY;
  how.resolve = RESOLVE_BENEATH | RESOLVE_NO_SYMLINKS;
  descriptor  = (int)syscall(SYS_openat2, root, relative, &how, sizeof(how));
  error =
      descriptor < 0 ? NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_open_beneath: open '%s'", path->buffer) : NEXUS_PROGRAM_ERROR_SUCCESS();
  (void)close(root);

  if (descriptor < 0) {
    return error;
  }

  if (fstat(descriptor, &opened) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_open_beneath: stat '%s'", path->buffer);
    (void)close(descriptor);

    return error;
  }

  if (!S_ISREG(opened.st_mode)) {
    (void)close(descriptor);

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE, "'%s' is not a regular file", path->buffer);
  }

  file = (NexusFileHandle *)fdopen(descriptor, "rb");

  if (file == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("nexus_filesystem_file_open_beneath: fdopen '%s'", path->buffer);
    (void)close(descriptor);

    return error;
  }

  *out_handle = file;

  if (out_info != NULL) {
    _nexus_filesystem_path_info_from_stat(&opened, out_info);
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#endif
