TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
CC          := clang
AR          := llvm-ar

TARGET      := libraylib2D_ps4.a

CFLAGS      := --target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -Wall -Wextra \
               -Iinclude -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include

ifeq ($(strip $(TOOLCHAIN)),)
$(error OO_PS4_TOOLCHAIN nao esta definido)
endif

.PHONY: all install clean

all: $(TARGET)

$(TARGET): raylib_sdl.o
	$(AR) rcs $@ $<

raylib_sdl.o: src/raylib_sdl.c include/raylib.h
	$(CC) $(CFLAGS) -c -o $@ $<

install: $(TARGET)
	mkdir -p $(TOOLCHAIN)/lib $(TOOLCHAIN)/include
	cp $(TARGET) $(TOOLCHAIN)/lib/
	cp include/raylib.h $(TOOLCHAIN)/include/
	@echo "$(TARGET) instalada com sucesso no PS4Toolchain!"

clean:
	rm -f *.o *.a