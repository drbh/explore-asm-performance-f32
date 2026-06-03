#include "kernels.h"

#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef float (*sum_fn)(const float *, size_t);

static volatile float g_sink;

static double now_seconds(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        perror("clock_gettime");
        exit(1);
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static size_t parse_input_size(int argc, char **argv) {
    if (argc < 2) {
        return 64 * 1024;
    }

    char *end = NULL;
    errno = 0;
    unsigned long value = strtoul(argv[1], &end, 10);
    if (errno != 0 || end == argv[1] || value == 0) {
        fprintf(stderr, "usage: %s [positive-size][K|M|G]\n", argv[0]);
        exit(2);
    }

    size_t multiplier = 1024 * 1024;
    if (*end != '\0') {
        if (end[1] != '\0') {
            fprintf(stderr, "usage: %s [positive-size][K|M|G]\n", argv[0]);
            exit(2);
        }

        switch (*end) {
        case 'K':
        case 'k':
            multiplier = 1024;
            break;
        case 'M':
        case 'm':
            multiplier = 1024 * 1024;
            break;
        case 'G':
        case 'g':
            multiplier = 1024 * 1024 * 1024;
            break;
        default:
            fprintf(stderr, "usage: %s [positive-size][K|M|G]\n", argv[0]);
            exit(2);
        }
    }

    return (size_t)value * multiplier;
}

static void fill_input(float *data, size_t len) {
    uint32_t state = 0x12345678u;

    for (size_t i = 0; i < len; i++) {
        state = state * 1664525u + 1013904223u;
        // Small values in [-1, 1) to limit accumulation error
        data[i] = (float)(int32_t)(state >> 16) / 32768.0f;
    }
}

static void validate(const char *name, sum_fn fn, const float *data, size_t len, float ref) {
    float result = fn(data, len);
    float rel_err = fabsf(result - ref) / fabsf(ref);
    printf("  %-16s %14.6f  rel_err %.2e%s\n",
           name, (double)result, (double)rel_err,
           rel_err > 1e-3f ? "  ** WARNING **" : "");
}

static double bench_one(const char *name, sum_fn fn, const float *data, size_t len) {
    size_t iters = 1;
    double elapsed = 0.0;

    do {
        double start = now_seconds();
        for (size_t i = 0; i < iters; i++) {
            g_sink += fn(data, len);
        }
        elapsed = now_seconds() - start;
        if (elapsed < 0.20) {
            iters *= 2;
        }
    } while (elapsed < 0.20);

    double best = 1e100;

    for (int sample = 0; sample < 9; sample++) {
        double start = now_seconds();
        for (size_t i = 0; i < iters; i++) {
            g_sink += fn(data, len);
        }
        elapsed = now_seconds() - start;
        if (elapsed < best) {
            best = elapsed;
        }
    }

    double bytes = (double)len * sizeof(float) * (double)iters;
    double gib_per_second = bytes / best / (1024.0 * 1024.0 * 1024.0);
    double ns_per_byte = best * 1e9 / bytes;

    printf("%-16s %8.2f GiB/s  %7.4f ns/byte  (%zu iters, best %.3f ms)\n",
           name, gib_per_second, ns_per_byte, iters, best * 1000.0);

    return gib_per_second;
}

int main(int argc, char **argv) {
    (void)pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);

    size_t len = parse_input_size(argc, argv);
    // len is byte count from parser; convert to element count
    size_t num_floats = len / sizeof(float);

    float *data = NULL;
    if (posix_memalign((void **)&data, 64, num_floats * sizeof(float)) != 0) {
        perror("posix_memalign");
        return 1;
    }

    fill_input(data, num_floats);

    float ref = sum_f32_c(data, num_floats);

    printf("input: %.3f MiB (%zu floats, %zu bytes)\n\n",
           (double)(num_floats * sizeof(float)) / (1024.0 * 1024.0), num_floats, num_floats * sizeof(float));

    printf("correctness (ref = %.6f):\n", (double)ref);
    validate("C -O3",        sum_f32_c,            data, num_floats, ref);
    validate("C NEON dep",   sum_f32_neon_dep_c,   data, num_floats, ref);
    validate("C NEON tuned", sum_f32_neon_tuned_c, data, num_floats, ref);
    validate("asm fadd",     sum_f32_asm,          data, num_floats, ref);

    printf("\nthroughput:\n");
    double c_gib        = bench_one("C -O3",        sum_f32_c,            data, num_floats);
    double neon_dep_gib = bench_one("C NEON dep",   sum_f32_neon_dep_c,   data, num_floats);
    double neon_tuned_gib = bench_one("C NEON tuned", sum_f32_neon_tuned_c, data, num_floats);
    double asm_gib      = bench_one("asm fadd",     sum_f32_asm,          data, num_floats);

    printf("\nspeedup:\n");
    printf("  asm / C:          %6.3fx\n", asm_gib / c_gib);
    printf("  asm / NEON dep:   %6.3fx\n", asm_gib / neon_dep_gib);
    printf("  asm / NEON tuned: %6.3fx\n", asm_gib / neon_tuned_gib);

    free(data);
    return (int)(unsigned)(*(volatile unsigned *)&g_sink) & 0;
}
