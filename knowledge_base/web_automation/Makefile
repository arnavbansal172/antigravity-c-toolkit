# ==============================================================================
# Hardened Systems C Makefile: Web Automation & Knowledge Base
# Target: Linux x86_64 (Intel Core i3-1125G4 Tiger Lake AVX2/AVX-512)
# ==============================================================================

CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -Werror -O2 -std=c11 -D_FORTIFY_SOURCE=3 \
           -fstack-protector-strong -ftrivial-auto-var-init=zero \
           -fstack-clash-protection -fPIE -Iinclude -I/home/randombro/include
LDFLAGS ?= -pie -Wl,-z,relro,-z,now -lm
AR      ?= ar
ARFLAGS ?= rcs

BIN_DIR   := bin
SRC_DIR   := src
INC_DIR   := include
TEST_DIR  := tests
BUILD_DIR := build
LIB_DIR   := lib

LIB_TARGET         := $(LIB_DIR)/libweb_cache.a
UNIT_TARGET        := $(BIN_DIR)/test_web_cache
ADV_WIRE_TARGET    := $(BIN_DIR)/test_web_cache_adversarial
ADV_SCHEMA_TARGET  := $(BIN_DIR)/test_adversarial_m4
ADV_STRESS_TARGET  := $(BIN_DIR)/stress_challenger_m5_it2
E2E_TARGET         := $(BIN_DIR)/e2e_test_runner

.PHONY: all clean test test_web_cache test_adversarial test_adversarial_wire test_adversarial_schema test_adversarial_stress stress_adversarial e2e_test e2e_test_runner check check-dongle-safety sanitize sast

all: $(LIB_TARGET) $(UNIT_TARGET) $(ADV_WIRE_TARGET) $(ADV_SCHEMA_TARGET) $(ADV_STRESS_TARGET) $(E2E_TARGET)

# Object directory creation
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(LIB_DIR):
	@mkdir -p $(LIB_DIR)

$(BIN_DIR):
	@mkdir -p $(BIN_DIR)

# Compile production Web Cache engine object
$(BUILD_DIR)/web_cache.o: $(SRC_DIR)/web_cache.c $(INC_DIR)/web_cache.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Build static library lib/libweb_cache.a
$(LIB_TARGET): $(BUILD_DIR)/web_cache.o | $(LIB_DIR)
	$(AR) $(ARFLAGS) $@ $<

# Compile unit test harness into binary linked against libweb_cache.a
$(UNIT_TARGET): $(TEST_DIR)/test_web_cache.c $(LIB_TARGET) | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -L$(LIB_DIR) -lweb_cache $(LDFLAGS) -o $@

# Compile wire & persistence adversarial test harness
$(ADV_WIRE_TARGET): $(TEST_DIR)/test_web_cache_adversarial.c $(LIB_TARGET) | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -L$(LIB_DIR) -lweb_cache $(LDFLAGS) -o $@

# Compile schema & safety adversarial test harness
$(ADV_SCHEMA_TARGET): $(TEST_DIR)/test_adversarial_m4.c $(LIB_TARGET) | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -L$(LIB_DIR) -lweb_cache $(LDFLAGS) -o $@

# Compile Challenger adversarial stress test harness (74 invariants)
$(ADV_STRESS_TARGET): $(TEST_DIR)/stress_challenger_m5_it2.c $(LIB_TARGET) | $(BIN_DIR)
	$(CC) $(CFLAGS) $< -L$(LIB_DIR) -lweb_cache $(LDFLAGS) -o $@

# Compile Track B E2E runner linked against lib/libweb_cache.a
$(E2E_TARGET): $(LIB_TARGET)
	@$(MAKE) -C tests/e2e all

e2e_test_runner: $(E2E_TARGET)

