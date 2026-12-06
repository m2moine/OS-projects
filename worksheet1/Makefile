CC = gcc
CFLAGS = -m32 -c
LDFLAGS = -m32 -no-pie
ASM = nasm
ASMFLAGS = -f elf -I src/

TARGETS = src/task1 src/task1_2 src/task2_1 src/task2_2 src/task2_3
COMMON_OBJS = src/driver.o src/asm_io.o

.PHONY: all clean

all: $(TARGETS)

# Shared object files
src/driver.o: src/driver.c
	$(CC) $(CFLAGS) $< -o $@

src/asm_io.o: src/asm_io.asm src/asm_io.inc
	$(ASM) $(ASMFLAGS) src/asm_io.asm -o $@

# Pattern rule to assemble any .asm file in src/
src/%.o: src/%.asm src/asm_io.inc
	$(ASM) $(ASMFLAGS) $< -o $@

# Link each executable
src/task1: src/task1.o $(COMMON_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

src/task1_2: src/task1_2.o $(COMMON_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

src/task2_1: src/task2_1.o $(COMMON_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

src/task2_2: src/task2_2.o $(COMMON_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

src/task2_3: src/task2_3.o $(COMMON_OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

clean:
	rm -f src/*.o $(TARGETS)