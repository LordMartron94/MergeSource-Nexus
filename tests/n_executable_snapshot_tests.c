/* Native test declarations precede Nexus's poisoning of raw mapping APIs. */
#ifdef __linux__
#  include <sys/mman.h>
#endif
#include <stdio.h>

#include <nexus.h>

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#if NEXUS_PLATFORM_LINUX
#  include <dirent.h>
#  include <linux/memfd.h>
#  include <stdarg.h>
#  include <sys/statvfs.h>

#  ifndef MFD_EXEC
#    define MFD_EXEC 0x0010U
#  endif

/* More than two default capture chunks, with a non-page-aligned final byte. */
#  define N_EXECUTABLE_SNAPSHOT_TEST_SIZE 131075U

#  define N_EXECUTABLE_SNAPSHOT_CHECK(condition)                                                                                                     \
    do {                                                                                                                                             \
      if (!(condition)) {                                                                                                                            \
        (void)fprintf(stderr, "executable snapshot test failed at line %d: %s\n", __LINE__, #condition);                                             \
        goto cleanup;                                                                                                                                \
      }                                                                                                                                              \
    } while (0)

#  define N_EXECUTABLE_SNAPSHOT_OK(call) N_EXECUTABLE_SNAPSHOT_CHECK((call)->code == GLOBAL_NEXUS_ERROR_SUCCESS)

static int n_executable_snapshot_tests_descriptor_count(void) {
  DIR           *directory;
  struct dirent *entry;
  int            count = 0;

  directory = opendir("/proc/self/fd");

  if (directory == NULL) {
    return -1;
  }

  while ((entry = readdir(directory)) != NULL) {
    if (entry->d_name[0] != '.') {
      count++;
    }
  }

  if (closedir(directory) != 0) {
    return -1;
  }

  return count;
}

/* The public client is also built without the instrumented backend, so the
   normal capture/recovery/lifetime checks exercise the actual shared library. */
static NexusError *n_executable_snapshot_tests_client(const NexusPath *path, uint_large *out_size) {
  NexusFileHandle *snapshot = NULL;
  NexusError      *error;
  NexusError      *cleanup_error;
  uint_large       size = 0U;

  *out_size = 0U;
  error     = nexus_filesystem_file_executable_snapshot_create(path, UINT_LARGE_MAX_VAL, FALSE, &snapshot);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return NEXUS_PROGRAM_ERRORS_FORWARD(error);
  }

  error         = nexus_filesystem_file_size_get(snapshot, &size);
  cleanup_error = nexus_filesystem_file_close(snapshot);

  if (cleanup_error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return NEXUS_PROGRAM_ERRORS_WRAP(error, error->code, "Snapshot cleanup also failed: %s",
                                       cleanup_error->message != NULL ? cleanup_error->message : "unknown");
    }

    return NEXUS_PROGRAM_ERRORS_FORWARD(cleanup_error);
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return NEXUS_PROGRAM_ERRORS_FORWARD(error);
  }

  *out_size = size;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#  ifdef NEXUS_EXECUTABLE_SNAPSHOT_INSTRUMENTED

typedef enum NexusExecutableSnapshotTestFault {
  NESTF_NONE,
  NESTF_OPEN,
  NESTF_INITIAL_STAT,
  NESTF_NEGATIVE_SIZE,
  NESTF_FINAL_STAT,
  NESTF_CREATE,
  NESTF_CREATE_DENIED,
  NESTF_LEGACY_EXEC,
  NESTF_READ,
  NESTF_READ_ZERO,
  NESTF_READ_INTERRUPT,
  NESTF_READ_PARTIAL,
  NESTF_WRITE,
  NESTF_WRITE_ZERO,
  NESTF_WRITE_INTERRUPT,
  NESTF_WRITE_PARTIAL,
  NESTF_GROW,
  NESTF_SHRINK,
  NESTF_TRUNCATE,
  NESTF_OVERWRITE,
  NESTF_REPLACE,
  NESTF_SYMLINK,
  NESTF_SOURCE_CLOSE,
  NESTF_ADD_SEALS,
  NESTF_GET_SEALS,
  NESTF_MISSING_SEALS,
  NESTF_REWIND,
  NESTF_READER,
  NESTF_CLEANUP_CLOSE,
  NESTF_MOUNT_QUERY,
  NESTF_NOEXEC,

  NESTF_COUNT
} NexusExecutableSnapshotTestFault;

