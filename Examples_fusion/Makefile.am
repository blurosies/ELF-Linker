ACLOCAL_AMFLAGS = -I ../m4

# no code transformations to work with thumb
AM_CFLAGS= @VD_CROSS_NOPIE_CFLAGS@ -mbig-endian -mno-thumb-interwork
AM_CCASFLAGS=-mbig-endian -mno-thumb-interwork

AM_LDFLAGS=

if HAVE_NO_STDLIB
# sans newlib, on a besoin de "puts" pour générer le programme, ainsi que d'un point d'entrée
fusion_result_SOURCES=mini-lib.c
AM_LDFLAGS += -nostdlib --entry main
endif

# Big endian
AM_LDFLAGS+=-Wl,-EB

if HAVE_ARM_COMPILER

noinst_PROGRAMS=fusion_result exemple_fused.o test_fused.o vide_test.o bss_test.o calc_test.o doublon_test.o reloc_multi.o reloc_order.o reloc_secfusion.o reloc_secnofusion.o reloc_sectypes.o test_syma.o test_symb.o test_symc.o

# il faudra linker avec fusion_result.o
fusion_result_LDADD=fusion_result.o

# mais il faut aussi construire explicitement fusion_result.o
# (cf la règle suivante)
nodist_EXTRA_fusion_result_SOURCES=fusion_result.o

# Appel du linker avec -nostdlib et -r car on ne fait qu'un link partiel
fusion_result.o: file1.o file2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

# TESTS pour la partie 2
test_fused.o: ../TESTS/test1.1.o ../TESTS/test1.2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

vide_test.o: ../TESTS/testvide1.o ../TESTS/testvide2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

bss_test.o: ../TESTS/bsstest1.o ../TESTS/bsstest2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

calc_test.o: ../TESTS/calctest1.o ../TESTS/calctest2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

doublon_test.o: ../TESTS/test_doublon.o ../TESTS/test_doublon.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

reloc_multi.o: ../TESTS/test_relocation_multi_reloc_a.o ../TESTS/test_relocation_multi_reloc_b.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

reloc_order.o: ../TESTS/test_relocation_order_a.o ../TESTS/test_relocation_order_b.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

reloc_secfusion.o: ../TESTS/test_relocation_sec_fusion_data_a.o ../TESTS/test_relocation_sec_fusion_data_b.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

reloc_secnofusion.o: ../TESTS/test_relocation_sec_nofusion_a.o ../TESTS/test_relocation_sec_nofusion_b.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

reloc_sectypes.o: ../TESTS/test_relocation_sec_types_a.o ../TESTS/test_relocation_sec_types_b.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

test_syma.o: ../TESTS/test_syma1.o ../TESTS/test_syma2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

test_symb.o: ../TESTS/test_symb1.o ../TESTS/test_symb2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

test_symc.o: ../TESTS/test_symc1.o ../TESTS/test_symc2.o
	$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r $^

# Second exemple qui ne fait que la fusion partielle
exemple_fused_o_SOURCES=exemple1.s exemple2.s
exemple_fused_o_LINK=$(AM_V_CCLD)$(LINK) -nostdlib -Wl,-r

else # HAVE_ARM_COMPILER
all: warn-no-cross-compiler

.PHONY: warn-no-cross-compiler
warn-no-cross-compiler:
	@echo "WARNING: No ARM cross compiler setup by the configure script. Not compiling anything"
endif # HAVE_ARM_COMPILER

clean-local:
	rm -f .deps/*.Po
	rm -f ../TESTS*/*.o

EXTRA_DIST=file1.c file2.c ../TESTS/test1.1.c ../TESTS/test1.2.c