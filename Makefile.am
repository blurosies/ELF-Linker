ACLOCAL_AMFLAGS = -I m4

AM_CFLAGS=-Wall -Werror -g
AM_CFLAGS+=-D DEBUG
AM_CFLAGS+=-D WARNING
# Uncomment if performance when running with -DDEBUG is an issue
# Warning, if uncommented, issuing calls to debug functions during options
# parsing might result in debug flag incorrectly set to 0 for some files
#AM_CFLAGS+=-D CACHE_DEBUG_FLAG



SUBDIRS=
SUBDIRS+=. Examples_fusion

bin_PROGRAMS=
bin_PROGRAMS+=Options_and_debug_example read_elf fusion_elf compar_elf

COMMON=debug.h debug.c util.h util.c elf.h \
        read_elf_get.h read_elf_get.c read_elf_print.h read_elf_print.c \
        fusion_elf_functions.h fusion_elf_functions.c

EXTRA_DIST=filtre.pl .gitignore

Options_and_debug_example_SOURCES=$(COMMON) Options_and_debug_example.c
read_elf_SOURCES=$(COMMON) read_elf.c elf.h read_elf_get.h read_elf_print.h
fusion_elf_SOURCES=$(COMMON) fusion_elf.c fusion_elf_functions.h read_elf_get.h elf.h
compar_elf_SOURCES=$(COMMON) compar_elf.c read_elf_get.h read_elf_print.h


EXTRA_DIST+=

