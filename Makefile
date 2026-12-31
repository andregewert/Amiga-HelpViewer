# HelpViewer - viewer for directories of HTML help pages (AmigaOS 3.2)
# Cross build with bebbo's amiga-gcc (m68k-amigaos-gcc) and NDK 3.2.

PREFIX  ?= /opt/amiga
HOST_CC ?= cc
CC      := $(PREFIX)/bin/m68k-amigaos-gcc
STRIP   := $(PREFIX)/bin/m68k-amigaos-strip

# Everything produced on the way goes to B, the finished files to O, laid out
# as on the Amiga. A project with this repository as a submodule sets B, O and
# the directories of the submodules it has itself to absolute paths and makes
# the target "viewer" (the program and its catalogs); then the submodules
# nested in here are not needed.
B       ?= build
O       ?= bin

DEVKIT          ?= amiga-devkit
HTML_GADGET     ?= external/html_gadget
REACTION_GADGETS ?= external/reaction_gadgets
OPENURL         ?= external/openurl
MDTOOLS         ?= external/mdtools
MD4C            := $(MDTOOLS)/md4c/src

ifeq ($(and $(wildcard $(DEVKIT)/make/charcheck.mk),$(wildcard $(HTML_GADGET)/include/gadgets/html.h),$(wildcard $(REACTION_GADGETS)/include/gadgets/dirtree.h),$(wildcard $(OPENURL)/developer/C/include/libraries/openurl.h)),)
$(error submodules are missing: git submodule update --init --recursive)
endif

CFLAGS  := -std=gnu99 -m68000 -msoft-float -noixemul -Os -Wall -Wextra -Wshadow -Wconversion \
           -Wno-pointer-sign -MMD -MP -Isrc -I$(DEVKIT)/src \
           -I$(REACTION_GADGETS)/include -I$(HTML_GADGET)/include \
           -I$(OPENURL)/developer/C/include
LDFLAGS := -m68000 -msoft-float -noixemul -Wl,-u,___stkinit

OBJECTS := $(B)/helpviewer.o $(B)/printwin.o $(B)/htmltitle.o \
           $(B)/searchwin.o $(B)/htmlfind.o $(B)/natsort.o $(B)/tooltypes.o $(B)/icontypes.o
