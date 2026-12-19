# Pure C AI & Tensor Engine Architecture

Building high-speed neural networks and transformer inference directly in C99 without Python or PyTorch dependencies (`llama2.c`, `llm.c`, and `ggml` design patterns).

---

## 1. Contiguous Flat Tensor Representation

In pure C, avoid multi-pointer representations (`float **`). Store tensors as a single contiguous array in Row-Major order:

```c
#include <stdint.h>
#include <stddef.h>
#include <math.h>

typedef struct {
    float  *data;
    size_t  rows;
    size_t  cols;
} Matrix;

static inline float mat_get(const Matrix *m, size_t r, size_t c) {
    return m->data[r * m->cols + c];
}

static inline void mat_set(Matrix *m, size_t r, size_t c, float val) {
    m->data[r * m->cols + c] = val;
}
```

---

## 2. High-Performance Matrix Multiplication (`GEMM`)

A naive 3-loop matrix multiply causes CPU cache misses. High-speed C engines use **cache blocking (tiling)** and loop reordering (`i-k-j` order):

```c
#define BLOCK_SIZE 64

// High-speed CPU Cache-Friendly GEMM: C = A * B
void matmul_tiled(const float *A, const float *B, float *C, size_t M, size_t N, size_t K) {
    // Clear output buffer C
    for (size_t i = 0; i < M * N; i++) C[i] = 0.0f;

    // Blocked tiled multiplication
    for (size_t ii = 0; ii < M; ii += BLOCK_SIZE) {
        size_t i_max = (ii + BLOCK_SIZE < M) ? ii + BLOCK_SIZE : M;

        for (size_t kk = 0; kk < K; kk += BLOCK_SIZE) {
            size_t k_max = (kk + BLOCK_SIZE < K) ? kk + BLOCK_SIZE : K;

            for (size_t jj = 0; jj < N; jj += BLOCK_SIZE) {
                size_t j_max = (jj + BLOCK_SIZE < N) ? jj + BLOCK_SIZE : N;

                for (size_t i = ii; i < i_max; i++) {
                    for (size_t k = kk; k < k_max; k++) {
                        float a_ik = A[i * K + k];
                        for (size_t j = jj; j < j_max; j++) {
                            C[i * N + j] += a_ik * B[k * N + j];
                        }
                    }
                }
            }
        }
    }
}
```

---

## 3. Hardware SIMD Vectorization (ARM NEON & AVX2)

Neural activations and dot products can be accelerated 4x–8x using CPU SIMD intrinsics:

### ARM NEON Dot-Product (For ARM Cortex-A9 / Raspberry Pi)
```c
#if defined(__ARM_NEON)
#include <arm_neon.h>

float dot_product_neon(const float *a, const float *b, size_t n) {
    float32x4_t sum_vec = vdupq_n_f32(0.0f);
    size_t i = 0;

    for (; i + 4 <= n; i += 4) {
        float32x4_t va = vld1q_f32(&a[i]);
        float32x4_t vb = vld1q_f32(&b[i]);
        sum_vec = vmlaq_f32(sum_vec, va, vb);
    }

    float sum = vgetq_lane_f32(sum_vec, 0) + vgetq_lane_f32(sum_vec, 1) +
                vgetq_lane_f32(sum_vec, 2) + vgetq_lane_f32(sum_vec, 3);

    // Accumulate remainder
    for (; i < n; i++) {
        sum += a[i] * b[i];
    }
    return sum;
}
#endif
```

---

## 4. Numerically Stable Softmax (Zero Allocation)

Prevent float overflow in attention mechanisms by subtracting the maximum element before exponentiation:

```c
void softmax_inplace(float *x, size_t size) {
    if (size == 0) return;

    // Find maximum
    float max_val = x[0];
    for (size_t i = 1; i < size; i++) {
        if (x[i] > max_val) max_val = x[i];
    }

    // Exponentiate & accumulate sum
    float sum = 0.0f;
    for (size_t i = 0; i < size; i++) {
        x[i] = expf(x[i] - max_val);
        sum += x[i];
    }

    // Normalize
    float inv_sum = 1.0f / sum;
    for (size_t i = 0; i < size; i++) {
        x[i] *= inv_sum;
    }
}
```

---

## 5. RMSNorm (Root Mean Square Normalization)

The standard normalization in modern architectures (Llama 2 / Llama 3 / Mistral):

```c
void rmsnorm(float *out, const float *x, const float *weight, size_t size, float eps) {
    float sum_sq = 0.0f;
    for (size_t i = 0; i < size; i++) {
        sum_sq += x[i] * x[i];
    }
    float scale = 1.0f / sqrtf((sum_sq / (float)size) + eps);

    for (size_t i = 0; i < size; i++) {
        out[i] = x[i] * scale * weight[i];
    }
}
```
