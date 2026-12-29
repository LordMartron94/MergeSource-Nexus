/* The Windows headers use memcpy/memset, which nexus.h poisons, so they come first; every file that needs them does this. */
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#include "../nexus.h"

/*
Directory collection by pattern uses the C library's POSIX regex where there is one. MinGW-w64 has none, so Nexus carries a small
matcher for the same extended syntax; defining NEXUS_FILESYSTEM_BUILTIN_REGEX selects it everywhere (the tests run it on Linux).
*/
#define N_FILESYSTEM_SEPARATOR "/"

#if !NEXUS_PLATFORM_POSIX || defined(NEXUS_FILESYSTEM_BUILTIN_REGEX)
#  define NEXUS_FILESYSTEM_USE_BUILTIN_REGEX 1
#endif

/* Summary: the name beside path under which a whole file is written before it takes path's place. */
static NexusError *n_filesystem_temporary_path_get(const NexusPath *path, NexusPath *out_temporary) {

  char name[NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 1U];

  /* A name that .tmp does not fit behind would be cut short and could be the file itself, which the write would then truncate. */
  if (nexus_strings_string_length_get(path->buffer) + 4U > NEXUS_FILESYSTEM_MAX_PATH_LENGTH) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE,
                                       "the path is too long to write a file named .tmp beside it: %.64s...", path->buffer);
  }

  (void)nexus_strings_string_format_with_truncation(name, NEXUS_SIZEOF(name), "%s.tmp", path->buffer);
  *out_temporary = nexus_filesystem_path_create(name);

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#if NEXUS_PLATFORM_POSIX_API

#  include <dirent.h>
#  include <errno.h>
#  include <stdio.h>
#  include <stdlib.h>
#  include <sys/stat.h>
#  include <sys/statvfs.h>
#  include <sys/types.h>
#  include <unistd.h>
#  if NEXUS_PLATFORM_LINUX
#    include <linux/limits.h>
#    include <linux/memfd.h>
#    include <sys/file.h>
#    ifndef MFD_EXEC
/* Linux's stable flag value, for toolchains predating the 6.3 UAPI header. */
#      define MFD_EXEC 0x0010U
#    endif
#  endif
#  if NEXUS_PLATFORM_POSIX
#    include <fcntl.h>
#    include <pwd.h>
#  endif
#  if NEXUS_PLATFORM_POSIX && !defined(NEXUS_FILESYSTEM_USE_BUILTIN_REGEX)
#    include <regex.h>
#  endif

/* memfd_create lives in <sys/mman.h> alongside mmap/munmap/mprotect, which nexus.h poisons
   (Insulation -- every mapping must go through nexus_memory_map/unmap, never libc directly) --
   so that header can't be included here even though this file only needs the one, unpoisoned
   symbol. A minimal manual prototype, matching the stable glibc/Linux signature exactly, avoids
   the conflict without reaching for NEXUS_INTERNAL_MEMORY_IMPLEMENTATION (that escape hatch is
   n_memory.c's own, for mmap/munmap/mprotect themselves -- this file never touches those). */
extern int memfd_create(const char *name, unsigned int flags);
#  ifndef N_FILESYSTEM_MFD_CLOEXEC
#    define N_FILESYSTEM_MFD_CLOEXEC 1U /* matches MFD_CLOEXEC in <sys/mman.h>, redeclared for the same reason as memfd_create above */
#  endif

/* An open file is not handed to the programs this process starts. The Windows C runtime has no such fopen flag. */
#  if NEXUS_PLATFORM_POSIX
#    define N_FILESYSTEM_MODE_CLOSE_ON_EXEC "e"
#  else
#    define N_FILESYSTEM_MODE_CLOSE_ON_EXEC ""
#  endif
#  define N_FILESYSTEM_MODE_SIZE 8U /* the longest fopen mode, the flag and the NUL */

#  ifndef NEXUS_FILESYSTEM_COPY_CHUNK_SIZE
#    define NEXUS_FILESYSTEM_COPY_CHUNK_SIZE (65536u)
#  endif

#  ifdef __MINGW32__

/* ---------------------------------------------------------------------------- */
/* WINDOWS SEMANTICS THE C RUNTIME LACKS                                        */
/* ---------------------------------------------------------------------------- */

/* Summary: the errno a Win32 error stands for, for the operations below that call Win32 directly. */
static int _nexus_filesystem_errno_from_windows(unsigned long code) {
  switch (code) {
  case ERROR_FILE_NOT_FOUND:
  case ERROR_PATH_NOT_FOUND:
  case ERROR_INVALID_NAME:
    return ENOENT;
  case ERROR_ACCESS_DENIED:
  case ERROR_SHARING_VIOLATION:
  case ERROR_LOCK_VIOLATION:
    return EACCES;
  case ERROR_ALREADY_EXISTS:
  case ERROR_FILE_EXISTS:
    return EEXIST;
  case ERROR_NOT_SAME_DEVICE:
    return EXDEV;
  case ERROR_DIR_NOT_EMPTY:
    return ENOTEMPTY;
  default:
    return EIO;
  }
}

