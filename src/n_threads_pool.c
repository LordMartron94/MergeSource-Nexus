#include "../nexus.h"

#define N_THREADS_POOL_QUEUE_CAPACITY_INITIAL 64U

/* A parallel loop in progress, living on its caller's stack until every participant has left. */
typedef struct NThreadsPoolRange {
  NexusThreadsPoolRangeFunc function;
  void                     *user_data;
  uint_large                count;
  uint_large                grain;
  NexusAtomicUintLarge      next;

  uint32 joined; /* guarded by the pool's mutex */
  uint32 active; /* guarded by the pool's mutex */
} NThreadsPoolRange;

/* Either a job, or an invitation for one worker to join a loop. */
typedef struct NThreadsPoolEntry {
  NexusThreadsPoolJobFunc function;
  void                   *user_data;
  NexusThreadsPoolGroup  *group;
  NThreadsPoolRange      *range;
  uint32                  control; /* the submitter's floating-point control word */
} NThreadsPoolEntry;

struct NexusThreadsPool {
  NexusThread **threads;
  NexusMutex   *mutex;
  NexusCond    *work; /* entries were queued, or the pool is stopping */
  NexusCond    *done; /* a job or a loop participant finished, or a job was queued */

  NThreadsPoolEntry *queue; /* a ring, guarded by mutex, as is everything below */
  uint_large         capacity;
  uint_large         head;
  uint_large         length;
  uint32             worker_count;
  boolean            stopping;
};

static void n_threads_pool_check(NexusError *error) {
  if (error->code != NEXUS_PROGRAM_ERROR_SUCCESS()->code) {
    NEXUS_PROGRAM_PANIC_ERROR(error);
  }
}

static void n_threads_pool_push(NexusThreadsPool *pool, const NThreadsPoolEntry *entry) {
  NThreadsPoolEntry *queue;
  uint_large         index;

  NEXUS_PROGRAM_INVARIANT(pool->capacity > 0U, "threads_pool: the queue has no capacity");

  if (pool->length == pool->capacity) {
    queue = (NThreadsPoolEntry *)nexus_memory_allocate(pool->capacity * 2U * NEXUS_SIZEOF(*queue));

    for (index = 0U; index < pool->length; index++) {
      queue[index] = pool->queue[(pool->head + index) % pool->capacity];
    }

    nexus_memory_deallocate(pool->queue);
    pool->queue = queue;
    pool->head  = 0U;
    pool->capacity *= 2U;
  }

  pool->queue[(pool->head + pool->length) % pool->capacity] = *entry;
  pool->length++;
}

/* Removes the entry at a position counted from the head, keeping the order of the rest. */
static NThreadsPoolEntry n_threads_pool_remove(NexusThreadsPool *pool, uint_large position) {
  NThreadsPoolEntry entry;
  uint_large        index;

  entry = pool->queue[(pool->head + position) % pool->capacity];

  for (index = position; index > 0U; index--) {
    pool->queue[(pool->head + index) % pool->capacity] = pool->queue[(pool->head + index - 1U) % pool->capacity];
  }

  pool->head = (pool->head + 1U) % pool->capacity;
  pool->length--;

  return entry;
}

static void n_threads_pool_chunks_run(NThreadsPoolRange *range, uint32 participant) {
  uint_large begin;

  for (;;) {
#if NEXUS_ARCHITECTURE_BITS == 64
    begin = (uint_large)nexus_threads_atomic_uint64_add(&range->next, range->grain) - range->grain;
#else
    begin = (uint_large)nexus_threads_atomic_uint32_add(&range->next, (uint32)range->grain) - range->grain;
#endif

    if (begin >= range->count) {
      return;
    }

    range->function(begin, range->count - begin > range->grain ? begin + range->grain : range->count, participant, range->user_data);
  }
}

/* A job or a loop runs under the denormal setting of the thread that asked for it. */
static void n_threads_pool_entry_run(const NThreadsPoolEntry *entry, uint32 participant) {
  uint32 previous = nexus_platform_denormal_policy_push(NDP_PRESERVE);

  nexus_platform_denormal_policy_pop(entry->control);

  if (entry->range != NULL) {
    n_threads_pool_chunks_run(entry->range, participant);
  } else {
    entry->function(entry->user_data);
  }

  nexus_platform_denormal_policy_pop(previous);
}

