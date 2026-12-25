#include "fir.h"
#include <stdio.h>

int main(void) {
  const float kernel[] = {0.0f, 1.0f, 1.0f, 0.0f};
  const size_t kernel_size = sizeof kernel / sizeof kernel[0];
  float input[8] = {1.0f};
  float output[8] = {0};
  const size_t n_samples = sizeof input / sizeof input[0];

  fir_t *filter = fir_new(kernel, kernel_size);
  if (!filter) {
    fprintf(stderr, "fir_new failed\n");
    return 1;
  }

  fir_process_block(filter, input, output, n_samples);
  fir_delete(filter);
  filter = NULL;

  printf("Output:");
  for (size_t i = 0; i < n_samples; i++) {
    printf(" %g", output[i]);
  }
  printf("\n");

  return 0;
}