/*
Summary: lstat for Windows: a symbolic link or junction is reported as a link (mode S_IFLNK) instead of being followed.
Description: the C runtime's stat follows links, so a recursive walk or delete that classified entries with it would descend into the target of
  a directory link. Any reparse point that is a symbolic link or a mount point (junction) counts as a link, and a dangling one is reported too.
  Other reparse points (cloud placeholders, dedup) are ordinary files and directories to every caller.
*/
int _nexus_filesystem_lstat(const char *path, struct stat *info) {
  unsigned long    attributes;
  WIN32_FIND_DATAA found;
  HANDLE           handle;

  attributes = GetFileAttributesA(path);
  if (attributes == INVALID_FILE_ATTRIBUTES) {
    errno = _nexus_filesystem_errno_from_windows(GetLastError());
    return -1;
  }

  if ((attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
    handle = FindFirstFileA(path, &found);
    if (handle != INVALID_HANDLE_VALUE) {
      (void)FindClose(handle);
      if (found.dwReserved0 == IO_REPARSE_TAG_SYMLINK || found.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT) {
        nexus_memory_bytes_set(info, NEXUS_SIZEOF(*info), 0);
        info->st_mode  = (unsigned short)(0120000 | 0777);
        info->st_nlink = 1;
        info->st_size  = (_off_t)found.nFileSizeLow;

        return 0;
      }
    }
  }

  return stat(path, info);
}

/* Summary: rename that replaces an existing destination, as POSIX rename does; the C runtime's rename fails with EEXIST instead. */
int _nexus_filesystem_rename_replace(const char *old_path, const char *new_path) {
  if (MoveFileExA(old_path, new_path, MOVEFILE_REPLACE_EXISTING) != 0) {
    return 0;
  }

  errno = _nexus_filesystem_errno_from_windows(GetLastError());

  return -1;
}

#  endif /* __MINGW32__ */

/* ---------------------------------------------------------------------------- */
/* PATHS                                                                        */
/* ---------------------------------------------------------------------------- */

boolean nexus_filesystem_path_has_extension(const NexusPath *path) {
  return nexus_filesystem_path_extension_get(path) != NULL;
}

boolean nexus_filesystem_path_is_present(const NexusPath *path) {
  boolean     present = FALSE;
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(path != NULL, "filesystem_path_is_present: NULL path");

  error = nexus_filesystem_path_exists(path, &present, TRUE);

  return error->code == GLOBAL_NEXUS_ERROR_SUCCESS && present ? TRUE : FALSE;
}

const char *nexus_filesystem_path_name_get(const NexusPath *path) {
  const char *last_separator;

  NEXUS_PROGRAM_PRECONDITION(path != NULL, "filesystem_path_name_get: NULL path");

  last_separator = nexus_strings_string_find_last(path->buffer, N_FILESYSTEM_SEPARATOR);

  return last_separator != NULL ? last_separator + 1 : path->buffer;
}

const char *nexus_filesystem_path_extension_get(const NexusPath *path) {
  const char *filename;
  const char *last_dot;

  filename = nexus_filesystem_path_name_get(path);
  last_dot = nexus_strings_string_find_last(filename, ".");

  if (last_dot == NULL || last_dot[1] == '\0')
    return NULL;

  while (filename < last_dot && *filename == '.')
    ++filename;

  return filename < last_dot ? last_dot + 1 : NULL;
}

boolean nexus_filesystem_path_extension_equals(const NexusPath *path, const char *extension) {
  const char *path_extension = nexus_filesystem_path_extension_get(path);

  return path_extension != NULL && nexus_strings_string_equals(path_extension, extension);
}

boolean nexus_filesystem_path_extension_is_any_of(const NexusPath *path, const NexusDataArray *extensions) {
  const char *path_extension;
  uint_large  i;

  NEXUS_PROGRAM_PRECONDITION(extensions != NULL, "extensions must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(extensions->element_size == NEXUS_SIZEOF(const char *), "extensions must contain string pointers");

  path_extension = nexus_filesystem_path_extension_get(path);

  if (path_extension == NULL)
    return FALSE;

  for (i = 0; i < extensions->capacity; i++) {
    const char *const *extension = (const char *const *)nexus_data_array_at_const(extensions, i);

    if (nexus_strings_string_equals(path_extension, *extension))
      return TRUE;
  }

  return FALSE;
}

/* ---------------------------------------------------------------------------- */
/* FILE I/O                                                                     */
/* ---------------------------------------------------------------------------- */

NexusError *nexus_filesystem_file_open(const NexusPath *file_path, NexusFileMode mode, NexusFileHandle **out_file_handle) {
  const char *c_mode;
  FILE       *file;
  NexusError *error;

  char       open_mode[N_FILESYSTEM_MODE_SIZE];
  uint_large mode_length;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_open");

  switch (mode) {
  case NFM_READ:
    c_mode = "r";
    break;
  case NFM_READ_BINARY:
    c_mode = "rb";
    break;
  case NFM_WRITE:
    c_mode = "w";
    break;
  case NFM_WRITE_BINARY:
    c_mode = "wb";
    break;
  case NFM_APPEND:
    c_mode = "a";
    break;
  case NFM_APPEND_BINARY:
    c_mode = "ab";
    break;
  case NFM_READ_PLUS:
    c_mode = "r+";
    break;
  case NFM_READ_BINARY_PLUS:
    c_mode = "rb+";
    break;
  case NFM_WRITE_PLUS:
    c_mode = "w+";
    break;
  case NFM_WRITE_BINARY_PLUS:
    c_mode = "wb+";
    break;
  case NFM_APPEND_PLUS:
    c_mode = "a+";
    break;
  case NFM_APPEND_BINARY_PLUS:
    c_mode = "ab+";
    break;
  default:
    /* An out-of-range enum must never be silently reinterpreted as a valid mode. */
    NEXUS_PROGRAM_PANIC("invalid NexusFileMode: %d", (int)mode);
    c_mode = NULL; /* unreachable -- PRECONDITION_ALWAYS aborts above */
    break;
  }

  mode_length = nexus_strings_string_length_get(c_mode);
  nexus_memory_bytes_copy(c_mode, open_mode, mode_length);
  nexus_memory_bytes_copy(N_FILESYSTEM_MODE_CLOSE_ON_EXEC, open_mode + mode_length, NEXUS_SIZEOF(N_FILESYSTEM_MODE_CLOSE_ON_EXEC));

  file = fopen(file_path->buffer, open_mode);
  if (file == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to open '%s'", file_path->buffer);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  *out_file_handle = (NexusFileHandle *)file;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

#  if NEXUS_PLATFORM_LINUX

NexusError *nexus_filesystem_file_anonymous_create(uint_large initial_size, NexusFileHandle **out_file_handle) {
  int         raw_descriptor;
  FILE       *file;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_anonymous_create");
  NEXUS_PROGRAM_PRECONDITION(initial_size > 0, "nexus_filesystem_file_anonymous_create: initial_size must be > 0");
  NEXUS_PROGRAM_PRECONDITION(out_file_handle != NULL, "nexus_filesystem_file_anonymous_create: out_file_handle must not be NULL");

  if ((off_t)initial_size < 0 || (uint_large)(off_t)initial_size != initial_size) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "anonymous file size %llu exceeds off_t",
                                        (unsigned long long)initial_size);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  raw_descriptor = memfd_create("nexus-anonymous-file", N_FILESYSTEM_MFD_CLOEXEC);
  if (raw_descriptor < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("memfd_create failed");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (ftruncate(raw_descriptor, (off_t)initial_size) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("ftruncate failed sizing an anonymous file to %llu bytes", (unsigned long long)initial_size);
    (void)close(raw_descriptor);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  file = fdopen(raw_descriptor, "r+b");
  if (file == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("fdopen failed for an anonymous file's descriptor");
    (void)close(raw_descriptor);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  *out_file_handle = (NexusFileHandle *)file;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

#  else /* !NEXUS_PLATFORM_LINUX (still NEXUS_PLATFORM_POSIX) */

NexusError *nexus_filesystem_file_anonymous_create(uint_large initial_size, NexusFileHandle **out_file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_anonymous_create");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_anonymous_create");
}

#  endif /* NEXUS_PLATFORM_LINUX */

int32 nexus_filesystem_file_descriptor_get(NexusFileHandle *file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_descriptor_get");
  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "nexus_filesystem_file_descriptor_get: file_handle must not be NULL");

  NEXUS_PROGRAM_CONTEXT_POP();
  return (int32)fileno((FILE *)file_handle);
}

NexusError *nexus_filesystem_file_size_get(NexusFileHandle *file_handle, uint_large *out_size) {
  struct stat status;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_size_get");
  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "file_size_get: file_handle must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_size != NULL, "file_size_get: out_size must not be NULL");

  *out_size = 0;
  if (fstat(fileno((FILE *)file_handle), &status) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to query file size");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (status.st_size < 0 || (off_t)(uint_large)status.st_size != status.st_size) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "file size cannot be represented as uint_large");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  *out_size = (uint_large)status.st_size;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_resize(NexusFileHandle *file_handle, uint_large size) {
  NexusError *error;
  FILE       *file;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_resize");
  NEXUS_PROGRAM_PRECONDITION(file_handle != NULL, "file_resize: file_handle must not be NULL");

  if ((off_t)size < 0 || (uint_large)(off_t)size != size) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "file size %llu exceeds off_t", (unsigned long long)size);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  file = (FILE *)file_handle;
  /* POSIX fflush also discards unread buffered input on a seekable stream,
     keeping stale read-ahead from surviving a shrink. */
  if (fflush(file) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to synchronize file before resizing");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (ftruncate(fileno(file), (off_t)size) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to resize file to %llu bytes", (unsigned long long)size);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_close(NexusFileHandle *file_handle) {
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_close");

  if (file_handle == NULL) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  error = &nexus_program_errors_success;

#  if NEXUS_PLATFORM_LINUX
  /* A process forked while the file was open holds the descriptor, and with it the lock, until it execs: fclose alone would not end the lock.
     Flushed first, so that the next holder of the lock reads everything written. */
  if (fflush((FILE *)file_handle) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to flush a file before closing it");
  }

  (void)flock(fileno((FILE *)file_handle), LOCK_UN);
#  endif

  if (fclose((FILE *)file_handle) != 0 && error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to close file");
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_read(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length, uint_large *out_bytes_read,
                                       boolean *out_reached_eof) {
  size_t      read_count;
  FILE       *file;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read");

  *out_bytes_read  = 0;
  *out_reached_eof = FALSE;

  if (byte_length == 0) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  NEXUS_PROGRAM_PRECONDITION(byte_length <= (uint_large)((size_t)-1), "file_read: byte_length exceeds this platform's size_t range");

  file            = (FILE *)file_handle;
  read_count      = fread(buffer, 1, (size_t)byte_length, file);
  *out_bytes_read = (uint_large)read_count;

  if (ferror(file) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read from file");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (read_count < (size_t)byte_length && feof(file) != 0) {
    *out_reached_eof = TRUE;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_read_at(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length, uint32 start_byte,
                                          uint_large *out_bytes_read) {
  size_t      read_count;
  FILE       *file;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_at");

  file = (FILE *)file_handle;

  if (fseek(file, (long)start_byte, SEEK_SET) != 0) {
    *out_bytes_read = 0;
    error           = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to seek to byte %u", start_byte);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_PRECONDITION(byte_length <= (uint_large)((size_t)-1), "file_read_at: byte_length exceeds this platform's size_t range");

  read_count      = fread(buffer, 1, (size_t)byte_length, file);
  *out_bytes_read = (uint_large)read_count;

  if (ferror(file) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read from file");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_read_line(NexusFileHandle *file_handle, char *buffer, uint_large buffer_max_length, uint_large *out_bytes_read) {
  FILE       *file;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_line");
  NEXUS_PROGRAM_PRECONDITION(buffer_max_length > 0, "file_read_line: buffer_max_length must be > 0");

  file = (FILE *)file_handle;

  if (fgets(buffer, (int)buffer_max_length, file) == NULL) {
    *out_bytes_read = 0;

    if (feof(file) != 0) {
      NEXUS_PROGRAM_CONTEXT_POP();
      return &nexus_program_errors_success;
    }

    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read a line from file");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  *out_bytes_read = nexus_strings_string_length_get(buffer);
  if (*out_bytes_read > 0 && buffer[*out_bytes_read - 1] == '\n') {
    buffer[*out_bytes_read - 1] = '\0';
    (*out_bytes_read)--;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_read_line_allocated(NexusFileHandle *file_handle, char **io_buffer, uint_large *io_buffer_capacity,
                                                      uint_large *out_bytes_read, boolean *out_reached_eof) {
  FILE       *file;
  char       *expanded_buffer;
  uint_large  count;
  uint_large  capacity;
  uint_large  expanded_capacity;
  int         character;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_line_allocated");

  file             = (FILE *)file_handle;
  count            = 0;
  capacity         = *io_buffer_capacity;
  *out_bytes_read  = 0;
  *out_reached_eof = FALSE;

  if (*io_buffer == NULL || capacity == 0) {
    capacity            = 256;
    *io_buffer          = (char *)nexus_memory_allocate(capacity);
    *io_buffer_capacity = capacity;
  }

  for (;;) {
    character = fgetc(file);

    if (character == EOF) {
      if (ferror(file) != 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read a line from file");
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }
      *out_reached_eof = TRUE;
      break;
    }

    if (character == '\n') {
      break;
    }

    if (character == '\r') {
      int next_character;

      next_character = fgetc(file);
      if (next_character == EOF) {
        if (ferror(file) != 0) {
          error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read a line from file");
          NEXUS_PROGRAM_CONTEXT_POP();
          return error;
        }
        *out_reached_eof = TRUE;
      } else if (next_character != '\n') {
        if (ungetc(next_character, file) == EOF) {
          error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to push back a character while reading a line");
          NEXUS_PROGRAM_CONTEXT_POP();
          return error;
        }
      }
      break;
    }

    NEXUS_PROGRAM_PRECONDITION_ALWAYS(count < UINT_LARGE_MAX_VAL - 1, "file_read_line_allocated: line exceeds the maximum representable length");

    if (count + 1 >= capacity) {
      expanded_capacity = (capacity > UINT_LARGE_MAX_VAL / 2) ? (count + 2) : (capacity * 2);

      NEXUS_PROGRAM_PRECONDITION_ALWAYS(expanded_capacity > count + 1, "file_read_line_allocated: capacity growth overflowed");

      expanded_buffer     = (char *)nexus_memory_reallocate(*io_buffer, expanded_capacity);
      *io_buffer          = expanded_buffer;
      *io_buffer_capacity = expanded_capacity;
      capacity            = expanded_capacity;
    }

    (*io_buffer)[count++] = (char)character;
  }

  if (count > 0 && (*io_buffer)[count - 1] == '\r') {
    count--;
  }

  (*io_buffer)[count] = '\0';
  *out_bytes_read     = count;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_write(NexusFileHandle *file_handle, const byte *bytes, uint_large length, uint_large *out_bytes_written) {
  size_t      written_count;
  FILE       *file;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_write");
  NEXUS_PROGRAM_PRECONDITION(length <= (uint_large)((size_t)-1), "file_write: length exceeds this platform's size_t range");

  file               = (FILE *)file_handle;
  written_count      = fwrite(bytes, 1, (size_t)length, file);
  *out_bytes_written = (uint_large)written_count;

  if (written_count != (size_t)length && ferror(file) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write to file");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_flush(NexusFileHandle *file_handle) {
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_flush");

  if (file_handle == NULL) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  if (fflush((FILE *)file_handle) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to flush file");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_file_copy(const NexusPath *source_path, const NexusPath *destination_path) {
  NexusFileHandle *source_handle;
  NexusFileHandle *destination_handle;
  FILE            *source_file;
  byte             chunk[NEXUS_FILESYSTEM_COPY_CHUNK_SIZE];
  NexusError      *error;
  NexusError      *flush_error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_copy");
  NEXUS_PROGRAM_PRECONDITION(!nexus_strings_string_equals(source_path->buffer, destination_path->buffer),
                             "file_copy: source_path and destination_path must differ");

  error = nexus_filesystem_file_ensure_parent_directory(destination_path);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  error = nexus_filesystem_file_open(source_path, NFM_READ_BINARY, &source_handle);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  error = nexus_filesystem_file_open(destination_path, NFM_WRITE_BINARY, &destination_handle);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(source_handle);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  source_file = (FILE *)source_handle;

  for (;;) {
    size_t     read_count;
    uint_large written_count;

    read_count = fread(chunk, 1, (size_t)NEXUS_FILESYSTEM_COPY_CHUNK_SIZE, source_file);

    if (read_count > 0) {
      error = nexus_filesystem_file_write(destination_handle, chunk, (uint_large)read_count, &written_count);
      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || written_count != (uint_large)read_count) {
        break;
      }
    }

    if (read_count < (size_t)NEXUS_FILESYSTEM_COPY_CHUNK_SIZE) {
      if (ferror(source_file) != 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read '%s' while copying", source_path->buffer);
      }
      break;
    }
  }

  flush_error = nexus_filesystem_file_flush(destination_handle);
  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = flush_error;
  }

  (void)nexus_filesystem_file_close(destination_handle);
  (void)nexus_filesystem_file_close(source_handle);

  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

NexusError *nexus_filesystem_file_ensure_parent_directory(const NexusPath *file_path) {
  NexusPath parent_path;

  parent_path = nexus_filesystem_path_parent(file_path);

  if (nexus_strings_string_equals(parent_path.buffer, file_path->buffer)) {
    /* No separator in file_path at all -- nothing to create. */
    return &nexus_program_errors_success;
  }

  return nexus_filesystem_directory_create_parents(&parent_path);
}

/* ---------------------------------------------------------------------------- */
/* DIRECTORIES                                                                  */
/* ---------------------------------------------------------------------------- */

NexusError *nexus_filesystem_directory_create_parents(const NexusPath *directory_path) {
  NexusPath   parent_path;
  NexusError *error;

  parent_path = nexus_filesystem_path_parent(directory_path);

  if (!nexus_strings_string_equals(parent_path.buffer, directory_path->buffer)) {
    error = nexus_filesystem_directory_create_parents(&parent_path);
    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return error;
    }
  }

  return nexus_filesystem_directory_create(directory_path);
}

/* Summary: nexus_filesystem_path_join for a name the file system gave, which may not fit. */
static NexusError *n_filesystem_path_extend(NexusPath *base, const char *addition) {
  if (base->path_length + nexus_strings_string_length_get(addition) + 1U >= NEXUS_FILESYSTEM_MAX_PATH_LENGTH) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG, "the path is too long: %.64s.../%.64s", base->buffer, addition);
  }

  nexus_filesystem_path_join(base, addition);

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_bytes_read_private(const NexusPath *path, byte *out_bytes, uint_large size) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_bytes != NULL && size > 0U && size <= NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM,
                             "nexus_filesystem_bytes_read_private: invalid arguments");

#  if NEXUS_PLATFORM_POSIX
  {
    NexusFileHandle *file = NULL;
    NexusError      *error;
    NexusError      *close_error;
    struct stat      info;
    byte             buffer[NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM + 1U]; /* one more shows a file that grew */
    uint_large       length      = 0U;
    boolean          reached_eof = FALSE;

    error = nexus_filesystem_file_open(path, NFM_READ_BINARY, &file);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return error;
    }

    if (fstat(nexus_filesystem_file_descriptor_get(file), &info) != 0) {
      /* Without the file's state nothing about it can be judged. */
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to inspect '%s'", path->buffer);
    } else if (!S_ISREG(info.st_mode) || info.st_uid != geteuid() || (info.st_mode & (S_IRWXG | S_IRWXO)) != 0 || (uint_large)info.st_size != size) {
      /* Not a regular file of the caller's own, open to others, or of another size. */
      error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_PRIVATE_FILE,
                                          "'%s' must be an owned private regular file of exactly %u bytes (chmod 600)", path->buffer, (uint32)size);
    } else {
      /* It is private and of the right size: read it, watching for a change meanwhile. */
      error = nexus_filesystem_file_read(file, buffer, size + 1U, &length, &reached_eof);

      if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && (length != size || !reached_eof)) {
        error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_CHANGED,
                                            "'%s' must be an owned private regular file of exactly %u bytes (chmod 600)", path->buffer, (uint32)size);
      }
    }

    close_error = nexus_filesystem_file_close(file);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = close_error;
    }

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      nexus_memory_bytes_copy_untraced(buffer, out_bytes, size);
    }

    nexus_memory_bytes_clear_secure(buffer, size + 1U);

    return error;
  }
#  else
  {
    NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_bytes_read_private");
    NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_bytes_read_private");
  }
#  endif
}

NexusError *nexus_filesystem_bytes_write_private(const NexusPath *path, const byte *bytes, uint_large size) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && bytes != NULL && size > 0U && size <= NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM,
                             "nexus_filesystem_bytes_write_private: invalid arguments");

#  if NEXUS_PLATFORM_POSIX
  {
    NexusPath   temporary;
    NexusError *error;
    uint_large  written = 0U;
    int64       taken;
    int         file;

    error = n_filesystem_temporary_path_get(path, &temporary);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return error;
    }

    error = nexus_filesystem_file_ensure_parent_directory(path);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      return error;
    }

    /* What is at the name is removed and the file made anew, so that no link or wider permission of an old one is used. */
    if (unlink(temporary.buffer) != 0 && errno != ENOENT) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
    }

    file = open(temporary.buffer, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, S_IRUSR | S_IWUSR);

    if (file < 0) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
    }

    /* The umask may have taken the owner's bits too. */
    if (fchmod(file, S_IRUSR | S_IWUSR) != 0) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
    }

    for (;;) {
      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || written == size) {
        break;
      }

      taken = (int64)write(file, bytes + written, (size_t)(size - written));

      if (taken >= 0) {
        written += (uint_large)taken;
      } else if (errno != EINTR) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
      }
    }

    if (close(file) != 0 && error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
    }

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && rename(temporary.buffer, path->buffer) != 0) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to write the private file '%s'", path->buffer);
    }

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      (void)unlink(temporary.buffer);
    }

    return error;
  }
