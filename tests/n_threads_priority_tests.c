#ifdef _WIN32
#  include <windows.h>
#endif

#include <nexus.h>

/* Nexus reports no priority, so the test asks the operating system. */
#if NEXUS_PLATFORM_LINUX
#  include <sys/resource.h>
#elif NEXUS_PLATFORM_MACOS
#  include <pthread/qos.h>
#endif

typedef struct NThreadsPriorityWorker {
  NexusSemaphore *started; /* posted once the worker has read its starting priority */
  NexusSemaphore *resume;  /* the worker waits here until the test lets it finish */
  boolean         lowers;
  int             before;
  int             after;
} NThreadsPriorityWorker;

static int n_threads_priority_read(void) {
#if NEXUS_PLATFORM_LINUX
  return getpriority(PRIO_PROCESS, 0);
#elif NEXUS_PLATFORM_WINDOWS
  return GetThreadPriority(GetCurrentThread());
#else
  return (int)qos_class_self();
#endif
}

static void n_threads_priority_work(void *user_data) {
  NThreadsPriorityWorker *worker;

  worker         = (NThreadsPriorityWorker *)user_data;
  worker->before = n_threads_priority_read();

  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_post(worker->started));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_wait(worker->resume));

  if (worker->lowers) {
    NEXUS_PROGRAM_CHECK(nexus_threads_priority_lower());
    /* A second call leaves the thread where the first put it. */
    NEXUS_PROGRAM_CHECK(nexus_threads_priority_lower());
  }

  worker->after = n_threads_priority_read();
}

int main(void) {
  NThreadsPriorityWorker lowering;
  NThreadsPriorityWorker sibling;
  NexusThread           *lowering_thread;
  NexusThread           *sibling_thread;
  int                    own;

#if NEXUS_PLATFORM_LINUX
  const int low = 19;
#elif NEXUS_PLATFORM_WINDOWS
  const int low = THREAD_PRIORITY_LOWEST;
#else
  const int low = (int)QOS_CLASS_UTILITY;
#endif

  own             = n_threads_priority_read();
  lowering.lowers = TRUE;
  sibling.lowers  = FALSE;

  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_create(&lowering.started, 0U));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_create(&lowering.resume, 0U));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_create(&sibling.started, 0U));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_create(&sibling.resume, 0U));

  NEXUS_PROGRAM_CHECK(nexus_threads_create(&sibling_thread, n_threads_priority_work, &sibling));
  NEXUS_PROGRAM_CHECK(nexus_threads_create(&lowering_thread, n_threads_priority_work, &lowering));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_wait(sibling.started));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_wait(lowering.started));

  /* The sibling reads its priority again only after the other thread has lowered its own. */
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_post(lowering.resume));
  NEXUS_PROGRAM_CHECK(nexus_threads_join(lowering_thread));
  NEXUS_PROGRAM_CHECK(nexus_threads_semaphore_post(sibling.resume));
  NEXUS_PROGRAM_CHECK(nexus_threads_join(sibling_thread));

  NEXUS_PROGRAM_ASSERT_ALWAYS(lowering.after == low, "the lowering thread must run at low priority");
  NEXUS_PROGRAM_ASSERT_ALWAYS(sibling.after == sibling.before, "a sibling thread must keep its priority");
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_threads_priority_read() == own, "the creating thread must keep its priority");

  nexus_threads_semaphore_destroy(lowering.started);
  nexus_threads_semaphore_destroy(lowering.resume);
  nexus_threads_semaphore_destroy(sibling.started);
  nexus_threads_semaphore_destroy(sibling.resume);

  return 0;
}
