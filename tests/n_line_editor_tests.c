#include <nexus.h>

#define CHECK(condition) NEXUS_PROGRAM_ASSERT_ALWAYS((condition), "%s", #condition)
#define SUCCEEDS(call)   CHECK((call)->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code)

/* What the editor last wrote to its screen. */
typedef struct NLineEditorTestScreen {
  char       bytes[1024];
  uint_large length;
} NLineEditorTestScreen;

static NexusError *n_line_editor_test_write(const byte *bytes, uint_large length, void *user_data) {
  NLineEditorTestScreen *screen = (NLineEditorTestScreen *)user_data;

  CHECK(length < NEXUS_SIZEOF(screen->bytes));
  nexus_memory_bytes_copy(bytes, screen->bytes, length);
  screen->bytes[length] = '\0';
  screen->length        = length;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

/* Summary: feeds every byte of keys, returning the event of the last one. */
static NexusLineEditorEvent n_line_editor_test_type(NexusLineEditor *editor, const char *keys) {
  NexusLineEditorEvent event = NLEE_NONE;

  for (; *keys != '\0'; keys++) {
    SUCCEEDS(nexus_line_editor_byte_feed(editor, (byte)*keys, &event));
  }

  return event;
}

static boolean n_line_editor_test_line_is(const NexusLineEditor *editor, const char *expected) {
  return nexus_strings_string_equals(nexus_line_editor_line_get(editor, NULL), expected);
}

static void n_line_editor_test_editing(NexusLineEditor *editor) {
  uint_large length;

  CHECK(n_line_editor_test_type(editor, "abc") == NLEE_NONE);
  CHECK(n_line_editor_test_type(editor, "\033[DX") == NLEE_NONE);
  CHECK(n_line_editor_test_line_is(editor, "abXc"));
  CHECK(n_line_editor_test_type(editor, "\r") == NLEE_LINE);
  CHECK(n_line_editor_test_line_is(editor, "abXc"));
  /* The line feed that follows a carriage return enters no second line. */
  CHECK(n_line_editor_test_type(editor, "\n") == NLEE_NONE);

  /* A character of several bytes moves and erases as one. */
  (void)n_line_editor_test_type(editor, "a\303\251b\033[D\177");
  CHECK(n_line_editor_test_line_is(editor, "ab"));
  (void)n_line_editor_test_type(editor, "\033[H\033[3~");
  CHECK(n_line_editor_test_line_is(editor, "b"));
  (void)n_line_editor_test_type(editor, "\033[Fc\001a\005d");
  CHECK(n_line_editor_test_line_is(editor, "abcd"));
  (void)n_line_editor_test_type(editor, "\025one two three\027");
  CHECK(n_line_editor_test_line_is(editor, "one two "));
  (void)n_line_editor_test_type(editor, "\001\006\006\006\013");
  CHECK(n_line_editor_test_line_is(editor, "one"));
  (void)nexus_line_editor_line_get(editor, &length);
  CHECK(length == 3U);
  CHECK(n_line_editor_test_type(editor, "\n") == NLEE_LINE);
}

static void n_line_editor_test_history(NexusLineEditor *editor) {
  (void)n_line_editor_test_type(editor, "first\n");
  (void)n_line_editor_test_type(editor, "second\n");
  (void)n_line_editor_test_type(editor, "second\n"); /* kept once */
  (void)n_line_editor_test_type(editor, "draft\033[A");
  CHECK(n_line_editor_test_line_is(editor, "second"));
  (void)n_line_editor_test_type(editor, "\033[A");
  CHECK(n_line_editor_test_line_is(editor, "first"));
  (void)n_line_editor_test_type(editor, "\033[B\033[B");
  CHECK(n_line_editor_test_line_is(editor, "draft"));

  /* Only the newest two lines are kept. */
  (void)n_line_editor_test_type(editor, "\025third\n\033[A\033[A\033[A\033[A");
  CHECK(n_line_editor_test_line_is(editor, "second"));
  (void)n_line_editor_test_type(editor, "\n");
}

static void n_line_editor_test_ends(NexusLineEditor *editor) {
  CHECK(n_line_editor_test_type(editor, "x\003") == NLEE_INTERRUPT);
  CHECK(n_line_editor_test_line_is(editor, ""));
  CHECK(n_line_editor_test_type(editor, "ab\033[D\004") == NLEE_NONE);
  CHECK(n_line_editor_test_line_is(editor, "a"));
  CHECK(n_line_editor_test_type(editor, "\177\004") == NLEE_END);
}

static void n_line_editor_test_screen(NexusLineEditor *editor, const NLineEditorTestScreen *screen) {
  SUCCEEDS(nexus_line_editor_line_begin(editor));
  (void)n_line_editor_test_type(editor, "half\033[D");
  SUCCEEDS(nexus_line_editor_print(editor, "heard something"));
  CHECK(nexus_strings_string_equals(screen->bytes, "\r\033[2Kheard something\n> half\r\033[5C"));

  /* A line wider than the terminal shows the part around the cursor. */
  (void)n_line_editor_test_type(editor, "\005 typed and more");
  CHECK(nexus_strings_string_equals(screen->bytes, "\r\033[2K>  more\r\033[7C"));

  /* Once entered, the whole line stays on screen and printing leaves it alone. */
  CHECK(n_line_editor_test_type(editor, "\r") == NLEE_LINE);
  CHECK(nexus_strings_string_equals(screen->bytes, "\r\033[2K> half typed and more\n"));
  SUCCEEDS(nexus_line_editor_print(editor, "later\n"));
  CHECK(nexus_strings_string_equals(screen->bytes, "later\n"));
}

int main(void) {
  NexusLineEditorConfiguration configuration = nexus_line_editor_configuration_default();
  NLineEditorTestScreen        screen;
  NexusLineEditor             *editor;

  configuration.write            = n_line_editor_test_write;
  configuration.write_user_data  = &screen;
  configuration.columns          = 9U;
  configuration.history_capacity = 2U;
  SUCCEEDS(nexus_line_editor_create(&configuration, &editor));
  n_line_editor_test_editing(editor);
  n_line_editor_test_history(editor);
  n_line_editor_test_ends(editor);
  n_line_editor_test_screen(editor, &screen);
  nexus_line_editor_destroy(editor);
  nexus_line_editor_destroy(NULL);

  return 0;
}
