CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic

ifeq ($(OS),Windows_NT)
EXE = .exe
RUN_TEST = .\test_runner.exe
RUN_BENCH = ..\bench.exe
MAKE_RESULTS = if not exist results mkdir results
CLEAN = if exist bench.exe del /Q bench.exe
CLEAN_TEST = if exist test_runner.exe del /Q test_runner.exe
else
EXE =
RUN_TEST = ./test_runner
RUN_BENCH = ../bench
MAKE_RESULTS = mkdir -p results
CLEAN = rm -f bench
CLEAN_TEST = rm -f test_runner
endif

COMMON = graph.c dijkstra.c
HEADERS = graph.h dijkstra.h

.PHONY: all test report clean

all: bench$(EXE)

bench$(EXE): bench.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) bench.c $(COMMON) -o $@

test_runner$(EXE): test.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) test.c $(COMMON) -o $@

test: test_runner$(EXE)
	$(RUN_TEST)

report: bench$(EXE)
	$(MAKE_RESULTS)
	cd results && $(RUN_BENCH) --report

clean:
	$(CLEAN)
	$(CLEAN_TEST)
