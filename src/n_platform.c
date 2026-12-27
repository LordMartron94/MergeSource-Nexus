/*
The platform-unsupported raiser is deliberately independent of Nexus's
assertion and error reporters: either system may need it while its own
platform-specific support is unavailable.
*/
#include "../nexus.h"

#include <errno.h>
#include <stdlib.h>

/* MXCSR bit 15 flushes denormal results to zero, bit 6 reads denormal operands as zero. */
#define N_PLATFORM_DENORMAL_FLUSH_BITS 0x8040U
#if (NEXUS_ARCH == NEXUS_ARCH_X86_64 || NEXUS_ARCH == NEXUS_ARCH_X86_32) && defined(__GNUC__) && defined(__SSE2__)
#  define N_PLATFORM_HAS_MXCSR 1
#else
#  define N_PLATFORM_HAS_MXCSR 0
#endif

#if NEXUS_PLATFORM_POSIX
#  include <fcntl.h>
#  include <pthread.h>
#  include <signal.h>
#  include <sys/poll.h>
#  include <unistd.h>
#endif

void _nexus_platform_unsupported_raise(const char *operation, const char *file, uint32 line) {
  const char *operation_description;
  const char *source_file;

  operation_description = operation != NULL ? operation : "unspecified platform-dependent operation";
  source_file           = file != NULL ? file : "<unknown>";

  /* Use the internal panic rather than the wrapper since we provide the source file+line rather than our own. */
  _nexus_program_panic(source_file, line, "Nexus unsupported platform operation: %s", operation_description);
  abort();
}

#if NEXUS_PLATFORM_POSIX
#  define N_PLATFORM_EVENTS_READ  POLLIN
#  define N_PLATFORM_EVENTS_WRITE POLLOUT
#else
#  define N_PLATFORM_EVENTS_READ  0
#  define N_PLATFORM_EVENTS_WRITE 0
#endif

#define N_PLATFORM_WAIT_OPERATION "nexus_platform_descriptor_wait"

static NexusError *_n_platform_descriptor_wait(int32 descriptor, int32 timeout_ms, short events, boolean *out_ready) {
#if NEXUS_PLATFORM_POSIX
  struct pollfd entry;
  int64         deadline;
  int64         remaining;
  int           timeout;
  int           result;

  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0 && timeout_ms >= -1, "platform_descriptor_wait: invalid descriptor/timeout");
  NEXUS_PROGRAM_PRECONDITION(out_ready != NULL, "platform_descriptor_wait: NULL output");

  *out_ready = FALSE;
  deadline   = 0;
  timeout    = (int)timeout_ms;

  if (timeout_ms > 0) {
    deadline = (int64)nexus_time_get_monotonic().time + ((int64)timeout_ms * 1000000LL);
  }

  for (;;) {
    entry.fd      = (int)descriptor;
    entry.events  = events;
    entry.revents = 0;
    result        = poll(&entry, 1U, timeout);

    if (result >= 0) {
      break;
    }

    if (errno != EINTR) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_wait: poll failed");
    }

    if (timeout_ms == 0) {
      return NEXUS_PROGRAM_ERROR_SUCCESS();
    }

    /* A signal interrupted a timed wait: continue for what is left of it. */
    if (timeout_ms > 0) {
      remaining = deadline - (int64)nexus_time_get_monotonic().time;

      if (remaining <= 0) {
        return NEXUS_PROGRAM_ERROR_SUCCESS();
      }

      timeout = (int)((remaining + 999999LL) / 1000000LL);
    }
  }

  if (result > 0 && (entry.revents & POLLNVAL) != 0) {
    errno = EBADF;

    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_wait: descriptor is not open");
  }

  *out_ready = result > 0;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)descriptor;
  (void)timeout_ms;
  (void)events;
  (void)out_ready;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE(N_PLATFORM_WAIT_OPERATION);
#endif
}

NexusError *nexus_platform_descriptor_wait_readable(int32 descriptor, int32 timeout_ms, boolean *out_readable) {
  return _n_platform_descriptor_wait(descriptor, timeout_ms, N_PLATFORM_EVENTS_READ, out_readable);
}

NexusError *nexus_platform_descriptor_wait_writable(int32 descriptor, int32 timeout_ms, boolean *out_writable) {
  return _n_platform_descriptor_wait(descriptor, timeout_ms, N_PLATFORM_EVENTS_WRITE, out_writable);
}

NexusError *nexus_platform_descriptor_close(int32 descriptor) {
#if NEXUS_PLATFORM_POSIX
  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0, "platform_descriptor_close: invalid descriptor");

  /* Linux releases the descriptor even when close is interrupted, so a retry could close someone else's. */
  if (close((int)descriptor) != 0 && errno != EINTR) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_close: close failed");
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)descriptor;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_close");
#endif
}

NexusError *nexus_platform_descriptor_duplicate(int32 descriptor, int32 *out_descriptor) {
#if NEXUS_PLATFORM_POSIX
  int copy;

  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0, "platform_descriptor_duplicate: invalid descriptor");
  NEXUS_PROGRAM_PRECONDITION(out_descriptor != NULL, "platform_descriptor_duplicate: NULL output");

  *out_descriptor = -1;
  copy            = fcntl((int)descriptor, F_DUPFD_CLOEXEC, 0);

  if (copy < 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_duplicate: fcntl failed");
  }

  *out_descriptor = (int32)copy;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)descriptor;
  (void)out_descriptor;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_duplicate");
