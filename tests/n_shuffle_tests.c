#include <nexus.h>

#if NEXUS_MEMORY_TRACING
static uint_large n_shuffle_storage_operations;

static void n_shuffle_allocation_trace(const char *message, ...) {
  if (message[0] == 'A' || message[0] == 'R' || message[0] == 'D') {
    n_shuffle_storage_operations++;
  }
}
#endif

static boolean n_shuffle_error_has_code(const NexusError *error, NexusErrorCode code) {
  while (error != NULL) {
    if (error->code == code) {
      return TRUE;
    }

    error = error->contained_error;
  }

  return FALSE;
}

static void n_shuffle_test_arrays(void) {
  static const byte    permutations[6][3] = {{1, 2, 0}, {2, 1, 0}, {2, 0, 1}, {0, 2, 1}, {1, 0, 2}, {0, 1, 2}};
  NexusRandomGenerator generator;
  NexusDataArray       array;
  NexusError          *error;
  byte                 tape[24];
  byte                 values[5];
  uint_large           first;
  uint_large           second;
  uint_large           index;
  uint64               sentinel;
  int                  objects[3];
  void                *pointers[4];
  uint32               seen;

  /* Exhaust all choice sequences for three elements, using exact tape bytes. */
  for (first = 0; first < 3U; first++) {
    for (second = 0; second < 2U; second++) {
      nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
      tape[0]   = first == 0 ? 3U : (byte)first;
      tape[8]   = (byte)second;
      values[0] = 0xa5U;
      values[4] = 0x5aU;
      for (index = 0; index < 3U; index++) {
        values[index + 1U] = (byte)index;
      }

      array = nexus_data_array_view_create(values, 1U, 5U);
      array = nexus_data_array_subview(array, 1U, 3U);
      nexus_random_generator_initialize_tape(&generator, tape, 16U);
      error = nexus_data_array_shuffle(&array, &generator);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "three-element shuffle failed");
      NEXUS_PROGRAM_ASSERT_ALWAYS(values[0] == 0xa5U && values[4] == 0x5aU, "shuffle escaped subview");
      for (index = 0; index < 3U; index++) {
        NEXUS_PROGRAM_ASSERT_ALWAYS(values[index + 1U] == permutations[(first * 2U) + second][index], "wrong exact permutation");
      }

      error = nexus_random_generator_uint64_get(&generator, &sentinel);
      NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS, "shuffle consumed fewer than two draws");
    }
  }

  /* A rejected zero draw must not introduce modulo bias or cause a swap. */
  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  tape[8]   = 3U;
  tape[16]  = 1U;
  values[0] = 0;
  values[1] = 1;
  values[2] = 2;
  nexus_random_generator_initialize_tape(&generator, tape, 24U);
  error = nexus_data_shuffle(values, 1U, 3U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && values[0] == 2U && values[1] == 1U && values[2] == 0U,
                              "shuffle mishandled rejection");
  error = nexus_random_generator_uint64_get(&generator, &sentinel);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS, "shuffle did not consume rejected draw");

  /* Fail after one completed swap; every original value remains present. */
  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  for (index = 0; index < 4U; index++) {
    values[index] = (byte)index;
  }

  nexus_random_generator_initialize_tape(&generator, tape, 8U);
  error = nexus_data_shuffle(values, 1U, 4U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_shuffle_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED) && values[0] == 3U && values[1] == 1U &&
                                  values[2] == 2U && values[3] == 0U,
                              "partial shuffle lost a completed swap");
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->contained_error != NULL, "shuffle dropped error attribution");

  /* No-op requests do not draw from even an exhausted generator. */
  nexus_random_generator_initialize_tape(&generator, NULL, 0);
  error = nexus_data_shuffle(NULL, 1U, 0, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "empty shuffle drew randomness");
  values[0] = 42U;
  error     = nexus_data_shuffle(values, 1U, 1U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS && values[0] == 42U, "singleton shuffle drew randomness");
  error = nexus_data_shuffle(values, 1U, 2U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && values[0] == 42U, "first-draw failure changed data");

  /* Pointer slots, including NULL, move verbatim without touching pointees. */
  for (index = 0; index < 3U; index++) {
    objects[index]  = (int)index;
    pointers[index] = &objects[index];
  }

  pointers[3] = NULL;
  nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
  error = nexus_data_shuffle((void *)pointers, NEXUS_SIZEOF(pointers[0]), 4U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "pointer shuffle failed");
  seen = 0;
  for (index = 0; index < 4U; index++) {
    if (pointers[index] == NULL) {
      seen |= 8U;
    } else {
      NEXUS_PROGRAM_ASSERT_ALWAYS(pointers[index] == &objects[0] || pointers[index] == &objects[1] || pointers[index] == &objects[2],
                                  "shuffle changed pointer value");
      seen |= 1U << (uint32) * (int *)pointers[index];
    }
  }

  NEXUS_PROGRAM_ASSERT_ALWAYS(seen == 15U && objects[0] == 0 && objects[1] == 1 && objects[2] == 2, "shuffle lost pointer or changed pointee");
}

