#include "../nexus.h"

#ifdef NEXUS_PLATFORM_LINUX
#  include <errno.h>
#  include <sys/resource.h>

/* The highest nice value: the smallest share of a contended processor that still makes progress. */
#  define N_THREADS_PRIORITY_NICE_LOW 19

NexusError *nexus_threads_priority_lower(void) {
  /* Unlike what POSIX says, Linux keeps a nice value per thread, and 0 names the calling one. */
  if (setpriority(PRIO_PROCESS, 0, N_THREADS_PRIORITY_NICE_LOW) != 0) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_THREADS_ERROR_PRIORITY_NOT_LOWERED, "setpriority failed with errno %d", errno);
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#endif
