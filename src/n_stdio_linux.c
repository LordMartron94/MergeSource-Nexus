#include "../nexus.h"

#ifdef NEXUS_PLATFORM_LINUX
#  include <errno.h>
#  include <stdlib.h>
#  include <sys/ioctl.h>
#  include <termios.h>
#  include <unistd.h>

static struct termios n_stdio_saved_attributes;
static boolean        n_stdio_editing            = FALSE;
static boolean        n_stdio_cleanup_registered = FALSE;

static void n_stdio_restore_on_exit(void) {
  if (n_stdio_editing) {
    while (tcsetattr(STDIN_FILENO, TCSANOW, &n_stdio_saved_attributes) != 0 && errno == EINTR) {
    }
  }
}

NexusError *nexus_stdio_stdin_edit_begin(void) {
  struct termios attributes;
  int            result;

  NEXUS_PROGRAM_PRECONDITION(!n_stdio_editing, "stdin_edit_begin: a terminal editing scope is already active");

  if (!nexus_stdio_stdin_is_terminal()) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STDIO_ERROR_EDIT_UNAVAILABLE, "%s", "stdin is not an interactive terminal");
  }

  if (!n_stdio_cleanup_registered) {
    if (atexit(n_stdio_restore_on_exit) != 0) {
      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_STDIO_ERROR_CLEANUP_REGISTRATION_FAILED, "%s",
                                         "failed to register terminal restoration at exit");
    }

    n_stdio_cleanup_registered = TRUE;
  }

  if (tcgetattr(STDIN_FILENO, &n_stdio_saved_attributes) != 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to read stdin terminal attributes");
  }

  attributes = n_stdio_saved_attributes;
  attributes.c_lflag &= (tcflag_t) ~(ICANON | ECHO | ISIG | IEXTEN);
  attributes.c_iflag &= (tcflag_t) ~(ICRNL | INLCR | IGNCR | IXON);
  attributes.c_cc[VMIN]  = 1;
  attributes.c_cc[VTIME] = 0;

  do {
    result = tcsetattr(STDIN_FILENO, TCSANOW, &attributes);
  } while (result != 0 && errno == EINTR);

  if (result != 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to enable stdin terminal editing");
  }

  n_stdio_editing = TRUE;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_stdio_stdin_edit_end(void) {
  int result;

  if (!n_stdio_editing) {
    return NEXUS_PROGRAM_ERROR_SUCCESS();
  }

  do {
    result = tcsetattr(STDIN_FILENO, TCSANOW, &n_stdio_saved_attributes);
  } while (result != 0 && errno == EINTR);

  if (result != 0) {
    return NEXUS_PROGRAM_ERROR_FROM_ERRNO("failed to restore stdin terminal attributes");
  }

  n_stdio_editing = FALSE;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

uint32 nexus_stdio_stdout_columns_get(void) {
  struct winsize size;

  return ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 ? (uint32)size.ws_col : 0U;
}
#endif