static void n_shuffle_test_sequences(void) {
  NexusDataList           *list;
  NexusDataStack          *stack;
  NexusDataSlabbedList    *slabbed_list;
  NexusDataSlabbedStack   *slabbed_stack;
  NexusDataLinkedList      linked_list;
  NexusDataLinkedListNode  nodes[9];
  NexusDataLinkedListNode *scratch[9];
  NexusDataLinkedListNode *node;
  NexusRandomGenerator     generator;
  NexusError              *error;
  byte                     values[9][3];
  byte                     expected[9][3];
  byte                     output[3];
  void                    *saved_list[9];
  void                    *saved_stack[9];
  void                    *list_storage;
  void                    *stack_storage;
  uint_large               count;
  uint_large               index;
  uint_large               identity;
  uint_large               list_capacity;
  uint_large               slabbed_capacity;

  for (count = 0; count <= 9U; count++) {
    list          = nexus_data_list_create(3U, 16U);
    stack         = nexus_data_stack_create(3U, 16U);
    slabbed_list  = nexus_data_slabbed_list_create(3U, 16U, 3U);
    slabbed_stack = nexus_data_slabbed_stack_create(3U, 16U, 3U);
    nexus_data_linked_list_initialize(&linked_list);
    for (index = 0; index < count; index++) {
      values[index][0] = (byte)index;
      values[index][1] = (byte)(index + 10U);
      values[index][2] = (byte)(index + 20U);
      nexus_memory_bytes_copy(values[index], expected[index], 3U);
      nexus_data_list_append(list, values[index]);
      nexus_data_stack_push(stack, values[index]);
      saved_list[index]  = nexus_data_slabbed_list_append(slabbed_list, values[index]);
      saved_stack[index] = nexus_data_slabbed_stack_push(slabbed_stack, values[index]);
      nexus_data_linked_list_node_initialize(&nodes[index]);
      nexus_data_linked_list_push_back(&linked_list, &nodes[index]);
    }

    list_storage     = nexus_data_list_data_get(list);
    stack_storage    = nexus_data_stack_data_get(stack);
    list_capacity    = nexus_data_list_capacity_get(list);
    slabbed_capacity = nexus_data_slabbed_list_capacity_get(slabbed_list);
#if NEXUS_MEMORY_TRACING
    n_shuffle_storage_operations = 0;
    nexus_memory_trace_function_set(n_shuffle_allocation_trace);
#endif
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_shuffle(expected, 3U, count, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "raw shuffle failed");
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_list_shuffle(list, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "list shuffle failed");
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_stack_shuffle(stack, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "stack shuffle failed");
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_slabbed_list_shuffle(slabbed_list, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "slabbed list shuffle failed");
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_slabbed_stack_shuffle(slabbed_stack, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "slabbed stack shuffle failed");
    nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
    error = nexus_data_linked_list_shuffle(&linked_list, count < 2U ? NULL : scratch, count, &generator);
    NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "linked list shuffle failed");
#if NEXUS_MEMORY_TRACING
    nexus_memory_trace_function_set(NULL);
    NEXUS_PROGRAM_ASSERT_ALWAYS(n_shuffle_storage_operations == 0, "shuffle allocated or freed storage");
#endif
    NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_list_length_get(list) == count && nexus_data_stack_length_get(stack) == count &&
                                    nexus_data_slabbed_list_length_get(slabbed_list) == count &&
                                    nexus_data_slabbed_stack_length_get(slabbed_stack) == count && linked_list.length == count &&
                                    nexus_data_list_capacity_get(list) == list_capacity &&
                                    nexus_data_slabbed_list_capacity_get(slabbed_list) == slabbed_capacity &&
                                    nexus_data_list_data_get(list) == list_storage && nexus_data_stack_data_get(stack) == stack_storage,
                                "shuffle changed storage or shape");
    node = linked_list.first;
    for (index = 0; index < count; index++) {
      identity = expected[index][0];
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_bytes_equal(nexus_data_list_at(list, index), expected[index], 3U) &&
                                      nexus_data_slabbed_list_at(slabbed_list, index) == saved_list[identity],
                                  "shuffle order differs from raw array");
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_memory_bytes_equal(saved_list[index], values[index], 3U) &&
                                      nexus_memory_bytes_equal(saved_stack[index], values[index], 3U),
                                  "shuffle moved slabbed payload");
      NEXUS_PROGRAM_ASSERT_ALWAYS(node == &nodes[identity] && node->owner == &linked_list &&
                                      node->previous == (index == 0 ? NULL : &nodes[expected[index - 1U][0]]),
                                  "shuffle corrupted linked nodes");
      node = node->next;
    }

    NEXUS_PROGRAM_ASSERT_ALWAYS(node == NULL && (count == 0 ? linked_list.last == NULL : linked_list.last == &nodes[expected[count - 1U][0]]),
                                "shuffle corrupted list boundary");
    for (index = count; index > 0; index--) {
      identity = expected[index - 1U][0];
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_slabbed_stack_peek(slabbed_stack) == saved_stack[identity], "shuffle changed slabbed stack identity");
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_stack_pop(stack, output) && nexus_memory_bytes_equal(output, expected[index - 1U], 3U),
                                  "wrong shuffled stack pop order");
      NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_slabbed_stack_pop(slabbed_stack, output) && nexus_memory_bytes_equal(output, expected[index - 1U], 3U),
                                  "wrong shuffled slabbed stack pop order");
    }

    nexus_data_linked_list_clear(&linked_list);
    nexus_data_list_destroy(list);
    nexus_data_stack_destroy(stack);
    nexus_data_slabbed_list_destroy(slabbed_list);
    nexus_data_slabbed_stack_destroy(slabbed_stack);
  }
}

