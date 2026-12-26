/* A batch scheduler: each batch is a list of tasks, each naming what it needs, run in dependency order with the most urgent ready
   task first. What outlives a batch is in one arena; names and edges are in another, released with each batch. */
#include <nexus.h>

#define SCHEDULER_TASK_CHUNK_SHIFT 8U
#define SCHEDULER_TASK_ESTIMATE    1024U
#define SCHEDULER_EDGE_ESTIMATE    4U

typedef struct SchedulerLine {
  const char        *name;
  uint32             priority;
  const char *const *needs;
  uint_large         need_count;
} SchedulerLine;

typedef struct SchedulerTask {
  const char    *name;
  uint32         priority;
  uint_large     waiting;
  NexusDataList *dependents; /* SchedulerTask *, in the batch arena */
} SchedulerTask;

typedef struct Scheduler {
  NexusDataArena          keep;  /* containers, reused by every batch */
  NexusDataArena          batch; /* names and edge lists, released per batch */
  NexusDataChunkedList    tasks;
  NexusDataHashMap       *by_name; /* const char * -> SchedulerTask * */
  NexusDataPriorityQueue *ready;   /* SchedulerTask * */
} Scheduler;

static uint64 scheduler_name_hash(const void *key, uint_large key_size, uint64 seed, void *user_data) {
  const char *name;
  uint64      hash;
  uint_large  index;

  (void)key_size;
  (void)user_data;

  name = *(const char *const *)key;
  hash = seed ^ 1469598103u;

  for (index = 0; name[index] != '\0'; index++) {
    hash = (hash ^ (byte)name[index]) * 1099511628u;
  }

  return hash;
}

static boolean scheduler_name_equals(const void *left, const void *right, uint_large key_size, void *user_data) {
  (void)key_size;
  (void)user_data;

  return nexus_strings_string_equals(*(const char *const *)left, *(const char *const *)right);
}

static int scheduler_task_compare(const void *left, const void *right, void *user_data) {
  const SchedulerTask *a;
  const SchedulerTask *b;

  (void)user_data;

  a = *(SchedulerTask *const *)left;
  b = *(SchedulerTask *const *)right;

  return (a->priority > b->priority) - (a->priority < b->priority);
}

static void scheduler_initialize(Scheduler *scheduler) {
  NexusDataHashMapConfig config;

  nexus_data_arena_initialize(&scheduler->keep);
  nexus_data_arena_initialize(&scheduler->batch);

  nexus_data_chunked_list_initialize_in_arena(&scheduler->keep, &scheduler->tasks, NEXUS_SIZEOF(SchedulerTask), SCHEDULER_TASK_CHUNK_SHIFT);

  nexus_data_hashmap_config_initialize(&config, NEXUS_SIZEOF(const char *), NEXUS_SIZEOF(SchedulerTask *));
  config.hash             = scheduler_name_hash;
  config.equals           = scheduler_name_equals;
  config.initial_capacity = SCHEDULER_TASK_ESTIMATE;
  scheduler->ready        = nexus_data_priority_queue_create_in_arena(&scheduler->keep, NEXUS_SIZEOF(SchedulerTask *), SCHEDULER_TASK_ESTIMATE,
                                                                      scheduler_task_compare, NULL);

  NEXUS_PROGRAM_CHECK(nexus_data_hashmap_create_in_arena(&scheduler->keep, &config, &scheduler->by_name));
}

static SchedulerTask *scheduler_task_find_or_add(Scheduler *scheduler, const char *name) {
  SchedulerTask *task;
  void          *found;

  found = nexus_data_hashmap_get_pointer(scheduler->by_name, (const void *)&name);

  if (found != NULL) {
    return (SchedulerTask *)found;
  }

  task             = (SchedulerTask *)nexus_data_chunked_list_append_uninitialized(&scheduler->tasks);
  task->name       = nexus_data_arena_string_copy(&scheduler->batch, name);
  task->priority   = 0;
  task->waiting    = 0;
  task->dependents = nexus_data_list_create_in_arena(&scheduler->batch, NEXUS_SIZEOF(SchedulerTask *), SCHEDULER_EDGE_ESTIMATE);

  nexus_data_hashmap_put_pointer(scheduler->by_name, (const void *)&task->name, task);

  return task;
}

