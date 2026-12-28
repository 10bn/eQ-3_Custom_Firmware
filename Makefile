PYTHON ?= python3
NODE ?= node
CC ?= cc
HOST_FLAGS = -std=c99 -O2 -Wall -Wextra -Werror -pedantic -Ifirmware
LOCAL_TOOLS = $(firstword $(wildcard local/toolchain/sdcc/*/bin/))
SDCC ?= $(LOCAL_TOOLS)sdcc
SIM ?= $(LOCAL_TOOLS)ucsim_stm8
STM8_FLAGS = -mstm8 --std-c99 --opt-code-size --Werror -Ifirmware
SOURCES = firmware/control.c firmware/bthome.c firmware/group.c
HEADERS = $(SOURCES:.c=.h)
STM8_OBJECTS = build/stm8/test_control.rel $(patsubst firmware/%.c,build/stm8/%.rel,$(SOURCES))

.PHONY: test test-capture test-sheet
test: test-capture test-sheet test-control test-stress

test-capture:
	$(PYTHON) -B -m unittest discover -s tests -p 'test_*.py'

test-sheet:
	$(NODE) --test tests/check-sheet.mjs

.PHONY: test-control test-stress test-stm8 test-sanitize demo
demo: build/demo
	./build/demo

build/demo: tools/demo.c $(SOURCES) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(HOST_FLAGS) $(CFLAGS) tools/demo.c $(SOURCES) -o $@

test-control: build/test_control
	./build/test_control

test-stress: build/stress
	./build/stress

build/stress: tests/stress.c $(SOURCES) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(HOST_FLAGS) $(CFLAGS) tests/stress.c $(SOURCES) -o $@

build/test_control: tests/test_control.c $(SOURCES) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(HOST_FLAGS) $(CFLAGS) tests/test_control.c $(SOURCES) -o $@

test-sanitize:
	mkdir -p build
	$(CC) $(HOST_FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/test_control.c $(SOURCES) -o build/sanitize
	./build/sanitize
	$(CC) $(HOST_FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/stress.c $(SOURCES) -o build/stress-san
	./build/stress-san

build/stm8/%.rel: firmware/%.c $(HEADERS) Makefile
	mkdir -p build/stm8
	$(SDCC) $(STM8_FLAGS) -c $< -o $@

build/stm8/test_control.rel: tests/test_control.c $(HEADERS) Makefile
	mkdir -p build/stm8
	$(SDCC) $(STM8_FLAGS) --max-allocs-per-node 300 -c $< -o $@

build/stm8/test.ihx: $(STM8_OBJECTS)
	$(SDCC) -mstm8 $(STM8_OBJECTS) -o $@

test-stm8: build/test_control build/stm8/test.ihx
	$(PYTHON) -B tests/simulate.py $(SIM) ./build/test_control build/stm8/test.ihx