static void n_shuffle_test_circular(void) {
  NexusDataQueue        *queue;
  NexusDataSlabbedQueue *slabbed_queue;
  NexusDataRingBuffer   *ringbuffer;
  NexusRandomGenerator   generator;
  NexusError            *error;
  NexusErrorCode         expected_code;
  void                  *saved[16];
  byte                   tape[8];
  int                    expected[8];
  int                    value;
  int                    output;
  uint_large             capacity;
  uint_large             offset;
  uint_large             count;
  uint_large             index;
  uint_large             mode;
  uint_large             first;
  uint_large             slabbed_capacity;

  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  tape[0] = 8U;
  /* Every occupancy/head combination includes spare slots and partial wraps. */
  for (capacity = 1U; capacity <= 8U; capacity *= 2U) {
    for (offset = 0; offset < capacity; offset++) {
      for (count = 0; count <= capacity; count++) {
        for (mode = 0; mode < 2U; mode++) {
          queue         = nexus_data_queue_create(NEXUS_SIZEOF(int), capacity);
          slabbed_queue = nexus_data_slabbed_queue_create(NEXUS_SIZEOF(int), capacity, 3U);
          ringbuffer    = nexus_data_ringbuffer_create(NEXUS_SIZEOF(int), capacity);
          for (index = 0; index < capacity + offset; index++) {
            if (index >= capacity) {
              nexus_data_queue_pop(queue, NULL);
              nexus_data_slabbed_queue_pop(slabbed_queue, NULL);
            }

            value = (int)index;
            nexus_data_queue_push(queue, &value);
            saved[index] = nexus_data_slabbed_queue_push(slabbed_queue, &value);
            nexus_data_ringbuffer_push(ringbuffer, &value);
          }

          for (index = 0; index < capacity - count; index++) {
            nexus_data_queue_pop(queue, NULL);
            nexus_data_slabbed_queue_pop(slabbed_queue, NULL);
            nexus_data_ringbuffer_pop(ringbuffer, NULL);
          }

          first            = capacity + offset - count;
          slabbed_capacity = nexus_data_slabbed_queue_capacity_get(slabbed_queue);
          for (index = 0; index < count; index++) {
            expected[index] = (int)(first + index);
          }

          if (mode == 0) {
            nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
          } else {
            nexus_random_generator_initialize_tape(&generator, tape, 8U);
          }

          error         = nexus_data_shuffle(expected, NEXUS_SIZEOF(expected[0]), count, &generator);
          expected_code = error->code;
#if NEXUS_MEMORY_TRACING
          n_shuffle_storage_operations = 0;
          if (mode == 0) {
            nexus_memory_trace_function_set(n_shuffle_allocation_trace);
          }
#endif
          if (mode == 0) {
            nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
          } else {
            nexus_random_generator_initialize_tape(&generator, tape, 8U);
          }

          error = nexus_data_queue_shuffle(queue, &generator);
          NEXUS_PROGRAM_ASSERT_ALWAYS((error->code == GLOBAL_NEXUS_ERROR_SUCCESS) == (expected_code == GLOBAL_NEXUS_ERROR_SUCCESS),
                                      "queue lost generator failure");
          if (mode == 0) {
            nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
          } else {
            nexus_random_generator_initialize_tape(&generator, tape, 8U);
          }

          error = nexus_data_slabbed_queue_shuffle(slabbed_queue, &generator);
          NEXUS_PROGRAM_ASSERT_ALWAYS((error->code == GLOBAL_NEXUS_ERROR_SUCCESS) == (expected_code == GLOBAL_NEXUS_ERROR_SUCCESS),
                                      "slabbed queue lost generator failure");
          if (mode == 0) {
            nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
          } else {
            nexus_random_generator_initialize_tape(&generator, tape, 8U);
          }

          error = nexus_data_ringbuffer_shuffle(ringbuffer, &generator);
          NEXUS_PROGRAM_ASSERT_ALWAYS((error->code == GLOBAL_NEXUS_ERROR_SUCCESS) == (expected_code == GLOBAL_NEXUS_ERROR_SUCCESS),
                                      "ringbuffer lost generator failure");
#if NEXUS_MEMORY_TRACING
          nexus_memory_trace_function_set(NULL);
          NEXUS_PROGRAM_ASSERT_ALWAYS(mode != 0 || n_shuffle_storage_operations == 0, "circular shuffle allocated or freed");
#endif
          NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_queue_length_get(queue) == count && nexus_data_slabbed_queue_length_get(slabbed_queue) == count &&
                                          nexus_data_ringbuffer_length_get(ringbuffer) == count &&
                                          nexus_data_ringbuffer_capacity_get(ringbuffer) == capacity &&
                                          nexus_data_slabbed_queue_capacity_get(slabbed_queue) == slabbed_capacity,
                                      "circular shuffle changed shape");
          for (index = 0; index < count; index++) {
            NEXUS_PROGRAM_ASSERT_ALWAYS(*(int *)saved[first + index] == (int)(first + index), "circular shuffle changed payload identity");
          }

          for (index = 0; index < count; index++) {
            NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_slabbed_queue_peek(slabbed_queue) == saved[expected[index]],
                                        "circular shuffle moved slabbed payload");
            NEXUS_PROGRAM_ASSERT_ALWAYS(*(int *)nexus_data_ringbuffer_at(ringbuffer, index) == expected[index], "wrong shuffled ring order");
            NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_queue_pop(queue, &output) && output == expected[index], "wrong shuffled queue order");
            NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_slabbed_queue_pop(slabbed_queue, &output) && output == expected[index],
                                        "wrong shuffled slabbed queue order");
          }

          value = 99;
          NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_ringbuffer_push(ringbuffer, &value) == (count == capacity),
                                      "shuffle changed ring overwrite behavior");
          NEXUS_PROGRAM_ASSERT_ALWAYS(*(int *)nexus_data_ringbuffer_at(ringbuffer, count == capacity ? count - 1U : count) == 99,
                                      "shuffle changed ring append position");
          nexus_data_queue_push(queue, &value);
          nexus_data_slabbed_queue_push(slabbed_queue, &value);
          NEXUS_PROGRAM_ASSERT_ALWAYS(nexus_data_queue_pop(queue, &output) && output == 99 && nexus_data_slabbed_queue_pop(slabbed_queue, &output) &&
                                          output == 99,
                                      "queue unusable after shuffle");
          nexus_data_queue_destroy(queue);
          nexus_data_slabbed_queue_destroy(slabbed_queue);
          nexus_data_ringbuffer_destroy(ringbuffer);
          nexus_program_errors_pool_reset();
        }
      }
    }
  }
}

