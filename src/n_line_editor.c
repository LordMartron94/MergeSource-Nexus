#include "../nexus.h"

#define N_LINE_EDITOR_STDIN        0
#define N_LINE_EDITOR_WAIT_MS      200 /* how often a waiting read looks for a captured signal */
#define N_LINE_EDITOR_LINE_INITIAL 256U
#define N_LINE_EDITOR_LINE_LIMIT   ((uint_large)1024U * 1024U)
#define N_LINE_EDITOR_INPUT        256U
#define N_LINE_EDITOR_COLUMNS      80U /* when the terminal does not say */
#define N_LINE_EDITOR_HISTORY      200U

typedef enum NexusLineEditorEscape {
  NLES_NONE,
  NLES_STARTED, /* after ESC */
  NLES_CONTROL, /* after ESC [ */
  NLES_SHIFTED  /* after ESC O */
} NexusLineEditorEscape;

struct NexusLineEditor {
  NexusMutex             *lock; /* the line and the screen */
  NexusLineEditorWriteFn *write;
  void                   *write_user_data;
  NexusStringBuilder      frame; /* one screen update, written at once */
  char                   *prompt;
  char                   *line;
  uint_large              length;
  uint_large              capacity;
  uint_large              cursor; /* byte offset, on a character boundary */
  char                  **history;
  char                   *draft; /* the unentered line while history is shown */
  uint32                  history_capacity;
  uint32                  history_count;
  uint32                  history_index;
  uint32                  prompt_columns;
  uint32                  columns;
  uint32                  parameter; /* first numeric argument of an escape sequence */
  uint32                  pending;   /* continuation bytes of a character still to come */
  NexusLineEditorEscape   escape;
  boolean                 parameter_closed; /* a ';' ended the first argument */
  boolean                 editing;          /* a line is on screen */
  boolean                 entered;          /* the line is complete; the next byte starts another */
  boolean                 returned;         /* the last byte was a carriage return */
  byte                    input[N_LINE_EDITOR_INPUT];
  uint_large              input_length;
  uint_large              input_offset;
};

static NexusError *n_line_editor_stdout_write(const byte *bytes, uint_large length, void *user_data) {
  uint_large  written = 0U;
  NexusError *error;

  (void)user_data;
  error = nexus_stdio_stdout_write(bytes, length, &written);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  return nexus_stdio_stdout_flush();
}

static void n_line_editor_lock(NexusLineEditor *editor) {
  NexusError *error = nexus_threads_mutex_lock(editor->lock);

  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "line editor lock failed");
}

static void n_line_editor_unlock(NexusLineEditor *editor) {
  NexusError *error = nexus_threads_mutex_unlock(editor->lock);

  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "line editor unlock failed");
}

static char *n_line_editor_text_copy(const char *text) {
  uint_large size = nexus_strings_string_length_get(text) + 1U;
  char      *copy = (char *)nexus_memory_allocate(size);

  nexus_memory_bytes_copy(text, copy, size);

  return copy;
}

static boolean n_line_editor_byte_leads(byte value) {
  return (value & 0xc0U) != 0x80U;
}

/* Summary: the columns text takes on screen, skipping terminal control sequences. */
static uint32 n_line_editor_columns_count(const char *text) {
  uint32 columns = 0U;

  while (*text != '\0') {
    if (*text == 27 && text[1] == '[') {
      text += 2;

      while (*text != '\0' && (*text < '@' || *text > '~')) {
        text++;
      }

      if (*text != '\0') {
        text++;
      }

      continue;
    }

    columns += n_line_editor_byte_leads((byte)*text) ? 1U : 0U;
    text++;
  }

  return columns;
}

static void n_line_editor_frame_append(NexusLineEditor *editor, const char *text) {
  NexusError *error = nexus_strings_string_builder_append(&editor->frame, text);

  NEXUS_PROGRAM_ASSERT_ALWAYS(error->code == GLOBAL_NEXUS_ERROR_SUCCESS, "line editor frame append failed");
}

