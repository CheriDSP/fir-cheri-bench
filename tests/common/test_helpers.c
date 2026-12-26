#include "test_helpers.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

static const char *current_test = "";
static bool current_failed = false;
static int tests_passed = 0;
static int tests_failed = 0;
static int tests_skipped = 0;

void fail(int line, const char *fmt, ...) {
  current_failed = true;

  va_list arguments;
  printf("  %s:%d: ", current_test, line);
  va_start(arguments, fmt);
  vprintf(fmt, arguments);
  va_end(arguments);
  printf("\n");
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
  fn();
  if (current_failed) {
    tests_failed++;
    printf("[FAIL] %s\n", test_name);
  } else {
    tests_passed++;
    printf("[PASS] %s\n", test_name);
  }
}

void skip_test(const char *test_name, const char *reason) {
  tests_skipped++;
  printf("[SKIP] %s (reason: %s)\n", test_name, reason);
}

int test_summary(void) {
  printf("\nSummary: %d passed, %d failed, %d skipped\n", tests_passed,
         tests_failed, tests_skipped);
  return tests_failed == 0 ? 0 : 1;
}
