CC ?= gcc
override CFLAGS += -Wall -Wextra -Werror -O2 -std=c11 -D_FORTIFY_SOURCE=3 \
          -fstack-protector-strong -ftrivial-auto-var-init=zero \
          -fstack-clash-protection -fPIE \
          -I../../include -I/home/randombro/include
override LDFLAGS += -pie -Wl,-z,relro,-z,now -lm

BIN_DIR = ../../bin
LIB_DIR = ../../lib
LIB_TARGET = $(LIB_DIR)/libweb_cache.a
TARGET = $(BIN_DIR)/e2e_test_runner

SRCS = test_runner.c \
       e2e_oracle.c \
       test_tier1_features.c \
       test_tier2_boundaries.c \
       test_tier3_combinations.c \
       test_tier4_scenarios.c

OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(LIB_TARGET):
	@$(MAKE) -C ../.. lib/libweb_cache.a

$(TARGET): $(OBJS) $(LIB_TARGET)
	@mkdir -p $(BIN_DIR)
	$(CC) $(OBJS) -L$(LIB_DIR) -lweb_cache $(LDFLAGS) -o $(TARGET)

%.o: %.c e2e_test.h e2e_oracle.h ../../include/web_cache.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	$(TARGET) --all

sast:
	@echo "[*] Running GCC -fanalyzer on E2E test suite..."
	@for f in $(SRCS); do \
		echo "          $$f..."; \
		$(CC) $(CFLAGS) -fanalyzer -fdiagnostics-show-cwe -c "$$f" -o /dev/null || exit 1; \
	done
	@echo "[+] E2E SAST verification complete: 0 CWE violations."

clean:
	rm -f $(OBJS) $(TARGET) *.gcda *.gcno

.PHONY: all test clean sast
