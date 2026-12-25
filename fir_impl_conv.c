#include "fir.h"
#include <stdlib.h>
#include <string.h>

struct fir {
  float *kernel;
  size_t kernel_size;
};

fir_t *fir_new(const float *kernel, size_t kernel_size) {
  if (!kernel || kernel_size == 0) {
    return NULL;
  }

  fir_t *filter = malloc(sizeof(*filter));
  if (!filter) {
    return NULL;
  }
  filter->kernel = malloc(kernel_size * sizeof(*(filter->kernel)));
  if (!filter->kernel) {
    free(filter);
    return NULL;
  }
  memcpy(filter->kernel, kernel, kernel_size * sizeof(*(filter->kernel)));
  filter->kernel_size = kernel_size;

  return filter;
}

void fir_delete(fir_t *filter) {
  if (!filter) {
    return;
  }

  free(filter->kernel);
  free(filter);
}

void fir_process_block(fir_t *filter, const float *input, float *output,
                       size_t n_samples) {
  if (!filter || !input || !output) {
    return;
  }

  for (size_t i = 0; i < n_samples; i++) {
    float accumulator = 0.0f;
    size_t kernel_bound =
        (i < filter->kernel_size) ? i + 1 : filter->kernel_size;
    for (size_t j = 0; j < kernel_bound; j++) {
      accumulator += filter->kernel[j] * input[i - j];
    }
    output[i] = accumulator;
  }
}

// No real usage in this no-buffer simple implementation
float fir_process_sample(fir_t *filter, float x) {
  float y = 0.0f;
  fir_process_block(filter, &x, &y, 1);
  return y;
}