static NexusExecutableSnapshotTestFault n_executable_snapshot_fault;
static int                              n_executable_snapshot_source  = -1;
static int                              n_executable_snapshot_backing = -1;
static int                              n_executable_snapshot_fixture = -1;
static unsigned int                     n_executable_snapshot_reads;
static unsigned int                     n_executable_snapshot_writes;
static unsigned int                     n_executable_snapshot_stats;
static unsigned int                     n_executable_snapshot_creates;
static boolean                          n_executable_snapshot_fault_hit;
static boolean                          n_executable_snapshot_renamed;
static boolean                          n_executable_snapshot_bad_flags;
static const char                      *n_executable_snapshot_path;
static const char                      *n_executable_snapshot_backup;

int     n_executable_snapshot_tests_open(const char *path, int flags, ...);
int     n_executable_snapshot_tests_fstat(int descriptor, struct stat *info);
int     n_executable_snapshot_tests_fstatvfs(int descriptor, struct statvfs *info);
int     n_executable_snapshot_tests_memfd_create(const char *name, unsigned int flags);
ssize_t n_executable_snapshot_tests_read(int descriptor, void *buffer, size_t count);
ssize_t n_executable_snapshot_tests_write(int descriptor, const void *buffer, size_t count);
int     n_executable_snapshot_tests_close(int descriptor);
int     n_executable_snapshot_tests_fcntl(int descriptor, int command, ...);
off_t   n_executable_snapshot_tests_lseek(int descriptor, off_t offset, int whence);
FILE   *n_executable_snapshot_tests_fdopen(int descriptor, const char *mode);

int n_executable_snapshot_tests_open(const char *path, int flags, ...) {
  int required = O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK;

  n_executable_snapshot_creates   = 0U;
  n_executable_snapshot_bad_flags = (flags != required);

  if (n_executable_snapshot_fault == NESTF_OPEN) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EACCES;

    return -1;
  }

  if (n_executable_snapshot_fault == NESTF_SYMLINK) {
    n_executable_snapshot_fault_hit = TRUE;

    if (rename(path, n_executable_snapshot_backup) != 0) {
      return -1;
    }

    n_executable_snapshot_renamed = TRUE;

    if (symlink(n_executable_snapshot_backup, path) != 0) {
      return -1;
    }
  }

  n_executable_snapshot_source = open(path, flags);

  return n_executable_snapshot_source;
}

int n_executable_snapshot_tests_fstat(int descriptor, struct stat *info) {
  int result;

  n_executable_snapshot_stats++;

  if ((n_executable_snapshot_fault == NESTF_INITIAL_STAT && n_executable_snapshot_stats == 1U) ||
      (n_executable_snapshot_fault == NESTF_FINAL_STAT && n_executable_snapshot_stats == 2U)) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EIO;

    return -1;
  }

  result = fstat(descriptor, info);

  if (result == 0 && n_executable_snapshot_fault == NESTF_NEGATIVE_SIZE) {
    n_executable_snapshot_fault_hit = TRUE;
    info->st_size                   = -1;
  }

  return result;
}

int n_executable_snapshot_tests_fstatvfs(int descriptor, struct statvfs *info) {
  int result;

  if (n_executable_snapshot_fault == NESTF_MOUNT_QUERY) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EIO;

    return -1;
  }

  result = fstatvfs(descriptor, info);

  if (result == 0 && n_executable_snapshot_fault == NESTF_NOEXEC) {
    n_executable_snapshot_fault_hit = TRUE;
    info->f_flag |= ST_NOEXEC;
  }

  return result;
}

