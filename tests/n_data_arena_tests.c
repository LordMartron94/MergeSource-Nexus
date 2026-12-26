/* The containers that live in an arena: growth, what stays readable, destroy, clear and the arena's release. Sanitized runs also
   show that none of them takes heap memory of its own, which their destroy would leave behind. */
#include <nexus.h>

#define ELEMENT_COUNT 1000U
#define SLAB_CAPACITY 8U

static int n_data_arena_tests_failures = 0;

#define CHECK(condition) n_data_arena_tests_check(__LINE__, (condition) ? TRUE : FALSE, #condition)
#define OK(expression)   CHECK((expression)->code == GLOBAL_NEXUS_ERROR_SUCCESS)

static void n_data_arena_tests_check(uint32 line, boolean held, const char *condition) {
  if (!held) {
    (void)nexus_stdio_stderr_write_formatted("line %u: %s\n", line, condition);
    n_data_arena_tests_failures++;
  }
}

static int n_data_arena_tests_compare(const void *left, const void *right, void *user_data) {
  uint32 a = *(const uint32 *)left;
  uint32 b = *(const uint32 *)right;

  (void)user_data;

  if (a < b) {
    return -1;
  }

  return a > b ? 1 : 0;
}

static void n_data_arena_tests_stack_and_queue(NexusDataArena *arena) {
  NexusDataStack *stack = nexus_data_stack_create_in_arena(arena, NEXUS_SIZEOF(uint32), 0U);
  NexusDataQueue *queue = nexus_data_queue_create_in_arena(arena, NEXUS_SIZEOF(uint32), 2U);
  const uint32   *first_stacked;
  const uint32   *first_queued;
  uint32          value = 0U;
  uint32          i;

  first_stacked = (const uint32 *)nexus_data_stack_push(stack, &value);
  first_queued  = (const uint32 *)nexus_data_queue_push(queue, &value);

  for (i = 1U; i < ELEMENT_COUNT; i++) {
    (void)nexus_data_stack_push(stack, &i);
    (void)nexus_data_queue_push(queue, &i);
  }

  CHECK(nexus_data_stack_length_get(stack) == ELEMENT_COUNT && nexus_data_queue_length_get(queue) == ELEMENT_COUNT);
  CHECK(*first_stacked == 0U && first_stacked != (const uint32 *)nexus_data_stack_data_get(stack));
  CHECK(*first_queued == 0U);

  /* Destroy leaves them to the arena. */
  nexus_data_stack_destroy(stack);
  nexus_data_queue_destroy(queue);

  for (i = 0U; i < ELEMENT_COUNT; i++) {
    CHECK(nexus_data_stack_pop(stack, &value) && value == ELEMENT_COUNT - 1U - i);
    CHECK(nexus_data_queue_pop(queue, &value) && value == i);
  }

  /* A queue that has wrapped around keeps its order when it grows. */
  for (i = 0U; i < 6U; i++) {
    (void)nexus_data_queue_push(queue, &i);
  }

  for (i = 0U; i < 3U; i++) {
    (void)nexus_data_queue_pop(queue, &value);
  }

  for (i = 6U; i < ELEMENT_COUNT * 2U; i++) {
    (void)nexus_data_queue_push(queue, &i);
  }

  for (i = 3U; i < ELEMENT_COUNT * 2U; i++) {
    CHECK(nexus_data_queue_pop(queue, &value) && value == i);
  }

  nexus_data_stack_clear(stack);
  nexus_data_queue_clear(queue);
  value = 7U;
  (void)nexus_data_stack_push(stack, &value);
  (void)nexus_data_queue_push(queue, &value);
  CHECK(*(uint32 *)nexus_data_stack_peek(stack) == 7U && *(uint32 *)nexus_data_queue_peek(queue) == 7U);
}

static void n_data_arena_tests_ringbuffer_and_priority_queue(NexusDataArena *arena) {
  NexusDataRingBuffer    *ringbuffer = nexus_data_ringbuffer_create_in_arena(arena, NEXUS_SIZEOF(uint32), 4U);
  NexusDataPriorityQueue *priorities = nexus_data_priority_queue_create_in_arena(arena, NEXUS_SIZEOF(uint32), 0U, n_data_arena_tests_compare, NULL);
  uint32                  value;
  uint32                  i;

  for (i = 0U; i < 6U; i++) {
    (void)nexus_data_ringbuffer_push(ringbuffer, &i);
  }

  for (i = 0U; i < ELEMENT_COUNT; i++) {
    value = ELEMENT_COUNT - 1U - i;
    (void)nexus_data_priority_queue_push(priorities, &value);
  }

  nexus_data_ringbuffer_destroy(ringbuffer);
  nexus_data_priority_queue_destroy(priorities);

  CHECK(nexus_data_ringbuffer_length_get(ringbuffer) == 4U && nexus_data_ringbuffer_capacity_get(ringbuffer) == 4U);
  CHECK(*(uint32 *)nexus_data_ringbuffer_at(ringbuffer, 0U) == 2U);

  for (i = 0U; i < ELEMENT_COUNT; i++) {
    CHECK(nexus_data_priority_queue_pop(priorities, &value) && value == i);
  }

  nexus_data_ringbuffer_clear(ringbuffer);
  nexus_data_priority_queue_clear(priorities);
  CHECK(nexus_data_ringbuffer_length_get(ringbuffer) == 0U && nexus_data_priority_queue_length_get(priorities) == 0U);
}