static void n_shuffle_test_linked_failure(void) {
  NexusDataLinkedList      list;
  NexusDataLinkedListNode  nodes[4];
  NexusDataLinkedListNode *scratch[4];
  NexusRandomGenerator     generator;
  NexusError              *error;
  byte                     tape[8];
  uint_large               index;

  nexus_data_linked_list_initialize(&list);
  for (index = 0; index < 4U; index++) {
    nexus_data_linked_list_node_initialize(&nodes[index]);
    nexus_data_linked_list_push_back(&list, &nodes[index]);
  }

  nexus_memory_bytes_clear(tape, NEXUS_SIZEOF(tape));
  nexus_random_generator_initialize_tape(&generator, tape, 8U);
  error = nexus_data_linked_list_shuffle(&list, scratch, 4U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code != GLOBAL_NEXUS_ERROR_SUCCESS && list.length == 4U && list.first == &nodes[0] && list.last == &nodes[3],
                              "linked shuffle failure changed list shape");
  for (index = 0; index < 4U; index++) {
    NEXUS_PROGRAM_ASSERT_ALWAYS(nodes[index].owner == &list && nodes[index].previous == (index == 0 ? NULL : &nodes[index - 1U]) &&
                                    nodes[index].next == (index == 3U ? NULL : &nodes[index + 1U]),
                                "linked shuffle failure committed links");
  }

  nexus_data_linked_list_clear(&list);
}