int n_executable_snapshot_tests_memfd_create(const char *name, unsigned int flags) {
  unsigned int required = MFD_CLOEXEC | MFD_ALLOW_SEALING;

  n_executable_snapshot_creates++;
  n_executable_snapshot_bad_flags =
      n_executable_snapshot_bad_flags || (flags != (required | MFD_EXEC) && !(n_executable_snapshot_creates == 2U && flags == required));

  if (n_executable_snapshot_fault == NESTF_CREATE || n_executable_snapshot_fault == NESTF_CREATE_DENIED ||
      (n_executable_snapshot_fault == NESTF_LEGACY_EXEC && n_executable_snapshot_creates == 1U)) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = ENOMEM;

    if (n_executable_snapshot_fault == NESTF_LEGACY_EXEC) {
      errno = EINVAL;
    } else if (n_executable_snapshot_fault == NESTF_CREATE_DENIED) {
      errno = EACCES;
    }

    return -1;
  }

  n_executable_snapshot_backing = memfd_create(name, flags);

  return n_executable_snapshot_backing;
}

ssize_t n_executable_snapshot_tests_read(int descriptor, void *buffer, size_t count) {
  byte marker = 0U;

  off_t changed_size;

  n_executable_snapshot_reads++;

  if (n_executable_snapshot_reads == 1U) {
    switch (n_executable_snapshot_fault) {
    case NESTF_READ:
    case NESTF_CLEANUP_CLOSE:
      n_executable_snapshot_fault_hit = TRUE;
      errno                           = EIO;

      return -1;
    case NESTF_READ_ZERO:
      n_executable_snapshot_fault_hit = TRUE;

      return 0;
    case NESTF_READ_INTERRUPT:
      n_executable_snapshot_fault_hit = TRUE;
      errno                           = EINTR;

      return -1;
    case NESTF_READ_PARTIAL:
      n_executable_snapshot_fault_hit = TRUE;
      count                           = 1U;
      break;
    case NESTF_GROW:
    case NESTF_SHRINK:
    case NESTF_TRUNCATE:
      n_executable_snapshot_fault_hit = TRUE;

      changed_size = (off_t)N_EXECUTABLE_SNAPSHOT_TEST_SIZE;

      if (n_executable_snapshot_fault == NESTF_TRUNCATE) {
        changed_size = 0;
      } else if (n_executable_snapshot_fault == NESTF_GROW) {
        changed_size++;
      } else {
        changed_size--;
      }

      if (ftruncate(n_executable_snapshot_fixture, changed_size) != 0) {
        return -1;
      }

      break;
    case NESTF_OVERWRITE:
      n_executable_snapshot_fault_hit = TRUE;

      if (pwrite(n_executable_snapshot_fixture, &marker, NEXUS_SIZEOF(marker), 0) != (ssize_t)NEXUS_SIZEOF(marker)) {
        return -1;
      }

      break;
    case NESTF_REPLACE:
      n_executable_snapshot_fault_hit = TRUE;

      if (rename(n_executable_snapshot_path, n_executable_snapshot_backup) != 0) {
        return -1;
      }

      n_executable_snapshot_renamed = TRUE;

      if (symlink("/dev/zero", n_executable_snapshot_path) != 0) {
        return -1;
      }

      break;
    default:
      break;
    }
  }

  return read(descriptor, buffer, count);
}

ssize_t n_executable_snapshot_tests_write(int descriptor, const void *buffer, size_t count) {
  n_executable_snapshot_writes++;

  if (n_executable_snapshot_writes == 1U) {
    switch (n_executable_snapshot_fault) {
    case NESTF_WRITE:
      n_executable_snapshot_fault_hit = TRUE;
      errno                           = ENOSPC;

      return -1;
    case NESTF_WRITE_ZERO:
      n_executable_snapshot_fault_hit = TRUE;

      return 0;
    case NESTF_WRITE_INTERRUPT:
      n_executable_snapshot_fault_hit = TRUE;
      errno                           = EINTR;

      return -1;
    case NESTF_WRITE_PARTIAL:
      n_executable_snapshot_fault_hit = TRUE;
      count                           = 1U;
      break;
    default:
      break;
    }
  }

  return write(descriptor, buffer, count);
}