#  else
  {
    NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_bytes_write_private");
    NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_bytes_write_private");
  }
#  endif
}

NexusError *nexus_filesystem_symlink_create(const NexusPath *target, const NexusPath *link_path) {
  NEXUS_PROGRAM_PRECONDITION(target != NULL && link_path != NULL, "nexus_filesystem_symlink_create: NULL arguments");

#  if NEXUS_PLATFORM_POSIX
  if (symlink(target->buffer, link_path->buffer) != 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to link '%s' to '%s'", link_path->buffer, target->buffer);
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#  else
  {
    NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_symlink_create");
    NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_symlink_create");
  }
#  endif
}

/* Classify entries through lstat so a symlink remains a leaf instead of becoming a recursion
   point. Propagate classification failures rather than guessing an entry type. */
NexusError *nexus_filesystem_directory_delete(const NexusPath *directory_path, boolean recursive) {
  DIR           *directory;
  struct dirent *entry;
  NexusPath      current_path;
  NexusPathType  entry_type;
  NexusError    *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_delete");

  if (!recursive) {
    if (rmdir(directory_path->buffer) == 0 || errno == ENOENT) {
      NEXUS_PROGRAM_CONTEXT_POP();
      return &nexus_program_errors_success;
    }

    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to delete directory '%s'", directory_path->buffer);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  directory = opendir(directory_path->buffer);
  if (directory != NULL) {
    for (;;) {
      entry = readdir(directory);
      if (entry == NULL) {
        break;
      }

      if (entry->d_name[0] == '.' && (entry->d_name[1] == '\0' || (entry->d_name[1] == '.' && entry->d_name[2] == '\0'))) {
        continue;
      }

      current_path = *directory_path;
      error        = n_filesystem_path_extend(&current_path, entry->d_name);

      if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
        error = nexus_filesystem_path_type_get(&current_path, &entry_type);
      }

      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        (void)closedir(directory);
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }

      error = (entry_type == NPT_DIRECTORY) ? nexus_filesystem_directory_delete(&current_path, TRUE) : nexus_filesystem_file_delete(&current_path);
      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        (void)closedir(directory);
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }
    }

    (void)closedir(directory);
  } else if (errno != ENOENT) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to open directory '%s'", directory_path->buffer);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (rmdir(directory_path->buffer) == 0 || errno == ENOENT) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to delete directory '%s'", directory_path->buffer);
  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

