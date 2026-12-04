CC ?= cc
CPPFLAGS ?=
CFLAGS ?= -O2 -g
LDFLAGS ?=
LDLIBS ?=
PYTHON ?= python3
TEMPLATE_LANG ?= en
TEMPLATE_STYLE ?= basic

BINARY := build/dmtic
STAGE := build/run/$(TEMPLATE_LANG)/$(TEMPLATE_STYLE)
SOURCES := $(wildcard src/*.c src/*.h)

.PHONY: all stage test clean
all: $(BINARY)

$(BINARY): $(SOURCES) Makefile
	mkdir -p build
	$(CC) $(CPPFLAGS) -DDMTIC_POSIX -std=gnu11 $(CFLAGS) $(LDFLAGS) -o $@ src/dmtic.c $(LDLIBS)

stage: $(BINARY)
	@case "$(TEMPLATE_LANG)" in en|ru) ;; *) echo 'TEMPLATE_LANG must be en or ru' >&2; exit 2;; esac
	@case "$(TEMPLATE_STYLE)" in advanced|basic|simple) ;; *) echo 'TEMPLATE_STYLE must be advanced, basic, or simple' >&2; exit 2;; esac
	mkdir -p "$(STAGE)/templates"
	cp "templates/$(TEMPLATE_LANG)/$(TEMPLATE_STYLE)/"*.tpl "$(STAGE)/templates/"
	@for name in DMTAREAS.INI DMTLINKS.INI; do \
	    if [ ! -e "$(STAGE)/$$name" ]; then cp "examples/$$name" "$(STAGE)/$$name" || exit; fi; \
	done
	@if [ ! -e "$(STAGE)/DMTIC.INI" ]; then \
	    case "$(TEMPLATE_LANG)" in en) lang=ENGLISH;; ru) lang=RUSSIAN;; esac; \
	    sed "s/@LANGUAGE@/$$lang/" examples/DMTIC.INI.in > "$(STAGE)/DMTIC.INI"; \
	fi
	@printf 'Run with DMTICPATH="%s" %s --help\n' "$(abspath $(STAGE))" "./$(BINARY)"

test: $(BINARY)
	$(PYTHON) tests/smoke.py $(BINARY)

clean:
	rm -f $(BINARY)