int n_executable_snapshot_tests_close(int descriptor) {
  int result = close(descriptor);

  if ((n_executable_snapshot_fault == NESTF_SOURCE_CLOSE && descriptor == n_executable_snapshot_source) ||
      n_executable_snapshot_fault == NESTF_CLEANUP_CLOSE) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EIO;

    return -1;
  }

  return result;
}

int n_executable_snapshot_tests_fcntl(int descriptor, int command, ...) {
  va_list arguments;
  int     seals;

  if (command == F_ADD_SEALS) {
    if (n_executable_snapshot_fault == NESTF_ADD_SEALS) {
      n_executable_snapshot_fault_hit = TRUE;
      errno                           = EPERM;

      return -1;
    }

    va_start(arguments, command);
    seals = va_arg(arguments, int);
    va_end(arguments);

    return fcntl(descriptor, command, seals);
  }

  if (n_executable_snapshot_fault == NESTF_GET_SEALS || n_executable_snapshot_fault == NESTF_MISSING_SEALS) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EIO;

    return n_executable_snapshot_fault == NESTF_GET_SEALS ? -1 : F_SEAL_WRITE;
  }

  return fcntl(descriptor, command);
}

off_t n_executable_snapshot_tests_lseek(int descriptor, off_t offset, int whence) {
  if (n_executable_snapshot_fault == NESTF_REWIND) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EIO;

    return -1;
  }

  return lseek(descriptor, offset, whence);
}

FILE *n_executable_snapshot_tests_fdopen(int descriptor, const char *mode) {
  if (n_executable_snapshot_fault == NESTF_READER) {
    n_executable_snapshot_fault_hit = TRUE;
    errno                           = EMFILE;

    return NULL;
  }

  n_executable_snapshot_bad_flags = n_executable_snapshot_bad_flags || mode[0] != 'r' || mode[1] != 'b' || mode[2] != '\0';

  return fdopen(descriptor, mode);
}
#  endif
#endif

