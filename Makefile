CC = gcc
CFLAGS = -Wall -Wextra -iquote include
DBGFLAGS = -Og -g -pg

SRCS := $(shell find ./src -name '*.c')
OBJS_ := $(SRCS:./src/%.c=%.o)
OBJS := $(addprefix obj/,$(OBJS_))
DBGOBJS := $(addprefix obj/debug/,$(OBJS_))
DEPS := $(OBJS:.o=.d) $(DBGOBJS:.o=.d)

.PHONY : clean all release debug

release : bin/release/chip8ame

debug : bin/debug/chip8ame

all : bin/release/chip8ame bin/debug/chip8ame

# Release build rules

bin/release/chip8ame : $(OBJS)
	$(CC) $(CFLAGS) -O2 -Wl,--gc-sections -s -o $@ $^ -lSDL2 -lm

obj/%.o: src/%.c
	$(CC) $(CFLAGS) -O2 -MMD -MP -isystem /usr/include/SDL2 -D_REENTRANT -ffunction-sections -fdata-sections -c -o $@ $<

# Debug build rules

bin/debug/chip8ame : $(DBGOBJS)
	$(CC) $(CFLAGS) $(DBGFLAGS) -o $@ $^ -lSDL2 -lm

obj/debug/%.o : src/%.c
	$(CC) $(CFLAGS) $(DBGFLAGS) -MMD -MP -isystem /usr/include/SDL2 -D_REENTRANT -c -o $@ $<

# Clean all built files

clean :
	rm bin/release/chip8ame obj/*.o bin/debug/chip8ame obj/debug/*.o

-include $(DEPS)