/* Summary: appends the prompt, the part of the line that fits and the cursor. */
static void n_line_editor_frame_line(NexusLineEditor *editor) {
  uint32                  columns = editor->columns != 0U ? editor->columns : nexus_stdio_stdout_columns_get();
  uint32                  room;
  uint32                  before = 0U;
  uint32                  skip;
  uint32                  shown = 0U;
  uint_large              from  = 0U;
  uint_large              until;
  uint_large              i;
  char                    kept;
  char                    move[32];
  NexusStringFormatResult formatted;

  if (columns == 0U) {
    columns = N_LINE_EDITOR_COLUMNS;
  }

  /* The last column stays free, so the terminal never wraps the row. */
  room = columns > editor->prompt_columns + 2U ? columns - editor->prompt_columns - 1U : 1U;

  for (i = 0U; i < editor->cursor; i++) {
    before += n_line_editor_byte_leads((byte)editor->line[i]) ? 1U : 0U;
  }

  skip = before >= room ? before - room + 1U : 0U;

  for (i = 0U; i < editor->length && shown <= skip; i++) {
    if (n_line_editor_byte_leads((byte)editor->line[i])) {
      from = i;
      shown++;
    }
  }

  from  = skip == 0U ? 0U : from;
  shown = 0U;

  for (until = from; until < editor->length; until++) {
    if (n_line_editor_byte_leads((byte)editor->line[until])) {
      if (shown == room) {
        break;
      }

      shown++;
    }
  }

  n_line_editor_frame_append(editor, editor->prompt);
  kept                = editor->line[until];
  editor->line[until] = '\0';
  n_line_editor_frame_append(editor, editor->line + from);
  editor->line[until] = kept;
  columns             = editor->prompt_columns + before - skip;
  n_line_editor_frame_append(editor, "\r");

  if (columns != 0U) {
    formatted = nexus_strings_string_format_with_truncation(move, NEXUS_SIZEOF(move), "\033[%uC", (unsigned int)columns);
    (void)formatted.truncated; /* a column number always fits */
    n_line_editor_frame_append(editor, move);
  }
}

static NexusError *n_line_editor_frame_write(NexusLineEditor *editor) {
  return editor->write((const byte *)nexus_strings_string_builder_string_get(&editor->frame), nexus_strings_string_builder_length_get(&editor->frame),
                       editor->write_user_data);
}

static NexusError *n_line_editor_redraw(NexusLineEditor *editor) {
  nexus_strings_string_builder_reset(&editor->frame);
  n_line_editor_frame_append(editor, "\r\033[2K");
  n_line_editor_frame_line(editor);

  return n_line_editor_frame_write(editor);
}

static void n_line_editor_line_reserve(NexusLineEditor *editor, uint_large length) {
  uint_large capacity = editor->capacity;

  while (capacity < length + 1U) {
    capacity *= 2U;
  }

  if (capacity != editor->capacity) {
    editor->line     = (char *)nexus_memory_reallocate(editor->line, capacity);
    editor->capacity = capacity;
  }
}

static void n_line_editor_line_set(NexusLineEditor *editor, const char *text) {
  uint_large length = nexus_strings_string_length_get(text);

  n_line_editor_line_reserve(editor, length);
  nexus_memory_bytes_copy(text, editor->line, length + 1U);
  editor->length = length;
  editor->cursor = length;
}

/* Summary: removes the bytes from a to b, both on character boundaries. */
static void n_line_editor_span_remove(NexusLineEditor *editor, uint_large from, uint_large until) {
  if (until <= from) {
    return;
  }

  nexus_memory_bytes_move(editor->line + until, editor->line + from, editor->length - until + 1U);
  editor->length -= until - from;
  editor->cursor = from;
}

static uint_large n_line_editor_previous_get(const NexusLineEditor *editor, uint_large at) {
  if (at == 0U) {
    return 0U;
  }

  do {
    at--;
  } while (at != 0U && !n_line_editor_byte_leads((byte)editor->line[at]));

  return at;
}

