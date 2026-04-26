CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -std=c99 -g

SRCS    := main.c shell.c string.c memory.c commands.c math.c scheduler.c
OBJS    := $(SRCS:.c=.o)
TARGET  := tricoreos

.PHONY: all run clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build complete → ./$(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

rebuild: clean all

main.o:      main.c      memory.h scheduler.h shell.h
shell.o:     shell.c     shell.h commands.h string.h scheduler.h
string.o:    string.c    string.h
memory.o:    memory.c    memory.h
math.o:      math.c      math.h
scheduler.o: scheduler.c scheduler.h string.h
commands.o:  commands.c  commands.h string.h memory.h scheduler.h math.h
