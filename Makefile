# a500lib - build examples (or your game) with vbcc for the Amiga 500.
#
#   make                 build EX (default 02_vsprites) as dh0/game
#   make EX=03_tilemap   build another example as dh0/game
#   make examples        build every example into dh0/<name>
#   make run             start WinUAE with dh0/ as the boot drive
#   make header          regenerate a500lib.h from engine/ (needs Python 3)
#   make clean
#
# Needs: VBCC environment variable set, vc/vbccm68k/vasmm68k_mot/vlink on PATH.
# For "make run": WINUAE = path to winuae64.exe, KICKSTART = path to a
# Kickstart 1.3 ROM (kept OUTSIDE this repository).

EX      ?= 02_vsprites
CC      := vc
CFLAGS  := +kick13 -c99 -O2 -cpu=68000 -I.
EXAMPLES := $(notdir $(wildcard examples/*))

WINUAE    ?= winuae64.exe
KICKSTART ?= $(error set KICKSTART to your Kickstart 1.3 ROM file)

ifeq ($(OS),Windows_NT)
  RM  := del /Q
  fix  = $(subst /,\,$1)
else
  RM  := rm -f
  fix  = $1
endif

.PHONY: all examples run header clean

all: dh0/game

dh0/game: examples/$(EX)/main.c a500lib.h
	$(CC) $(CFLAGS) -o $@ $<

examples: $(addprefix dh0/,$(EXAMPLES))

dh0/%: examples/%/main.c a500lib.h
	$(CC) $(CFLAGS) -o $@ $<

run: dh0/game
	"$(WINUAE)" -f uae/a500.uae -s "kickstart_rom_file=$(KICKSTART)" \
	  -s "filesystem2=rw,DH0:game:$(CURDIR)/dh0,0"

header:
	python tools/amalgamate.py

clean:
	-$(RM) $(call fix,dh0/game) $(addprefix $(call fix,dh0/),$(EXAMPLES))
