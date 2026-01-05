#ifndef __FUSION_ELF_FUNCTIONS_H__
#define __FUSION_ELF_FUNCTIONS_H__
#include "elf.h"
#include "read_elf_get.h"

//Structure contenant le nouvelle indice et l'offset en plus pour acceder a la partie du fichier2
typedef struct
{
    int new_indice;
    int offset_supp;
}Remapping;

void print_remapping_table(Remapping *map, int size) ;
char* fusion_string_table(char*shstrtab_s1,char *shstrtab_s2,int size_s1,int size_s2);

int est_section_debug(char *nom_section);

int section_utile(Elf32_Shdr *sections,Elf32_Ehdr *header,char *shstrtab,Elf32_Shdr *section_clean);

int fusioner_section(Elf32_Ehdr *header_fusion,Elf32_Shdr *sections1,int taille_s1,Elf32_Shdr *sections2,int taille_s2,Elf32_Shdr * section_headers_fusion,int taille_string_table_s1,char* shstrtab_fusion,Remapping *Map_f2, Remapping *Map_f1);

void afficher_table_symboles_memoire(Elf32_Ehdr *header, Elf32_Sym *symtab, int nb_symboles, char *strtab, char *shstrtab, Elf32_Shdr *sections);
int fusioner_symbols(FILE *f1, Elf32_Ehdr *h1, Elf32_Shdr *sh1, char *shstrtab1, FILE *f2, Elf32_Ehdr *h2, Elf32_Shdr *sh2, char *shstrtab2, Remapping *map_f2, Remapping *map_f1, Elf32_Sym **sym_out, char **str_out);

int fusioner_reloc(RelocSection * r1, RelocSection * r2, Elf32_Shdr * section_headers, Elf32_Sym * symbols, RelocSection * out);

#endif