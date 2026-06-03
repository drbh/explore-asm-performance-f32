#include "kernels.h"

#include <arm_neon.h>

float sum_f32_c(const float *data, size_t len) {
    float sum = 0.0f;

    for (size_t i = 0; i < len; i++) {
        sum += data[i];
    }

    return sum;
}

float sum_f32_neon_dep_c(const float *data, size_t len) {
    size_t i = 0;
    float32x4_t acc = vdupq_n_f32(0.0f);

    for (; i + 16 <= len; i += 16) {
        float32x4_t a = vld1q_f32(data + i);
        float32x4_t b = vld1q_f32(data + i + 4);
        float32x4_t c = vld1q_f32(data + i + 8);
        float32x4_t d = vld1q_f32(data + i + 12);

        acc = vaddq_f32(acc, a);
        acc = vaddq_f32(acc, b);
        acc = vaddq_f32(acc, c);
        acc = vaddq_f32(acc, d);
    }

    float sum = vaddvq_f32(acc);
    for (; i < len; i++) {
        sum += data[i];
    }

    return sum;
}

float sum_f32_neon_tuned_c(const float *data, size_t len) {
    size_t i = 0;
    float32x4_t acc0 = vdupq_n_f32(0.0f);
    float32x4_t acc1 = vdupq_n_f32(0.0f);
    float32x4_t acc2 = vdupq_n_f32(0.0f);
    float32x4_t acc3 = vdupq_n_f32(0.0f);

    for (; i + 16 <= len; i += 16) {
        float32x4_t a = vld1q_f32(data + i);
        float32x4_t b = vld1q_f32(data + i + 4);
        float32x4_t c = vld1q_f32(data + i + 8);
        float32x4_t d = vld1q_f32(data + i + 12);

        acc0 = vaddq_f32(acc0, a);
        acc1 = vaddq_f32(acc1, b);
        acc2 = vaddq_f32(acc2, c);
        acc3 = vaddq_f32(acc3, d);
    }

    float32x4_t acc = vaddq_f32(vaddq_f32(acc0, acc1), vaddq_f32(acc2, acc3));
    float sum = vaddvq_f32(acc);
    for (; i < len; i++) {
        sum += data[i];
    }

    return sum;
}