static uint_large n_line_editor_next_get(const NexusLineEditor *editor, uint_large at) {
  if (at == editor->length) {
    return at;
  }

  do {
    at++;
  } while (at != editor->length && !n_line_editor_byte_leads((byte)editor->line[at]));

  return at;
}

static void n_line_editor_history_show(NexusLineEditor *editor, uint32 index) {
  if (editor->history_index == editor->history_count) {
    if (editor->draft != NULL) {
      nexus_memory_deallocate(editor->draft);
    }

    editor->draft = n_line_editor_text_copy(editor->line);
  }

  editor->history_index = index;
  n_line_editor_line_set(editor, index == editor->history_count ? editor->draft : editor->history[index]);
}

static void n_line_editor_history_add(NexusLineEditor *editor) {
  uint32 i;

  if (editor->history_capacity != 0U && editor->length != 0U &&
      (editor->history_count == 0U || !nexus_strings_string_equals(editor->history[editor->history_count - 1U], editor->line))) {
    if (editor->history_count == editor->history_capacity) {
      nexus_memory_deallocate(editor->history[0]);

      for (i = 1U; i < editor->history_count; i++) {
        editor->history[i - 1U] = editor->history[i];
      }

      editor->history_count--;
    }

    editor->history[editor->history_count++] = n_line_editor_text_copy(editor->line);
  }

  editor->history_index = editor->history_count;
}

/* Summary: acts on the final byte of an escape sequence. */
static void n_line_editor_key_apply(NexusLineEditor *editor, byte final) {
  uint32 key = final;

  if (final == '~') {
    switch (editor->parameter) {
    case 1:
    case 7:
      key = 'H';
      break;
    case 4:
    case 8:
      key = 'F';
      break;
    case 3:
      key = '~';
      break;
    default:
      key = 0U;
      break;
    }
  }

  switch (key) {
  case 'A':
    if (editor->history_index != 0U) {
      n_line_editor_history_show(editor, editor->history_index - 1U);
    }

    break;
  case 'B':
    if (editor->history_index < editor->history_count) {
      n_line_editor_history_show(editor, editor->history_index + 1U);
    }

    break;
  case 'C':
    editor->cursor = n_line_editor_next_get(editor, editor->cursor);
    break;
  case 'D':
    editor->cursor = n_line_editor_previous_get(editor, editor->cursor);
    break;
  case 'H':
    editor->cursor = 0U;
    break;
  case 'F':
    editor->cursor = editor->length;
    break;
  case '~':
    n_line_editor_span_remove(editor, editor->cursor, n_line_editor_next_get(editor, editor->cursor));
    break;
  default:
    break;
  }
}

/* Summary: consumes a byte of an escape sequence; TRUE once the sequence has ended. */
static boolean n_line_editor_escape_feed(NexusLineEditor *editor, byte value) {
  if (editor->escape == NLES_STARTED) {
    editor->escape = NLES_NONE;

    if (value == '[') {
      editor->escape = NLES_CONTROL;
    } else if (value == 'O') {
      editor->escape = NLES_SHIFTED;
    }

    editor->parameter        = 0U;
    editor->parameter_closed = FALSE;

    return editor->escape == NLES_NONE;
  }

  if (editor->escape == NLES_CONTROL && value >= '0' && value <= '?') {
    if (value == ';') {
      editor->parameter_closed = TRUE;
    } else if (!editor->parameter_closed && value <= '9' && editor->parameter < 1000U) {
      editor->parameter = (editor->parameter * 10U) + (uint32)(value - '0');
    }

    return FALSE;
  }

  if (value >= '@' && value <= '~') {
    n_line_editor_key_apply(editor, value);
  }

  editor->escape = NLES_NONE;

  return TRUE;
}

