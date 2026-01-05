#ifndef __FUSION_ELF_FUNCTIONS_H__
#define __FUSION_ELF_FUNCTIONS_H__
#include "elf.h"
#include "read_elf_get.h"

// Étape 6 : Table de correspondance des sections (pour chaque fichier d'entrée)
typedef struct {
    Elf32_Addr new_offset; // Offset supplementaire après la concaténation de la section du f2
    Elf32_Word new_index;          // Nouvel index (numéro) de la section dans le fichier résultat
} SectionMap;

// Étape 7 : Table de renumérotation des symboles (pour chaque fichier d'entrée)
// L'index du tableau correspond à l'ancien index du symbole dans le fichier initial
// La valeur correspond au nouvel index du symbole dans la table globale fusionnée
typedef int* SymbolMap;

int fusioner_section_headers();

int fusioner_symbols();

int fusioner_reloc(RelocSection * reloc_fusion, int * rf_length, RelocSection * r1, int r1_length, RelocSection * r2, int r2_length,
                    SectionMap * r1_secMap, SectionMap * r2_secMap, SymbolMap symMap, 
                    FILE * f, Elf32_Sym * r1_symtab, Elf32_Sym * r2_symtab, char * section_content , Elf32_Shdr * section_hdr);
#endif