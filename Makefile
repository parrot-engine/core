BUILD_NAME=$(shell $(CC) -dumpmachine)

SRC_DIR=src
SRC_DIR=src
BUILD_DIR=$(BUILD_DIR)/$(BUILD_NAME)

CC=gcc
AR=ar

CFLAGS += -std=c99 -pedantic-errors
CFLAGS += -Wall -Werror
CFLAGS += -Iinclude
CFLAGS += -g
CFLAGS += $(EXTRA_CFLAGS) $(EXTRA_FLAGS)

SRCS=$(shell find $(SRC_DIR) -type f -name "*.c")
OBJS=$(patsubst %, $(BUILD_DIR)/%.o, $(SRCS))

OUTPUT_STATIC=$(BUILD_DIR)/libparrotcore.a
TEST=$(BUILD_DIR)/test

.PHONY: all
all: $(OUTPUT_STATIC)

$(OUTPUT_STATIC): $(OBJS)
	$(AR) rcs $@ $(OBJS)

.PHONY: test
test: $(TEST)
	exec $(TEST)

$(TEST): $(OUTPUT_STATIC) test.c
	$(CC) $(CFLAGS) -o $@ $(shell pwd)/test.c $(OUTPUT_STATIC) -lm

$(BUILD_DIR)/%.o: %
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $(shell pwd)/$<

.PHONY: clean
clean:
	rm -r $(BUILD_DIR)
