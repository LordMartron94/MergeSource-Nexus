#include <nexus.h>

#define CHECK(condition) NEXUS_PROGRAM_ASSERT_ALWAYS((condition), "%s", #condition)

#if NEXUS_ARCH == NEXUS_ARCH_X86_64
typedef struct NPlatformTestUnderflow {
  NexusSemaphore *finished;
  boolean         flushed;
} NPlatformTestUnderflow;

/* Volatile, so that each product is computed where it is written. */
static volatile real64 n_platform_test_small  = 1.0e-300;
static volatile real64 n_platform_test_factor = 1.0e-10;

static boolean n_platform_test_is_flushing(void) {
  return n_platform_test_small * n_platform_test_factor == 0;
}

static void n_platform_test_job(void *user_data) {
  NPlatformTestUnderflow *underflow = (NPlatformTestUnderflow *)user_data;

  underflow->flushed = n_platform_test_is_flushing();
  CHECK(nexus_threads_semaphore_post(underflow->finished)->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code);
}

/* The job is awaited on a semaphore rather than the group, so that a worker has to run it. */
static boolean n_platform_test_worker_is_flushing(NexusThreadsPool *pool) {
  NPlatformTestUnderflow underflow;

  underflow.flushed = FALSE;
  CHECK(nexus_threads_semaphore_create(&underflow.finished, 0U)->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code);
  nexus_threads_pool_job_submit(pool, NULL, n_platform_test_job, &underflow);
  CHECK(nexus_threads_semaphore_wait(underflow.finished)->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code);
  nexus_threads_semaphore_destroy(underflow.finished);
  return underflow.flushed;
}
#endif

int main(void) {
#if NEXUS_ARCH == NEXUS_ARCH_X86_64
  volatile real64   denormal = 1.0e-310;
  volatile real64   large    = 1.0e10;
  NexusThreadsPool *pool;
  uint32            outer;
  uint32            inner;

  CHECK(!n_platform_test_is_flushing() && denormal * large > 0);
  CHECK(nexus_threads_pool_create(1U, &pool)->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code);

  outer = nexus_platform_denormal_policy_push(NDP_FLUSH);
  CHECK(n_platform_test_is_flushing() && denormal * large == 0);
  /* The worker was started before the push, and still follows the submitter. */
  CHECK(n_platform_test_worker_is_flushing(pool));
  inner = nexus_platform_denormal_policy_push(NDP_PRESERVE);
  CHECK(n_platform_test_is_flushing());
  nexus_platform_denormal_policy_pop(inner);
  inner = nexus_platform_denormal_policy_push(NDP_GRADUAL);
  CHECK(!n_platform_test_is_flushing() && denormal * large > 0);
  CHECK(!n_platform_test_worker_is_flushing(pool));
  nexus_platform_denormal_policy_pop(inner);
  CHECK(n_platform_test_is_flushing());
  nexus_platform_denormal_policy_pop(outer);
  CHECK(!n_platform_test_is_flushing() && denormal * large > 0);
  CHECK(!n_platform_test_worker_is_flushing(pool));

  nexus_threads_pool_destroy(pool);
#else
  nexus_platform_denormal_policy_pop(nexus_platform_denormal_policy_push(NDP_FLUSH));
#endif

  return 0;
}
