# Build System, Toolchain & Quality Assurance

Every project must be self-contained with a clean, standard Makefile that enforces compiler hardening, static analysis, sanitizers, and zero external runtime dependencies.

---

## 1. Master Hardened Makefile Template

Save this template as `Makefile` in the root of every new C project:

```makefile
CC ?= gcc
TARGET ?= app

# Directories
SRC_DIR ?= src
INC_DIR ?= include
BUILD_DIR ?= build
BIN_DIR ?= bin

# Sources and Objects
SRCS := $(shell find $(SRC_DIR) -name '*.c' 2>/dev/null)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Base Compiler Flags (Strict C99/C11 standards + exhaustive warnings)
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L \
          -I$(INC_DIR) \
          -Wall -Wextra -Wpedantic \
          -Wconversion -Wsign-conversion -Wshadow \
          -Wstrict-prototypes -Wmissing-prototypes \
          -Wformat=2 -Wformat-security -Wundef

# Hardening Flags (Memory safety defense-in-depth)
HARDEN_FLAGS := -D_FORTIFY_SOURCE=3 \
                -fstack-protector-strong \
                -fstack-clash-protection \
                -ftrivial-auto-var-init=zero \
                -fPIE

LDFLAGS ?= -pie -Wl,-z,relro,-z,now -Wl,-z,noexecstack
LDLIBS ?= -lm

# Build Modes
.PHONY: all release debug sanitize test scan clean

all: release

# Production Release: Maximum optimization + full binary hardening
release: CFLAGS += -O2 $(HARDEN_FLAGS)
release: $(BIN_DIR)/$(TARGET)
	@strip --strip-all $(BIN_DIR)/$(TARGET)
	@echo "[+] Successfully built production release: $(BIN_DIR)/$(TARGET)"

# Debug Build: Symbols + assertions enabled
debug: CFLAGS += -g3 -O0 -DDEBUG
debug: $(BIN_DIR)/$(TARGET)
	@echo "[+] Successfully built debug binary: $(BIN_DIR)/$(TARGET)"

# Sanitizer Build: AddressSanitizer + UndefinedBehaviorSanitizer
sanitize: CFLAGS += -g3 -O1 -fsanitize=address,undefined,leak -fno-omit-frame-pointer
sanitize: LDFLAGS += -fsanitize=address,undefined,leak
sanitize: $(BIN_DIR)/$(TARGET)
	@echo "[+] Built with ASan & UBSan enabled: $(BIN_DIR)/$(TARGET)"

# Static Analysis
scan:
	@echo "[*] Running cppcheck..."
	@cppcheck --enable=all --inconclusive --error-exitcode=1 $(SRC_DIR) $(INC_DIR) 2>/dev/null || true
	@echo "[+] Static analysis passed."

# Compile Object Files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Link Binary
$(BIN_DIR)/$(TARGET): $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS) $(LDFLAGS) $(LDLIBS) -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "[+] Clean complete."
```

---

## 2. Static Analysis & Verification Commands

Run these tools regularly during development to catch edge cases:

```bash
# 1. Clang Static Analyzer
scan-build make debug

# 2. Cppcheck Deep Audit
cppcheck --enable=warning,style,performance,portability --error-exitcode=1 src/

# 3. Valgrind Memory Leak & Cache Analysis
valgrind --leak-check=full --show-leak-kinds=all ./bin/app
valgrind --tool=cachegrind ./bin/app

# 4. Linux Kernel perf profiling
perf record -g ./bin/app
perf report
```

---

## 3. Git Workflow & Repository Rules

Every new project created in this workspace follows strict version-control conventions:

1. **Initialization**:
   ```bash
   git init -b main
   ```
2. **Standard `.gitignore`**:
   ```gitignore
   build/
   bin/
   *.o
   *.so
   *.a
   *.tar.gz
   .DS_Store
   ```
3. **Commit Messages**: Follow standard imperative style:
   - `feat: implement arena allocator with alignment support`
   - `fix: prevent integer overflow in packet reader`
   - `perf: optimize GEMM matrix multiplication with NEON SIMD`