CATCOMP := $(DEVKIT)/tools/catcomp.py
LANGUAGES := $(basename $(notdir $(wildcard catalogs/*.ct)))
CATALOGS := $(foreach l,$(LANGUAGES),$(O)/Catalogs/$(l)/HelpViewer.catalog)
CLASSES := $(O)/Classes/Gadgets/dirtree.gadget $(O)/Classes/Gadgets/html.gadget
HELP_SOURCES := $(shell find help -type f)

LATIN1  := $(wildcard src/*.c src/*.h tests/*.c catalogs/* sample/*.html sample/*/* package/*) \
           $(HELP_SOURCES) tools/mkhelp.c LICENSE Makefile

.PHONY: all viewer check icons dist clean
all: charcheck viewer $(CLASSES) $(O)/mdtohtml $(B)/help.done
viewer: $(O)/HelpViewer $(CATALOGS)

# Included after "all" so that charcheck does not become the default goal.
include $(DEVKIT)/make/charcheck.mk

$(O)/HelpViewer: $(OBJECTS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS)

$(B)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

# modules of the devkit: natural order of the pages (as in the tree), tool types
$(B)/natsort.o $(B)/tooltypes.o $(B)/icontypes.o: $(B)/%.o: $(DEVKIT)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Wno-conversion -Wno-sign-conversion -c -o $@ $<

# in git, so building needs Python only for the catalogs
src/helpviewer_strings.h: catalogs/HelpViewer.cd $(CATCOMP)
	python3 $(CATCOMP) header $< $@ HELPVIEWER_STRINGS

$(O)/Catalogs/%/HelpViewer.catalog: catalogs/%.ct catalogs/HelpViewer.cd $(CATCOMP)
	@mkdir -p $(dir $@)
	python3 $(CATCOMP) catalog catalogs/HelpViewer.cd $< $@

# The classes are built by the Makefiles of their projects, with our devkit.
$(O)/Classes/Gadgets/dirtree.gadget: $(wildcard $(REACTION_GADGETS)/src/*/*.c $(REACTION_GADGETS)/src/*/*.h $(REACTION_GADGETS)/include/gadgets/*.h) $(REACTION_GADGETS)/Makefile
	$(MAKE) -C $(REACTION_GADGETS) PREFIX=$(PREFIX) DEVKIT=$(abspath $(DEVKIT)) \
		B=$(abspath $(B))/reaction_gadgets O=$(abspath $(dir $@)) $(abspath $@)
	@touch $@

$(O)/Classes/Gadgets/html.gadget: $(wildcard $(HTML_GADGET)/src/*.c $(HTML_GADGET)/src/*.h $(HTML_GADGET)/include/gadgets/*.h) $(HTML_GADGET)/Makefile
	@mkdir -p $(B)/html_gadget $(dir $@)
	$(MAKE) -C $(HTML_GADGET) PREFIX=$(PREFIX) DEVKIT=$(abspath $(DEVKIT)) \
		B=$(abspath $(B))/html_gadget O=$(abspath $(B))/html_gadget $(abspath $(B))/html_gadget/html.gadget
	cp $(B)/html_gadget/html.gadget $@

# mdtohtml (the Kickdown project), which makes help pages from Markdown;
# compiled unchanged and without our warnings.
MD_DEFS := -w -DMD4C_USE_ASCII -I$(MDTOOLS)/src -I$(MD4C)
MD_OBJECTS := $(foreach n,mdtohtml mdtree mdtree_dos mdconv entity_stub fileio md4c md4c-html,$(B)/mdtools/$(n).o)

$(B)/mdtools/%.o: $(MDTOOLS)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) -std=gnu99 -m68000 -msoft-float -noixemul -Os -fno-common $(MD_DEFS) -c -o $@ $<

$(B)/mdtools/%.o: $(MD4C)/%.c
	@mkdir -p $(dir $@)
	$(CC) -std=gnu99 -m68000 -msoft-float -noixemul -Os -fno-common $(MD_DEFS) -c -o $@ $<

$(O)/mdtohtml: $(MD_OBJECTS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) -o $(B)/mdtools/mdtohtml.debug $(MD_OBJECTS)
	$(STRIP) -o $@ $(B)/mdtools/mdtohtml.debug

# HelpViewer's own help: help/<language>/*.md become O/Help/<language>/*.html
# with the same converter, compiled for the host. Fails on a dead link.
$(B)/mkhelp: tools/mkhelp.c $(MDTOOLS)/test/hosttree.c $(wildcard $(MDTOOLS)/src/md*.c)
	@mkdir -p $(dir $@)
	$(HOST_CC) -O1 $(MD_DEFS) -I$(MDTOOLS)/test '-DMD4C_VERSION_STR="host"' -o $@ tools/mkhelp.c \
		$(MDTOOLS)/src/mdtree.c $(MDTOOLS)/src/mdconv.c $(MDTOOLS)/src/entity_stub.c $(MD4C)/md4c.c $(MD4C)/md4c-html.c

$(B)/help.done: $(HELP_SOURCES) tools/help.html $(B)/mkhelp
	@mkdir -p $(O)
	$(B)/mkhelp help $(O)/Help tools/help.html
	@touch $@

# Host tests of the portable code
check: $(B)/test_htmltitle $(B)/test_htmlfind
	$(B)/test_htmltitle
	$(B)/test_htmlfind

$(B)/test_htmltitle: src/htmltitle.c src/htmltitle.h tests/test_htmltitle.c
	@mkdir -p $(dir $@)
	$(HOST_CC) -std=c99 -g -O1 -fsanitize=address,undefined -Wall -Wextra -Wshadow -Wconversion -Isrc \
		-o $@ src/htmltitle.c tests/test_htmltitle.c

$(B)/test_htmlfind: src/htmlfind.c src/htmlfind.h src/htmltitle.c src/htmltitle.h tests/test_htmlfind.c
	@mkdir -p $(dir $@)
	$(HOST_CC) -std=c99 -g -O1 -fsanitize=address,undefined -Wall -Wextra -Wshadow -Wconversion -Isrc \
		-o $@ src/htmlfind.c src/htmltitle.c tests/test_htmlfind.c

# HTML documentation of the sources in B/docs (Doxygen on the host)
include $(DEVKIT)/make/docs.mk
VERSION := $(shell sed -n 's/.*$$VER: HelpViewer \([0-9.]*\) .*/\1/p' src/helpviewer.c)
$(eval $(call DOXYGEN_DOCS,docs,HelpViewer,$(VERSION),$(filter-out src/helpviewer_strings.h,$(wildcard src/*.c src/*.h tests/*.c)),$(B)/docs))

icons:
	python3 tools/mkicons.py

# Aminet archive dist/HelpViewer.lha (+ HelpViewer.readme)
dist: all
	python3 tools/mkdist.py

clean:
	rm -rf $(B) $(O)

-include $(OBJECTS:.o=.d)
