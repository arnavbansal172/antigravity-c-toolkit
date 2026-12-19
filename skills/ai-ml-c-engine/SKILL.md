---
name: ai-ml-c-engine
description: Pure C neural network engines, transformer models (llama2.c, llm.c), tensor math, matrix multiplication, SIMD optimization, and zero-dependency machine learning architectures.
---

# Pure C Machine Learning & Neural Network Engine

## Principles
- **Zero Heavy Dependencies**: Implement tensor math, neural layers, and transformers strictly from scratch in standard C99/C11.
- **Hardware Acceleration**: Optimize matrix multiplication (`GEMM`) using cache blocking, AVX2 / AVX-512 / ARM NEON intrinsics, and loop unrolling.
- **Memory Efficiency**: Contiguous flat tensor buffers with explicit memory layouts (Row-Major format).

## Supported Architectures
1. **Transformer Inference (like llama2.c / llm.c)**:
   - RoPE (Rotary Positional Embeddings)
   - Multi-Head Attention & Multi-Query Attention (MHA/MQA/GQA)
   - SwiGLU / GeLU feedforward networks
   - RMSNorm / LayerNorm
   - Softmax with numerical stability tricks (max subtraction)
   - KV Cache management for autoregressive token generation
2. **Quantization Formats**:
   - FP32, FP16, INT8, and INT4 (Q4_0, Q8_0) block quantization.
3. **Training & Backpropagation**:
   - Automatic differentiation with reverse-mode computational graphs.
   - AdamW / SGD optimizers with weight decay.
