#include "../fir.h"
#include "common/test_helpers.h"
#include "golden_vectors.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static void test_api_contract(void) {
  const float kernel[2] = {1.0f, 0.5f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const float reference_output[4] = {42.0f, 42.0f, 42.0f, 42.0f};
  float output[4];
  const size_t output_size = sizeof(output) / sizeof(output[0]);

  REQUIRE(output_size ==
          (sizeof(reference_output) / sizeof(reference_output[0])));

  CHECK(fir_new(NULL, 2) == NULL);
  CHECK(fir_new(kernel, 0) == NULL);
  CHECK(fir_new(NULL, 0) == NULL);
  fir_delete(NULL); // should not crash the program

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  memcpy(output, reference_output, output_size * sizeof(*output));
  fir_process_block(
      NULL, input, output,
      output_size); // since filter is NULL, output should stay unchanged
  CHECK_EXACT_ARRAY(output, reference_output, output_size);

  memcpy(output, reference_output, output_size * sizeof(*output));
  fir_process_block(filter, NULL, output, output_size);
  CHECK_EXACT_ARRAY(output, reference_output, output_size);

  fir_process_block(filter, input, NULL,
                    output_size); // doesn't crash the program

  memcpy(output, reference_output, output_size * sizeof(*output));
  fir_process_block(filter, input, output,
                    0); // output size of 0 leaves output unchanged
  CHECK_EXACT_ARRAY(output, reference_output, output_size);

  fir_delete(filter);
}

static void test_kernel_copy(void) {
  float kernel[3] = {1.0f, 2.0f, 3.0f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[3] = {1.0f, 0.0f, 0.0f};
  const float expected[3] = {1.0f, 2.0f, 3.0f};
  float output[3] = {0.0f, 0.0f, 0.0f};
  const size_t output_size = sizeof(output) / sizeof(output[0]);

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  // changing kernel array doesn't change internal kernel in fir_t
  kernel[0] = 100.0f;
  kernel[1] = 200.0f;
  kernel[2] = 300.0f;

  fir_process_block(filter, input, output, output_size);
  CHECK_EXACT_ARRAY(output, expected, output_size);

  fir_delete(filter);
}

static void test_input_unchanged(void) {
  const float kernel[2] = {1.0f, 0.5f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  float input_snapshot[4];
  const float expected[4] = {1.0f, 2.5f, 4.0f, 5.5f};
  float output[4];
  const size_t input_size = sizeof(input) / sizeof(input[0]);

  memcpy(input_snapshot, input, sizeof(input));

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_process_block(filter, input, output, input_size);

  CHECK_EXACT_ARRAY(input, input_snapshot,
                    input_size); // fir_process_block didn't modify the input
  CHECK_EXACT_ARRAY(output, expected, input_size);

  fir_delete(filter);
}

static void test_output_bounds(void) {
  const float kernel[2] = {1.0f, 0.5f};
  const size_t kernel_size = sizeof(kernel) / sizeof(kernel[0]);
  const float input[4] = {1.0f, 2.0f, 3.0f, 4.0f};
  const size_t n_samples = sizeof(input) / sizeof(input[0]);
  const float expected[4] = {1.0f, 2.5f, 4.0f, 5.5f};
  const float reference_output[5] = {42.0f, 42.0f, 42.0f, 42.0f, 42.0f};
  float output[5];
  const size_t output_size = sizeof(output) / sizeof(output[0]);
  REQUIRE(
      output_size >
      n_samples); // output needs to be at least one element longer than input
                  // in order to correctly check the fir_process_block bounds

  memcpy(output, reference_output, sizeof(output));

  fir_t *filter = fir_new(kernel, kernel_size);
  REQUIRE(filter != NULL);

  fir_process_block(filter, input, output, n_samples);

  CHECK_EXACT(
      output[n_samples],
      reference_output[n_samples]); // an element outside of fir_process_block
                                    // bounds stays untouched
  CHECK_EXACT_ARRAY(
      output, expected,
      n_samples); // elements up to n_samples are correctly written

  fir_delete(filter);
}

int main(void) {
  // line buffering ensures stdout is flushed in tests that crash
  setvbuf(stdout, NULL, _IOLBF, 0);

  printf("ABI: %s (sizeof(void*)=%zu, sizeof(size_t)=%zu)\n", abi_name(),
         sizeof(void *), sizeof(size_t));

  RUN_TEST(test_abi_sanity);
  RUN_TEST(test_golden_vectors);
  RUN_TEST(test_api_contract);
  RUN_TEST(test_kernel_copy);
  RUN_TEST(test_input_unchanged);
  RUN_TEST(test_output_bounds);
  skip_test("test_process_sample",
            "requires stateful fir implementation with buffered history");
  skip_test("test_process_block_invariance",
            "requires stateful fir implementation to check that output is the "
            "same when split across calls");

  return test_summary();
}