static void n_threads_pool_work(void *user_data) {
  NexusThreadsPool *pool;
  NThreadsPoolEntry entry;
  uint32            participant;

  pool = (NexusThreadsPool *)user_data;
  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));

  for (;;) {
    while (pool->length == 0U && !pool->stopping) {
      n_threads_pool_check(nexus_threads_cond_wait(pool->work, pool->mutex));
    }

    if (pool->length == 0U) {
      break;
    }

    entry       = n_threads_pool_remove(pool, 0U);
    participant = 0U;

    if (entry.range != NULL) {
      participant = ++entry.range->joined;
      entry.range->active++;
    }

    n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));

    n_threads_pool_entry_run(&entry, participant);

    n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));

    if (entry.range != NULL) {
      entry.range->active--;
      n_threads_pool_check(nexus_threads_cond_broadcast(pool->done));
    } else if (entry.group != NULL) {
      entry.group->pending--;
      n_threads_pool_check(nexus_threads_cond_broadcast(pool->done));
    }
  }

  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
}

NexusError *nexus_threads_pool_create(uint32 worker_count, NexusThreadsPool **out_pool) {
  NexusThreadsPool *pool;
  NexusError       *error;
  uint32            started;
  uint32            index;
  uint32            processors;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_create");
  NEXUS_PROGRAM_PRECONDITION(out_pool != NULL, "threads_pool_create: out_pool must not be NULL");

  if (worker_count == 0U) {
    processors   = nexus_threads_processor_count_get();
    worker_count = processors > 1U ? processors - 1U : 1U;
  }

  pool               = (NexusThreadsPool *)nexus_memory_allocate(NEXUS_SIZEOF(*pool));
  pool->threads      = (NexusThread **)nexus_memory_allocate((uint_large)worker_count * NEXUS_SIZEOF(*pool->threads));
  pool->queue        = (NThreadsPoolEntry *)nexus_memory_allocate(N_THREADS_POOL_QUEUE_CAPACITY_INITIAL * NEXUS_SIZEOF(*pool->queue));
  pool->capacity     = N_THREADS_POOL_QUEUE_CAPACITY_INITIAL;
  pool->head         = 0U;
  pool->length       = 0U;
  pool->worker_count = worker_count;
  pool->stopping     = FALSE;
  pool->mutex        = NULL;
  pool->work         = NULL;
  pool->done         = NULL;
  started            = 0U;

  error = nexus_threads_mutex_create(&pool->mutex);

  if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code) {
    error = nexus_threads_cond_create(&pool->work);
  }

  if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code) {
    error = nexus_threads_cond_create(&pool->done);
  }

  while (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code && started < worker_count) {
    error = nexus_threads_create(&pool->threads[started], n_threads_pool_work, pool);

    if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code) {
      started++;
    }
  }

  if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code) {
    *out_pool = pool;
    NEXUS_PROGRAM_CONTEXT_POP();

    return error;
  }

  if (started > 0U) {
    n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));
    pool->stopping = TRUE;
    n_threads_pool_check(nexus_threads_cond_broadcast(pool->work));
    n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
  }

  for (index = 0U; index < started; index++) {
    n_threads_pool_check(nexus_threads_join(pool->threads[index]));
  }

  if (pool->done != NULL) {
    nexus_threads_cond_destroy(pool->done);
  }

  if (pool->work != NULL) {
    nexus_threads_cond_destroy(pool->work);
  }

  if (pool->mutex != NULL) {
    nexus_threads_mutex_destroy(pool->mutex);
  }

  nexus_memory_deallocate(pool->queue);
  nexus_memory_deallocate((void *)pool->threads);
  nexus_memory_deallocate(pool);
  NEXUS_PROGRAM_CONTEXT_POP();

  return error;
}

void nexus_threads_pool_destroy(NexusThreadsPool *pool) {
  uint32 index;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_destroy");
  NEXUS_PROGRAM_PRECONDITION(pool != NULL, "threads_pool_destroy: pool must not be NULL");

  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));
  pool->stopping = TRUE;
  n_threads_pool_check(nexus_threads_cond_broadcast(pool->work));
  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));

  /* Workers leave only once the queue is empty. */
  for (index = 0U; index < pool->worker_count; index++) {
    n_threads_pool_check(nexus_threads_join(pool->threads[index]));
  }

  nexus_threads_cond_destroy(pool->done);
  nexus_threads_cond_destroy(pool->work);
  nexus_threads_mutex_destroy(pool->mutex);
  nexus_memory_deallocate(pool->queue);
  nexus_memory_deallocate((void *)pool->threads);
  nexus_memory_deallocate(pool);
  NEXUS_PROGRAM_CONTEXT_POP();
}

uint32 nexus_threads_pool_worker_count_get(const NexusThreadsPool *pool) {
  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_worker_count_get");
  NEXUS_PROGRAM_PRECONDITION(pool != NULL, "threads_pool_worker_count_get: pool must not be NULL");
  NEXUS_PROGRAM_CONTEXT_POP();

  return pool->worker_count;
}

