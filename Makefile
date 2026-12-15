# Makefile for jterm (monolithic build)
#
# This builds jterm from the consolidated monolith (foot.c).
# Generated files (wayland protocols, terminfo, srgb tables)
# are produced in the build directory.

PREFIX      ?= /usr/local
BINDIR      ?= $(PREFIX)/bin
DATADIR     ?= $(PREFIX)/share
SYSCONFDIR  ?= /etc
MANDIR      ?= $(DATADIR)/man
DOCDIR      ?= $(DATADIR)/doc/jterm
APPDIR      ?= $(DATADIR)/applications
ICONDIR     ?= $(DATADIR)/icons/hicolor
TERMINFODIR ?= $(DATADIR)/terminfo

CC          ?= cc
PKG_CONFIG  ?= pkg-config
PYTHON      ?= python3
WAYLAND_SCANNER := $(shell $(PKG_CONFIG) --variable=wayland_scanner wayland-scanner 2>/dev/null)
ifeq ($(WAYLAND_SCANNER),)
WAYLAND_SCANNER := wayland-scanner
endif

DEFAULT_TERMINFO ?= jterm
TERMINFO_BASE    ?= $(DEFAULT_TERMINFO)

BUILDDIR    ?= build

# Feature toggles
ENABLE_IME               ?= 1
ENABLE_GRAPHEME_CLUSTERING ?= $(shell $(PKG_CONFIG) --exists libutf8proc && echo 1 || echo 0)

# Dependencies
# fcft and tllist are vendored in this directory (fcft.c/fcft.h and
# tllist.c), so they are no longer found via pkg-config. fcft's own
# dependencies (pixman-1, fontconfig, freetype2, harfbuzz, libutf8proc)
# are listed directly; tllist is header-only and is #included as
# tllist.c by foot.c/fcft.c (see the banner in tllist.c).
PKGS_JTERM = pixman-1 wayland-client wayland-cursor xkbcommon fontconfig cairo harfbuzz freetype2 libutf8proc
PKGS_CLIENT = pixman-1

ifeq ($(ENABLE_GRAPHEME_CLUSTERING),1)
PKGS_JTERM += libutf8proc
PKGS_CLIENT += libutf8proc
PKGS_CLIENT += libutf8proc
CFLAGS_GRAPHEME = -DJTERM_GRAPHEME_CLUSTERING=1
endif

# Optional epoll-shim (BSD)
EPOLL_PKG := $(shell $(PKG_CONFIG) --exists epoll-shim && echo epoll-shim)
ifneq ($(EPOLL_PKG),)
PKGS_JTERM += epoll-shim
endif

CFLAGS_PKG_JTERM   := $(shell for p in $(PKGS_JTERM); do $(PKG_CONFIG) --cflags $$p 2>/dev/null; done)
LIBS_PKG_JTERM     := $(shell for p in $(PKGS_JTERM); do $(PKG_CONFIG) --libs $$p 2>/dev/null; done) -lm -pthread
CFLAGS_PKG_CLIENT := $(shell for p in $(PKGS_CLIENT); do $(PKG_CONFIG) --cflags $$p 2>/dev/null; done)
LIBS_PKG_CLIENT   := $(shell for p in $(PKGS_CLIENT); do $(PKG_CONFIG) --libs $$p 2>/dev/null; done) -lm -pthread

# Feature tests (best-effort, match meson)
HAVE_MEMFD     := $(shell printf '%s\n' '#define _GNU_SOURCE' '#include <sys/mman.h>' 'int main(void){return memfd_create("x",0);}' | $(CC) -x c -o /dev/null - >/dev/null 2>&1 && echo 1 || echo 0)
HAVE_EXECVPE   := $(shell printf '%s\n' '#define _GNU_SOURCE' '#include <unistd.h>' 'int main(void){char*c[]={"x",0};return execvpe("x",c,c);}' | $(CC) -x c -o /dev/null - >/dev/null 2>&1 && echo 1 || echo 0)
HAVE_SIGABBREV := $(shell printf '%s\n' '#define _GNU_SOURCE' '#include <string.h>' 'int main(void){return (int)(unsigned long)sigabbrev_np(1);}' | $(CC) -x c -o /dev/null - >/dev/null 2>&1 && echo 1 || echo 0)

FEATURE_CFLAGS :=
ifeq ($(HAVE_MEMFD),1)
FEATURE_CFLAGS += -DMEMFD_CREATE
endif
ifeq ($(HAVE_EXECVPE),1)
FEATURE_CFLAGS += -DEXECVPE
endif
ifeq ($(HAVE_SIGABBREV),1)
FEATURE_CFLAGS += -DSIGABBREV_NP
endif
ifeq ($(ENABLE_IME),1)
FEATURE_CFLAGS += -DJTERM_IME_ENABLED=1
endif

