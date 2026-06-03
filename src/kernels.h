#ifndef KERNELS_H
#define KERNELS_H

#include <stddef.h>

float sum_f32_c(const float *data, size_t len);
float sum_f32_neon_dep_c(const float *data, size_t len);
float sum_f32_neon_tuned_c(const float *data, size_t len);
float sum_f32_asm(const float *data, size_t len);

#endif