static void n_line_editor_byte_insert(NexusLineEditor *editor, byte value) {
  if (editor->length == N_LINE_EDITOR_LINE_LIMIT) {
    return;
  }

  n_line_editor_line_reserve(editor, editor->length + 1U);
  nexus_memory_bytes_move(editor->line + editor->cursor, editor->line + editor->cursor + 1U, editor->length - editor->cursor + 1U);
  editor->line[editor->cursor] = (char)value;
  editor->cursor++;
  editor->length++;

  if (value >= 0xc0U) {
    editor->pending = 1U + (value >= 0xe0U ? 1U : 0U) + (value >= 0xf0U ? 1U : 0U);
  } else if (editor->pending != 0U && !n_line_editor_byte_leads(value)) {
    editor->pending--;
  } else {
    editor->pending = 0U;
  }
}

/* Summary: ends the line on screen with tail, showing it whole. */
static NexusError *n_line_editor_line_close(NexusLineEditor *editor, const char *tail) {
  nexus_strings_string_builder_reset(&editor->frame);
  n_line_editor_frame_append(editor, "\r\033[2K");
  n_line_editor_frame_append(editor, editor->prompt);
  n_line_editor_frame_append(editor, editor->line);
  n_line_editor_frame_append(editor, tail);
  editor->editing = FALSE;
  editor->entered = TRUE;
  editor->pending = 0U;

  return n_line_editor_frame_write(editor);
}

static void n_line_editor_line_clear(NexusLineEditor *editor) {
  editor->line[0]       = '\0';
  editor->length        = 0U;
  editor->cursor        = 0U;
  editor->escape        = NLES_NONE;
  editor->pending       = 0U;
  editor->entered       = FALSE;
  editor->history_index = editor->history_count;
}

NexusLineEditorConfiguration nexus_line_editor_configuration_default(void) {
  NexusLineEditorConfiguration configuration;

  configuration.prompt           = "> ";
  configuration.write            = NULL;
  configuration.write_user_data  = NULL;
  configuration.columns          = 0U;
  configuration.history_capacity = N_LINE_EDITOR_HISTORY;

  return configuration;
}

NexusError *nexus_line_editor_create(const NexusLineEditorConfiguration *configuration, NexusLineEditor **out_editor) {
  NexusLineEditor *editor;
  NexusError      *error;

  NEXUS_PROGRAM_PRECONDITION(configuration != NULL && configuration->prompt != NULL && out_editor != NULL,
                             "line_editor_create: arguments must not be NULL");

  *out_editor = NULL;
  editor      = (NexusLineEditor *)nexus_memory_allocate(NEXUS_SIZEOF(*editor));
  nexus_memory_bytes_clear(editor, NEXUS_SIZEOF(*editor));
  error = nexus_threads_mutex_create(&editor->lock);

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    nexus_memory_deallocate(editor);

    return error;
  }

  editor->write            = configuration->write != NULL ? configuration->write : n_line_editor_stdout_write;
  editor->write_user_data  = configuration->write_user_data;
  editor->frame            = nexus_strings_string_builder_create_growable(N_LINE_EDITOR_LINE_INITIAL);
  editor->prompt           = n_line_editor_text_copy(configuration->prompt);
  editor->prompt_columns   = n_line_editor_columns_count(editor->prompt);
  editor->columns          = configuration->columns;
  editor->capacity         = N_LINE_EDITOR_LINE_INITIAL;
  editor->line             = (char *)nexus_memory_allocate(editor->capacity);
  editor->line[0]          = '\0';
  editor->history_capacity = configuration->history_capacity;

  if (editor->history_capacity != 0U) {
    editor->history = (char **)nexus_memory_allocate((uint_large)editor->history_capacity * NEXUS_SIZEOF(*editor->history));
  }

  *out_editor = editor;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

