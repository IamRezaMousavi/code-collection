/**
 * @Author: Reza Mousavi
 * @Date:   2025-10-30 00:13:44
 * @Last Modified by:   Reza Mousavi
 * @Last Modified time: 2026-12-10 16:44:41
 */

#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define RED_TEXT "\033[0;31m"
#define GREEN_TEXT "\033[0;32m"
#define YELLOW_TEXT "\033[0;33m"
#define BLUE_TEXT "\033[0;34m"
#define MAGENTA_TEXT "\033[0;35m"
#define CYAN_TEXT "\033[0;36m"

#define BOLD_RED_TEXT "\033[1;31m"
#define BOLD_GREEN_TEXT "\033[1;32m"
#define BOLD_YELLOW_TEXT "\033[1;33m"
#define BOLD_BLUE_TEXT "\033[1;34m"
#define BOLD_MAGENTA_TEXT "\033[1;35m"
#define BOLD_CYAN_TEXT "\033[1;36m"

#define UNDERLINE_RED_TEXT "\033[4;31m"
#define UNDERLINE_GREEN_TEXT "\033[4;32m"
#define UNDERLINE_YELLOW_TEXT "\033[4;33m"
#define UNDERLINE_BLUE_TEXT "\033[4;34m"
#define UNDERLINE_MAGENTA_TEXT "\033[4;35m"
#define UNDERLINE_CYAN_TEXT "\033[4;36m"

#define RESET_TEXT "\033[0m"

void setupConsole(void);
void restoreConsole(void);

#ifdef _WIN32
// Some old MinGW/CYGWIN distributions don't define this:
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

static HANDLE stdoutHandle;
static DWORD outModeInit;

void setupConsole(void) {
  DWORD outMode = 0;
  stdoutHandle = GetStdHandle(STD_OUTPUT_HANDLE);

  if (stdoutHandle == INVALID_HANDLE_VALUE)
    exit(GetLastError());

  if (!GetConsoleMode(stdoutHandle, &outMode))
    exit(GetLastError());

  outModeInit = outMode;

  // Enable ANSI escape codes
  outMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;

  if (!SetConsoleMode(stdoutHandle, outMode))
    exit(GetLastError());
}

void restoreConsole(void) {
  printf(RESET_TEXT);

  // Reset console mode
  if (!SetConsoleMode(stdoutHandle, outModeInit))
    exit(GetLastError());
}
#else
void setupConsole(void) {}

void restoreConsole(void) {
  printf(RESET_TEXT);
}
#endif

int main(int argc, const char *argv[]) {
  setupConsole();

  printf("Reset\n");
  printf(RED_TEXT "HI" RESET_TEXT "\n");
  printf("Reset\n");
  printf(GREEN_TEXT "HI" RESET_TEXT "\n");
  printf("Reset\n");
  printf(MAGENTA_TEXT "HI" RESET_TEXT "\n");
  printf("Reset\n");
  printf(BOLD_RED_TEXT "HI" RESET_TEXT "\n");
  printf("Reset\n");
  printf(UNDERLINE_GREEN_TEXT "HI" RESET_TEXT "\n");
  printf("Reset\n");

  restoreConsole();
  return 0;
}
