#ifdef _WIN32
#  include <windows.h>
#endif

#include "../nexus.h" /* IWYU pragma: keep */

#ifdef NEXUS_PLATFORM_WINDOWS

NexusError *nexus_threads_priority_lower(void) {
  if (!SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_THREADS_ERROR_PRIORITY_NOT_LOWERED, "SetThreadPriority failed with error %lu",
                                       (unsigned long)GetLastError());
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#endif
