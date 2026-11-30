/*
The platform-unsupported raiser is deliberately independent of Nexus's
assertion and error reporters: either system may need it while its own
platform-specific support is unavailable.
*/
#include "../nexus.h"

#include <errno.h>
#include <stdlib.h>

#if NEXUS_PLATFORM_POSIX
#  include <fcntl.h>
#  include <sys/poll.h>
#  include <unistd.h>
#endif

void _nexus_platform_unsupported_raise(const char *operation, const char *file, uint32 line) {
  const char *operation_description;
  const char *source_file;

  operation_description = operation != NULL ? operation : "unspecified platform-dependent operation";
  source_file           = file != NULL ? file : "<unknown>";

  /* Use the internal panic rather than the wrapper since we provide the source file+line rather than our own. */
  _nexus_program_panic("Nexus unsupported platform operation: %s", source_file, line, operation_description);
  abort();
}

NexusError *nexus_platform_descriptor_wait_readable(int32 descriptor, int32 timeout_ms, boolean *out_readable) {
#if NEXUS_PLATFORM_POSIX
  struct pollfd entry;
  int64         deadline;
  int64         remaining;
  int           timeout;
  int           result;

  NEXUS_PROGRAM_PRECONDITION(descriptor >= 0 && timeout_ms >= -1, "platform_descriptor_wait_readable: invalid descriptor/timeout");
  NEXUS_PROGRAM_PRECONDITION(out_readable != NULL, "platform_descriptor_wait_readable: NULL output");

  *out_readable = FALSE;
  deadline      = 0;
  timeout       = (int)timeout_ms;

  if (timeout_ms > 0) {
    deadline = (int64)nexus_time_get_monotonic().time + ((int64)timeout_ms * 1000000LL);
  }

  for (;;) {
    entry.fd      = (int)descriptor;
    entry.events  = POLLIN;
    entry.revents = 0;
    result        = poll(&entry, 1U, timeout);

    if (result >= 0) {
      break;
    }

    if (errno != EINTR) {
      return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_wait_readable: poll failed");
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

    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("platform_descriptor_wait_readable: descriptor is not open");
  }

  *out_readable = result > 0;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  (void)descriptor;
  (void)timeout_ms;
  (void)out_readable;
  NEXUS_PLATFORM_UNSUPPORTED_RAISE("nexus_platform_descriptor_wait_readable");
#endif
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