NexusError *nexus_filesystem_directory_visit(const NexusPath *directory_path, NexusFilesystemVisitCallback *callback, void *user_data) {
  DIR           *directory;
  struct dirent *entry;
  NexusPath      entry_path;
  NexusError    *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_visit");

  directory = opendir(directory_path->buffer);
  if (directory == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to open directory '%s'", directory_path->buffer);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  error = &nexus_program_errors_success;

  for (;;) {
    errno = 0;
    entry = readdir(directory);
    if (entry == NULL) {
      if (errno != 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read directory '%s'", directory_path->buffer);
      }
      break;
    }

    if (entry->d_name[0] == '.' && (entry->d_name[1] == '\0' || (entry->d_name[1] == '.' && entry->d_name[2] == '\0'))) {
      continue;
    }

    entry_path = *directory_path;
    error      = n_filesystem_path_extend(&entry_path, entry->d_name);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = callback(&entry_path, user_data);
    }

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      break;
    }
  }

  if (closedir(directory) != 0 && error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to close directory '%s'", directory_path->buffer);
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

/* Stop on the first callback failure, propagate directory errors, and use lstat-based entry
   classification so a symlink is never followed as a recursion point. */
NexusError *nexus_filesystem_directory_walk(const NexusPath *directory_path, boolean recursive, NexusFilesystemWalkCallback *callback,
                                            void *user_data) {
  DIR           *directory;
  struct dirent *entry;
  NexusPath      entry_path;
  NexusPathType  entry_type;
  NexusError    *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_walk");

  directory = opendir(directory_path->buffer);
  if (directory == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to open directory '%s'", directory_path->buffer);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  error = &nexus_program_errors_success;

  for (;;) {
    errno = 0;
    entry = readdir(directory);
    if (entry == NULL) {
      if (errno != 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read directory '%s'", directory_path->buffer);
      }
      break;
    }

    if (entry->d_name[0] == '.' && (entry->d_name[1] == '\0' || (entry->d_name[1] == '.' && entry->d_name[2] == '\0'))) {
      continue;
    }

    entry_path = *directory_path;
    error      = n_filesystem_path_extend(&entry_path, entry->d_name);

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      break;
    }

    error = nexus_filesystem_path_type_get(&entry_path, &entry_type);
    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      break;
    }

    error = callback(&entry_path, entry_type, user_data);
    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      break;
    }

    if (recursive && entry_type == NPT_DIRECTORY) {
      error = nexus_filesystem_directory_walk(&entry_path, TRUE, callback, user_data);
      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        break;
      }
    }
  }

  if (closedir(directory) != 0 && error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to close directory '%s'", directory_path->buffer);
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

typedef enum NFilesystemCollectMode {
  N_FILESYSTEM_COLLECT_MODE_COUNT,
  N_FILESYSTEM_COLLECT_MODE_WRITE
} NFilesystemCollectMode;

typedef struct NFilesystemCollector {
  NexusFilesystemFilterCallback *filter;
  const void                    *filter_user_data;
  NexusPathList                 *path_list;
  NFilesystemCollectMode         mode;
  uint64                         write_index;
} NFilesystemCollector;

static NexusError *_nexus_filesystem_collector_callback(const NexusPath *entry_path, NexusPathType entry_type, void *user_data) {
  NFilesystemCollector *collector = (NFilesystemCollector *)user_data;

  NEXUS_PROGRAM_CONTEXT_PUSH("_nexus_filesystem_collector_callback");

  if (collector->filter != NULL && !collector->filter(entry_path, entry_type, collector->filter_user_data)) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  switch (collector->mode) {
  case N_FILESYSTEM_COLLECT_MODE_COUNT:
    collector->path_list->count++;
    break;

  case N_FILESYSTEM_COLLECT_MODE_WRITE:
    NEXUS_PROGRAM_PRECONDITION_ALWAYS(collector->write_index < collector->path_list->count,
                                      "directory_collect: destination path list is smaller than the match count");
    collector->path_list->paths[collector->write_index] = *entry_path;
    collector->write_index++;
    break;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_filesystem_directory_collect(const NexusPath *directory_path, boolean recursive, NexusFilesystemFilterCallback *filter,
                                               const void *filter_user_data, NexusPathList *out_path_list) {
  NFilesystemCollector collector;

  collector.filter           = filter;
  collector.filter_user_data = filter_user_data;
  collector.path_list        = out_path_list;
  collector.write_index      = 0;

  if (out_path_list->paths == NULL) {
    out_path_list->count = 0;
    collector.mode       = N_FILESYSTEM_COLLECT_MODE_COUNT;
    return nexus_filesystem_directory_walk(directory_path, recursive, _nexus_filesystem_collector_callback, &collector);
  }

  collector.mode = N_FILESYSTEM_COLLECT_MODE_WRITE;
  return nexus_filesystem_directory_walk(directory_path, recursive, _nexus_filesystem_collector_callback, &collector);
}

NexusError *nexus_filesystem_directory_collect_allocated(const NexusPath *directory_path, boolean recursive, NexusFilesystemFilterCallback *filter,
                                                         const void *filter_user_data, NexusPathList *out_path_list) {
  NexusError *error;

  out_path_list->paths = NULL;
  out_path_list->count = 0;

  error = nexus_filesystem_directory_collect(directory_path, recursive, filter, filter_user_data, out_path_list);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || out_path_list->count == 0) {
    return error;
  }

  out_path_list->paths = (NexusPath *)nexus_memory_allocate(out_path_list->count * NEXUS_SIZEOF(NexusPath));

  return nexus_filesystem_directory_collect(directory_path, recursive, filter, filter_user_data, out_path_list);
}

#  if !defined(NEXUS_FILESYSTEM_USE_BUILTIN_REGEX)
static boolean _nexus_filesystem_regex_filter_callback(const NexusPath *entry_path, NEXUS_MAYBE_UNUSED NexusPathType entry_type,
                                                       const void *user_data) {
  const regex_t *compiled_pattern = (const regex_t *)user_data;
  return regexec(compiled_pattern, entry_path->buffer, 0, NULL, 0) == 0;
}

NexusError *nexus_filesystem_directory_collect_matching_allocated(const NexusPath *directory_path, boolean recursive, const char *regex_pattern,
                                                                  NexusPathList *out_path_list) {
  regex_t     compiled_pattern;
  NexusError *error;
  int         compile_result;
  char        error_message[256];

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_collect_matching_allocated");

  compile_result = regcomp(&compiled_pattern, regex_pattern, REG_EXTENDED | REG_NOSUB);
  if (compile_result != 0) {
    (void)regerror(compile_result, &compiled_pattern, error_message, NEXUS_SIZEOF(error_message));
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_REGEX_PATTERN_INVALID, "invalid regex pattern '%s': %s", regex_pattern,
                                        error_message);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  error = nexus_filesystem_directory_collect_allocated(directory_path, recursive, _nexus_filesystem_regex_filter_callback, &compiled_pattern,
                                                       out_path_list);

  regfree(&compiled_pattern);

  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

#  else /* NEXUS_FILESYSTEM_USE_BUILTIN_REGEX */

/*
A matcher for POSIX extended regular expressions: literals, `.`, bracket expressions (ranges, negation, [:class:]), `^` and `$`, grouping,
alternation `|`, and the repetitions `*` `+` `?` `{m}` `{m,}` `{m,n}`. A pattern matches a path when it matches anywhere in it, as regexec does.
It runs as a Thompson automaton: time is linear in the length of the path times the size of the program, however the pattern is written.
Not provided: back-references, collating elements and equivalence classes, and anything locale-dependent (classes are ASCII).
*/

#    define N_RX_MAX_NODES        1024U
#    define N_RX_MAX_INSTRUCTIONS 4096U
#    define N_RX_MAX_SETS         64U
#    define N_RX_MAX_REPEAT       255U
#    define N_RX_INFINITE         0xFFFFU

typedef enum NexusRegexNodeKind {
  N_RX_N_EMPTY,
  N_RX_N_CHAR,
  N_RX_N_ANY,
  N_RX_N_SET,
  N_RX_N_BOL,
  N_RX_N_EOL,
  N_RX_N_CAT,
  N_RX_N_ALT,
  N_RX_N_REPEAT
} NexusRegexNodeKind;

typedef struct NexusRegexNode {
  byte   kind;
  byte   ch;  /* N_RX_N_CHAR */
  uint16 a;   /* N_RX_N_SET: the set; CAT/ALT: left; REPEAT: the operand */
  uint16 b;   /* CAT/ALT: right */
  uint16 min; /* REPEAT */
  uint16 max; /* REPEAT, N_RX_INFINITE for none */
} NexusRegexNode;

typedef enum NexusRegexOp {
  N_RX_OP_CHAR,
  N_RX_OP_ANY,
  N_RX_OP_SET,
  N_RX_OP_SPLIT,
  N_RX_OP_JUMP,
  N_RX_OP_BOL,
  N_RX_OP_EOL,
  N_RX_OP_MATCH
} NexusRegexOp;

typedef struct NexusRegexInstruction {
  byte   op;
  byte   ch;
  uint16 x; /* SET: the set; SPLIT/JUMP: a target */
  uint16 y; /* SPLIT: the other target */
} NexusRegexInstruction;

typedef struct NexusRegex {
  const char           *pattern;
  uint_large            position;
  const char           *failure;
  uint32                node_count;
  NexusRegexNode        nodes[N_RX_MAX_NODES];
  uint32                set_count;
  byte                  sets[N_RX_MAX_SETS][32];
  uint32                length;
  NexusRegexInstruction program[N_RX_MAX_INSTRUCTIONS];
  /* Scratch of the matcher: two thread lists and the generation each program counter was last added in. */
  uint16 current[N_RX_MAX_INSTRUCTIONS];
  uint16 next[N_RX_MAX_INSTRUCTIONS];
  uint32 added[N_RX_MAX_INSTRUCTIONS];
  uint32 generation;
  uint16 stack[(2U * N_RX_MAX_INSTRUCTIONS) + 2U]; /* a program counter is processed once but may be pushed by several predecessors */
} NexusRegex;

static uint16 _nexus_regex_node_make(NexusRegex *regex, byte kind) {
  NexusRegexNode *node;

  if (regex->failure != NULL) {
    return 0;
  }

  if (regex->node_count >= N_RX_MAX_NODES) {
    regex->failure = "the pattern is too long";

    return 0;
  }

  node       = &regex->nodes[regex->node_count];
  node->kind = kind;
  node->ch   = 0;
  node->a    = 0;
  node->b    = 0;
  node->min  = 0;
  node->max  = 0;

  return (uint16)regex->node_count++;
}

static boolean _nexus_regex_class_has(const char *name, uint_large length, uint32 ch) {
  boolean upper;
  boolean lower;
  boolean digit;

  upper = ch >= 'A' && ch <= 'Z';
  lower = ch >= 'a' && ch <= 'z';
  digit = ch >= '0' && ch <= '9';

  if (length == 5 && nexus_strings_string_starts_with(name, "alpha")) {
    return upper || lower;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "digit")) {
    return digit;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "alnum")) {
    return upper || lower || digit;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "upper")) {
    return upper;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "lower")) {
    return lower;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "space")) {
    return ch == ' ' || (ch >= 9 && ch <= 13);
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "blank")) {
    return ch == ' ' || ch == '\t';
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "punct")) {
    return ch > 32 && ch < 127 && !(upper || lower || digit);
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "print")) {
    return ch >= 32 && ch < 127;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "graph")) {
    return ch > 32 && ch < 127;
  }
  if (length == 5 && nexus_strings_string_starts_with(name, "cntrl")) {
    return ch < 32 || ch == 127;
  }
  if (length == 6 && nexus_strings_string_starts_with(name, "xdigit")) {
    return digit || (ch >= 'A' && ch <= 'F') || (ch >= 'a' && ch <= 'f');
  }

  return FALSE;
}

/* Summary: parses a bracket expression, the pattern position being just after `[`, into a new set; returns its node. */
static uint16 _nexus_regex_bracket_parse(NexusRegex *regex) {
  byte      *set;
  boolean    negate;
  boolean    first;
  uint32     ch;
  uint32     end;
  uint_large i;
  uint16     node;

  if (regex->set_count >= N_RX_MAX_SETS) {
    regex->failure = "too many bracket expressions";

    return 0;
  }

  set = regex->sets[regex->set_count];
  for (i = 0; i < 32; i++) {
    set[i] = 0;
  }

  negate = FALSE;
  first  = TRUE;
  if (regex->pattern[regex->position] == '^') {
    negate = TRUE;
    regex->position++;
  }

  for (;;) {
    ch = (byte)regex->pattern[regex->position];

    if (ch == '\0') {
      regex->failure = "a bracket expression is not closed";

      return 0;
    }

    if (ch == ']' && !first) {
      regex->position++;
      break;
    }

    first = FALSE;

    if (ch == '[' && regex->pattern[regex->position + 1] == ':') {
      const char *name;
      uint_large  length;
      boolean     found;

      name   = regex->pattern + regex->position + 2;
      length = 0;
      while (name[length] != '\0' && !(name[length] == ':' && name[length + 1] == ']')) {
        length++;
      }

      if (name[length] == '\0') {
        regex->failure = "a character class is not closed";

        return 0;
      }

      found = FALSE;
      for (end = 0; end < 256; end++) {
        if (_nexus_regex_class_has(name, length, end)) {
          set[end >> 3] = (byte)(set[end >> 3] | (1U << (end & 7U)));
          found         = TRUE;
        }
      }

      if (!found) {
        regex->failure = "unknown character class";

        return 0;
      }

      regex->position += length + 4;
      continue;
    }

    regex->position++;
    end = ch;

    if (regex->pattern[regex->position] == '-' && regex->pattern[regex->position + 1] != ']' && regex->pattern[regex->position + 1] != '\0') {
      end = (byte)regex->pattern[regex->position + 1];
      regex->position += 2;

      if (end < ch) {
        regex->failure = "a range of a bracket expression is reversed";

        return 0;
      }
    }

    for (; ch <= end; ch++) {
      set[ch >> 3] = (byte)(set[ch >> 3] | (1U << (ch & 7U)));
    }
  }

  if (negate) {
    for (i = 0; i < 32; i++) {
      set[i] = (byte)~set[i];
    }
  }

  node = _nexus_regex_node_make(regex, N_RX_N_SET);
  if (regex->failure == NULL) {
    regex->nodes[node].a = (uint16)regex->set_count++;
  }

  return node;
}

static uint16 _nexus_regex_alternation_parse(NexusRegex *regex, uint32 depth);