void nexus_threads_pool_job_submit(NexusThreadsPool *pool, NexusThreadsPoolGroup *group, NexusThreadsPoolJobFunc function, void *user_data) {
  NThreadsPoolEntry entry;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_job_submit");
  NEXUS_PROGRAM_PRECONDITION(pool != NULL, "threads_pool_job_submit: pool must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(function != NULL, "threads_pool_job_submit: function must not be NULL");

  entry.function  = function;
  entry.user_data = user_data;
  entry.group     = group;
  entry.range     = NULL;
  entry.control   = nexus_platform_denormal_policy_push(NDP_PRESERVE);

  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));

  if (group != NULL) {
    group->pending++;
  }

  n_threads_pool_push(pool, &entry);
  n_threads_pool_check(nexus_threads_cond_signal(pool->work));
  /* A waiter of this group may be the only thread free to run it. */
  n_threads_pool_check(nexus_threads_cond_broadcast(pool->done));
  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
  NEXUS_PROGRAM_CONTEXT_POP();
}

void nexus_threads_pool_group_wait(NexusThreadsPool *pool, NexusThreadsPoolGroup *group) {
  NThreadsPoolEntry entry;
  uint_large        position;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_group_wait");
  NEXUS_PROGRAM_PRECONDITION(pool != NULL, "threads_pool_group_wait: pool must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(group != NULL, "threads_pool_group_wait: group must not be NULL");

  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));

  while (group->pending > 0U) {
    for (position = 0U; position < pool->length; position++) {
      if (pool->queue[(pool->head + position) % pool->capacity].group == group) {
        break;
      }
    }

    if (position == pool->length) {
      n_threads_pool_check(nexus_threads_cond_wait(pool->done, pool->mutex));

      continue;
    }

    entry = n_threads_pool_remove(pool, position);
    n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
    n_threads_pool_entry_run(&entry, 0U);
    n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));
    group->pending--;
    n_threads_pool_check(nexus_threads_cond_broadcast(pool->done));
  }

  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
  NEXUS_PROGRAM_CONTEXT_POP();
}

void nexus_threads_pool_range_run(NexusThreadsPool *pool, uint_large count, uint_large grain, NexusThreadsPoolRangeFunc function, void *user_data) {
  NThreadsPoolRange range;
  NThreadsPoolEntry entry;
  uint_large        chunks;
  uint_large        invitations;
  uint_large        index;
  uint_large        position;

  NEXUS_PROGRAM_CONTEXT_PUSH("nexus_threads_pool_range_run");
  NEXUS_PROGRAM_PRECONDITION(function != NULL, "threads_pool_range_run: function must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(grain > 0U || count == 0U, "threads_pool_range_run: grain must not be 0");

  if (count == 0U) {
    NEXUS_PROGRAM_CONTEXT_POP();

    return;
  }

  chunks = ((count - 1U) / grain) + 1U;

  if (pool == NULL || chunks == 1U) {
    for (index = 0U; index<count; index += count - index> grain ? grain : count - index) {
      function(index, count - index > grain ? index + grain : count, 0U, user_data);
    }

    NEXUS_PROGRAM_CONTEXT_POP();

    return;
  }

  range.function  = function;
  range.user_data = user_data;
  range.count     = count;
  range.grain     = grain;
  range.joined    = 0U;
  range.active    = 0U;
  nexus_memory_object_clear(range.next);

  entry.function  = NULL;
  entry.user_data = NULL;
  entry.group     = NULL;
  entry.range     = &range;
  entry.control   = nexus_platform_denormal_policy_push(NDP_PRESERVE);
  invitations     = chunks - 1U < (uint_large)pool->worker_count ? chunks - 1U : (uint_large)pool->worker_count;

  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));

  for (index = 0U; index < invitations; index++) {
    n_threads_pool_push(pool, &entry);
  }

  n_threads_pool_check(nexus_threads_cond_broadcast(pool->work));
  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));

  n_threads_pool_chunks_run(&range, 0U);

  /* Withdraw invitations nobody took, then wait for those who did before the loop's storage goes. */
  n_threads_pool_check(nexus_threads_mutex_lock(pool->mutex));
  position = 0U;

  while (position < pool->length) {
    if (pool->queue[(pool->head + position) % pool->capacity].range == &range) {
      (void)n_threads_pool_remove(pool, position);
    } else {
      position++;
    }
  }

  while (range.active > 0U) {
    n_threads_pool_check(nexus_threads_cond_wait(pool->done, pool->mutex));
  }

  n_threads_pool_check(nexus_threads_mutex_unlock(pool->mutex));
  NEXUS_PROGRAM_CONTEXT_POP();
}
