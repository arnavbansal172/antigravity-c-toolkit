# Hardened Memory Safety in Pure C

To achieve military-grade security in pure C and eliminate ~70% of industry zero-days (buffer overflows, Use-After-Free, double-free), code must be designed around **deterministic lifetime architectures**.

---

## 1. The Arena Allocator (Eliminating Heap Vulnerabilities)

In standard C, dynamic memory using `malloc()` and `free()` introduces fragmentation, dangling pointers, Use-After-Free (UAF), and double-free bugs.

### Architectural Rule
* **Allocate once** upfront (at startup or thread initialization).
* **Bump-allocate** sequentially without individual frees.
* **Reset** the arena offset when a request, network packet, or frame completes.
* **Result**: UAF and double-free are mathematically impossible.

### Production Implementation
```c
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

#define ARENA_ALIGNMENT 8
#define ALIGN_UP(n, align) (((n) + (align) - 1) & ~((align) - 1))

typedef struct {
    uint8_t *buffer;
    size_t   capacity;
    size_t   offset;
} Arena;

void arena_init(Arena *a, void *backing_memory, size_t capacity) {
    a->buffer = (uint8_t *)backing_memory;
    a->capacity = capacity;
    a->offset = 0;
}

void *arena_alloc(Arena *a, size_t size) {
    size_t aligned_size = ALIGN_UP(size, ARENA_ALIGNMENT);
    
    // Bounds check to prevent buffer overflow
    if (a->offset + aligned_size > a->capacity || a->offset + aligned_size < a->offset) {
        return NULL; // Out of memory
    }
    
    void *ptr = &a->buffer[a->offset];
    a->offset += aligned_size;
    return ptr;
}

void *arena_alloc_zero(Arena *a, size_t size) {
    void *ptr = arena_alloc(a, size);
    if (ptr) {
        memset(ptr, 0, size);
    }
    return ptr;
}

// Scratch Arena: Temporary memory checkpoint
typedef struct {
    Arena *arena;
    size_t prev_offset;
} ScratchArena;

ScratchArena scratch_begin(Arena *a) {
    return (ScratchArena){ .arena = a, .prev_offset = a->offset };
}

void scratch_end(ScratchArena s) {
    s.arena->offset = s.prev_offset;
}

void arena_reset(Arena *a) {
    a->offset = 0;
}
```

---

## 2. Bounded Slices (Banish Null-Terminated Strings)

Raw `char *` strings cause buffer overflows (`strcpy`, `sprintf`, off-by-one errors). Replace them entirely with **Length-Prefixed Slices**.

### Bounded Slice Primitive
```c
typedef struct {
    const uint8_t *data;
    size_t         len;
} ByteSlice;

#define SLICE_LITERAL(str) ((ByteSlice){ .data = (const uint8_t *)(str), .len = sizeof(str) - 1 })

static inline ByteSlice slice_from_parts(const void *data, size_t len) {
    return (ByteSlice){ .data = (const uint8_t *)data, .len = len };
}

static inline bool slice_equals(ByteSlice a, ByteSlice b) {
    if (a.len != b.len) return false;
    return memcmp(a.data, b.data, a.len) == 0;
}

static inline bool slice_starts_with(ByteSlice src, ByteSlice prefix) {
    if (src.len < prefix.len) return false;
    return memcmp(src.data, prefix.data, prefix.len) == 0;
}

// Sub-slice with strict bounds checking
static inline bool slice_sub(ByteSlice src, size_t offset, size_t len, ByteSlice *out) {
    if (offset > src.len || offset + len > src.len || offset + len < offset) {
        return false; // Prevent integer overflow and out-of-bounds
    }
    out->data = src.data + offset;
    out->len = len;
    return true;
}
```

---

## 3. Safe Stream Deserialization

When parsing incoming network packets or AT responses, consume bytes sequentially using verified bounds checking:

```c
typedef struct {
    ByteSlice slice;
    size_t    cursor;
} SliceReader;

static inline void reader_init(SliceReader *r, ByteSlice s) {
    r->slice = s;
    r->cursor = 0;
}

static inline size_t reader_remaining(const SliceReader *r) {
    return (r->cursor <= r->slice.len) ? (r->slice.len - r->cursor) : 0;
}

static inline bool reader_read_u8(SliceReader *r, uint8_t *out) {
    if (reader_remaining(r) < sizeof(uint8_t)) return false;
    *out = r->slice.data[r->cursor++];
    return true;
}

static inline bool reader_read_u16_be(SliceReader *r, uint16_t *out) {
    if (reader_remaining(r) < sizeof(uint16_t)) return false;
    const uint8_t *p = &r->slice.data[r->cursor];
    *out = (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
    r->cursor += 2;
    return true;
}

static inline bool reader_read_u32_be(SliceReader *r, uint32_t *out) {
    if (reader_remaining(r) < sizeof(uint32_t)) return false;
    const uint8_t *p = &r->slice.data[r->cursor];
    *out = ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |
           ((uint32_t)p[3]);
    r->cursor += 4;
    return true;
}
```

---

## 4. Integer Overflow Protection

Always guard against arithmetic wrap-around before sizing allocations or slices:

```c
static inline bool safe_add_size(size_t a, size_t b, size_t *out) {
    #if defined(__has_builtin) && __has_builtin(__builtin_add_overflow)
        return !__builtin_add_overflow(a, b, out);
    #else
        if (SIZE_MAX - a < b) return false;
        *out = a + b;
        return true;
    #endif
}

static inline bool safe_mul_size(size_t a, size_t b, size_t *out) {
    #if defined(__has_builtin) && __has_builtin(__builtin_mul_overflow)
        return !__builtin_mul_overflow(a, b, out);
    #else
        if (a > 0 && SIZE_MAX / a < b) return false;
        *out = a * b;
        return true;
    #endif
}
```

---

## 5. Compiler Defense-in-Depth Flags

Enforce these compiler flags in your Makefile to catch mistakes during compilation and abort immediately upon any runtime corruption attempt:

```makefile
# Strict diagnostic warnings treated as errors
WARN_FLAGS := -Wall -Wextra -Wpedantic -Werror \
              -Wconversion -Wsign-conversion -Wshadow \
              -Wstrict-prototypes -Wmissing-prototypes \
              -Wformat=2 -Wformat-security -Wundef

# Hardening against buffer overflows, stack smashing, and control-flow hijacking
HARDEN_FLAGS := -D_FORTIFY_SOURCE=3 \
                -fstack-protector-strong \
                -ftrivial-auto-var-init=zero \
                -fstack-clash-protection \
                -fPIE -pie \
                -Wl,-z,relro,-z,now \
                -Wl,-z,noexecstack

# Debug / Sanitizer flags (run in CI or local test targets)
SAN_FLAGS := -fsanitize=address,undefined,leak \
             -fno-omit-frame-pointer
```