static void n_shuffle_test_stream_exhaustion(void) {
  NexusRandomGenerator generator;
  NexusError          *error;
  byte                 key[32];
  byte                 nonce[12];
  byte                 values[10];
  uint_large           index;
  uint32               seen;

  nexus_memory_bytes_clear(key, NEXUS_SIZEOF(key));
  nexus_memory_bytes_clear(nonce, NEXUS_SIZEOF(nonce));
  for (index = 0; index < 10U; index++) {
    values[index] = (byte)index;
  }

  /* Nine draws exceed the final ChaCha block even without any rejection. */
  nexus_random_generator_initialize_chacha20(&generator, key, nonce, 0xffffffffU);
  error = nexus_data_shuffle(values, 1U, 10U, &generator);
  NEXUS_PROGRAM_ASSERT_ALWAYS(n_shuffle_error_has_code(error, GLOBAL_NEXUS_RANDOM_ERROR_STREAM_EXHAUSTED), "shuffle dropped stream exhaustion");
  seen = 0;
  for (index = 0; index < 10U; index++) {
    NEXUS_PROGRAM_ASSERT_ALWAYS(values[index] < 10U, "failed stream shuffle corrupted payload");
    seen |= 1U << values[index];
  }

  NEXUS_PROGRAM_ASSERT_ALWAYS(seen == 1023U, "failed stream shuffle lost an element");
}

int main(void) {
  n_shuffle_test_arrays();
  n_shuffle_test_sequences();
  n_shuffle_test_circular();
  n_shuffle_test_linked_failure();
  n_shuffle_test_stream_exhaustion();

  return 0;
}
