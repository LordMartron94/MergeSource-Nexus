#include <stdarg.h>

#include "../nexus.h"

/* ---------------------------------------------------------------------------- */
/* ARGUMENT AND ENVIRONMENT BUILDERS                                             */
/* ---------------------------------------------------------------------------- */

/* Both builders keep their strings in a NexusDataList of pointers that always ends in one NULL
   element. The list's own storage is then already the NULL-terminated array execve wants, so
   array_get is O(1) and never builds anything. Each string is its own allocation: a spawn is a
   fork and an exec, not a hot path, and a replaced or removed environment entry can be freed at
   once instead of lingering in a shared buffer. */
struct NexusProcessArguments {
  NexusDataList *entries;
};

struct NexusProcessEnvironment {
  NexusDataList *entries;
};

static NexusDataList *n_process_entries_create(void) {
  NexusDataList *entries;

  entries = nexus_data_list_create(NEXUS_EFFECTIVE_POINTER_SIZE_BYTES, 8U);
  (void)nexus_data_list_append_pointer(entries, NULL);

  return entries;
}

static void n_process_entries_destroy(NexusDataList *entries) {
  uint_large index;
  uint_large count;

  /* The last element is the NULL terminator, never an allocation. */
  count = nexus_data_list_length_get(entries) - 1U;

  for (index = 0U; index < count; index++) {
    nexus_memory_deallocate(nexus_data_list_pointer_at(entries, index));
  }

  nexus_data_list_destroy(entries);
}

/* Inserting just before the terminator keeps the NULL last. */
static void n_process_entries_append(NexusDataList *entries, char *entry) {
  nexus_data_list_insert_pointer(entries, nexus_data_list_length_get(entries) - 1U, entry);
}

static char *n_process_text_copy(const char *text, uint_large length) {
  char *copy;

  copy = (char *)nexus_memory_allocate(length + 1U);

  if (length > 0U) {
    nexus_memory_bytes_copy(text, copy, length);
  }

  copy[length] = '\0';

  return copy;
}

/*
Summary: makes entry, a complete NAME=value string, the one entry for name -- or, with a NULL
  entry, removes every entry for name.
Description: the first existing entry for name is replaced in place so the order of an inherited
  environment survives; any later entry for the same name is removed, since getenv reports the
  first and a duplicate would otherwise reach the child. Without an existing entry, entry is
  appended. Takes ownership of entry.
*/
static void n_process_environment_entry_place(NexusDataList *entries, const char *name, uint_large name_length, char *entry) {
  uint_large index;
  boolean    placed;
  char      *existing;
  char     **slot;

  placed = FALSE;
  index  = 0U;

  /* The final element is the NULL terminator, so the entries are [0, length - 1). */
  while (index + 1U < nexus_data_list_length_get(entries)) {
    existing = (char *)nexus_data_list_pointer_at(entries, index);

    if (nexus_strings_string_starts_with(existing, name) && existing[name_length] == '=') {
      nexus_memory_deallocate(existing);

      if (entry != NULL && !placed) {
        slot   = (char **)nexus_data_list_at(entries, index);
        *slot  = entry;
        placed = TRUE;
        index++;
      } else {
        nexus_data_list_remove_pointer(entries, index, NULL);
      }
    } else {
      index++;
    }
  }

  if (entry != NULL && !placed) {
    n_process_entries_append(entries, entry);
  }
}

NexusProcessArguments *nexus_process_arguments_create(void) {
  NexusProcessArguments *arguments;

  arguments          = (NexusProcessArguments *)nexus_memory_allocate(NEXUS_SIZEOF(*arguments));
  arguments->entries = n_process_entries_create();

  return arguments;
}

void nexus_process_arguments_append(NexusProcessArguments *arguments, const char *argument) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_arguments_append");
  NEXUS_PROGRAM_PRECONDITION(arguments != NULL, "process_arguments_append: arguments must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(argument != NULL, "process_arguments_append: argument must not be NULL");

  n_process_entries_append(arguments->entries, n_process_text_copy(argument, (uint_large)nexus_strings_string_length_get(argument)));

  NEXUS_PROGRAM_CONTEXT_POP();
}