void nexus_line_editor_destroy(NexusLineEditor *editor) {
  uint32 i;

  if (editor == NULL) {
    return;
  }

  for (i = 0U; i < editor->history_count; i++) {
    nexus_memory_deallocate(editor->history[i]);
  }

  if (editor->history != NULL) {
    nexus_memory_deallocate((void *)editor->history);
  }

  if (editor->draft != NULL) {
    nexus_memory_deallocate(editor->draft);
  }

  nexus_strings_string_builder_destroy(&editor->frame);
  nexus_memory_deallocate(editor->prompt);
  nexus_memory_deallocate(editor->line);
  nexus_threads_mutex_destroy(editor->lock);
  nexus_memory_deallocate(editor);
}

NexusError *nexus_line_editor_line_begin(NexusLineEditor *editor) {
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(editor != NULL, "line_editor_line_begin: editor must not be NULL");

  n_line_editor_lock(editor);
  n_line_editor_line_clear(editor);
  editor->editing = TRUE;
  error           = n_line_editor_redraw(editor);
  n_line_editor_unlock(editor);

  return error;
}

NexusError *nexus_line_editor_byte_feed(NexusLineEditor *editor, byte value, NexusLineEditorEvent *out_event) {
  NexusError *error = NEXUS_PROGRAM_ERROR_SUCCESS();
  uint_large  from;
  boolean     follows_return;

  NEXUS_PROGRAM_PRECONDITION(editor != NULL && out_event != NULL, "line_editor_byte_feed: arguments must not be NULL");

  *out_event = NLEE_NONE;
  n_line_editor_lock(editor);
  follows_return   = editor->returned;
  editor->returned = value == '\r';

  if (follows_return && value == '\n') {
    n_line_editor_unlock(editor);

    return error;
  }

  if (editor->entered) {
    n_line_editor_line_clear(editor);
  }

  editor->editing = TRUE;

  if (editor->escape != NLES_NONE) {
    if (n_line_editor_escape_feed(editor, value)) {
      error = n_line_editor_redraw(editor);
    }

    n_line_editor_unlock(editor);

    return error;
  }

  switch (value) {
  case 27:
    editor->escape  = NLES_STARTED;
    editor->pending = 0U;
    n_line_editor_unlock(editor);

    return error;
  case '\r':
  case '\n':
    *out_event = NLEE_LINE;
    n_line_editor_history_add(editor);
    error = n_line_editor_line_close(editor, "\n");
    n_line_editor_unlock(editor);

    return error;
  case 3:
    *out_event = NLEE_INTERRUPT;
    error      = n_line_editor_line_close(editor, "^C\n");
    n_line_editor_line_clear(editor);
    editor->editing = FALSE;
    n_line_editor_unlock(editor);

    return error;
  case 4:
    if (editor->length == 0U) {
      *out_event = NLEE_END;
      error      = n_line_editor_line_close(editor, "\n");
      n_line_editor_unlock(editor);

      return error;
    }

    n_line_editor_span_remove(editor, editor->cursor, n_line_editor_next_get(editor, editor->cursor));
    break;
  case 1:
    editor->cursor = 0U;
    break;
  case 5:
    editor->cursor = editor->length;
    break;
  case 2:
    editor->cursor = n_line_editor_previous_get(editor, editor->cursor);
    break;
  case 6:
    editor->cursor = n_line_editor_next_get(editor, editor->cursor);
    break;
  case 16:
    n_line_editor_key_apply(editor, 'A');
    break;
  case 14:
    n_line_editor_key_apply(editor, 'B');
    break;
  case 8:
  case 127:
    n_line_editor_span_remove(editor, n_line_editor_previous_get(editor, editor->cursor), editor->cursor);
    break;
  case 11:
    n_line_editor_span_remove(editor, editor->cursor, editor->length);
    break;
  case 21:
    n_line_editor_span_remove(editor, 0U, editor->cursor);
    break;
  case 23:
    from = editor->cursor;

    while (from != 0U && editor->line[from - 1U] == ' ') {
      from--;
    }

    while (from != 0U && editor->line[from - 1U] != ' ') {
      from--;
    }

    n_line_editor_span_remove(editor, from, editor->cursor);
    break;
  case 12:
    nexus_strings_string_builder_reset(&editor->frame);
    n_line_editor_frame_append(editor, "\033[H\033[2J");
    n_line_editor_frame_line(editor);
    error = n_line_editor_frame_write(editor);
    n_line_editor_unlock(editor);

    return error;
  case '\t':
    n_line_editor_byte_insert(editor, ' ');
    break;
  default:
    if (value < 32U) {
      n_line_editor_unlock(editor);

      return error;
    }

    n_line_editor_byte_insert(editor, value);
    break;
  }

  /* A character is drawn once all its bytes are here. */
  if (editor->pending == 0U) {
    error = n_line_editor_redraw(editor);
  }

  n_line_editor_unlock(editor);

  return error;
}

