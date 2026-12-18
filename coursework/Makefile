CC = gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
ifeq ($(OS),Windows_NT)
EXE = .exe
RUN = ./
CLEAN = del /Q demo_app.exe test_runner.exe bench.exe 2>nul
else
EXE =
RUN = ./
CLEAN = rm -f demo_app test_runner bench
endif
COMMON = hash.c
.PHONY: all demo test report clean
all: demo_app$(EXE) test_runner$(EXE) bench$(EXE)
demo: demo_app$(EXE)
	$(RUN)demo_app$(EXE)
demo_app$(EXE): main.c $(COMMON) hash.h
	$(CC) $(CFLAGS) main.c $(COMMON) -o $@
test_runner$(EXE): test.c $(COMMON) hash.h
	$(CC) $(CFLAGS) test.c $(COMMON) -o $@
test: test_runner$(EXE)
	$(RUN)test_runner$(EXE)
bench$(EXE): bench.c $(COMMON) hash.h
	$(CC) $(CFLAGS) bench.c $(COMMON) -o $@
report: bench$(EXE)
	$(RUN)bench$(EXE)
clean:
	-$(CLEAN)