/* Summary: one atom of the pattern with its repetitions. */
static uint16 _nexus_regex_repeat_parse(NexusRegex *regex, uint32 depth) {
  uint16 atom;
  uint32 ch;

  ch = (byte)regex->pattern[regex->position];
  regex->position++;

  if (ch == '(') {
    if (depth >= 64) {
      regex->failure = "groups are nested too deeply";

      return 0;
    }

    atom = _nexus_regex_alternation_parse(regex, depth + 1);

    if (regex->failure == NULL && regex->pattern[regex->position] != ')') {
      regex->failure = "a group is not closed";

      return 0;
    }

    regex->position++;
  } else if (ch == '[') {
    atom = _nexus_regex_bracket_parse(regex);
  } else if (ch == '.') {
    atom = _nexus_regex_node_make(regex, N_RX_N_ANY);
  } else if (ch == '^') {
    atom = _nexus_regex_node_make(regex, N_RX_N_BOL);
  } else if (ch == '$') {
    atom = _nexus_regex_node_make(regex, N_RX_N_EOL);
  } else if (ch == '*' || ch == '+' || ch == '?' || ch == '{') {
    regex->failure = "a repetition has nothing to repeat";

    return 0;
  } else {
    if (ch == '\\') {
      ch = (byte)regex->pattern[regex->position];

      if (ch == '\0') {
        regex->failure = "the pattern ends with a backslash";

        return 0;
      }

      regex->position++;
    }

    atom = _nexus_regex_node_make(regex, N_RX_N_CHAR);
    if (regex->failure == NULL) {
      regex->nodes[atom].ch = (byte)ch;
    }
  }

  while (regex->failure == NULL) {
    uint32 min;
    uint32 max;
    uint32 count;
    uint16 node;

    ch = (byte)regex->pattern[regex->position];

    if (ch == '*') {
      min = 0;
      max = N_RX_INFINITE;
      regex->position++;
    } else if (ch == '+') {
      min = 1;
      max = N_RX_INFINITE;
      regex->position++;
    } else if (ch == '?') {
      min = 0;
      max = 1;
      regex->position++;
    } else if (ch == '{') {
      uint32 digits;

      regex->position++;
      min    = 0;
      digits = 0;
      while (regex->pattern[regex->position] >= '0' && regex->pattern[regex->position] <= '9') {
        min = (min * 10U) + (uint32)(regex->pattern[regex->position] - '0');
        digits++;
        regex->position++;
        if (min > N_RX_MAX_REPEAT) {
          regex->failure = "a repetition count is too large";

          return 0;
        }
      }

      if (digits == 0) {
        regex->failure = "a repetition count is missing";

        return 0;
      }

      max = min;
      if (regex->pattern[regex->position] == ',') {
        regex->position++;
        max    = N_RX_INFINITE;
        digits = 0;
        count  = 0;
        while (regex->pattern[regex->position] >= '0' && regex->pattern[regex->position] <= '9') {
          count = (count * 10U) + (uint32)(regex->pattern[regex->position] - '0');
          digits++;
          regex->position++;
          if (count > N_RX_MAX_REPEAT) {
            regex->failure = "a repetition count is too large";

            return 0;
          }
        }

        if (digits > 0) {
          max = count;
        }
      }

      if (regex->pattern[regex->position] != '}') {
        regex->failure = "a repetition is not closed";

        return 0;
      }

      regex->position++;

      if (max != N_RX_INFINITE && max < min) {
        regex->failure = "a repetition range is reversed";

        return 0;
      }
    } else {
      break;
    }

    node = _nexus_regex_node_make(regex, N_RX_N_REPEAT);
    if (regex->failure != NULL) {
      return 0;
    }

    regex->nodes[node].a   = atom;
    regex->nodes[node].min = (uint16)min;
    regex->nodes[node].max = (uint16)max;
    atom                   = node;
  }

  return atom;
}

static uint16 _nexus_regex_concatenation_parse(NexusRegex *regex, uint32 depth) {
  uint16 left;
  uint16 right;
  uint16 node;
  uint32 ch;

  left = _nexus_regex_node_make(regex, N_RX_N_EMPTY);

  for (;;) {
    ch = (byte)regex->pattern[regex->position];
    if (regex->failure != NULL || ch == '\0' || ch == '|' || ch == ')') {
      break;
    }

    right = _nexus_regex_repeat_parse(regex, depth);
    node  = _nexus_regex_node_make(regex, N_RX_N_CAT);
    if (regex->failure != NULL) {
      break;
    }

    regex->nodes[node].a = left;
    regex->nodes[node].b = right;
    left                 = node;
  }

  return left;
}

static uint16 _nexus_regex_alternation_parse(NexusRegex *regex, uint32 depth) {
  uint16 left;
  uint16 right;
  uint16 node;

  left = _nexus_regex_concatenation_parse(regex, depth);

  while (regex->failure == NULL && regex->pattern[regex->position] == '|') {
    regex->position++;
    right = _nexus_regex_concatenation_parse(regex, depth);
    node  = _nexus_regex_node_make(regex, N_RX_N_ALT);
    if (regex->failure != NULL) {
      break;
    }

    regex->nodes[node].a = left;
    regex->nodes[node].b = right;
    left                 = node;
  }

  return left;
}

static uint32 _nexus_regex_emit(NexusRegex *regex, byte operation, byte ch, uint16 x, uint16 y) {
  NexusRegexInstruction *instruction;

  if (regex->failure != NULL) {
    return 0;
  }

  if (regex->length >= N_RX_MAX_INSTRUCTIONS) {
    regex->failure = "the pattern is too complex";

    return 0;
  }

  instruction     = &regex->program[regex->length];
  instruction->op = operation;
  instruction->ch = ch;
  instruction->x  = x;
  instruction->y  = y;

  return regex->length++;
}

/* Summary: compiles a node into instructions that fall through to the instruction after them. */
static void _nexus_regex_compile(NexusRegex *regex, uint16 index, uint32 depth) {
  const NexusRegexNode *node;
  uint32                split;
  uint32                jump;
  uint32                start;
  uint32                count;
  uint32                ends[N_RX_MAX_REPEAT];

  if (regex->failure != NULL) {
    return;
  }

  if (depth > 256) {
    regex->failure = "the pattern is nested too deeply";

    return;
  }

  node = &regex->nodes[index];

  switch (node->kind) {
  case N_RX_N_EMPTY:
    break;
  case N_RX_N_CHAR:
    (void)_nexus_regex_emit(regex, N_RX_OP_CHAR, node->ch, 0, 0);
    break;
  case N_RX_N_ANY:
    (void)_nexus_regex_emit(regex, N_RX_OP_ANY, 0, 0, 0);
    break;
  case N_RX_N_SET:
    (void)_nexus_regex_emit(regex, N_RX_OP_SET, 0, node->a, 0);
    break;
  case N_RX_N_BOL:
    (void)_nexus_regex_emit(regex, N_RX_OP_BOL, 0, 0, 0);
    break;
  case N_RX_N_EOL:
    (void)_nexus_regex_emit(regex, N_RX_OP_EOL, 0, 0, 0);
    break;
  case N_RX_N_CAT:
    _nexus_regex_compile(regex, node->a, depth + 1);
    _nexus_regex_compile(regex, node->b, depth + 1);
    break;
  case N_RX_N_ALT:
    split = _nexus_regex_emit(regex, N_RX_OP_SPLIT, 0, 0, 0);
    _nexus_regex_compile(regex, node->a, depth + 1);
    jump = _nexus_regex_emit(regex, N_RX_OP_JUMP, 0, 0, 0);
    if (regex->failure == NULL) {
      regex->program[split].x = (uint16)(split + 1U);
      regex->program[split].y = (uint16)regex->length;
    }
    _nexus_regex_compile(regex, node->b, depth + 1);
    if (regex->failure == NULL) {
      regex->program[jump].x = (uint16)regex->length;
    }
    break;
  case N_RX_N_REPEAT:
    /* The operand is written `min` times, then either looped (no maximum) or made optional `max - min` times, each skipping to the end. */
    for (count = 0; count < N_RX_MAX_REPEAT; count++) {
      ends[count] = 0;
    }

    for (count = 0; count < node->min; count++) {
      _nexus_regex_compile(regex, node->a, depth + 1);
    }

    if (node->max == N_RX_INFINITE) {
      start = regex->length;
      split = _nexus_regex_emit(regex, N_RX_OP_SPLIT, 0, 0, 0);
      _nexus_regex_compile(regex, node->a, depth + 1);
      jump = _nexus_regex_emit(regex, N_RX_OP_JUMP, 0, (uint16)start, 0);
      if (regex->failure == NULL) {
        regex->program[split].x = (uint16)(split + 1U);
        regex->program[split].y = (uint16)regex->length;
      }
      (void)jump;
    } else {
      for (count = 0; count < (uint32)(node->max - node->min); count++) {
        ends[count] = _nexus_regex_emit(regex, N_RX_OP_SPLIT, 0, 0, 0);
        _nexus_regex_compile(regex, node->a, depth + 1);
        if (regex->failure == NULL) {
          regex->program[ends[count]].x = (uint16)(ends[count] + 1U);
        }
      }

      for (count = 0; regex->failure == NULL && count < (uint32)(node->max - node->min); count++) {
        regex->program[ends[count]].y = (uint16)regex->length;
      }
    }
    break;
  default:
    regex->failure = "internal error: unknown node";
    break;
  }
}

/* Summary: compiles pattern; NULL on success, otherwise what is wrong with it. */
static const char *_nexus_regex_create(NexusRegex *regex, const char *pattern) {
  uint16 root;

  regex->pattern    = pattern;
  regex->position   = 0;
  regex->failure    = NULL;
  regex->node_count = 0;
  regex->set_count  = 0;
  regex->length     = 0;
  regex->generation = 0;

  root = _nexus_regex_alternation_parse(regex, 0);

  if (regex->failure == NULL && regex->pattern[regex->position] != '\0') {
    regex->failure = "a closing parenthesis has no opening one";
  }

  _nexus_regex_compile(regex, root, 0);
  (void)_nexus_regex_emit(regex, N_RX_OP_MATCH, 0, 0, 0);

  return regex->failure;
}

/*
Summary: adds the thread at program counter start, and everything it reaches without consuming a byte, to a list; TRUE when that reaches MATCH.
Description: BOL and EOL are assertions about the position, so they are decided here, where the position is known.
*/
static boolean _nexus_regex_thread_add(NexusRegex *regex, uint16 *list, uint32 *list_length, uint32 start, uint_large position, uint_large size) {
  uint32  top;
  uint32  pc;
  boolean matched;

  matched             = FALSE;
  top                 = 0;
  regex->stack[top++] = (uint16)start;

  while (top > 0) {
    const NexusRegexInstruction *instruction;

    pc = regex->stack[--top];

    if (regex->added[pc] == regex->generation) {
      continue;
    }

    regex->added[pc] = regex->generation;
    instruction      = &regex->program[pc];

    switch (instruction->op) {
    case N_RX_OP_JUMP:
      regex->stack[top++] = instruction->x;
      break;
    case N_RX_OP_SPLIT:
      /* Pushed in reverse so the first branch is explored first; the order does not matter for a yes/no answer. */
      regex->stack[top++] = instruction->y;
      regex->stack[top++] = instruction->x;
      break;
    case N_RX_OP_BOL:
      if (position == 0) {
        regex->stack[top++] = (uint16)(pc + 1U);
      }
      break;
    case N_RX_OP_EOL:
      if (position == size) {
        regex->stack[top++] = (uint16)(pc + 1U);
      }
      break;
    case N_RX_OP_MATCH:
      matched = TRUE;
      break;
    default:
      list[(*list_length)++] = (uint16)pc;
      break;
    }
  }

  return matched;
}