#endif
}

NexusError *nexus_platform_descriptor_pipe_create(int32 *out_read, int32 *out_write) {
#if NEXUS_PLATFORM_POSIX
  int ends[2];

  NEXUS_PROGRAM_PRECONDITION(out_read != NULL && out_write != NULL, "platform_descriptor_pipe_create: NULL outputs");

  *out_read  = -1;
  *out_write = -1;

  if (pipe2(ends, O_CLOEXEC) != 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_pipe_create: pipe2 failed");
  }

  *out_read  = (int32)ends[0];
  *out_write = (int32)ends[1];

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)out_read;
  (void)out_write;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_pipe_create");
#endif
}

NexusError *nexus_platform_descriptor_read(int32 descriptor, byte *buffer, uint_large capacity, uint_large *out_taken, boolean *out_ended) {
#if NEXUS_PLATFORM_POSIX
  ssize_t taken;

  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0 && buffer != NULL && capacity > 0U, "platform_descriptor_read: invalid arguments");
  NEXUS_PROGRAM_PRECONDITION(out_taken != NULL && out_ended != NULL, "platform_descriptor_read: NULL outputs");

  *out_taken = 0U;
  *out_ended = FALSE;

  do {
    taken = read((int)descriptor, buffer, (size_t)capacity);
  } while (taken < 0 && errno == EINTR);

  if (taken < 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_read: read failed");
  }

  *out_taken = (uint_large)taken;
  *out_ended = taken == 0 ? TRUE : FALSE;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)descriptor;
  (void)buffer;
  (void)capacity;
  (void)out_taken;
  (void)out_ended;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_read");
#endif
}

NexusError *nexus_platform_descriptor_write(int32 descriptor, const byte *bytes, uint_large length, uint_large *out_given) {
#if NEXUS_PLATFORM_POSIX
  sigset_t    blocked;
  sigset_t    before;
  sigset_t    pending;
  NexusError *error;
  uint_large  given;
  int         saved;

  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0 && (bytes != NULL || length == 0U) && out_given != NULL, "platform_descriptor_write: invalid arguments");

  *out_given = 0U;
  error      = NEXUS_PROGRAM_ERROR_SUCCESS();
  given      = 0U;
  saved      = 0;

  /* A write to a pipe nobody reads raises SIGPIPE; hold it back for this thread and take it away again. */
  (void)sigemptyset(&blocked);
  (void)sigaddset(&blocked, SIGPIPE);
  (void)pthread_sigmask(SIG_BLOCK, &blocked, &before);

  while (given < length) {
    ssize_t written;

    written = write((int)descriptor, bytes + given, (size_t)(length - given));

    if (written < 0 && errno == EINTR) {
      continue;
    }

    if (written < 0) {
      saved = errno;
      break;
    }

    given += (uint_large)written;
  }

  if (saved == EPIPE) {
    (void)sigpending(&pending);

    if (sigismember(&pending, SIGPIPE) == 1) {
      struct timespec none;
      int             signal_number;

      none.tv_sec   = 0;
      none.tv_nsec  = 0;
      signal_number = sigtimedwait(&blocked, NULL, &none);
      (void)signal_number;
    }
  }

  (void)pthread_sigmask(SIG_SETMASK, &before, NULL);

  if (saved != 0) {
    errno = saved;
    error = NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_write: write failed");
  }

  *out_given = given;

  return error;
#else
  (void)descriptor;
  (void)bytes;
  (void)length;
  (void)out_given;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_write");
#endif
}

boolean nexus_platform_cpu_has(NexusCpuFeature feature) {
#if (NEXUS_ARCH == NEXUS_ARCH_X86_64 || NEXUS_ARCH == NEXUS_ARCH_X86_32) && defined(__GNUC__)
  switch (feature) {
  case NCF_AVX2:
    return (boolean)(__builtin_cpu_supports("avx2") != 0);
  case NCF_FMA:
    return (boolean)(__builtin_cpu_supports("fma") != 0);
  default:
    return FALSE;
  }
#else
  (void)feature;

  return FALSE;
#endif
}

/* The builtins rather than xmmintrin.h, which names the allocators Nexus poisons. */
uint32 nexus_platform_denormal_policy_push(NexusDenormalPolicy policy) {
#if N_PLATFORM_HAS_MXCSR
  uint32 previous_control = (uint32)__builtin_ia32_stmxcsr();

  if (policy == NDP_FLUSH) {
    __builtin_ia32_ldmxcsr(previous_control | N_PLATFORM_DENORMAL_FLUSH_BITS);
  } else if (policy == NDP_GRADUAL) {
    __builtin_ia32_ldmxcsr(previous_control & ~N_PLATFORM_DENORMAL_FLUSH_BITS);
  }

  return previous_control;
#else
  (void)policy;

  return 0U;
#endif
}

void nexus_platform_denormal_policy_pop(uint32 previous_control) {
#if N_PLATFORM_HAS_MXCSR
  uint32 control = (uint32)__builtin_ia32_stmxcsr();
  uint32 wanted  = (control & ~N_PLATFORM_DENORMAL_FLUSH_BITS) | (previous_control & N_PLATFORM_DENORMAL_FLUSH_BITS);

  if (wanted != control) {
    __builtin_ia32_ldmxcsr(wanted);
  }
#else
  (void)previous_control;
#endif
}
