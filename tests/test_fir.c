#include "../fir.h"
#include "common/test_helpers.h"
#include "golden_vectors.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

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

static void test_golden_vectors(void) {
  for (size_t i = 0; i < GOLDEN_VECTOR_COUNT; i++) {
    const golden_vector *vector = &golden_vectors[i];
    fir_t *current_fir = fir_new(vector->kernel, vector->kernel_size);
    CHECK(current_fir != NULL);
    if (current_fir == NULL) {
      continue;
    }

    float *output = malloc(vector->n_samples * sizeof(*output));
    CHECK(output != NULL);
    if (output == NULL) {
      fir_delete(current_fir);
      continue;
    }

    fir_process_block(current_fir, vector->input, output, vector->n_samples);

    for (size_t j = 0; j < vector->n_samples; j++) {
      if (vector->check_type == EXACT) {
        CHECK_EXACT(output[j], vector->expected[j]);
      } else {
        CHECK_NEAR(output[j], vector->expected[j], 1e-5, 1e-5);
      }
    }

    free(output);
    fir_delete(current_fir);
  }
}

int main(void) {
  // line buffering ensures stdout is flushed in tests that crash
  setvbuf(stdout, NULL, _IOLBF, 0);

  printf("ABI: %s (sizeof(void*)=%zu, sizeof(size_t)=%zu)\n", abi_name(),
         sizeof(void *), sizeof(size_t));

  RUN_TEST(test_abi_sanity);
  RUN_TEST(test_golden_vectors);

  return test_summary();
}