const char *nexus_line_editor_line_get(const NexusLineEditor *editor, uint_large *out_length) {
  NEXUS_PROGRAM_PRECONDITION(editor != NULL, "line_editor_line_get: editor must not be NULL");

  if (out_length != NULL) {
    *out_length = editor->length;
  }

  return editor->line;
}

NexusError *nexus_line_editor_read(NexusLineEditor *editor, NexusLineEditorEvent *out_event) {
  NexusError *error;
  NexusError *restored;
  boolean     readable;
  boolean     ended;

  NEXUS_PROGRAM_PRECONDITION(editor != NULL && out_event != NULL, "line_editor_read: arguments must not be NULL");

  *out_event = NLEE_NONE;
  error      = nexus_stdio_stdin_edit_begin();

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return error;
  }

  error = nexus_line_editor_line_begin(editor);

  while (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && *out_event == NLEE_NONE) {
    if (editor->input_offset == editor->input_length) {
      if (nexus_signals_received_get(NEXUS_SIGNAL_INTERRUPT) || nexus_signals_received_get(NEXUS_SIGNAL_TERMINATE)) {
        *out_event = NLEE_INTERRUPT;
        break;
      }

      error = nexus_platform_descriptor_wait_readable(N_LINE_EDITOR_STDIN, N_LINE_EDITOR_WAIT_MS, &readable);

      if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
        /* A signal can break the wait; the check above then ends the read. */
        if (nexus_signals_received_get(NEXUS_SIGNAL_INTERRUPT) || nexus_signals_received_get(NEXUS_SIGNAL_TERMINATE)) {
          error = NEXUS_PROGRAM_ERROR_SUCCESS();
        }

        continue;
      }

      if (!readable) {
        continue;
      }

      editor->input_offset = 0U;
      error                = nexus_platform_descriptor_read(N_LINE_EDITOR_STDIN, editor->input, N_LINE_EDITOR_INPUT, &editor->input_length, &ended);

      if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS && (ended || editor->input_length == 0U)) {
        *out_event = NLEE_END;
      }

      continue;
    }

    error = nexus_line_editor_byte_feed(editor, editor->input[editor->input_offset++], out_event);
  }

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS || (*out_event != NLEE_LINE && editor->editing)) {
    editor->editing = FALSE;
  }

  restored = nexus_stdio_stdin_edit_end();

  return error->code != GLOBAL_NEXUS_ERROR_SUCCESS ? error : restored;
}

NexusError *nexus_line_editor_print(NexusLineEditor *editor, const char *text) {
  uint_large  length;
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION(editor != NULL && text != NULL, "line_editor_print: arguments must not be NULL");

  length = nexus_strings_string_length_get(text);
  n_line_editor_lock(editor);
  nexus_strings_string_builder_reset(&editor->frame);

  if (editor->editing) {
    n_line_editor_frame_append(editor, "\r\033[2K");
  }

  n_line_editor_frame_append(editor, text);

  if (length == 0U || text[length - 1U] != '\n') {
    n_line_editor_frame_append(editor, "\n");
  }

  if (editor->editing) {
    n_line_editor_frame_line(editor);
  }

  error = n_line_editor_frame_write(editor);
  n_line_editor_unlock(editor);

  return error;
}
