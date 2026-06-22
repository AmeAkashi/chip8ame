CC = gcc
CFLAGS = -Wall -Wextra -iquote include -O2
DBGFLAGS = -Wall -Wextra -iquote include -Og -g -pg

OBJS_ := main.o chip-8.o
OBJS := $(addprefix obj/,$(OBJS_))
DBGOBJS := $(addprefix obj/debug/,$(OBJS_))

.PHONY : clean all release debug

release : bin/release/chip8ame

debug : bin/debug/chip8ame

all : bin/release/chip8ame bin/debug/chip8ame

# Release build rules

bin/release/chip8ame : $(OBJS)
	$(CC) $(CFLAGS) -Wl,--gc-sections -s -o $@ $^ -lSDL2

obj/main.o : src/main.c include/chip-8.h
	$(CC) $(CFLAGS) -I/usr/include/SDL2 -D_REENTRANT -ffunction-sections -fdata-sections -c -o $@ $<

obj/chip-8.o: src/chip-8.c include/chip-8.h
	$(CC) $(CFLAGS) -I/usr/include/SDL2 -D_REENTRANT -ffunction-sections -fdata-sections -c -o $@ $<
# Debug build rules

bin/debug/chip8ame : $(DBGOBJS)
	$(CC) $(DBGFLAGS) -o $@ $^ -lSDL2

obj/debug/main.o : src/main.c include/chip-8.h
	$(CC) $(DBGFLAGS) -I/usr/include/SDL2 -D_REENTRANT -c -o $@ $<

obj/debug/chip-8.o: src/chip-8.c include/chip-8.h
	$(CC) $(DBGFLAGS) -I/usr/include/SDL2 -D_REENTRANT -c -o $@ $<

# Clean all built files

clean :
	rm bin/release/chip8ame obj/*.o bin/debug/chip8ame obj/debug/*.o
