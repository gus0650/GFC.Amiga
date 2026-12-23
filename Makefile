# GFC.Amiga - build examples (or your game) with vbcc for the Amiga 500.
#
#   make                 build EX (default 02_vsprites) as dh0/game
#   make EX=03_tilemap   build another example as dh0/game
#   make examples        build every example into dh0/<name>
#   make run             start WinUAE (built-in AROS ROM), dh0/ as boot drive
#   make adf             bootable floppy image dist/$(GAME).adf
#   make hdf             bootable 2 MB hardfile  dist/$(GAME).hdf
#   make web             web page that plays the HDF from a save state, without
#                        booting: dist/$(GAME)-web (see docs/web-player.md)
#   make menu            one bootable hardfile dist/GFCDemos.hdf with every
#                        example and a menu (00_menu) to start them
#   make header          regenerate gfc.h from engine/ (needs Python 3)
#   make lib             linker library lib/gfc.lib, one object per module
#   make ... LIB=1       link programs against lib/gfc.lib instead of compiling
#                        the whole library into each one (smaller programs)
#   make clean
#
# ADF/HDF need xdftool from amitools (pip install amitools). Both images
# hold s/startup-sequence (starts the game), the program $(EXE), its icon and
# the data drawer, all in the root. Example: make adf EX=03_tilemap GAME=Tilemap
#
# Needs: VBCC environment variable set, vc/vbccm68k/vasmm68k_mot/vlink on PATH.
# For "make run": WINUAE = path to winuae64.exe. WinUAE's built-in AROS
# ROM is used, so no Kickstart file is needed.

EX      ?= 02_vsprites
GAME    ?= Game
EXE     ?= game
XDFTOOL ?= xdftool
PYTHON  ?= python
GAME_VERSION ?= 0.1
CC      := vc
CFLAGS  := +kick13 -c99 -O2 -cpu=68000 -I.
EXAMPLES := $(notdir $(wildcard examples/*))

WINUAE    ?= winuae64.exe

# LIB=1: the program's GFC_IMPLEMENTATION is switched off (GFC_IMPLEMENTED)
# and only the modules it uses come from lib/gfc.lib.
LIB     ?= 0
LIBFILE := lib/gfc.lib
LIBOBJS := $(patsubst engine/%.c,build/lib/%.o,$(wildcard engine/*.c))
ifeq ($(LIB),1)
  CFLAGS += -DGFC_IMPLEMENTED
  LDLIBS := -Llib -lgfc
  LIBDEP := $(LIBFILE)
endif

ifeq ($(OS),Windows_NT)
  RM  := del /Q
  fix  = $(subst /,\,$1)
else
  RM  := rm -f
  fix  = $1
endif

.PHONY: all examples run adf hdf web menu manual lib header clean

all: dh0/game

dh0/game: examples/$(EX)/main.c gfc.h $(LIBDEP) FORCE
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

examples: $(addprefix dh0/,$(EXAMPLES))

dh0/%: examples/%/main.c gfc.h $(LIBDEP)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

# --- linker library ----------------------------------------------------
# Every engine/*.c becomes one object; an Amiga hunk library is just the
# objects joined, and vlink takes only the ones a program needs.
lib: $(LIBFILE)

build/lib/%.o: engine/%.c engine/*.h
	$(PYTHON) -c "import os; os.makedirs('build/lib', exist_ok=True)"
	$(CC) +kick13 -c99 -O2 -cpu=68000 -Iengine -c -o $@ $<

$(LIBFILE): $(LIBOBJS)
	$(PYTHON) -c "import os, sys; os.makedirs('lib', exist_ok=True); open(sys.argv[1], 'wb').write(b''.join(open(f, 'rb').read() for f in sys.argv[2:]))" $@ $(LIBOBJS)

run: dh0/game
	"$(WINUAE)" -f uae/a500.uae -s "kickstart_rom_file=:AROS" \
	  -s "filesystem2=rw,DH0:game:$(CURDIR)/dh0,0"

# --- disk images ----------------------------------------------------------
# Both get the same content: s/startup-sequence, $(EXE) + icon.
# Files in examples/$(EX)/data/ go into a "data" drawer next to the program
# (the game reads them as data/<name>). The program sits in the root because
# that is the current directory after booting.
DATA_FILES   = $(wildcard examples/$(EX)/data/*)
DATA_CONTENT = $(if $(DATA_FILES),+ makedir data \
  $(foreach f,$(DATA_FILES),+ write $(f) data/$(notdir $(f))))
DISK_CONTENT = + makedir s + write dist/startup-sequence s/startup-sequence \
  + write dh0/game $(EXE) + write assets/icons/game.info $(EXE).info \
  $(DATA_CONTENT)

adf: dist/$(GAME).adf
hdf: dist/$(GAME).hdf

dist/startup-sequence: FORCE
	$(file >$@,$(EXE))

dist/$(GAME).adf: dh0/game dist/startup-sequence assets/icons/game.info $(DATA_FILES)
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create + format $(GAME) ofs + boot install $(DISK_CONTENT)

dist/$(GAME).hdf: dh0/game dist/startup-sequence assets/icons/game.info $(DATA_FILES)
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create size=2Mi + format $(GAME) ofs $(DISK_CONTENT)

web: dist/$(GAME).hdf
	$(PYTHON) tools/make_player.py $< --title "$(GAME)" --version $(GAME_VERSION)

FORCE:

header:
	python tools/amalgamate.py

clean:
	-$(RM) $(call fix,dh0/game) $(addprefix $(call fix,dh0/),$(EXAMPLES))
	-$(RM) $(call fix,dist/*.adf dist/*.hdf dist/startup-sequence)
	-$(RM) $(call fix,$(LIBFILE)) $(call fix,$(LIBOBJS))

# --- all examples on one hardfile, started from a menu -----------------
# The root holds the menu, every example and one shared data drawer
# (files with the same name in several examples are the same file).
MENU_DEMOS = $(filter-out 00_menu,$(EXAMPLES))
MENU_DATA  = $(sort $(notdir $(wildcard examples/*/data/*)))

menu: dist/GFCDemos.hdf

dist/menu-startup: FORCE
	$(file >$@,menu)

dist/GFCDemos.hdf: examples dist/menu-startup assets/icons/game.info
	-$(RM) $(call fix,$@)
	$(XDFTOOL) $@ create size=2Mi + format GFCDemos ofs + makedir s \
	  + write dist/menu-startup s/startup-sequence \
	  + write dh0/00_menu menu + write assets/icons/game.info menu.info \
	  $(foreach d,$(MENU_DEMOS),+ write dh0/$(d) $(d)) + makedir data \
	  $(foreach f,$(MENU_DATA),+ write $(firstword $(wildcard examples/*/data/$(f))) data/$(f))

# --- the manual as PDF -------------------------------------------------
# dist/GFC.Amiga-Manual-v<VERSION>.pdf from README.md, docs/*.md, CHANGELOG.md
# and the screenshots in docs/manual/screens/. Needs pandoc and Chrome.
manual:
	$(PYTHON) tools/make_manual.py