# Wayland protocol versions/features
WL_PROTO_VER := $(shell $(PKG_CONFIG) --modversion wayland-protocols 2>/dev/null)
HAVE_XDG_TOPLEVEL_TAG := $(shell $(PKG_CONFIG) --atleast-version=1.43 wayland-protocols 2>/dev/null && echo 1 || echo 0)
HAVE_EXT_BG_EFFECT    := $(shell $(PKG_CONFIG) --atleast-version=1.45 wayland-protocols 2>/dev/null && echo 1 || echo 0)
ifeq ($(HAVE_XDG_TOPLEVEL_TAG),1)
FEATURE_CFLAGS += -DHAVE_XDG_TOPLEVEL_TAG=1
endif
ifeq ($(HAVE_EXT_BG_EFFECT),1)
FEATURE_CFLAGS += -DHAVE_EXT_BACKGROUND_EFFECT=1
endif

CFLAGS  ?= -march=native -O2 -g -flto
CFLAGS  += -std=c11 -Wall -Wextra -Wpedantic -Wstrict-aliasing -fstrict-aliasing \
           -D_GNU_SOURCE=200809L \
           -DJTERM_DEFAULT_TERM=\"$(DEFAULT_TERMINFO)\" \
           $(CFLAGS_GRAPHEME) $(FEATURE_CFLAGS)
LDFLAGS ?=

# Wayland protocols
WL_DATADIR := $(shell $(PKG_CONFIG) --variable=pkgdatadir wayland-protocols)

WL_XML = \
	$(WL_DATADIR)/stable/xdg-shell/xdg-shell.xml \
	$(WL_DATADIR)/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml \
	$(WL_DATADIR)/unstable/xdg-output/xdg-output-unstable-v1.xml \
	$(WL_DATADIR)/unstable/primary-selection/primary-selection-unstable-v1.xml \
	$(WL_DATADIR)/stable/presentation-time/presentation-time.xml \
	$(WL_DATADIR)/unstable/text-input/text-input-unstable-v3.xml \
	$(WL_DATADIR)/staging/xdg-activation/xdg-activation-v1.xml \
	$(WL_DATADIR)/stable/viewporter/viewporter.xml \
	$(WL_DATADIR)/staging/fractional-scale/fractional-scale-v1.xml \
	$(WL_DATADIR)/unstable/tablet/tablet-unstable-v2.xml \
	$(WL_DATADIR)/staging/cursor-shape/cursor-shape-v1.xml \
	$(WL_DATADIR)/staging/single-pixel-buffer/single-pixel-buffer-v1.xml \
	$(WL_DATADIR)/staging/xdg-toplevel-icon/xdg-toplevel-icon-v1.xml \
	$(WL_DATADIR)/staging/xdg-system-bell/xdg-system-bell-v1.xml \
	$(WL_DATADIR)/staging/color-management/color-management-v1.xml

ifeq ($(HAVE_XDG_TOPLEVEL_TAG),1)
WL_XML += $(WL_DATADIR)/staging/xdg-toplevel-tag/xdg-toplevel-tag-v1.xml
endif
ifeq ($(HAVE_EXT_BG_EFFECT),1)
WL_XML += $(WL_DATADIR)/staging/ext-background-effect/ext-background-effect-v1.xml
endif

WL_BASENAMES := $(notdir $(WL_XML:.xml=))
WL_HEADERS := $(addprefix $(BUILDDIR)/,$(WL_BASENAMES:=.h))
WL_SRCS    := $(addprefix $(BUILDDIR)/,$(WL_BASENAMES:=.c))
WL_OBJS    := $(WL_SRCS:.c=.o)

GEN_H = $(BUILDDIR)/jterm-terminfo.h $(BUILDDIR)/emoji-variation-sequences.h $(BUILDDIR)/srgb.h
GEN_C = $(BUILDDIR)/srgb.c
GEN_OBJS = $(BUILDDIR)/srgb.o

COMMON_INCLUDES = -I. -I$(BUILDDIR)

all: $(BUILDDIR)/jterm $(BUILDDIR)/jtermctl

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

# --- code generation ---

$(BUILDDIR)/jterm.info.preprocessed: foot.info | $(BUILDDIR)
	sed 's/@default_terminfo@/$(DEFAULT_TERMINFO)/g' foot.info > $@

$(BUILDDIR)/jterm-terminfo.h: scripts/generate-builtin-terminfo.py foot.info | $(BUILDDIR)
	$(PYTHON) scripts/generate-builtin-terminfo.py '@default_terminfo@' foot.info $(DEFAULT_TERMINFO) $@

$(BUILDDIR)/emoji-variation-sequences.h: scripts/generate-emoji-variation-sequences.py unicode/emoji-variation-sequences.txt | $(BUILDDIR)
	$(PYTHON) scripts/generate-emoji-variation-sequences.py unicode/emoji-variation-sequences.txt $@

