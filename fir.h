#ifndef FIR_H
#define FIR_H

#include <stddef.h>

typedef struct fir fir_t;

fir_t *fir_new(const float *kernel, size_t kernel_size);
void fir_delete(fir_t *filter);

float fir_process_sample(fir_t *filter, float x);
void fir_process_block(fir_t *filter, const float *input, float *output,
                       size_t n_samples);

#endif