static void n_data_arena_tests_slabbed(NexusDataArena *arena) {
  NexusDataSlabbedList          *list  = nexus_data_slabbed_list_create_in_arena(arena, NEXUS_SIZEOF(uint32), 0U, SLAB_CAPACITY);
  NexusDataSlabbedStack         *stack = nexus_data_slabbed_stack_create_in_arena(arena, NEXUS_SIZEOF(uint32), 3U, SLAB_CAPACITY);
  NexusDataSlabbedQueue         *queue = nexus_data_slabbed_queue_create_in_arena(arena, NEXUS_SIZEOF(uint32), 0U, 0U);
  NexusDataSlabbedPriorityQueue *priorities =
      nexus_data_slabbed_priority_queue_create_in_arena(arena, NEXUS_SIZEOF(uint32), 0U, SLAB_CAPACITY, n_data_arena_tests_compare, NULL);
  const uint32 *first_listed;
  const uint32 *first_stacked;
  const uint32 *first_queued;
  uint32        value = 0U;
  uint32        i;

  first_listed  = (const uint32 *)nexus_data_slabbed_list_append(list, &value);
  first_stacked = (const uint32 *)nexus_data_slabbed_stack_push(stack, &value);
  first_queued  = (const uint32 *)nexus_data_slabbed_queue_push(queue, &value);
  (void)nexus_data_slabbed_priority_queue_push(priorities, &value);

  for (i = 1U; i < ELEMENT_COUNT; i++) {
    (void)nexus_data_slabbed_list_append(list, &i);
    (void)nexus_data_slabbed_stack_push(stack, &i);
    (void)nexus_data_slabbed_queue_push(queue, &i);
    (void)nexus_data_slabbed_priority_queue_push(priorities, &i);
  }

  /* A slabbed container's elements are aligned as a heap one's are, wherever the arena stands. */
  CHECK((uint_large)first_listed % NEXUS_ALIGNOF(real64) == 0U && (uint_large)first_listed % (NEXUS_SIZEOF(void *) * 2U) == 0U);

  /* Elements never move. */
  CHECK(first_listed == (const uint32 *)nexus_data_slabbed_list_at(list, 0U) && *first_listed == 0U);
  CHECK(*first_stacked == 0U && first_queued == (const uint32 *)nexus_data_slabbed_queue_peek(queue));

  nexus_data_slabbed_list_destroy(list);
  nexus_data_slabbed_stack_destroy(stack);
  nexus_data_slabbed_queue_destroy(queue);
  nexus_data_slabbed_priority_queue_destroy(priorities);

  for (i = 0U; i < ELEMENT_COUNT; i++) {
    CHECK(*(uint32 *)nexus_data_slabbed_list_at(list, i) == i);
    CHECK(nexus_data_slabbed_stack_pop(stack, &value) && value == ELEMENT_COUNT - 1U - i);
    CHECK(nexus_data_slabbed_queue_pop(queue, &value) && value == i);
    CHECK(nexus_data_slabbed_priority_queue_pop(priorities, &value) && value == i);
  }

  nexus_data_slabbed_list_clear(list);
  value = 7U;
  (void)nexus_data_slabbed_list_append(list, &value);
  CHECK(nexus_data_slabbed_list_length_get(list) == 1U && *(uint32 *)nexus_data_slabbed_list_at(list, 0U) == 7U);
}

