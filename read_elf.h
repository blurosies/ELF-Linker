#ifndef __MY_READELF__
#define __MY_READELF__
#include <elf.h>

typedef struct {
    Elf32_Shdr *hdr;        // en-tête de la section de réimplantation
    Elf32_Shdr *target;     // section cible (indiquée par sh_info)
    void       *entries;    // tableau de Elf32_Rel ou Elf32_Rela
    int         count;      // nombre d’entrées
    int         is_rela;    // 1 si RELA, 0 si REL
} RelocSection;

#endif