void nexus_process_arguments_append_formatted(NexusProcessArguments *arguments, const char *format, ...) {
  va_list args;
  int     required_length;
  char   *argument;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_arguments_append_formatted");
  NEXUS_PROGRAM_PRECONDITION(arguments != NULL, "process_arguments_append_formatted: arguments must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(format != NULL, "process_arguments_append_formatted: format must not be NULL");

  /* Two independent va_start/va_end pairs, one to measure and one to write: -std=c89 has no
     va_copy, and a va_list cannot be walked twice (see nexus_strings_string_builder_append_formatted). */
  va_start(args, format);
  required_length = stbsp_vsnprintf(NULL, 0, format, args);
  va_end(args);

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(required_length >= 0, "process_arguments_append_formatted: formatting reported a negative length");

  argument = (char *)nexus_memory_allocate((uint_large)required_length + 1U);

  va_start(args, format);
  (void)stbsp_vsnprintf(argument, required_length + 1, format, args);
  va_end(args);

  n_process_entries_append(arguments->entries, argument);

  NEXUS_PROGRAM_CONTEXT_POP();
}

const char *const *nexus_process_arguments_array_get(const NexusProcessArguments *arguments) {
  const char *const *array;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_arguments_array_get");
  NEXUS_PROGRAM_PRECONDITION(arguments != NULL, "process_arguments_array_get: arguments must not be NULL");

  array = (const char *const *)nexus_data_list_data_get_const(arguments->entries);

  NEXUS_PROGRAM_CONTEXT_POP();

  return array;
}

void nexus_process_arguments_destroy(NexusProcessArguments *arguments) {
  if (arguments == NULL) {
    return;
  }

  n_process_entries_destroy(arguments->entries);
  nexus_memory_deallocate(arguments);
}

NexusProcessEnvironment *nexus_process_environment_create(void) {
  NexusProcessEnvironment *environment;

  environment          = (NexusProcessEnvironment *)nexus_memory_allocate(NEXUS_SIZEOF(*environment));
  environment->entries = n_process_entries_create();

  return environment;
}

void nexus_process_environment_set(NexusProcessEnvironment *environment, const char *name, const char *value) {
  uint_large name_length;
  uint_large value_length;
  char      *entry;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_environment_set");
  NEXUS_PROGRAM_PRECONDITION(environment != NULL, "process_environment_set: environment must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name != NULL, "process_environment_set: name must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(value != NULL, "process_environment_set: value must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name[0] != '\0', "process_environment_set: name must not be empty");
  NEXUS_PROGRAM_PRECONDITION(!nexus_strings_string_contains(name, "="), "process_environment_set: name '%s' must not contain '='", name);

  name_length  = (uint_large)nexus_strings_string_length_get(name);
  value_length = (uint_large)nexus_strings_string_length_get(value);

  entry = (char *)nexus_memory_allocate(name_length + 1U + value_length + 1U);
  nexus_memory_bytes_copy(name, entry, name_length);
  entry[name_length] = '=';

  if (value_length > 0U) {
    nexus_memory_bytes_copy(value, entry + name_length + 1U, value_length);
  }

  entry[name_length + 1U + value_length] = '\0';

  n_process_environment_entry_place(environment->entries, name, name_length, entry);

  NEXUS_PROGRAM_CONTEXT_POP();
}

void nexus_process_environment_set_formatted(NexusProcessEnvironment *environment, const char *name, const char *format, ...) {
  va_list    args;
  int        required_length;
  uint_large name_length;
  char      *entry;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_environment_set_formatted");
  NEXUS_PROGRAM_PRECONDITION(environment != NULL, "process_environment_set_formatted: environment must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name != NULL, "process_environment_set_formatted: name must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(format != NULL, "process_environment_set_formatted: format must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name[0] != '\0', "process_environment_set_formatted: name must not be empty");
  NEXUS_PROGRAM_PRECONDITION(!nexus_strings_string_contains(name, "="), "process_environment_set_formatted: name '%s' must not contain '='", name);

  name_length = (uint_large)nexus_strings_string_length_get(name);

  /* Measure, then write: see nexus_process_arguments_append_formatted for the two va_start pairs. */
  va_start(args, format);
  required_length = stbsp_vsnprintf(NULL, 0, format, args);
  va_end(args);

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(required_length >= 0, "process_environment_set_formatted: formatting reported a negative length");

  entry = (char *)nexus_memory_allocate(name_length + 1U + (uint_large)required_length + 1U);
  nexus_memory_bytes_copy(name, entry, name_length);
  entry[name_length] = '=';

  va_start(args, format);
  (void)stbsp_vsnprintf(entry + name_length + 1U, required_length + 1, format, args);
  va_end(args);

  n_process_environment_entry_place(environment->entries, name, name_length, entry);

  NEXUS_PROGRAM_CONTEXT_POP();
}

void nexus_process_environment_unset(NexusProcessEnvironment *environment, const char *name) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_environment_unset");
  NEXUS_PROGRAM_PRECONDITION(environment != NULL, "process_environment_unset: environment must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name != NULL, "process_environment_unset: name must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(name[0] != '\0', "process_environment_unset: name must not be empty");
  NEXUS_PROGRAM_PRECONDITION(!nexus_strings_string_contains(name, "="), "process_environment_unset: name '%s' must not contain '='", name);

  n_process_environment_entry_place(environment->entries, name, (uint_large)nexus_strings_string_length_get(name), NULL);

  NEXUS_PROGRAM_CONTEXT_POP();
}

const char *const *nexus_process_environment_array_get(const NexusProcessEnvironment *environment) {
  const char *const *array;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_environment_array_get");
  NEXUS_PROGRAM_PRECONDITION(environment != NULL, "process_environment_array_get: environment must not be NULL");

  array = (const char *const *)nexus_data_list_data_get_const(environment->entries);

  NEXUS_PROGRAM_CONTEXT_POP();

  return array;
}

void nexus_process_environment_destroy(NexusProcessEnvironment *environment) {
  if (environment == NULL) {
    return;
  }

  n_process_entries_destroy(environment->entries);
  nexus_memory_deallocate(environment);
}

/* ---------------------------------------------------------------------------- */
/* SPAWN, WAIT AND COMMUNICATE                                                   */
/* ---------------------------------------------------------------------------- */

#define N_PROCESS_GROUP_SIGNAL_CONTEXT   "nexus_process_group_signal"
#define N_PROCESS_GROUP_SIGNAL_OPERATION "process_group_signal"

#if NEXUS_PLATFORM_LINUX

#  include <errno.h>
#  include <fcntl.h>
#  include <signal.h>
#  include <stddef.h>
#  include <stdlib.h>
#  include <sys/poll.h>
#  include <sys/stat.h>
#  include <sys/syscall.h>
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <unistd.h>

/* Declared by <unistd.h> only under _GNU_SOURCE on glibc; nexus.h deliberately only defines the
   narrower _DEFAULT_SOURCE (see its GLOBAL DEFINES section), so this one symbol is declared by
   hand rather than widening every translation unit's feature-macro exposure for it alone. */
extern char **environ; /* NOLINT(readability-redundant-declaration) */

/* Room for confstr(_CS_PATH), the search path used when the child's environment has no PATH; the POSIX value is a few dozen bytes. */
#  define N_PROCESS_DEFAULT_PATH_MAX_LENGTH 256U

struct NexusProcess {
  pid_t pid;
  int   pidfd;
  int   stdin_fd;  /* parent-side write end, or -1 if not piped or closed since */
  int   stdout_fd; /* parent-side read end, or -1 if not piped or drained */
  int   stderr_fd; /* parent-side read end, or -1 if not piped or drained */

  boolean                stdin_piped; /* the spawn-time modes, which closing a descriptor does not change */
  boolean                stdout_piped;
  boolean                stderr_piped;
  boolean                has_exited;
  NexusProcessExitStatus exit_status;
};

/*
Summary: pidfd_open/pidfd_send_signal have no glibc wrapper as of this codebase's target glibc --
  issued as raw syscalls, matching the syscall-numbers-only availability confirmed for this
  platform (see adr/0004).
*/
static int n_process_pidfd_open(pid_t pid) {
  long result;
  result = syscall(SYS_pidfd_open, (long)pid, (long)0);
  return (int)result;
}

static int n_process_pidfd_send_signal(int pidfd, int signal_number) {
  long result;
  result = syscall(SYS_pidfd_send_signal, (long)pidfd, (long)signal_number, 0L, (long)0);
  return (int)result;
}

static int n_process_native_signal_number_get(NexusProcessSignal signal) {
  switch (signal) {
  case NEXUS_PROCESS_SIGNAL_INTERRUPT:
    return SIGINT;

  case NEXUS_PROCESS_SIGNAL_TERMINATE:
    return SIGTERM;

  case NEXUS_PROCESS_SIGNAL_KILL:
    return SIGKILL;

  default:
    return 0;
  }
}

/*
Summary: the argv/envp execve actually wants is char *const[], predating POSIX const-correctness;
  execve itself never writes through either array. Going through (const void *) is the standard
  way to cast away constness without -Wcast-qual flagging it as accidental.
*/
static char *const *n_process_exec_argv_get(const char *const *argv) {
  return (char *const *)(const void *)argv;
}

/*
Summary: finds the file a program name stands for the way execvp does, but in the parent before
  fork: the child must stay async-signal-safe, and here a failure can still become a NexusError.
Description: a name containing '/' is used as given. Any other name is looked up in the PATH of the
  environment the child receives -- envp's PATH, or this process's own when envp is NULL, the same
  lookup `env PATH=... name` makes. An unset PATH falls back to confstr(_CS_PATH), as execvp does.
  A relative or empty entry means this process's working directory and is made absolute here, so
  the chdir to working_directory the child performs before execve cannot change which file was
  checked. A match is a regular file this process may execute: a directory with the execute bit is
  not a program.
Params:
  name         borrowed; argv[0]
  envp         borrowed; NULL-terminated environment the child receives, or NULL for this process's own
  buffer       receives the resolved path when name contains no '/'; untouched otherwise
  out_program  the path to execve: name itself, or buffer
Returns: 0 when a program was found, otherwise the errno to report: EACCES when a candidate existed
  but is not an executable regular file, else ENOENT. A candidate too long for buffer is skipped.
Thread-safety: with envp NULL this reads this process's environment, so it must not race with
  nexus_environment_variable_set or unset.
*/
static int n_process_program_resolve(const char *name, const char *const *envp, char *buffer, uint_large buffer_max_length,
                                     const char **out_program) {
  static const char       path_assignment[] = "PATH=";
  char                    default_path[N_PROCESS_DEFAULT_PATH_MAX_LENGTH];
  const char             *search_path;
  const char             *entry;
  const char             *entry_end;
  uint_large              entry_length;
  uint_large              prefix_length;
  uint_large              index;
  size_t                  default_path_length;
  struct stat             info;
  NexusStringFormatResult formatted;
  boolean                 entry_is_relative;
  boolean                 access_denied;

  if (nexus_strings_string_find(name, "/") != NULL) {
    *out_program = name;
    return 0;
  }
  if (name[0] == '\0') {
    return ENOENT;
  }

  search_path = NULL;
  if (envp == NULL) {
    search_path = getenv("PATH");
  } else {
    for (index = 0; envp[index] != NULL && search_path == NULL; ++index) {
      if (nexus_strings_string_starts_with(envp[index], path_assignment)) {
        search_path = envp[index] + nexus_strings_string_length_get(path_assignment);
      }
    }
  }
  if (search_path == NULL) {
    default_path_length = confstr(_CS_PATH, default_path, NEXUS_SIZEOF(default_path));
    if (default_path_length == 0 || default_path_length > NEXUS_SIZEOF(default_path)) {
      return ENOENT;
    }
    search_path = default_path;
  }

  access_denied = FALSE;
  entry         = search_path;
  while (entry != NULL) {
    entry_end         = nexus_strings_string_find(entry, ":");
    entry_length      = entry_end != NULL ? (uint_large)(entry_end - entry) : (uint_large)nexus_strings_string_length_get(entry);
    entry_is_relative = (boolean)(entry_length == 0 || entry[0] != '/');

    if (entry_is_relative) {
      if (getcwd(buffer, (size_t)buffer_max_length) != NULL) {
        prefix_length = (uint_large)nexus_strings_string_length_get(buffer);
        formatted     = nexus_strings_string_format_with_truncation(&buffer[prefix_length], buffer_max_length - prefix_length, "/%.*s/%s",
                                                                    (int)entry_length, entry, name);
      } else {
        formatted.truncated = TRUE; /* no usable working directory, so no usable candidate for this entry */
      }
    } else {
      formatted = nexus_strings_string_format_with_truncation(buffer, buffer_max_length, "%.*s/%s", (int)entry_length, entry, name);
    }

    if (!formatted.truncated && stat(buffer, &info) == 0) {
      if (S_ISREG(info.st_mode) && access(buffer, X_OK) == 0) {
        *out_program = buffer;
        return 0;
      }
      access_denied = TRUE;
    }

    entry = entry_end != NULL ? entry_end + 1 : NULL;
  }

  return access_denied ? EACCES : ENOENT;
}

/*
Summary: runs entirely between fork() and either execve() succeeding or _exit(127) -- every
  operation here (dup2, close, chdir, open, write, execve, _exit) is async-signal-safe, and
  nothing from Nexus's own error/context/allocation machinery may be touched on this path: the
  parent may be mid-mutation of that shared static state at the instant of fork, and the child
  starts with a frozen, possibly-inconsistent copy of it.
Params:
  program              the file to execve, already resolved by n_process_program_resolve in the parent;
                         execve never searches PATH, so options->argv[0] alone cannot be trusted for a bare name
  error_pipe_write_fd  close-on-exec; closes itself on a successful execve, otherwise this
                         function writes errno to it before _exit(127)
*/
static void n_process_child_run(const NexusProcessSpawnOptions *options, const char *program, int error_pipe_write_fd, int stdin_child_fd,
                                int stdout_child_fd, int stderr_child_fd) {
  int failure_errno;

  if ((stdin_child_fd >= 0 && dup2(stdin_child_fd, STDIN_FILENO) < 0) || (stdout_child_fd >= 0 && dup2(stdout_child_fd, STDOUT_FILENO) < 0) ||
      (stderr_child_fd >= 0 && dup2(stderr_child_fd, STDERR_FILENO) < 0)) {
    failure_errno = errno;
    (void)write(error_pipe_write_fd, &failure_errno, NEXUS_SIZEOF(failure_errno));
    _exit(127);
  }

  if (options->working_directory != NULL && chdir(options->working_directory) != 0) {
    failure_errno = errno;
    (void)write(error_pipe_write_fd, &failure_errno, NEXUS_SIZEOF(failure_errno));
    _exit(127);
  }

  execve(program, n_process_exec_argv_get(options->argv), options->envp != NULL ? n_process_exec_argv_get(options->envp) : environ);

  /* execve only returns on failure. */
  failure_errno = errno;
  (void)write(error_pipe_write_fd, &failure_errno, NEXUS_SIZEOF(failure_errno));
  _exit(127);
}

/*
Summary: opens the pipe (if mode is NEXUS_PROCESS_STREAM_PIPE) or /dev/null (if DISCARD) a single
  stream needs, split into the fd the child dup2's onto its own std* slot and the fd the parent
  keeps (-1 if the stream is piped from the child's side / not applicable).
Params:
  out_child_fd   the fd the child should dup2 onto its std* slot, or -1 for INHERIT (no dup2 needed)
  out_parent_fd  the parent-side pipe end to keep open (PIPE only), else -1
*/
static boolean n_process_stream_open(NexusProcessStreamMode mode, boolean is_input, int *out_child_fd, int *out_parent_fd) {
  int pipe_fds[2];
  int devnull_fd;

  switch (mode) {
  case NEXUS_PROCESS_STREAM_INHERIT:
    *out_child_fd  = -1;
    *out_parent_fd = -1;
    return TRUE;

  case NEXUS_PROCESS_STREAM_PIPE:
    if (pipe(pipe_fds) != 0) {
      return FALSE;
    }
    if (fcntl(pipe_fds[0], F_SETFD, FD_CLOEXEC) != 0 || fcntl(pipe_fds[1], F_SETFD, FD_CLOEXEC) != 0) {
      (void)close(pipe_fds[0]);
      (void)close(pipe_fds[1]);
      return FALSE;
    }
    /* is_input: the child reads, so its fd is the pipe's read end and the parent writes to the
       write end. Otherwise (stdout/stderr) it's the reverse. */
    *out_child_fd  = is_input ? pipe_fds[0] : pipe_fds[1];
    *out_parent_fd = is_input ? pipe_fds[1] : pipe_fds[0];
    return TRUE;

  case NEXUS_PROCESS_STREAM_DISCARD:
    devnull_fd = open("/dev/null", is_input ? O_RDONLY : O_WRONLY);
    if (devnull_fd < 0) {
      return FALSE;
    }
    *out_child_fd  = devnull_fd;
    *out_parent_fd = -1;
    return TRUE;

  default:
    return FALSE;
  }
}

NexusError *nexus_process_spawn(const NexusProcessSpawnOptions *options, NexusProcess **out_process) {
  int           error_pipe_fds[2];
  int           stdin_child_fd;
  int           stdin_parent_fd;
  int           stdout_child_fd;
  int           stdout_parent_fd;
  int           stderr_child_fd;
  int           stderr_parent_fd;
  pid_t         child_pid;
  int           pidfd;
  ssize_t       bytes_read;
  int           child_errno;
  int           resolve_errno;
  const char   *program;
  char          program_path[NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 1];
  NexusError   *error;
  NexusProcess *process;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_spawn");
  NEXUS_PROGRAM_PRECONDITION(options != NULL, "process_spawn: options must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_process != NULL, "process_spawn: out_process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(options->argv != NULL && options->argv[0] != NULL,
                             "process_spawn: options->argv must be non-NULL with a non-NULL argv[0]");

  /* Before any descriptor is opened, so a program that cannot be found has nothing to clean up. */
  resolve_errno = n_process_program_resolve(options->argv[0], options->envp, program_path, NEXUS_SIZEOF(program_path), &program);
  if (resolve_errno != 0) {
    error = _nexus_program_errors_from_errno_create(resolve_errno, __FILE__, __LINE__, "process_spawn: no executable '%s' found", options->argv[0]);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (!n_process_stream_open(options->stdin_mode, TRUE, &stdin_child_fd, &stdin_parent_fd)) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: failed to set up the child's stdin");
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  if (!n_process_stream_open(options->stdout_mode, FALSE, &stdout_child_fd, &stdout_parent_fd)) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: failed to set up the child's stdout");
    if (stdin_child_fd >= 0) {
      (void)close(stdin_child_fd);
    }
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  if (!n_process_stream_open(options->stderr_mode, FALSE, &stderr_child_fd, &stderr_parent_fd)) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: failed to set up the child's stderr");
    if (stdin_child_fd >= 0) {
      (void)close(stdin_child_fd);
    }
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_child_fd >= 0) {
      (void)close(stdout_child_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (pipe(error_pipe_fds) != 0 || fcntl(error_pipe_fds[0], F_SETFD, FD_CLOEXEC) != 0 || fcntl(error_pipe_fds[1], F_SETFD, FD_CLOEXEC) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: failed to create the exec-status pipe");
    if (stdin_child_fd >= 0) {
      (void)close(stdin_child_fd);
    }
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_child_fd >= 0) {
      (void)close(stdout_child_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    if (stderr_child_fd >= 0) {
      (void)close(stderr_child_fd);
    }
    if (stderr_parent_fd >= 0) {
      (void)close(stderr_parent_fd);
    }
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  child_pid = fork();
  if (child_pid < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: fork failed");
    (void)close(error_pipe_fds[0]);
    (void)close(error_pipe_fds[1]);
    if (stdin_child_fd >= 0) {
      (void)close(stdin_child_fd);
    }
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_child_fd >= 0) {
      (void)close(stdout_child_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    if (stderr_child_fd >= 0) {
      (void)close(stderr_child_fd);
    }
    if (stderr_parent_fd >= 0) {
      (void)close(stderr_parent_fd);
    }
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  if (child_pid == 0) {
    (void)close(error_pipe_fds[0]);
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    if (stderr_parent_fd >= 0) {
      (void)close(stderr_parent_fd);
    }
    n_process_child_run(options, program, error_pipe_fds[1], stdin_child_fd, stdout_child_fd, stderr_child_fd);
    /* n_process_child_run never returns -- it always execve's or _exit(127)'s. */
  }

  /* Parent, from here on. */
  (void)close(error_pipe_fds[1]);
  if (stdin_child_fd >= 0) {
    (void)close(stdin_child_fd);
  }
  if (stdout_child_fd >= 0) {
    (void)close(stdout_child_fd);
  }
  if (stderr_child_fd >= 0) {
    (void)close(stderr_child_fd);
  }

  /* Blocks until the child either exec's (pipe closes via O_CLOEXEC, read returns 0) or reports
     a setup/exec errno -- both happen within microseconds of fork, never an open-ended wait. */
  bytes_read = read(error_pipe_fds[0], &child_errno, NEXUS_SIZEOF(child_errno));
  (void)close(error_pipe_fds[0]);

  if (bytes_read > 0) {
    /* The child reported a setup or exec failure and has already _exit(127)'d; reap it now so it
       doesn't linger as a zombie the caller was never given a handle to reap. */
    (void)waitpid(child_pid, NULL, 0);
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    if (stderr_parent_fd >= 0) {
      (void)close(stderr_parent_fd);
    }
    error =
        _nexus_program_errors_from_errno_create(child_errno, __FILE__, __LINE__, "process_spawn: the child failed to start '%s'", options->argv[0]);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  pidfd = n_process_pidfd_open(child_pid);
  if (pidfd < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_spawn: pidfd_open failed for pid %ld", (long)child_pid);
    /* The child is already running and has exec'd successfully; this process just can't track it
       race-free going forward. Leaving it running (not killing it) is the same destroy-never-kills
       guarantee nexus_process_destroy makes -- a spawn that can't hand back a usable handle still
       must not silently kill what it started. */
    if (stdin_parent_fd >= 0) {
      (void)close(stdin_parent_fd);
    }
    if (stdout_parent_fd >= 0) {
      (void)close(stdout_parent_fd);
    }
    if (stderr_parent_fd >= 0) {
      (void)close(stderr_parent_fd);
    }
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  process                     = (NexusProcess *)nexus_memory_allocate(NEXUS_SIZEOF(*process));
  process->pid                = child_pid;
  process->pidfd              = pidfd;
  process->stdin_fd           = stdin_parent_fd;
  process->stdout_fd          = stdout_parent_fd;
  process->stderr_fd          = stderr_parent_fd;
  process->stdin_piped        = stdin_parent_fd >= 0 ? TRUE : FALSE;
  process->stdout_piped       = stdout_parent_fd >= 0 ? TRUE : FALSE;
  process->stderr_piped       = stderr_parent_fd >= 0 ? TRUE : FALSE;
  process->has_exited         = FALSE;
  process->exit_status.kind   = NEXUS_PROCESS_EXIT_NORMAL;
  process->exit_status.detail = 0;

  *out_process = process;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

int32 nexus_process_id_get(const NexusProcess *process) {
  int32 pid;
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_id_get");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_id_get: process must not be NULL");
  pid = (int32)process->pid;
  NEXUS_PROGRAM_CONTEXT_POP();
  return pid;
}

int32 nexus_process_stdin_fd_get(const NexusProcess *process) {
  int32 descriptor;
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_stdin_fd_get");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_stdin_fd_get: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(process->stdin_fd >= 0, "process_stdin_fd_get: process's stdin was not spawned with NEXUS_PROCESS_STREAM_PIPE");
  descriptor = (int32)process->stdin_fd;
  NEXUS_PROGRAM_CONTEXT_POP();
  return descriptor;
}

int32 nexus_process_stdout_fd_get(const NexusProcess *process) {
  int32 descriptor;
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_stdout_fd_get");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_stdout_fd_get: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(process->stdout_fd >= 0, "process_stdout_fd_get: process's stdout was not spawned with NEXUS_PROCESS_STREAM_PIPE");
  descriptor = (int32)process->stdout_fd;
  NEXUS_PROGRAM_CONTEXT_POP();
  return descriptor;
}

/* Summary: poll, gone on with for the time still left when a handled signal interrupts it. */
static int n_process_targets_poll(struct pollfd *targets, nfds_t count, int32 timeout_milliseconds) {
  NexusTime deadline  = nexus_time_get_monotonic();
  int       remaining = timeout_milliseconds < 0 ? -1 : (int)timeout_milliseconds;
  int       result;

  if (timeout_milliseconds > 0) {
    deadline = nexus_time_add_duration(deadline, nexus_time_duration_from_milliseconds(timeout_milliseconds));
  }

  for (;;) {
    result = poll(targets, count, remaining);

    if (result >= 0 || errno != EINTR) {
      break;
    }

    if (timeout_milliseconds > 0) {
      remaining = (int)nexus_time_timeout_ms_get(deadline);
    }
  }

  return result;
}

/*
Summary: reaps process via waitid(P_PIDFD, ...) and fills its cached exit status. Only called
  once pidfd has actually indicated the child is exited/exiting -- waitid here never blocks.
*/
static NexusError *n_process_reap(NexusProcess *process) {
  siginfo_t   info;
  NexusError *error;

  info.si_pid = 0;
  if (waitid(P_PIDFD, (id_t)process->pidfd, &info, WEXITED) != 0 || info.si_pid == 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_reap: waitid failed for pid %ld", (long)process->pid);
    return error;
  }

  if (info.si_code == CLD_EXITED) {
    process->exit_status.kind   = NEXUS_PROCESS_EXIT_NORMAL;
    process->exit_status.detail = info.si_status;
  } else {
    process->exit_status.kind   = NEXUS_PROCESS_EXIT_SIGNALED;
    process->exit_status.detail = info.si_status;
  }
  process->has_exited = TRUE;
  return &nexus_program_errors_success;
}

NexusError *nexus_process_poll(NexusProcess *process, NexusProcessExitStatus *out_status, boolean *out_has_exited) {
  struct pollfd poll_target;
  int           poll_result;
  NexusError   *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_poll");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_poll: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_status != NULL, "process_poll: out_status must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_has_exited != NULL, "process_poll: out_has_exited must not be NULL");

  if (process->has_exited) {
    *out_status     = process->exit_status;
    *out_has_exited = TRUE;
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  poll_target.fd     = process->pidfd;
  poll_target.events = POLLIN;
  poll_result        = n_process_targets_poll(&poll_target, 1, 0);
  if (poll_result < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_poll: poll failed for pid %ld", (long)process->pid);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  if (poll_result == 0) {
    *out_has_exited = FALSE;
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  error = n_process_reap(process);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  *out_status     = process->exit_status;
  *out_has_exited = TRUE;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_process_wait(NexusProcess *process, int32 timeout_milliseconds, NexusProcessExitStatus *out_status, boolean *out_has_exited) {
  struct pollfd poll_target;
  int           poll_result;
  NexusError   *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_wait");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_wait: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_status != NULL, "process_wait: out_status must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_has_exited != NULL, "process_wait: out_has_exited must not be NULL");

  if (process->has_exited) {
    *out_status     = process->exit_status;
    *out_has_exited = TRUE;
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  poll_target.fd     = process->pidfd;
  poll_target.events = POLLIN;
  poll_result        = n_process_targets_poll(&poll_target, 1, timeout_milliseconds);
  if (poll_result < 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_wait: poll failed for pid %ld", (long)process->pid);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  if (poll_result == 0) {
    *out_has_exited = FALSE;
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  error = n_process_reap(process);
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }
  *out_status     = process->exit_status;
  *out_has_exited = TRUE;
  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

/*
Summary: appends [data, data + size) to list (element_size 1) -- list_append_uninitialized bumps
  the length by one element at a time (no bulk-append exists on NexusDataList today), so this
  reserves once up front to guarantee no reallocation happens mid-loop, then the per-byte calls
  are pure bump-and-copy. Not a hot path: bounded by pipe throughput, not called per-frame.
*/
static void n_process_buffer_append(NexusDataList *list, const byte *data, uint_large size) {
  uint_large i;
  void      *slot;

  if (size == 0) {
    return;
  }
  nexus_data_list_reserve(list, nexus_data_list_length_get(list) + size);
  for (i = 0; i < size; i++) {
    slot          = nexus_data_list_append_uninitialized(list);
    *(byte *)slot = data[i];
  }
}

NexusError *nexus_process_communicate(NexusProcess *process, const void *stdin_data, uint_large stdin_size, NexusDataList *out_stdout,
                                      NexusDataList *out_stderr, int32 timeout_milliseconds, NexusProcessExitStatus *out_status,
                                      boolean *out_has_exited) {
  struct pollfd poll_targets[4];
  nfds_t        poll_count;
  int           stdin_index;
  int           stdout_index;
  int           stderr_index;
  int           pidfd_index;
  uint_large    stdin_written;
  byte          read_buffer[4096];
  ssize_t       io_result;
  int           poll_result;
  NexusError   *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_communicate");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_communicate: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_status != NULL, "process_communicate: out_status must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(out_has_exited != NULL, "process_communicate: out_has_exited must not be NULL");
  NEXUS_PROGRAM_PRECONDITION((out_stdout != NULL) == (process->stdout_piped != FALSE),
                             "process_communicate: out_stdout must be given if and only if stdout_mode was NEXUS_PROCESS_STREAM_PIPE");
  NEXUS_PROGRAM_PRECONDITION((out_stderr != NULL) == (process->stderr_piped != FALSE),
                             "process_communicate: out_stderr must be given if and only if stderr_mode was NEXUS_PROCESS_STREAM_PIPE");
  NEXUS_PROGRAM_PRECONDITION(stdin_size == 0 || process->stdin_piped,
                             "process_communicate: stdin_data/stdin_size given but stdin_mode was not NEXUS_PROCESS_STREAM_PIPE");

  if (process->has_exited) {
    *out_status     = process->exit_status;
    *out_has_exited = TRUE;
    NEXUS_PROGRAM_CONTEXT_POP();
    return &nexus_program_errors_success;
  }

  stdin_written = 0;

  for (;;) {
    poll_count   = 0;
    stdin_index  = -1;
    stdout_index = -1;
    stderr_index = -1;

    if (process->stdin_fd >= 0 && stdin_written < stdin_size) {
      stdin_index                     = (int)poll_count;
      poll_targets[poll_count].fd     = process->stdin_fd;
      poll_targets[poll_count].events = POLLOUT;
      poll_count++;
    }
    if (process->stdout_fd >= 0) {
      stdout_index                    = (int)poll_count;
      poll_targets[poll_count].fd     = process->stdout_fd;
      poll_targets[poll_count].events = POLLIN;
      poll_count++;
    }
    if (process->stderr_fd >= 0) {
      stderr_index                    = (int)poll_count;
      poll_targets[poll_count].fd     = process->stderr_fd;
      poll_targets[poll_count].events = POLLIN;
      poll_count++;
    }
    pidfd_index                     = (int)poll_count;
    poll_targets[poll_count].fd     = process->pidfd;
    poll_targets[poll_count].events = POLLIN;
    poll_count++;

    poll_result = n_process_targets_poll(poll_targets, poll_count, timeout_milliseconds);
    if (poll_result < 0) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_communicate: poll failed for pid %ld", (long)process->pid);
      NEXUS_PROGRAM_CONTEXT_POP();
      return error;
    }
    if (poll_result == 0) {
      *out_has_exited = FALSE;
      NEXUS_PROGRAM_CONTEXT_POP();
      return &nexus_program_errors_success;
    }

    if (stdin_index >= 0 && (poll_targets[stdin_index].revents & (POLLOUT | POLLERR)) != 0) {
      io_result = write(process->stdin_fd, (const byte *)stdin_data + stdin_written, stdin_size - stdin_written);
      if (io_result < 0) {
        if (errno == EPIPE) {
          /* The child stopped reading its stdin -- not a failure of this call; see Description. */
          (void)close(process->stdin_fd);
          process->stdin_fd = -1;
        } else {
          error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_communicate: writing stdin failed for pid %ld", (long)process->pid);
          NEXUS_PROGRAM_CONTEXT_POP();
          return error;
        }
      } else {
        stdin_written += (uint_large)io_result;
        if (stdin_written >= stdin_size) {
          (void)close(process->stdin_fd);
          process->stdin_fd = -1;
        }
      }
    }

    if (stdout_index >= 0 && (poll_targets[stdout_index].revents & (POLLIN | POLLHUP | POLLERR)) != 0) {
      io_result = read(process->stdout_fd, read_buffer, NEXUS_SIZEOF(read_buffer));
      if (io_result < 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_communicate: reading stdout failed for pid %ld", (long)process->pid);
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }
      if (io_result == 0) {
        (void)close(process->stdout_fd);
        process->stdout_fd = -1;
      } else {
        n_process_buffer_append(out_stdout, read_buffer, (uint_large)io_result);
      }
    }

    if (stderr_index >= 0 && (poll_targets[stderr_index].revents & (POLLIN | POLLHUP | POLLERR)) != 0) {
      io_result = read(process->stderr_fd, read_buffer, NEXUS_SIZEOF(read_buffer));
      if (io_result < 0) {
        error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_communicate: reading stderr failed for pid %ld", (long)process->pid);
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }
      if (io_result == 0) {
        (void)close(process->stderr_fd);
        process->stderr_fd = -1;
      } else {
        n_process_buffer_append(out_stderr, read_buffer, (uint_large)io_result);
      }
    }

    if ((poll_targets[pidfd_index].revents & POLLIN) != 0 && process->stdout_fd < 0 && process->stderr_fd < 0) {
      /* The child has exited and every piped stream it had is fully drained. */
      error = n_process_reap(process);
      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        NEXUS_PROGRAM_CONTEXT_POP();
        return error;
      }
      *out_status     = process->exit_status;
      *out_has_exited = TRUE;
      NEXUS_PROGRAM_CONTEXT_POP();
      return &nexus_program_errors_success;
    }
  }
}

NexusError *nexus_process_signal(NexusProcess *process, NexusProcessSignal signal) {
  int         native_signal;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_signal");
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_signal: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(signal < NEXUS_PROCESS_SIGNAL_COUNT, "process_signal: invalid NexusProcessSignal: %d", (int)signal);

  native_signal = n_process_native_signal_number_get(signal);
  if (n_process_pidfd_send_signal(process->pidfd, native_signal) != 0) {
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_signal: pidfd_send_signal failed for pid %ld", (long)process->pid);
    NEXUS_PROGRAM_CONTEXT_POP();
    return error;
  }

  NEXUS_PROGRAM_CONTEXT_POP();
  return &nexus_program_errors_success;
}

NexusError *nexus_process_group_signal(NexusProcess *process, NexusProcessSignal signal) {
  int         native_signal;
  NexusError *error;

  NEXUS_PROGRAM_CONTEXT_PUSH(N_PROCESS_GROUP_SIGNAL_CONTEXT);
  NEXUS_PROGRAM_PRECONDITION(process != NULL, "process_group_signal: process must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(signal < NEXUS_PROCESS_SIGNAL_COUNT, "process_group_signal: invalid NexusProcessSignal: %d", (int)signal);

  native_signal = n_process_native_signal_number_get(signal);

  if (kill(-process->pid, native_signal) != 0) {
    /* No group yet: the child has not made it, so it has started nothing either. */
    if (errno != ESRCH || process->has_exited || n_process_pidfd_send_signal(process->pidfd, native_signal) != 0) {
      error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("process_group_signal: kill failed for group %ld", (long)process->pid);
      NEXUS_PROGRAM_CONTEXT_POP();

      return error;
    }

    /* It may have made the group meanwhile; what is in it is reached too. */
    (void)kill(-process->pid, native_signal);
  }

  NEXUS_PROGRAM_CONTEXT_POP();

  return &nexus_program_errors_success;
}

void nexus_process_destroy(NexusProcess *process) {
  if (process == NULL) {
    return;
  }

  (void)close(process->pidfd);
  if (process->stdin_fd >= 0) {
    (void)close(process->stdin_fd);
  }
  if (process->stdout_fd >= 0) {
    (void)close(process->stdout_fd);
  }
  if (process->stderr_fd >= 0) {
    (void)close(process->stderr_fd);
  }
  nexus_memory_deallocate(process);
}

NexusProcessEnvironment *nexus_process_environment_create_inherited(void) {
  NexusProcessEnvironment *environment;
  char                   **variable;

  environment = nexus_process_environment_create();

  /* environ is NULL after clearenv(), which is an empty environment, not an error. */
  if (environ != NULL) {
    for (variable = environ; *variable != NULL; variable++) {
      n_process_entries_append(environment->entries, n_process_text_copy(*variable, (uint_large)nexus_strings_string_length_get(*variable)));
    }
  }

  return environment;
}

#else

NexusError *nexus_process_spawn(const NexusProcessSpawnOptions *options, NexusProcess **out_process) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_spawn");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_spawn");
}
int32 nexus_process_id_get(const NexusProcess *process) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_id_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_id_get");
}
int32 nexus_process_stdin_fd_get(const NexusProcess *process) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_stdin_fd_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_stdin_fd_get");
}
int32 nexus_process_stdout_fd_get(const NexusProcess *process) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_stdout_fd_get");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_stdout_fd_get");
}
NexusError *nexus_process_poll(NexusProcess *process, NexusProcessExitStatus *out_status, boolean *out_has_exited) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_poll");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_poll");
}
NexusError *nexus_process_wait(NexusProcess *process, int32 timeout_milliseconds, NexusProcessExitStatus *out_status, boolean *out_has_exited) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_wait");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_wait");
}
NexusError *nexus_process_communicate(NexusProcess *process, const void *stdin_data, uint_large stdin_size, NexusDataList *out_stdout,
                                      NexusDataList *out_stderr, int32 timeout_milliseconds, NexusProcessExitStatus *out_status,
                                      boolean *out_has_exited) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_communicate");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_communicate");
}
NexusError *nexus_process_signal(NexusProcess *process, NexusProcessSignal signal) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_signal");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_signal");
}
NexusError *nexus_process_group_signal(NexusProcess *process, NexusProcessSignal signal) {
  NEXUS_PROGRAM_CONTEXT_PUSH(N_PROCESS_GROUP_SIGNAL_CONTEXT);
  NEXUS_PLATFORM_UNSUPPORTED_RAISE(N_PROCESS_GROUP_SIGNAL_OPERATION);
}
void nexus_process_destroy(NexusProcess *process) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_destroy");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_destroy");
}
NexusProcessEnvironment *nexus_process_environment_create_inherited(void) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_process_environment_create_inherited");
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("process_environment_create_inherited");
}

#endif