/* Summary: whether the pattern matches anywhere in text. */
static boolean _nexus_regex_matches(NexusRegex *regex, const char *text) {
  uint_large size;
  uint_large position;
  uint32     current_length;
  uint32     next_length;
  uint32     i;
  uint16    *current;
  uint16    *next;
  uint16    *swap;

  size    = nexus_strings_string_length_get(text);
  current = regex->current;
  next    = regex->next;

  current_length = 0;

  /* Every call uses generations no earlier call used, so the marks never need clearing between paths; they are cleared when the counter nears its end. */
  if (regex->generation > 0xF0000000U - (uint32)(size < 0x0FFFFFFFU ? size : 0x0FFFFFFFU)) {
    for (i = 0; i < N_RX_MAX_INSTRUCTIONS; i++) {
      regex->added[i] = 0;
    }

    regex->generation = 0;
  }

  regex->generation++;

  for (position = 0; position <= size; position++) {
    /* A match may start at every position, so the start of the program joins the threads of every position. */
    /* The threads in `current` were added in the generation of this position, so adding more joins them. */
    if (_nexus_regex_thread_add(regex, current, &current_length, 0, position, size)) {
      return TRUE;
    }

    if (position == size) {
      break;
    }

    regex->generation++;
    next_length = 0;

    for (i = 0; i < current_length; i++) {
      const NexusRegexInstruction *instruction;
      boolean                      advance;
      uint32                       ch;

      instruction = &regex->program[current[i]];
      ch          = (byte)text[position];
      advance     = FALSE;

      if (instruction->op == N_RX_OP_CHAR) {
        advance = instruction->ch == ch;
      } else if (instruction->op == N_RX_OP_ANY) {
        advance = TRUE;
      } else if (instruction->op == N_RX_OP_SET) {
        advance = (regex->sets[instruction->x][ch >> 3] & (1U << (ch & 7U))) != 0;
      }

      if (advance && _nexus_regex_thread_add(regex, next, &next_length, (uint32)current[i] + 1U, position + 1, size)) {
        return TRUE;
      }
    }

    swap           = current;
    current        = next;
    next           = swap;
    current_length = next_length;
  }

  return FALSE;
}

/* The filter callback receives its user data as const, but the matcher keeps scratch state, so the data is a holder of the matcher's address. */
typedef struct NexusRegexHolder {
  NexusRegex *regex;
} NexusRegexHolder;

static boolean _nexus_filesystem_regex_filter_callback(const NexusPath *entry_path, NEXUS_MAYBE_UNUSED NexusPathType entry_type,
                                                       const void *user_data) {
  return _nexus_regex_matches(((const NexusRegexHolder *)user_data)->regex, entry_path->buffer);
}

NexusError *nexus_filesystem_directory_collect_matching_allocated(const NexusPath *directory_path, boolean recursive, const char *regex_pattern,
                                                                  NexusPathList *out_path_list) {
  NexusRegex      *regex;
  NexusRegexHolder holder;
  NexusError      *error;
  const char      *failure;
  uint32           failure_index;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_collect_matching_allocated");

  regex   = (NexusRegex *)nexus_memory_allocate(NEXUS_SIZEOF(*regex));
  failure = _nexus_regex_create(regex, regex_pattern);
  if (failure != NULL) {
    error =
        NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_REGEX_PATTERN_INVALID, "invalid regex pattern '%s': %s", regex_pattern, failure);
    nexus_memory_deallocate(regex);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  for (failure_index = 0; failure_index < N_RX_MAX_INSTRUCTIONS; failure_index++) {
    regex->added[failure_index] = 0;
  }

  regex->generation = 0;

  holder.regex = regex;
  error = nexus_filesystem_directory_collect_allocated(directory_path, recursive, _nexus_filesystem_regex_filter_callback, &holder, out_path_list);

  nexus_memory_deallocate(regex);

  NEXUS_PROGRAM_CONTEXT_POP();
  return error;
}

#  endif /* NEXUS_FILESYSTEM_USE_BUILTIN_REGEX */

/* ---------------------------------------------------------------------------- */
/* SPECIAL DIRECTORIES                                                          */
/* ---------------------------------------------------------------------------- */

NexusError *nexus_filesystem_special_directory_get(NexusSpecialDirectory directory, NexusPath *out_path) {
  const char *value;
#  if NEXUS_PLATFORM_POSIX
  struct passwd *password_entry;
#  endif
  NexusPath   home_path;
  NexusError *result;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_special_directory_get");

  switch (directory) {
  case NSD_HOME:
    value = getenv("HOME");
    if (value != NULL && value[0] != '\0') {
      *out_path = nexus_filesystem_path_create(value);
      result    = &nexus_program_errors_success;
      break;
    }

#  if NEXUS_PLATFORM_POSIX
    password_entry = getpwuid(getuid());
    if (password_entry != NULL && password_entry->pw_dir != NULL) {
      *out_path = nexus_filesystem_path_create(password_entry->pw_dir);
      result    = &nexus_program_errors_success;
      break;
    }
#  else
    value = getenv("USERPROFILE");
    if (value != NULL && value[0] != '\0') {
      *out_path = nexus_filesystem_path_create(value);
      result    = &nexus_program_errors_success;
      break;
    }
#  endif

    result = NEXUS_PROGRAM_ERROR_FROM_ERRNO("could not determine the home directory: no HOME and no passwd entry");
    break;

  case NSD_TEMP:
    value = getenv("TMPDIR");
    if (value == NULL || value[0] == '\0') {
      value = getenv("TMP");
    }
    if (value == NULL || value[0] == '\0') {
      value = getenv("TEMP");
    }
    if (value == NULL || value[0] == '\0') {
      value = "/tmp";
    }
    *out_path = nexus_filesystem_path_create(value);
    result    = &nexus_program_errors_success;
    break;

  case NSD_CONFIG:
  case NSD_CACHE:
  case NSD_DATA: {
    const char *xdg_variable;
    const char *fallback_suffix;

    switch (directory) {
    case NSD_CONFIG:
      xdg_variable    = "XDG_CONFIG_HOME";
      fallback_suffix = ".config";
      break;
    case NSD_CACHE:
      xdg_variable    = "XDG_CACHE_HOME";
      fallback_suffix = ".cache";
      break;
    default:
      xdg_variable    = "XDG_DATA_HOME";
      fallback_suffix = ".local/share";
      break;
    }

    value = getenv(xdg_variable);
    if (value != NULL && value[0] != '\0') {
      *out_path = nexus_filesystem_path_create(value);
      result    = &nexus_program_errors_success;
      break;
    }

    result = nexus_filesystem_special_directory_get(NSD_HOME, &home_path);
    if (result->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
      break;
    }

    nexus_filesystem_path_join(&home_path, fallback_suffix);
    *out_path = home_path;
    result    = &nexus_program_errors_success;
    break;
  }

  case NSD_OPT:
    *out_path = nexus_filesystem_path_create("/opt");
    result    = &nexus_program_errors_success;
    break;

  default:
    NEXUS_PROGRAM_PANIC("invalid NexusSpecialDirectory: %d", (int)directory);
    result = &nexus_program_errors_success; /* unreachable -- PRECONDITION_ALWAYS aborts above */
    break;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return result;
}

#else /* !NEXUS_PLATFORM_POSIX */

NexusError *nexus_filesystem_file_open(const NexusPath *file_path, NexusFileMode mode, NexusFileHandle **out_file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_open");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_open");
}
NexusError *nexus_filesystem_file_anonymous_create(uint_large initial_size, NexusFileHandle **out_file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_anonymous_create");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_anonymous_create");
}
int32 nexus_filesystem_file_descriptor_get(NexusFileHandle *file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_descriptor_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_descriptor_get");
}
NexusError *nexus_filesystem_file_size_get(NexusFileHandle *file_handle, uint_large *out_size) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_size_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_size_get");
}
NexusError *nexus_filesystem_file_resize(NexusFileHandle *file_handle, uint_large size) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_resize");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_resize");
}
NexusError *nexus_filesystem_file_close(NexusFileHandle *file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_close");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_close");
}
NexusError *nexus_filesystem_file_read(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length, uint_large *out_bytes_read,
                                       boolean *out_reached_eof) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_read");
}
NexusError *nexus_filesystem_file_read_at(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length, uint32 start_byte,
                                          uint_large *out_bytes_read) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_at");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_read_at");
}
NexusError *nexus_filesystem_file_read_line(NexusFileHandle *file_handle, char *buffer, uint_large buffer_max_length, uint_large *out_bytes_read) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_line");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_read_line");
}
NexusError *nexus_filesystem_file_read_line_allocated(NexusFileHandle *file_handle, char **io_buffer, uint_large *io_buffer_capacity,
                                                      uint_large *out_bytes_read, boolean *out_reached_eof) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_read_line_allocated");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_read_line_allocated");
}
NexusError *nexus_filesystem_file_write(NexusFileHandle *file_handle, const byte *bytes, uint_large length, uint_large *out_bytes_written) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_write");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_write");
}
NexusError *nexus_filesystem_file_flush(NexusFileHandle *file_handle) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_flush");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_flush");
}
NexusError *nexus_filesystem_file_copy(const NexusPath *source_path, const NexusPath *destination_path) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_copy");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_copy");
}
NexusError *nexus_filesystem_file_ensure_parent_directory(const NexusPath *file_path) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_file_ensure_parent_directory");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_ensure_parent_directory");
}
NexusError *nexus_filesystem_directory_create_parents(const NexusPath *directory_path) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_create_parents");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_create_parents");
}
NexusError *nexus_filesystem_bytes_read_private(const NexusPath *path, byte *out_bytes, uint_large size) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_bytes_read_private");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_bytes_read_private");
}
NexusError *nexus_filesystem_bytes_write_private(const NexusPath *path, const byte *bytes, uint_large size) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_bytes_write_private");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_bytes_write_private");
}
NexusError *nexus_filesystem_symlink_create(const NexusPath *target, const NexusPath *link_path) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_symlink_create");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_symlink_create");
}
NexusError *nexus_filesystem_directory_delete(const NexusPath *directory_path, boolean recursive) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_delete");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_delete");
}
NexusError *nexus_filesystem_directory_visit(const NexusPath *directory_path, NexusFilesystemVisitCallback *callback, void *user_data) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_visit");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_visit");
}
NexusError *nexus_filesystem_directory_walk(const NexusPath *directory_path, boolean recursive, NexusFilesystemWalkCallback *callback,
                                            void *user_data) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_walk");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_walk");
}
NexusError *nexus_filesystem_directory_collect(const NexusPath *directory_path, boolean recursive, NexusFilesystemFilterCallback *filter,
                                               const void *filter_user_data, NexusPathList *out_path_list) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_collect");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_collect");
}
NexusError *nexus_filesystem_directory_collect_allocated(const NexusPath *directory_path, boolean recursive, NexusFilesystemFilterCallback *filter,
                                                         const void *filter_user_data, NexusPathList *out_path_list) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_collect_allocated");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_collect_allocated");
}
NexusError *nexus_filesystem_directory_collect_matching_allocated(const NexusPath *directory_path, boolean recursive, const char *regex_pattern,
                                                                  NexusPathList *out_path_list) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_directory_collect_matching_allocated");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_directory_collect_matching_allocated");
}
NexusError *nexus_filesystem_special_directory_get(NexusSpecialDirectory directory, NexusPath *out_path) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_filesystem_special_directory_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_special_directory_get");
}