# Execute native GCC static analysis with MITRE CWE diagnostics (-fanalyzer)
sast:
	@echo "[*] Running GCC static analyzer with MITRE CWE diagnostics (-fanalyzer)..."
	@echo "    [1/6] Analyzing production engine: $(SRC_DIR)/web_cache.c..."
	@$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c $(SRC_DIR)/web_cache.c -o /dev/null
	@echo "    [2/6] Analyzing unit test suite: $(TEST_DIR)/test_web_cache.c..."
	@$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c $(TEST_DIR)/test_web_cache.c -o /dev/null
	@echo "    [3/6] Analyzing wire adversarial suite: $(TEST_DIR)/test_web_cache_adversarial.c..."
	@$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c $(TEST_DIR)/test_web_cache_adversarial.c -o /dev/null
	@echo "    [4/6] Analyzing schema adversarial suite: $(TEST_DIR)/test_adversarial_m4.c..."
	@$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c $(TEST_DIR)/test_adversarial_m4.c -o /dev/null
	@echo "    [5/6] Analyzing Challenger stress suite: $(TEST_DIR)/stress_challenger_m5_it2.c..."
	@$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c $(TEST_DIR)/stress_challenger_m5_it2.c -o /dev/null
	@echo "    [6/6] Analyzing E2E test suite..."
	@$(MAKE) -C tests/e2e sast
	@echo "[+] SAST static verification complete: 0 CWE violations across all modules."

# Execute standalone unit test suite
test_web_cache: $(UNIT_TARGET)
	@./$(UNIT_TARGET)

# Execute wire & persistence adversarial test suite
test_adversarial_wire: $(ADV_WIRE_TARGET)
	@./$(ADV_WIRE_TARGET)

# Execute schema & safety adversarial test suite
test_adversarial_schema: $(ADV_SCHEMA_TARGET)
	@./$(ADV_SCHEMA_TARGET)

# Execute Challenger adversarial stress test suite
test_adversarial_stress: $(ADV_STRESS_TARGET)
	@./$(ADV_STRESS_TARGET)

stress_adversarial: test_adversarial_stress

# Execute all three adversarial test suites
test_adversarial: $(ADV_WIRE_TARGET) $(ADV_SCHEMA_TARGET) $(ADV_STRESS_TARGET)
	@echo "=== [1/3] Running Web Cache Wire & Persistence Adversarial Suite ==="
	@./$(ADV_WIRE_TARGET)
	@echo "=== [2/3] Running Web Cache Schema & Safety Adversarial Suite ==="
	@./$(ADV_SCHEMA_TARGET)
	@echo "=== [3/3] Running Challenger Adversarial Stress Suite ==="
	@./$(ADV_STRESS_TARGET)

# Execute Track B E2E suite
e2e_test: $(E2E_TARGET)
	@./$(E2E_TARGET) --all

# Audit codebase for prohibited Huawei E3372h flash writes
check-dongle-safety:
	@echo "[*] Auditing web_automation for prohibited Huawei E3372h flash writes..."
	@if grep --exclude="dongle_safety.h" --exclude="soc_telemetry.*" -rnE \
		"/dev/mtd|/dev/mtdblock|flash_erase|nandwrite|flashcp|AT\^NVWREX|AT\^GODLOAD" $(SRC_DIR) $(INC_DIR) 2>/dev/null; then \
		echo "[-] CRITICAL VIOLATION: Forbidden raw MTD / flash write commands detected!"; \
		exit 1; \
	fi
	@echo "[+] Dongle flash safety audit passed: 0 prohibited raw flash calls found."

# Target test: compiles and runs bin/test_web_cache
test: test_web_cache

# Target check: runs full quality gate (dongle safety, SAST, unit tests, adversarial tests, and e2e tests)
check: check-dongle-safety sast test test_adversarial e2e_test

# Target sanitize: compiles and runs test suites under AddressSanitizer and UndefinedBehaviorSanitizer
sanitize:
	@$(MAKE) clean
	@$(MAKE) CFLAGS="$(CFLAGS) -fsanitize=address,undefined -g" LDFLAGS="$(LDFLAGS) -fsanitize=address,undefined" all test test_adversarial e2e_test

clean:
	@$(MAKE) -C tests/e2e clean
	rm -rf $(BUILD_DIR) $(LIB_DIR) $(UNIT_TARGET) $(ADV_WIRE_TARGET) $(ADV_SCHEMA_TARGET) $(ADV_STRESS_TARGET) $(E2E_TARGET)
