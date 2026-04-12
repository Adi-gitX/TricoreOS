# TriCoreOS — Phase 1 Build File
#
# Targets
#   make          → compile everything → ./tricoreos
#   make run      → compile + launch the shell
#   make clean    → remove object files and the binary
#   make rebuild  → clean + full recompile

CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -std=c99 -g

SRCS    := main.c shell.c string.c memory.c commands.c
OBJS    := $(SRCS:.c=.o)
TARGET  := tricoreos

# ────────────────────────────────────────────────────────────────────
.PHONY: all run clean rebuild

all: $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build complete → ./$(TARGET)"

# Compile each .c → .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Compile + run
run: all
	./$(TARGET)

# Remove build artefacts
clean:
	rm -f $(OBJS) $(TARGET)

# Full recompile from scratch
rebuild: clean all

# ────────────────────────────────────────────────────────────────────
# Dependency tracking (header changes force recompilation)
main.o:     main.c     memory.h shell.h
shell.o:    shell.c    shell.h commands.h string.h
string.o:   string.c   string.h
memory.o:   memory.c   memory.h
commands.o: commands.c commands.h string.h memory.h