static void scheduler_batch_reset(Scheduler *scheduler) {
  nexus_data_chunked_list_clear(&scheduler->tasks);
  nexus_data_hashmap_clear(scheduler->by_name);
  nexus_data_priority_queue_clear(scheduler->ready);

  /* An arena is emptied by releasing it and initializing it again. */
  nexus_data_arena_release(&scheduler->batch);
  nexus_data_arena_initialize(&scheduler->batch);
}

/* Writes the run order into order, a list of const char *. Returns FALSE on a cycle. */
static boolean scheduler_batch_run(Scheduler *scheduler, const SchedulerLine *lines, uint_large line_count, NexusDataList *order) {
  SchedulerTask *task;
  SchedulerTask *need;
  SchedulerTask *next;
  void          *popped;
  uint_large     line;
  uint_large     index;

  scheduler_batch_reset(scheduler);
  nexus_data_hashmap_reserve(scheduler->by_name, line_count);
  nexus_data_list_clear(order);
  nexus_data_list_reserve(order, line_count);

  for (line = 0; line < line_count; line++) {
    task           = scheduler_task_find_or_add(scheduler, lines[line].name);
    task->priority = lines[line].priority;

    for (index = 0; index < lines[line].need_count; index++) {
      need = scheduler_task_find_or_add(scheduler, lines[line].needs[index]);

      nexus_data_list_append_pointer(need->dependents, task);
      task->waiting++;
    }
  }

  for (index = 0; index < nexus_data_chunked_list_length_get(&scheduler->tasks); index++) {
    task = (SchedulerTask *)nexus_data_chunked_list_at(&scheduler->tasks, index);

    if (task->waiting == 0) {
      nexus_data_priority_queue_push_pointer(scheduler->ready, task);
    }
  }

  for (;;) {
    if (!nexus_data_priority_queue_pop_pointer(scheduler->ready, &popped)) {
      break;
    }

    task = (SchedulerTask *)popped;
    nexus_data_list_append_pointer(order, task->name);

    for (index = 0; index < nexus_data_list_length_get(task->dependents); index++) {
      next = (SchedulerTask *)nexus_data_list_pointer_at(task->dependents, index);
      next->waiting--;

      if (next->waiting == 0) {
        nexus_data_priority_queue_push_pointer(scheduler->ready, next);
      }
    }
  }

  return nexus_data_list_length_get(order) == nexus_data_chunked_list_length_get(&scheduler->tasks);
}

int main(void) {
  static const char *const link_needs[] = {"compile"};
  static const char *const test_needs[] = {"link", "fixtures"};

  static const SchedulerLine lines[] = {
      {"test", 1, test_needs, 2},
      {"link", 2, link_needs, 1},
      {"compile", 3, NULL, 0},
      {"fixtures", 4, NULL, 0},
  };

  Scheduler      scheduler;
  NexusDataList *order;
  uint_large     batch;
  boolean        complete;

  scheduler_initialize(&scheduler);

  order = nexus_data_list_create_in_arena(&scheduler.keep, NEXUS_SIZEOF(const char *), 0);

  for (batch = 0; batch < 3; batch++) {
    complete = scheduler_batch_run(&scheduler, lines, 4, order);

    NEXUS_PROGRAM_ASSERT_ALWAYS(complete && nexus_data_list_length_get(order) == 4, "every task runs");
    NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_strings_string_equals((const char *)nexus_data_list_pointer_at(order, 3), "test"), "test runs last");
  }

  nexus_data_arena_release(&scheduler.batch);
  nexus_data_arena_release(&scheduler.keep);

  return 0;
}
