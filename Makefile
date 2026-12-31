TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
CC          := clang
AR          := llvm-ar

TARGET      := libraylib2D_ps4.a
HEADER_SRC  := include/raylib.h
HEADER_DST  := $(TOOLCHAIN)/include/raylib.h
LIB_DST     := $(TOOLCHAIN)/lib/$(TARGET)
OBJDIR      := build

CFLAGS      := --target=x86_64-pc-freebsd12-elf -fPIC -O2 -funwind-tables -Wall -Wextra \
               -Iinclude -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include

ifeq ($(strip $(TOOLCHAIN)),)
$(error OO_PS4_TOOLCHAIN nao esta definido)
endif

.PHONY: all clean uninstall

all: $(LIB_DST) $(HEADER_DST)
	@echo "Atualizado no toolchain: $(LIB_DST) e $(HEADER_DST)"

$(OBJDIR)/raylib_sdl.o: src/raylib_sdl.c $(HEADER_SRC)
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(LIB_DST): $(OBJDIR)/raylib_sdl.o
	@mkdir -p $(TOOLCHAIN)/lib
	$(AR) rcs $@ $<

$(HEADER_DST): $(HEADER_SRC)
	@mkdir -p $(TOOLCHAIN)/include
	cp -f $< $@

uninstall:
	rm -f $(LIB_DST) $(HEADER_DST)

clean:
	rm -rf $(OBJDIR)