$(BUILDDIR)/srgb.c $(BUILDDIR)/srgb.h: scripts/srgb.py | $(BUILDDIR)
	$(PYTHON) scripts/srgb.py $(BUILDDIR)/srgb.c $(BUILDDIR)/srgb.h

# Wayland protocol generation (pattern rules via explicit rules)
define WL_RULE
$(BUILDDIR)/$(notdir $(1:.xml=.h)): $(1) | $(BUILDDIR)
	$(WAYLAND_SCANNER) client-header $$< $$@

$(BUILDDIR)/$(notdir $(1:.xml=.c)): $(1) | $(BUILDDIR)
	$(WAYLAND_SCANNER) private-code $$< $$@
endef
$(foreach x,$(WL_XML),$(eval $(call WL_RULE,$(x))))

$(BUILDDIR)/%.o: $(BUILDDIR)/%.c $(WL_HEADERS) $(GEN_H) | $(BUILDDIR)
	$(CC) $(CFLAGS) $(CFLAGS_PKG_JTERM) $(COMMON_INCLUDES) -c -o $@ $<

# --- binaries ---

# Vendored fcft 3.3.3 (see fcft.c). tllist has no object file: it is
# header-only and #included as tllist.c by foot.c and fcft.c.
# The -Wno-* flags silence warnings that upstream fcft/nanosvg code
# triggers under this project's -Wextra (they are not enabled by
# upstream's own build).
$(BUILDDIR)/fcft.o: fcft.c fcft.h tllist.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(CFLAGS_PKG_JTERM) $(COMMON_INCLUDES) \
		-Wno-unused-parameter -Wno-sign-compare \
		-c -o $@ fcft.c

$(BUILDDIR)/jterm: foot.c fcft.c fcft.h tllist.c $(GEN_H) $(GEN_C) $(WL_HEADERS) $(WL_SRCS) $(BUILDDIR)/srgb.c $(BUILDDIR)/fcft.o | $(BUILDDIR)
	$(CC) $(CFLAGS) $(CFLAGS_PKG_JTERM) $(COMMON_INCLUDES) -DJTERM_MONOLITH \
		-o $@ foot.c $(BUILDDIR)/fcft.o $(BUILDDIR)/srgb.c $(WL_SRCS) $(LIBS_PKG_JTERM) $(LDFLAGS)

$(BUILDDIR)/jtermctl: jtermctl.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Legacy/individual targets (optional)
$(BUILDDIR)/jtermclient: foot.c tllist.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(CFLAGS_PKG_CLIENT) $(COMMON_INCLUDES) -DJTERM_MONOLITH_CLIENT \
		-o $@ foot.c $(LIBS_PKG_CLIENT) $(LDFLAGS)

$(BUILDDIR)/xtgettcap: foot.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(COMMON_INCLUDES) -DJTERM_MONOLITH_XTGETTCAP \
		-o $@ foot.c $(LDFLAGS)

xtgettcap: $(BUILDDIR)/xtgettcap

# --- install ---

install: all
	install -Dm755 $(BUILDDIR)/jterm $(DESTDIR)$(BINDIR)/jterm
	install -Dm755 $(BUILDDIR)/jtermctl $(DESTDIR)$(BINDIR)/jtermctl
	install -Dm644 jterm.desktop $(DESTDIR)$(APPDIR)/jterm.desktop
	install -Dm644 icons/jterm.svg \
		$(DESTDIR)$(ICONDIR)/scalable/apps/jterm.svg
	install -Dm644 icons/jterm.png \
		$(DESTDIR)$(ICONDIR)/256x256/apps/jterm.png
	@if [ ! -d $(DESTDIR)/etc/jt ]; then \
		install -d -m755 $(DESTDIR)/etc/jt; \
	fi
	@if [ -f $(DESTDIR)/etc/jt/terminal.conf ]; then \
		chmod 0666 $(DESTDIR)/etc/jt/terminal.conf; \
	else \
		printf '%s\n' \
			'# jtsettings terminal font configuration' \
			'# Read by jterm; any user may edit this file.' \
			'# A fontconfig pattern may be used for font=, e.g. font=Monospace:size=12' \
			'font=Monospace' \
			'size=12' > $(DESTDIR)/etc/jt/terminal.conf; \
		chmod 0666 $(DESTDIR)/etc/jt/terminal.conf; \
	fi
	@if command -v gtk-update-icon-cache >/dev/null 2>&1; then \
		gtk-update-icon-cache -f -t $(DESTDIR)$(ICONDIR) >/dev/null 2>&1 || true; \
	fi

install-terminfo: $(BUILDDIR)/jterm.info.preprocessed
	mkdir -p $(DESTDIR)$(TERMINFODIR)
	tic -x -o $(DESTDIR)$(TERMINFODIR) -e $(TERMINFO_BASE),$(TERMINFO_BASE)-direct $(BUILDDIR)/jterm.info.preprocessed

clean:
	rm -rf $(BUILDDIR)

.PHONY: all clean install install-terminfo xtgettcap
