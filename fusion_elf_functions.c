#include "fusion_elf_functions.h"

int fusioner_section_headers();

int fusioner_symbols();

int fusioner_reloc(RelocSection * r1, RelocSection * r2, Elf32_Shdr * section_headers, Elf32_Sym * symbols, RelocSection * out){
    return 0;
}