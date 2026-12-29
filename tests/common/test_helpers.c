#include "test_helpers.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

static const char *current_test = "";
static bool current_failed = false;
static int tests_passed = 0;
static int tests_failed = 0;
static int tests_skipped = 0;
static char error_log[4096];
static size_t error_log_len = 0;
static bool error_log_truncated = false;
static double total_test_seconds = 0.0;

static double now_seconds(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
    return 0.0;
  }
  return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static void error_vprintf(const char *fmt, va_list args) {
  if (error_log_len >= sizeof(error_log) - 1) {
    error_log_truncated = true;
    return;
  }

  size_t remaining = sizeof(error_log) - error_log_len;
  int written = vsnprintf(error_log + error_log_len, remaining, fmt, args);
  if (written < 0) {
    error_log_truncated = true;
    return;
  }

  if ((size_t)written >= remaining) {
    error_log_len = sizeof(error_log) - 1;
    error_log_truncated = true;
  } else {
    error_log_len += (size_t)written;
  }
}

static void error_printf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  error_vprintf(fmt, args);
  va_end(args);
}

void fail(int line, const char *fmt, ...) {
  current_failed = true;

  error_printf("  %s:%d: ", current_test, line);

  va_list arguments;
  va_start(arguments, fmt);
  error_vprintf(fmt, arguments);
  va_end(arguments);

  error_printf("\n");
}

void check_near(double lhs, double rhs, double absolute_tolerance,
                double relative_tolerance, const char *expr, int line) {
  double diff = lhs >= rhs ? lhs - rhs : rhs - lhs;
  double magnitude = rhs >= 0 ? rhs : -rhs;
  double tolerance = absolute_tolerance + relative_tolerance * magnitude;
  if (!(diff <= tolerance)) {
    fail(line,
         "CHECK_NEAR failed: %s = %.17g, expected %.17g (diff %.17g > "
         "tolerance %.17g)",
         expr, lhs, rhs, diff, tolerance);
  }
}

void run_test(const char *test_name, test_fn fn) {
  current_test = test_name;
  current_failed = false;
  error_log_len = 0;
  error_log[0] = '\0';
  error_log_truncated = false;

  printf("[RUN] %s\n", test_name);

  double start = now_seconds();
  fn();
  double elapsed = now_seconds() - start;
  total_test_seconds += elapsed;

  if (current_failed) {
    tests_failed++;
    printf("[FAIL] %s (%.3f ms)\n%s", test_name, elapsed * 1000.0, error_log);
    if (error_log_truncated) {
      printf("  ... error output truncated ...\n");
    }
  } else {
    tests_passed++;
    printf("[PASS] %s (%.3f ms)\n", test_name, elapsed * 1000.0);
  }
}

void skip_test(const char *test_name, const char *reason) {
  tests_skipped++;
  printf("[SKIP] %s (reason: %s)\n", test_name, reason);
}

int test_summary(void) {
  printf("\nSummary: %d passed, %d failed, %d skipped; Total test time: %.3f "
         "ms\n\n",
         tests_passed, tests_failed, tests_skipped,
         total_test_seconds * 1000.0);
  return tests_failed == 0 ? 0 : 1;
}
