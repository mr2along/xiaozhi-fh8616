CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
BUILD := build
.PHONY: all test clean
all: $(BUILD)/hal-smoke
$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/hal-smoke: hal/hal_stub.c tests/hal_smoke.c hal/hal.h | $(BUILD)
	$(CC) $(CFLAGS) -Ihal hal/hal_stub.c tests/hal_smoke.c -o $@
test: $(BUILD)/hal-smoke
	./$(BUILD)/hal-smoke
clean:
	rm -rf $(BUILD)