static void n_data_arena_tests_hashmaps(NexusDataArena *arena) {
  NexusDataHashMapConfig   config;
  NexusDataHashMap        *map;
  NexusDataSlabbedHashMap *slabbed;
  const uint32            *first;
  const uint32            *first_slabbed;
  uint32                   value;
  uint32                   key = 0U;
  uint32                   i;

  nexus_data_hashmap_config_initialize(&config, NEXUS_SIZEOF(uint32), NEXUS_SIZEOF(uint32));
  OK(nexus_data_hashmap_create_in_arena(arena, &config, &map));
  config.initial_capacity = 4U;
  OK(nexus_data_slabbed_hashmap_create_in_arena(arena, &config, SLAB_CAPACITY, &slabbed));

  nexus_data_hashmap_put(map, &key, &key);
  nexus_data_slabbed_hashmap_put(slabbed, &key, &key);
  first         = (const uint32 *)nexus_data_hashmap_get(map, &key);
  first_slabbed = (const uint32 *)nexus_data_slabbed_hashmap_get(slabbed, &key);

  for (i = 1U; i < ELEMENT_COUNT; i++) {
    nexus_data_hashmap_put(map, &i, &i);
    nexus_data_slabbed_hashmap_put(slabbed, &i, &i);
  }

  /* A flat map's outgrown table stays readable; a slabbed map's values do not move. */
  CHECK(*first == 0U && first != (const uint32 *)nexus_data_hashmap_get(map, &key));
  CHECK(first_slabbed == (const uint32 *)nexus_data_slabbed_hashmap_get(slabbed, &key));

  nexus_data_hashmap_destroy(map);
  nexus_data_slabbed_hashmap_destroy(slabbed);

  /* Enough removing and inserting to rehash at the same size. */
  for (i = 0U; i < ELEMENT_COUNT * 4U; i++) {
    key   = i;
    value = i + ELEMENT_COUNT;
    CHECK(nexus_data_hashmap_remove(map, &key, NULL));
    CHECK(nexus_data_slabbed_hashmap_remove(slabbed, &key, NULL));
    nexus_data_hashmap_put(map, &value, &value);
    nexus_data_slabbed_hashmap_put(slabbed, &value, &value);
  }

  CHECK(nexus_data_hashmap_length_get(map) == ELEMENT_COUNT && nexus_data_slabbed_hashmap_length_get(slabbed) == ELEMENT_COUNT);

  for (i = ELEMENT_COUNT * 4U; i < ELEMENT_COUNT * 5U; i++) {
    CHECK(nexus_data_hashmap_get_copy(map, &i, &value) && value == i);
    CHECK(nexus_data_slabbed_hashmap_get_copy(slabbed, &i, &value) && value == i);
  }

  nexus_data_hashmap_clear(map);
  nexus_data_slabbed_hashmap_clear(slabbed);
  nexus_data_hashmap_put(map, &key, &key);
  nexus_data_slabbed_hashmap_put(slabbed, &key, &key);
  CHECK(nexus_data_hashmap_length_get(map) == 1U && nexus_data_slabbed_hashmap_contains(slabbed, &key));
}

static void n_data_arena_tests_chunked_list_and_word_map(NexusDataArena *arena) {
  NexusDataChunkedList list;
  NexusDataWordMap    *map = nexus_data_word_map_create_in_arena(arena, 1U, 1U, 0U);
  const uint32        *first;
  uint_large          *stored;
  uint_large           key;
  uint32               value = 0U;
  uint32               i;

  /* Chunks of four, so that the chunk table grows too. */
  nexus_data_chunked_list_initialize_in_arena(arena, &list, NEXUS_SIZEOF(uint32), 2U);
  first = (const uint32 *)nexus_data_chunked_list_append(&list, &value);

  for (i = 1U; i < ELEMENT_COUNT; i++) {
    (void)nexus_data_chunked_list_append(&list, &i);
  }

  CHECK(first == (const uint32 *)nexus_data_chunked_list_at(&list, 0U));

  for (i = 0U; i < ELEMENT_COUNT; i++) {
    CHECK(*(const uint32 *)nexus_data_chunked_list_at(&list, i) == i);
    key        = i;
    stored     = nexus_data_word_map_insert(map, &key);
    stored[0U] = key + 1U;
  }

  nexus_data_word_map_destroy(map);
  CHECK(nexus_data_word_map_length_get(map) == ELEMENT_COUNT);

  for (key = 0U; key < ELEMENT_COUNT; key++) {
    stored = nexus_data_word_map_get(map, &key);
    CHECK(stored != NULL && stored[0U] == key + 1U);
  }

  nexus_data_word_map_clear(map);
  key = 1U;
  CHECK(nexus_data_word_map_get(map, &key) == NULL);

  nexus_data_chunked_list_clear(&list);
  (void)nexus_data_chunked_list_append(&list, &value);
  CHECK(nexus_data_chunked_list_length_get(&list) == 1U);

  /* Release empties the list; its chunks stay the arena's. */
  nexus_data_chunked_list_release(&list);
  CHECK(nexus_data_chunked_list_length_get(&list) == 0U && *first == 0U);
}

int main(void) {
  NexusDataArena arena;

  nexus_data_arena_initialize(&arena);
  n_data_arena_tests_stack_and_queue(&arena);
  n_data_arena_tests_ringbuffer_and_priority_queue(&arena);
  (void)nexus_data_arena_allocate(&arena, 8U); /* leaves the arena off a sixteen-byte boundary */
  n_data_arena_tests_slabbed(&arena);
  n_data_arena_tests_hashmaps(&arena);
  n_data_arena_tests_chunked_list_and_word_map(&arena);
  nexus_data_arena_release(&arena);

  return n_data_arena_tests_failures == 0 ? 0 : 1;
}
