#include "../nexus.h" /* IWYU pragma: keep */

#ifdef NEXUS_PLATFORM_MACOS
#  include <pthread/qos.h>

NexusError *nexus_threads_priority_lower(void) {
  int result;

  /* Utility, not background: background also throttles the thread's disk and network use. */
  result = pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);

  if (result != 0) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_THREADS_ERROR_PRIORITY_NOT_LOWERED, "pthread_set_qos_class_self_np failed with error %d", result);
  }

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

#endif
