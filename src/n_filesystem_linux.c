#include "../nexus.h"

#ifdef NEXUS_PLATFORM_LINUX
#  include <errno.h>
#  include <fcntl.h>
#  include <sys/file.h>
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

#endif