#endif

/* These need no more than the calls above, so every platform shares them. */

#define N_FILESYSTEM_DIGEST_CHUNK_SIZE 16384U

NexusError *nexus_filesystem_file_digest(NexusHashAlgorithm algorithm, const NexusPath *path, byte *out_digest, uint_large capacity) {
  NexusHashContext *context;
  NexusFileHandle  *file;
  NexusError       *error;
  NexusError       *close_error;
  byte              chunk[N_FILESYSTEM_DIGEST_CHUNK_SIZE];
  uint_large        length;
  boolean           reached_eof = FALSE;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_digest != NULL, "nexus_filesystem_file_digest: NULL arguments");

  error = nexus_filesystem_file_open(path, NFM_READ_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_hash_context_create(algorithm, &context);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  for (;;) {
    error = nexus_filesystem_file_read(file, chunk, NEXUS_SIZEOF(chunk), &length, &reached_eof);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
      error = nexus_hash_context_update(context, chunk, length);
    }

    if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || reached_eof) {
      break;
    }
  }

  close_error = nexus_filesystem_file_close(file);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = close_error;
  }

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = nexus_hash_context_finalize(context, out_digest, capacity);
  }

  nexus_hash_context_destroy(context);

  return error;
}

/* Summary: writes the file beside path and renames it over path; durable syncs it before the rename and path's folder after. */
static NexusError *n_filesystem_bytes_replace(const NexusPath *path, const byte *bytes, uint_large length, boolean durable) {
  NexusFileHandle *file;
  NexusPath        temporary;
  NexusError      *error;
  uint_large       written;

  error = n_filesystem_temporary_path_get(path, &temporary);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_ensure_parent_directory(path);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_open(&temporary, NFM_WRITE_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  written = 0U;

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && written < length) {
    uint_large taken;

    error = nexus_filesystem_file_write(file, bytes + written, length - written, &taken);
    written += error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? taken : 0U;
  }

  /* The bytes are on the device before they are given the file's name. */
  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && durable) {
    error = nexus_filesystem_file_sync(file);
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);
    (void)nexus_filesystem_file_delete(&temporary);

    return error;
  }

  error = nexus_filesystem_file_close(file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_delete(&temporary);

    return error;
  }

  /* The old file is replaced only by a complete one. */
  error = nexus_filesystem_path_rename(&temporary, path);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_delete(&temporary);

    return error;
  }

  if (durable) {
    NexusPath directory = nexus_filesystem_path_parent(path);

    error = nexus_filesystem_directory_sync(&directory);
  }

  return error;
}

NexusError *nexus_filesystem_bytes_write(const NexusPath *path, const byte *bytes, uint_large length) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && (bytes != NULL || length == 0U), "nexus_filesystem_bytes_write: NULL arguments");

  return n_filesystem_bytes_replace(path, bytes, length, FALSE);
}

NexusError *nexus_filesystem_bytes_write_durable(const NexusPath *path, const byte *bytes, uint_large length) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && (bytes != NULL || length == 0U), "nexus_filesystem_bytes_write_durable: NULL arguments");

  return n_filesystem_bytes_replace(path, bytes, length, TRUE);
}

NexusError *nexus_filesystem_text_write(const NexusPath *path, const char *text, uint_large length) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && (text != NULL || length == 0U), "nexus_filesystem_text_write: NULL arguments");

  return nexus_filesystem_bytes_write(path, (const byte *)text, length);
}

NexusError *nexus_filesystem_bytes_append(const NexusPath *path, const byte *bytes, uint_large length) {
  NexusFileHandle *file;
  NexusError      *error;
  uint_large       written;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && (bytes != NULL || length == 0U), "nexus_filesystem_bytes_append: NULL arguments");

  error = nexus_filesystem_file_ensure_parent_directory(path);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_open(path, NFM_APPEND_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  written = 0U;

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && written < length) {
    uint_large taken;

    error = nexus_filesystem_file_write(file, bytes + written, length - written, &taken);
    written += error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? taken : 0U;
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  return nexus_filesystem_file_close(file);
}

NexusError *nexus_filesystem_text_append(const NexusPath *path, const char *text, uint_large length) {
  NEXUS_PROGRAM_PRECONDITION(path != NULL && (text != NULL || length == 0U), "nexus_filesystem_text_append: NULL arguments");

  return nexus_filesystem_bytes_append(path, (const byte *)text, length);
}

NexusError *nexus_filesystem_bytes_read_allocated(const NexusPath *path, byte **out_bytes, uint_large *out_length) {
  NexusFileHandle *file;
  NexusError      *error;
  byte            *bytes;
  uint_large       size;
  uint_large       filled;
  boolean          ended;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_bytes != NULL, "nexus_filesystem_bytes_read_allocated: NULL arguments");

  *out_bytes = NULL;

  if (out_length != NULL) {
    *out_length = 0U;
  }

  error = nexus_filesystem_file_open(path, NFM_READ_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_size_get(file, &size);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  /* One byte more holds the 0 after the data, so a size that fills the whole range cannot be asked for. */
  if (size + 1U < size) {
    (void)nexus_filesystem_file_close(file);

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "the file of %llu bytes is too large to hold in memory",
                                       (unsigned long long)size);
  }

  bytes  = (byte *)nexus_memory_allocate(size + 1U);
  filled = 0U;
  ended  = FALSE;

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && filled < size && !ended) {
    uint_large taken;

    error = nexus_filesystem_file_read(file, bytes + filled, size - filled, &taken, &ended);
    filled += error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? taken : 0U;
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);
    nexus_memory_deallocate(bytes);

    return error;
  }

  error = nexus_filesystem_file_close(file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    nexus_memory_deallocate(bytes);

    return error;
  }

  bytes[filled] = 0U;
  *out_bytes    = bytes;

  if (out_length != NULL) {
    *out_length = filled;
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_text_read_allocated(const NexusPath *path, char **out_text, uint_large *out_length) {
  NexusError *error;
  byte       *bytes;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_text != NULL, "nexus_filesystem_text_read_allocated: NULL arguments");

  error     = nexus_filesystem_bytes_read_allocated(path, &bytes, out_length);
  *out_text = (char *)bytes;

  return error;
}

NexusError *nexus_filesystem_bytes_read_into(const NexusPath *path, byte *buffer, uint_large capacity, uint_large *out_length) {
  NexusFileHandle *file;
  NexusError      *error;
  uint_large       filled;
  boolean          ended;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_length != NULL && (buffer != NULL || capacity == 0U),
                             "nexus_filesystem_bytes_read_into: NULL arguments");

  *out_length = 0U;
  error       = nexus_filesystem_file_open(path, NFM_READ_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  filled = 0U;
  ended  = FALSE;

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && filled < capacity && !ended) {
    uint_large taken;

    error = nexus_filesystem_file_read(file, buffer + filled, capacity - filled, &taken, &ended);
    filled += error->code == GLOBAL_NEXUS_ERROR_SUCCESS ? taken : 0U;
  }

  /* A full buffer holds the whole file only when nothing follows; end of file is reported by the read that finds it. */
  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && !ended) {
    byte       following;
    uint_large taken;

    error = nexus_filesystem_file_read(file, &following, 1U, &taken, &ended);

    if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && taken != 0U) {
      error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE,
                                          "the file holds more than the %llu bytes of the buffer", (unsigned long long)capacity);
    }
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  error = nexus_filesystem_file_close(file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  *out_length = filled;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_file_map(const NexusPath *path, NexusFileMapping *out_mapping) {
  NexusFileHandle *file;
  NexusError      *error;
  void            *pointer;
  uint_large       size;
  uint_large       mapped;

  NEXUS_PROGRAM_PRECONDITION(path != NULL && out_mapping != NULL, "nexus_filesystem_file_map: NULL arguments");

  out_mapping->data = NULL;
  out_mapping->size = 0U;
  out_mapping->base = NULL;
  error             = nexus_filesystem_file_open(path, NFM_READ_BINARY, &file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_size_get(file, &size);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  /* Nothing can be mapped at size 0, and an empty file has nothing to read. */
  if (size == 0U) {
    return nexus_filesystem_file_close(file);
  }

  error = nexus_memory_map(file, size, NMP_READ, NMS_PRIVATE, &pointer, &mapped);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_filesystem_file_close(file);

    return error;
  }

  /* The mapping does not need the file once it exists. */
  error = nexus_filesystem_file_close(file);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    (void)nexus_memory_unmap(pointer, mapped);

    return error;
  }

  out_mapping->data = (const byte *)pointer;
  out_mapping->size = mapped;
  out_mapping->base = pointer;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_file_unmap(NexusFileMapping *mapping) {
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(mapping != NULL, "nexus_filesystem_file_unmap: NULL mapping");

  if (mapping->base == NULL) {
    return NEXUS_PROGRAM_ERROR_SUCCESS();
  }

  error = nexus_memory_unmap(mapping->base, mapping->size);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    mapping->data = NULL;
    mapping->size = 0U;
    mapping->base = NULL;
  }

  return error;
}

NexusError *nexus_filesystem_path_resolve(const NexusPath *path, NexusPath *out_path) {
#if NEXUS_PLATFORM_LINUX
  char        resolved_buffer[PATH_MAX];
  char       *resolved;
  uint_large  length;
  NexusError *error;
#endif

  NEXUS_PROGRAM_PRECONDITION(path != NULL, "Path must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_path != NULL, "Resolved path output must not be NULL");

#if NEXUS_PLATFORM_LINUX
  /* realpath requires its native bound, which may exceed NexusPath capacity.
     Separate storage also permits in-place resolution without aliasing libc's
     restricted input and output buffers. */
  resolved = realpath(path->buffer, resolved_buffer);

  if (resolved == NULL) {
    error                 = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot resolve filesystem path");
    out_path->path_length = 0U;
    out_path->buffer[0]   = '\0';

    return error;
  }

  length = nexus_strings_string_length_get(resolved);

  if (length > NEXUS_FILESYSTEM_MAX_PATH_LENGTH) {
    out_path->path_length = 0U;
    out_path->buffer[0]   = '\0';

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "%s", "Resolved path exceeds NexusPath capacity");
  }

  nexus_memory_bytes_copy(resolved, out_path->buffer, length + 1U);
  out_path->path_length = (uint64)length;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_path_resolve");

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#endif
}

NexusError *nexus_filesystem_executable_path_get(NexusPath *out_path) {
#if NEXUS_PLATFORM_LINUX
  ssize_t length;
#endif

  NEXUS_PROGRAM_PRECONDITION(out_path != NULL, "Executable path output must not be NULL");

  nexus_memory_object_clear(*out_path);

#if NEXUS_PLATFORM_LINUX
  length = readlink("/proc/self/exe", out_path->buffer, NEXUS_SIZEOF(out_path->buffer));

  if (length < 0) {
    out_path->buffer[0] = '\0';

    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot read the executable path");
  }

  if ((uint_large)length >= NEXUS_SIZEOF(out_path->buffer)) {
    nexus_memory_object_clear(*out_path);

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "%s", "Executable path exceeds NexusPath capacity");
  }

  out_path->path_length    = (uint64)length;
  out_path->buffer[length] = '\0';

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_executable_path_get");

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#endif
}