int main(void) {
#if NEXUS_PLATFORM_LINUX
  char             temporary_path[] = "/tmp/nexus-executable-snapshot-XXXXXX";
  char             backup_path[NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 1U];
  NexusPath        path;
  NexusFileHandle *snapshot = NULL;
  NexusError      *error;
  void            *mapping     = NULL;
  void            *rejected    = NULL;
  uint_large       mapped_size = 0U;
  uint_large       rejected_size;
  uint_large       size;
  uint_large       bytes_read;
  uint_large       bytes_written;
  uint_large       filled;
  boolean          eof;
  byte            *payload = NULL;
  byte            *copy    = NULL;
  byte             marker  = 0U;
  int              fixture = -1;
  int              alias   = -1;
  int              descriptor;
  int              descriptor_flags;
  int              baseline;
  int              seals;
  int              actual_seals;
  int              result = 1;
  uint_large       i;
#  ifdef NEXUS_EXECUTABLE_SNAPSHOT_INSTRUMENTED
  NexusExecutableSnapshotTestFault fault;
  boolean                          success_expected;
  unsigned int                     repetition;
#  endif

  fixture = mkstemp(temporary_path);
  N_EXECUTABLE_SNAPSHOT_CHECK(fixture >= 0);
  path = nexus_filesystem_path_create(temporary_path);
  (void)stbsp_snprintf(backup_path, (int)NEXUS_SIZEOF(backup_path), "%s.backup", temporary_path);
  payload = (byte *)nexus_memory_allocate(N_EXECUTABLE_SNAPSHOT_TEST_SIZE);
  copy    = (byte *)nexus_memory_allocate(N_EXECUTABLE_SNAPSHOT_TEST_SIZE);

  for (i = 0U; i < N_EXECUTABLE_SNAPSHOT_TEST_SIZE; i++) {
    payload[i] = (byte)(1U + (i % 251U));
  }

  /* Failure then redeployment/retry is part of the actual shared API client. */
  error = n_executable_snapshot_tests_client(&path, &size);
  N_EXECUTABLE_SNAPSHOT_CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && size == 0U);
  filled = 0U;

  while (filled < N_EXECUTABLE_SNAPSHOT_TEST_SIZE) {
    ssize_t given = write(fixture, payload + filled, (size_t)(N_EXECUTABLE_SNAPSHOT_TEST_SIZE - filled));

    N_EXECUTABLE_SNAPSHOT_CHECK(given > 0);
    filled += (uint_large)given;
  }

  N_EXECUTABLE_SNAPSHOT_OK(n_executable_snapshot_tests_client(&path, &size));
  N_EXECUTABLE_SNAPSHOT_CHECK(size == N_EXECUTABLE_SNAPSHOT_TEST_SIZE);
  baseline = n_executable_snapshot_tests_descriptor_count();
  N_EXECUTABLE_SNAPSHOT_CHECK(baseline >= 0);
  error = nexus_filesystem_file_executable_snapshot_create(&path, N_EXECUTABLE_SNAPSHOT_TEST_SIZE - 1U, FALSE, &snapshot);
  N_EXECUTABLE_SNAPSHOT_CHECK(error->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE && snapshot == NULL);
  N_EXECUTABLE_SNAPSHOT_OK(nexus_filesystem_file_executable_snapshot_create(&path, N_EXECUTABLE_SNAPSHOT_TEST_SIZE, FALSE, &snapshot));
  descriptor       = nexus_filesystem_file_descriptor_get(snapshot);
  descriptor_flags = fcntl(descriptor, F_GETFD);
  N_EXECUTABLE_SNAPSHOT_CHECK(descriptor_flags >= 0 && (descriptor_flags & FD_CLOEXEC) != 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(lseek(descriptor, 0, SEEK_CUR) == 0);
  seals        = F_SEAL_WRITE | F_SEAL_GROW | F_SEAL_SHRINK | F_SEAL_SEAL;
  actual_seals = fcntl(descriptor, F_GET_SEALS);
  N_EXECUTABLE_SNAPSHOT_CHECK(actual_seals >= 0 && (actual_seals & seals) == seals);
  N_EXECUTABLE_SNAPSHOT_OK(nexus_memory_map(snapshot, size, (NexusMemoryProtection)(NMP_READ | NMP_EXEC), NMS_PRIVATE, &mapping, &mapped_size));
  N_EXECUTABLE_SNAPSHOT_OK(nexus_memory_unmap(mapping, mapped_size));
  mapping = NULL;

  alias = dup(descriptor);
  N_EXECUTABLE_SNAPSHOT_CHECK(alias >= 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(pwrite(alias, &marker, 1U, 0) == -1 && errno == EPERM);
  N_EXECUTABLE_SNAPSHOT_CHECK(ftruncate(alias, 0) == -1 && errno == EPERM);
  N_EXECUTABLE_SNAPSHOT_CHECK(ftruncate(alias, N_EXECUTABLE_SNAPSHOT_TEST_SIZE + 1U) == -1 && errno == EPERM);
  N_EXECUTABLE_SNAPSHOT_CHECK(close(alias) == 0);
  (void)stbsp_snprintf(backup_path, (int)NEXUS_SIZEOF(backup_path), "/proc/self/fd/%d", descriptor);
  alias = open(backup_path, O_RDWR | O_CLOEXEC);
  N_EXECUTABLE_SNAPSHOT_CHECK(alias >= 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(write(alias, &marker, 1U) == -1 && errno == EPERM);
  N_EXECUTABLE_SNAPSHOT_CHECK(close(alias) == 0);
  alias = -1;
  (void)stbsp_snprintf(backup_path, (int)NEXUS_SIZEOF(backup_path), "%s.backup", temporary_path);
  error = nexus_memory_map(snapshot, 1U, NMP_READ_WRITE, NMS_SHARED, &rejected, &rejected_size);
  N_EXECUTABLE_SNAPSHOT_CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && rejected == NULL && rejected_size == 0U);
  N_EXECUTABLE_SNAPSHOT_OK(nexus_memory_map(snapshot, size, NMP_READ, NMS_PRIVATE, &mapping, &mapped_size));
  N_EXECUTABLE_SNAPSHOT_CHECK(mapped_size == N_EXECUTABLE_SNAPSHOT_TEST_SIZE);

  /* Mutation via a hard link, truncation and removal cannot affect the map. */
  N_EXECUTABLE_SNAPSHOT_CHECK(link(temporary_path, backup_path) == 0);
  alias = open(backup_path, O_WRONLY | O_CLOEXEC);
  N_EXECUTABLE_SNAPSHOT_CHECK(alias >= 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(pwrite(alias, &marker, 1U, 0) == 1);
  N_EXECUTABLE_SNAPSHOT_CHECK(ftruncate(alias, 0) == 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(close(alias) == 0);
  alias = -1;
  N_EXECUTABLE_SNAPSHOT_CHECK(unlink(temporary_path) == 0 && unlink(backup_path) == 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(nexus_memory_bytes_equal(mapping, payload, size));
  N_EXECUTABLE_SNAPSHOT_OK(nexus_memory_unmap(mapping, mapped_size));
  mapping = NULL;
  N_EXECUTABLE_SNAPSHOT_OK(nexus_filesystem_file_read(snapshot, copy, size, &bytes_read, &eof));
  N_EXECUTABLE_SNAPSHOT_CHECK(bytes_read == size && nexus_memory_bytes_equal(copy, payload, size));
  error = nexus_filesystem_file_write(snapshot, &marker, 1U, &bytes_written);
  N_EXECUTABLE_SNAPSHOT_CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS);
  N_EXECUTABLE_SNAPSHOT_OK(nexus_filesystem_file_close(snapshot));
  snapshot = NULL;
  N_EXECUTABLE_SNAPSHOT_CHECK(n_executable_snapshot_tests_descriptor_count() == baseline);

  N_EXECUTABLE_SNAPSHOT_CHECK(close(fixture) == 0);
  fixture = open(temporary_path, O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, S_IRUSR | S_IWUSR);
  N_EXECUTABLE_SNAPSHOT_CHECK(fixture >= 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(symlink(temporary_path, backup_path) == 0);
  {
    NexusPath symlink_path = nexus_filesystem_path_create(backup_path);

    error = nexus_filesystem_file_executable_snapshot_create(&symlink_path, UINT_LARGE_MAX_VAL, FALSE, &snapshot);
    N_EXECUTABLE_SNAPSHOT_CHECK(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && snapshot == NULL);
  }

  N_EXECUTABLE_SNAPSHOT_CHECK(unlink(backup_path) == 0);
  N_EXECUTABLE_SNAPSHOT_CHECK(mkfifo(backup_path, S_IRUSR | S_IWUSR) == 0);
  {
    NexusPath fifo_path = nexus_filesystem_path_create(backup_path);

    error = nexus_filesystem_file_executable_snapshot_create(&fifo_path, UINT_LARGE_MAX_VAL, FALSE, &snapshot);
    N_EXECUTABLE_SNAPSHOT_CHECK(error->code == GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE && snapshot == NULL);
  }

  N_EXECUTABLE_SNAPSHOT_CHECK(unlink(backup_path) == 0);

#  ifdef NEXUS_EXECUTABLE_SNAPSHOT_INSTRUMENTED
  n_executable_snapshot_fixture = fixture;
  n_executable_snapshot_path    = temporary_path;
  n_executable_snapshot_backup  = backup_path;

  for (repetition = 0U; repetition < 3U; repetition++) {
    for (fault = NESTF_NONE; fault < NESTF_COUNT; fault++) {
      N_EXECUTABLE_SNAPSHOT_CHECK(ftruncate(fixture, 0) == 0 && lseek(fixture, 0, SEEK_SET) == 0);
      N_EXECUTABLE_SNAPSHOT_CHECK(write(fixture, payload, N_EXECUTABLE_SNAPSHOT_TEST_SIZE) == N_EXECUTABLE_SNAPSHOT_TEST_SIZE);
      n_executable_snapshot_fault     = fault;
      n_executable_snapshot_source    = -1;
      n_executable_snapshot_backing   = -1;
      n_executable_snapshot_reads     = 0U;
      n_executable_snapshot_writes    = 0U;
      n_executable_snapshot_stats     = 0U;
      n_executable_snapshot_creates   = 0U;
      n_executable_snapshot_fault_hit = FALSE;
      n_executable_snapshot_bad_flags = FALSE;
      snapshot                        = (NexusFileHandle *)payload;
      error                           = nexus_filesystem_file_executable_snapshot_create(&path, UINT_LARGE_MAX_VAL, FALSE, &snapshot);
      success_expected = fault == NESTF_NONE || fault == NESTF_LEGACY_EXEC || fault == NESTF_READ_INTERRUPT || fault == NESTF_READ_PARTIAL ||
                         fault == NESTF_WRITE_INTERRUPT || fault == NESTF_WRITE_PARTIAL || fault == NESTF_OVERWRITE || fault == NESTF_REPLACE;

      N_EXECUTABLE_SNAPSHOT_CHECK(!n_executable_snapshot_bad_flags);
      N_EXECUTABLE_SNAPSHOT_CHECK(fault == NESTF_NONE || n_executable_snapshot_fault_hit);
      N_EXECUTABLE_SNAPSHOT_CHECK((error->code == GLOBAL_NEXUS_ERROR_SUCCESS) == success_expected);

      if (success_expected) {
        n_executable_snapshot_fault = NESTF_NONE;
        N_EXECUTABLE_SNAPSHOT_CHECK(snapshot != NULL);
        N_EXECUTABLE_SNAPSHOT_OK(nexus_filesystem_file_read(snapshot, copy, N_EXECUTABLE_SNAPSHOT_TEST_SIZE, &bytes_read, &eof));
        N_EXECUTABLE_SNAPSHOT_CHECK(bytes_read == N_EXECUTABLE_SNAPSHOT_TEST_SIZE);

        if (fault == NESTF_OVERWRITE) {
          N_EXECUTABLE_SNAPSHOT_CHECK(copy[0] == 0U);
          copy[0] = payload[0];
        }

        N_EXECUTABLE_SNAPSHOT_CHECK(nexus_memory_bytes_equal(copy, payload, N_EXECUTABLE_SNAPSHOT_TEST_SIZE));
        N_EXECUTABLE_SNAPSHOT_OK(nexus_filesystem_file_close(snapshot));
        snapshot = NULL;
      } else {
        N_EXECUTABLE_SNAPSHOT_CHECK(snapshot == NULL);

        if (fault == NESTF_CLEANUP_CLOSE) {
          N_EXECUTABLE_SNAPSHOT_CHECK(error->contained_error != NULL && error->contained_error->contained_error != NULL);
        }
      }

      if (fault == NESTF_CREATE_DENIED) {
        N_EXECUTABLE_SNAPSHOT_CHECK(n_executable_snapshot_creates == 1U);
      }

      if (fault == NESTF_LEGACY_EXEC) {
        N_EXECUTABLE_SNAPSHOT_CHECK(n_executable_snapshot_creates == 2U);
      }

      if (n_executable_snapshot_renamed) {
        N_EXECUTABLE_SNAPSHOT_CHECK(unlink(temporary_path) == 0 && rename(backup_path, temporary_path) == 0);
        n_executable_snapshot_renamed = FALSE;
      }

      N_EXECUTABLE_SNAPSHOT_CHECK(n_executable_snapshot_tests_descriptor_count() == baseline);
      nexus_program_errors_pool_reset();
    }
  }
#  endif

  result = 0;
  (void)fprintf(stdout, "Executable snapshot capture, immutability, recovery and lifetime checks passed.\n");

cleanup:
  if (mapping != NULL) {
    (void)nexus_memory_unmap(mapping, mapped_size);
  }

  if (snapshot != NULL && (void *)snapshot != (void *)payload) {
    (void)nexus_filesystem_file_close(snapshot);
  }

  if (alias >= 0) {
    (void)close(alias);
  }

  if (fixture >= 0) {
    (void)close(fixture);
    (void)unlink(temporary_path);
    (void)unlink(backup_path);
  }

  if (copy != NULL) {
    nexus_memory_deallocate(copy);
  }

  if (payload != NULL) {
    nexus_memory_deallocate(payload);
  }

  return result;
#else
  return 77;
#endif
}
