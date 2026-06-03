.text
.align 2
.globl _sum_f32_asm

// float sum_f32_asm(const float *data, size_t len)
// x0 = data pointer, x1 = element count
// Returns sum in s0
_sum_f32_asm:
    mov x2, x0              // x2 = working pointer
    mov x3, x1              // x3 = remaining count

    movi v16.4s, #0         // 8 independent accumulators
    movi v17.4s, #0
    movi v18.4s, #0
    movi v19.4s, #0
    movi v20.4s, #0
    movi v21.4s, #0
    movi v22.4s, #0
    movi v23.4s, #0

    cmp x3, #32
    b.lo Ltail

Lmain_loop:
    // Load 8 vectors = 32 floats = 128 bytes
    ld1 {v0.4s, v1.4s, v2.4s, v3.4s}, [x2], #64
    ld1 {v4.4s, v5.4s, v6.4s, v7.4s}, [x2], #64

    fadd v16.4s, v16.4s, v0.4s
    fadd v17.4s, v17.4s, v1.4s
    fadd v18.4s, v18.4s, v2.4s
    fadd v19.4s, v19.4s, v3.4s
    fadd v20.4s, v20.4s, v4.4s
    fadd v21.4s, v21.4s, v5.4s
    fadd v22.4s, v22.4s, v6.4s
    fadd v23.4s, v23.4s, v7.4s

    subs x3, x3, #32
    cmp x3, #32
    b.hs Lmain_loop

    // Reduce 8 accumulators -> 1
    fadd v16.4s, v16.4s, v17.4s
    fadd v18.4s, v18.4s, v19.4s
    fadd v20.4s, v20.4s, v21.4s
    fadd v22.4s, v22.4s, v23.4s
    fadd v16.4s, v16.4s, v18.4s
    fadd v20.4s, v20.4s, v22.4s
    fadd v16.4s, v16.4s, v20.4s

    // Horizontal sum: 4 lanes -> scalar
    faddp v16.4s, v16.4s, v16.4s
    faddp s0, v16.2s

Ltail:
    cbz x3, Ldone

Ltail_loop:
    ldr s1, [x2], #4
    fadd s0, s0, s1
    subs x3, x3, #1
    b.ne Ltail_loop

Ldone:
    ret
