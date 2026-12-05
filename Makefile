# GFC.Amiga - build examples (or your game) with vbcc for the Amiga 500.
#
#   make                 build EX (default 02_vsprites) as dh0/game
#   make EX=03_tilemap   build another example as dh0/game
#   make examples        build every example into dh0/<name>
#   make run             start WinUAE (built-in AROS ROM), dh0/ as boot drive
#   make adf             bootable floppy image dist/$(GAME).adf
#   make hdf             bootable 2 MB hardfile  dist/$(GAME).hdf
#   make menu            one bootable hardfile dist/GFCDemos.hdf with every
#                        example and a menu (00_menu) to start them
#   make header          regenerate gfc.h from engine/ (needs Python 3)
#   make clean
#
# ADF/HDF need xdftool from amitools (pip install amitools). Both images
# hold s/startup-sequence (starts the game) and a drawer $(GAME) with the
# program $(EXE) and its icon. Example: make adf EX=03_tilemap GAME=Tilemap
#
# Needs: VBCC environment variable set, vc/vbccm68k/vasmm68k_mot/vlink on PATH.
# For "make run": WINUAE = path to winuae64.exe. WinUAE's built-in AROS
# ROM is used, so no Kickstart file is needed.

EX      ?= 02_vsprites
GAME    ?= Game
EXE     ?= game
XDFTOOL ?= xdftool
CC      := vc
CFLAGS  := +kick13 -c99 -O2 -cpu=68000 -I.
EXAMPLES := $(notdir $(wildcard examples/*))

WINUAE    ?= winuae64.exe

ifeq ($(OS),Windows_NT)
  RM  := del /Q
  fix  = $(subst /,\,$1)
else
  RM  := rm -f
  fix  = $1
endif

.PHONY: all examples run adf hdf menu header clean

all: dh0/game

dh0/game: examples/$(EX)/main.c gfc.h FORCE
	$(CC) $(CFLAGS) -o $@ $<

examples: $(addprefix dh0/,$(EXAMPLES))

dh0/%: examples/%/main.c gfc.h
	$(CC) $(CFLAGS) -o $@ $<

run: dh0/game
	"$(WINUAE)" -f uae/a500.uae -s "kickstart_rom_file=:AROS" \
	  -s "filesystem2=rw,DH0:game:$(CURDIR)/dh0,0"

# --- disk images ----------------------------------------------------------
# Both get the same content: s/startup-sequence, $(GAME)/$(EXE) + icon.
# Files in examples/$(EX)/data/ go into a "data" drawer next to the program
# (the game reads them as PROGDIR:data/<name>).
DATA_FILES   = $(wildcard examples/$(EX)/data/*)
DATA_CONTENT = $(if $(DATA_FILES),+ makedir $(GAME)/data \
  $(foreach f,$(DATA_FILES),+ write $(f) $(GAME)/data/$(notdir $(f))))
DISK_CONTENT = + makedir s + write dist/startup-sequence s/startup-sequence \
  + makedir $(GAME) + write dh0/game $(GAME)/$(EXE) \
  + write assets/icons/game.info $(GAME)/$(EXE).info $(DATA_CONTENT)

adf: dist/$(GAME).adf
hdf: dist/$(GAME).hdf

dist/startup-sequence: FORCE
	$(file >$@,$(GAME)/$(EXE))

dist/$(GAME).adf: dh0/game dist/startup-sequence assets/icons/game.info $(DATA_FILES)
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create + format $(GAME) ofs + boot install $(DISK_CONTENT)

dist/$(GAME).hdf: dh0/game dist/startup-sequence assets/icons/game.info $(DATA_FILES)
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create size=2Mi + format $(GAME) ofs $(DISK_CONTENT)

FORCE:

header:
	python tools/amalgamate.py

clean:
	-$(RM) $(call fix,dh0/game) $(addprefix $(call fix,dh0/),$(EXAMPLES))
	-$(RM) $(call fix,dist/*.adf dist/*.hdf dist/startup-sequence)

# --- all examples on one hardfile, started from a menu -----------------
# Drawer GFCDemos holds the menu, every example and one shared data drawer
# (files with the same name in several examples are the same file).
MENU_DEMOS = $(filter-out 00_menu,$(EXAMPLES))
MENU_DATA  = $(sort $(notdir $(wildcard examples/*/data/*)))

menu: dist/GFCDemos.hdf

dist/menu-startup: FORCE
	$(file >$@,GFCDemos/menu)

dist/GFCDemos.hdf: examples dist/menu-startup assets/icons/game.info
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create size=2Mi + format GFCDemos ofs + makedir s \
	  + write dist/menu-startup s/startup-sequence + makedir GFCDemos \
	  + write dh0/00_menu GFCDemos/menu + write assets/icons/game.info GFCDemos/menu.info \
	  $(foreach d,$(MENU_DEMOS),+ write dh0/$(d) GFCDemos/$(d)) + makedir GFCDemos/data \
	  $(foreach f,$(MENU_DATA),+ write $(firstword $(wildcard examples/*/data/$(f))) GFCDemos/data/$(f))
