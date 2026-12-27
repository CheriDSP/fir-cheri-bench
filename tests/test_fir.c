#include "common/test_helpers.h"
#include <stddef.h>
#include <stdio.h>

static const char *abi_name(void) {
#if defined(__CHERI_PURE_CAPABILITY__)
  return "purecap";
#elif defined(__CHERI_HYBRID__)
  return "hybrid";
#else
  return "plain";
#endif
}

static void test_abi_sanity(void) {
#ifdef __CHERI_PURE_CAPABILITY__
  CHECK(sizeof(void *) == 16);
#else
  CHECK(sizeof(void *) == 8);
#endif
  CHECK(sizeof(size_t) == 8);
}

int main(void) {
  // line buffering ensures stdout is flushed in tests that crash
  setvbuf(stdout, NULL, _IOLBF, 0);

  printf("ABI: %s (sizeof(void*)=%zu, sizeof(size_t)=%zu)\n", abi_name(),
         sizeof(void *), sizeof(size_t));

  RUN_TEST(test_abi_sanity);

  return test_summary();
}