NexusError *nexus_filesystem_file_executable_snapshot_create(const NexusPath *source_path, uint_large maximum_size, boolean allow_noexec_source,
                                                             NexusFileHandle **out_snapshot) {
#if NEXUS_PLATFORM_LINUX
  struct stat    initial;
  struct stat    final;
  struct statvfs mount;
  byte           buffer[NEXUS_FILESYSTEM_COPY_CHUNK_SIZE];
  uint_large     remaining;
  uint_large     written;
  size_t         requested;

  ssize_t     taken;
  ssize_t     given;
  int         source_descriptor   = -1;
  int         snapshot_descriptor = -1;
  int         seals               = F_SEAL_WRITE | F_SEAL_GROW | F_SEAL_SHRINK | F_SEAL_SEAL;
  int         actual_seals;
  int         close_result;
  FILE       *snapshot;
  NexusError *error;
#endif

  NEXUS_PROGRAM_PRECONDITION(source_path != NULL, "executable_snapshot_create: source_path must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_snapshot != NULL, "executable_snapshot_create: out_snapshot must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(maximum_size > 0U, "executable_snapshot_create: maximum_size must be greater than 0");
  *out_snapshot = NULL;

#if NEXUS_PLATFORM_LINUX
  /* Nonblocking open prevents a raced FIFO from waiting for a writer. Type
     validation applies to the opened object, never to an earlier path stat. */
  source_descriptor = open(source_path->buffer, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);

  if (source_descriptor < 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot open executable snapshot source '%s'", source_path->buffer);
  }

  if (fstat(source_descriptor, &initial) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot inspect executable snapshot source");
    goto failure;
  }

  if (!S_ISREG(initial.st_mode)) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE, "Executable snapshot source is not a regular file");
    goto failure;
  }

  /* The copy does not inherit its source mount's flags, so noexec is enforced
     here, on the opened object. An unanswered query refuses the source. */
  if (!allow_noexec_source) {
    if (fstatvfs(source_descriptor, &mount) != 0) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot inspect executable snapshot source mount");
      goto failure;
    }

    if ((mount.f_flag & ST_NOEXEC) != 0U) {
      error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_NOEXEC_SOURCE, "Executable snapshot source is on a noexec mount");
      goto failure;
    }
  }

  if (initial.st_size == 0) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL, "Executable snapshot source is empty");
    goto failure;
  }

  if (initial.st_size < 0 || (uint64)initial.st_size > (uint64)UINT_LARGE_MAX_VAL) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "Executable snapshot length is not representable");
    goto failure;
  }

  remaining = (uint_large)initial.st_size;

  if (remaining > maximum_size) {
    error =
        NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, "Executable snapshot source exceeds the maximum length");
    goto failure;
  }

  snapshot_descriptor = memfd_create("nexus-executable-snapshot", MFD_CLOEXEC | MFD_ALLOW_SEALING | MFD_EXEC);
  /* Only the newly introduced EXEC flag can be unsupported in this fixed flag
     combination. Policy denial (EACCES/EPERM) must never take this fallback. */
  if (snapshot_descriptor < 0 && errno == EINVAL) {
    snapshot_descriptor = memfd_create("nexus-executable-snapshot", MFD_CLOEXEC | MFD_ALLOW_SEALING);
  }

  if (snapshot_descriptor < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot create executable snapshot backing file");
    goto failure;
  }

  while (remaining != 0U) {
    requested = remaining < NEXUS_SIZEOF(buffer) ? (size_t)remaining : NEXUS_SIZEOF(buffer);
    taken     = read(source_descriptor, buffer, requested);

    if (taken < 0) {
      if (errno == EINTR) {
        continue;
      }

      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot read executable snapshot source");
      goto failure;
    }

    if (taken == 0) {
      error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_CHANGED, "Executable snapshot source ended before its captured length");
      goto failure;
    }

    written = 0U;

    while (written < (uint_large)taken) {
      given = write(snapshot_descriptor, buffer + written, (size_t)((uint_large)taken - written));

      if (given < 0) {
        if (errno == EINTR) {
          continue;
        }

        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot write executable snapshot backing file");
        goto failure;
      }

      if (given == 0) {
        error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_SNAPSHOT_COPY_FAILURE, "Executable snapshot write made no progress");
        goto failure;
      }

      written += (uint_large)given;
    }

    remaining -= (uint_large)taken;
  }

  if (fstat(source_descriptor, &final) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot recheck executable snapshot source length");
    goto failure;
  }

  if (final.st_size != initial.st_size) {
    error = NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_CHANGED, "Executable snapshot source changed length during capture");
    goto failure;
  }

  close_result      = close(source_descriptor);
  source_descriptor = -1;

  if (close_result != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot close executable snapshot source");
    goto failure;
  }

  /* Raw writes are complete: there is no stream output to flush and no shared
     writable mapping. Seal the backing inode before creating the reader. */
  if (fcntl(snapshot_descriptor, F_ADD_SEALS, seals) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot seal executable snapshot");
    goto failure;
  }

  actual_seals = fcntl(snapshot_descriptor, F_GET_SEALS);

  if (actual_seals < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot verify executable snapshot seals");
    goto failure;
  }

  if ((actual_seals & seals) != seals) {
    error =
        NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_NOT_SEALED, "Executable snapshot is missing required content or size seals");
    goto failure;
  }

  if (lseek(snapshot_descriptor, 0, SEEK_SET) < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot rewind executable snapshot");
    goto failure;
  }

  snapshot = fdopen(snapshot_descriptor, "rb");

  if (snapshot == NULL) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("Cannot create executable snapshot reader");
    goto failure;
  }

  *out_snapshot = (NexusFileHandle *)snapshot;

  return NEXUS_PROGRAM_ERROR_SUCCESS();

failure:
  /* Linux consumes an fd on close failure as well; never retry its number. */
  if (source_descriptor >= 0 && close(source_descriptor) != 0) {
    error = NEXUS_PROGRAM_ERRORS_WRAP(error, error->code, "Snapshot source cleanup also failed (errno %d)", errno);
  }

  if (snapshot_descriptor >= 0 && close(snapshot_descriptor) != 0) {
    error = NEXUS_PROGRAM_ERRORS_WRAP(error, error->code, "Snapshot backing cleanup also failed (errno %d)", errno);
  }

  return error;
#else
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("filesystem_file_executable_snapshot_create");

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#endif
}

boolean nexus_filesystem_path_is_inside(const NexusPath *directory, const NexusPath *path) {
  uint_large length;

  NEXUS_PROGRAM_PRECONDITION(directory != NULL && path != NULL, "nexus_filesystem_path_is_inside: NULL argument");

  if (!nexus_strings_string_starts_with(path->buffer, directory->buffer)) {
    return FALSE;
  }

  length = directory->path_length;

  /* A directory that ends in '/', such as the root, already holds the separator. */
  return (length > 0U && directory->buffer[length - 1U] == '/') || path->buffer[length] == '\0' || path->buffer[length] == '/' ? TRUE : FALSE;
}

NexusError *nexus_filesystem_bytes_read_beneath(NexusDataArena *arena, const NexusPath *directory, const char *relative, byte **out_bytes,
                                                uint_large *out_length) {
  NexusFileHandle *file = NULL;
  NexusPath        path;
  NexusError      *error;
  NexusError      *close_error;
  byte            *bytes  = NULL;
  uint_large       size   = 0U;
  uint_large       length = 0U;
  boolean          reached_eof;

  NEXUS_PROGRAM_PRECONDITION(arena != NULL && directory != NULL && relative != NULL && out_bytes != NULL && out_length != NULL,
                             "nexus_filesystem_bytes_read_beneath: NULL arguments");

  *out_bytes  = NULL;
  *out_length = 0U;

  if (directory->path_length + nexus_strings_string_length_get(relative) + 1U >= NEXUS_FILESYSTEM_MAX_PATH_LENGTH) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG, "the path is too long: %.64s.../%.64s", directory->buffer,
                                       relative);
  }

  path = *directory;
  nexus_filesystem_path_join(&path, relative);
  error = nexus_filesystem_file_open_beneath(directory, &path, &file, NULL);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_filesystem_file_size_get(file, &size);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    bytes = (byte *)nexus_data_arena_allocate(arena, size + 1U);

    if (size > 0U) {
      error = nexus_filesystem_file_read(file, bytes, size, &length, &reached_eof);
    }
  }

  close_error = nexus_filesystem_file_close(file);

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = close_error;
  }

  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    *out_bytes  = bytes;
    *out_length = length;
  }

  return error;
}

/* What the walk of nexus_filesystem_directory_entries_collect gathers. */
typedef struct NFilesystemEntries {
  NexusDataArena *arena;
  NexusDataList  *items;
  uint_large      prefix_length; /* of the walked directory and its separator */
} NFilesystemEntries;

static NexusError *n_filesystem_entry_add(const NexusPath *entry_path, NexusPathType entry_type, void *user_data) {
  NFilesystemEntries  *entries = (NFilesystemEntries *)user_data;
  NexusFilesystemEntry entry;

  entry.path =
      nexus_data_arena_text_copy(entries->arena, entry_path->buffer + entries->prefix_length, entry_path->path_length - entries->prefix_length);
  entry.type = entry_type;
  (void)nexus_data_list_append(entries->items, &entry);

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_directory_entries_collect(NexusDataArena *arena, const NexusPath *directory, boolean recursive,
                                                       NexusDataList **out_entries) {
  NFilesystemEntries entries;
  NexusError        *error;

  NEXUS_PROGRAM_PRECONDITION(arena != NULL && directory != NULL && out_entries != NULL, "nexus_filesystem_directory_entries_collect: NULL arguments");

  *out_entries          = NULL;
  entries.arena         = arena;
  entries.items         = nexus_data_list_create_in_arena(arena, NEXUS_SIZEOF(NexusFilesystemEntry), 0U);
  entries.prefix_length = (uint_large)directory->path_length + 1U;

  error = nexus_filesystem_directory_walk(directory, recursive, n_filesystem_entry_add, &entries);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  nexus_data_list_sort(entries.items, nexus_strings_string_pointer_compare, NULL);
  *out_entries = entries.items;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_filesystem_path_delete(const NexusPath *path) {
  boolean       present = FALSE;
  NexusPathType type    = NPT_UNKNOWN;
  NexusError   *error;

  NEXUS_PROGRAM_PRECONDITION(path != NULL, "nexus_filesystem_path_delete: NULL path");

  /* A link is asked about, not followed: what it points at stays. */
  error = nexus_filesystem_path_exists(path, &present, FALSE);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || !present) {
    return error;
  }

  error = nexus_filesystem_path_type_get(path, &type);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  return type == NPT_DIRECTORY ? nexus_filesystem_directory_delete(path, TRUE) : nexus_filesystem_file_delete(path);
}
