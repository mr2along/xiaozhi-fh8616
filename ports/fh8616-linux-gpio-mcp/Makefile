CC ?= arm-linux-gcc
CFLAGS ?= -Os -Wall -Wextra -std=c99 -D_GNU_SOURCE
CJSON_CFLAGS ?=
CJSON_LIBS ?= -lcjson
TARGET ?= fh_gpio_mcpd

all: $(TARGET)

$(TARGET): fh_gpio_mcpd.c
	$(CC) $(CFLAGS) $(CJSON_CFLAGS) -o $@ $< $(CJSON_LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
