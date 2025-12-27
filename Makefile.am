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
bin_PROGRAMS+=Options_and_debug_example read_elf fusion_elf

COMMON= util.h util.c
read_elf_print= read_elf_print.c read_elf_print.h
read_elf_get= read_elf_get.c read_elf_get.h
fusion_elf_functions= fusion_elf_functions.c fusion_elf_functions.h
EXTRA_DIST=filtre.pl .gitignore

Options_and_debug_example_SOURCES=$(COMMON) Options_and_debug_example.c debug.h debug.c
read_elf_SOURCES= read_elf.c $(read_elf_get) $(read_elf_print) elf.h $(COMMON)
fusion_elf_SOURCES= fusion_elf.c $(fusion_elf_functions) $(read_elf_get) $(COMMON)


