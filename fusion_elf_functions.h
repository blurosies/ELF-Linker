#ifndef __FUSION_ELF_FUNCTIONS_H__
#define __FUSION_ELF_FUNCTIONS_H__
#include "elf.h"
#include "read_elf_get.h"

int fusioner_section_headers();

int fusioner_symbols();

int fusioner_reloc(RelocSection * r1, RelocSection * r2, Elf32_Shdr * section_headers, Elf32_Sym * symbols, RelocSection * out);

#endif