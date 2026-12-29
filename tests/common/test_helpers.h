#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include <stddef.h>

typedef void (*test_fn)(void);

#define FAIL(...)                                                              \
  do {                                                                         \
    fail(__LINE__, __VA_ARGS__);                                               \
  } while (0)

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fail(__LINE__, "CHECK failed: %s", #cond);                               \
    }                                                                          \
  } while (0)

#define REQUIRE(cond)                                                          \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fail(__LINE__, "REQUIRE failed: %s", #cond);                             \
      return;                                                                  \
    }                                                                          \
  } while (0)

#define CHECK_EXACT(lhs, rhs)                                                  \
  do {                                                                         \
    double l_ = (double)(lhs);                                                 \
    double r_ = (double)(rhs);                                                 \
    if (l_ != r_) {                                                            \
      fail(__LINE__, "CHECK_EXACT failed: %s = %.17g, expected %.17g", #lhs,   \
           l_, r_);                                                            \
    }                                                                          \
  } while (0)

#define CHECK_EXACT_ARRAY(lhs, rhs, count)                                     \
  do {                                                                         \
    size_t check_count_ = (size_t)(count);                                     \
    for (size_t check_i_ = 0; check_i_ < check_count_; check_i_++) {           \
      CHECK_EXACT((lhs)[check_i_], (rhs)[check_i_]);                           \
    }                                                                          \
  } while (0)

#define CHECK_NEAR(lhs, rhs, absolute_tolerance, relative_tolerance)           \
  do {                                                                         \
    check_near((double)(lhs), (double)(rhs), (double)(absolute_tolerance),     \
               (double)(relative_tolerance), #lhs, __LINE__);                  \
  } while (0)

#define RUN_TEST(fn)                                                           \
  do {                                                                         \
    run_test(#fn, fn);                                                         \
  } while (0)

void fail(int line, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void check_near(double lhs, double rhs, double absolute_tolerance,
                double relative_tolerance, const char *expr, int line);
void run_test(const char *test_name, test_fn fn);
void skip_test(const char *test_name, const char *reason);
int test_summary(void);

#endif
