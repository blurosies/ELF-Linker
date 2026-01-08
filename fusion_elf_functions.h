#ifndef __FUSION_ELF_FUNCTIONS_H__
#define __FUSION_ELF_FUNCTIONS_H__
#include "elf.h"
#include "read_elf_get.h"

//Structure contenant le nouvelle indice et l'offset en plus pour acceder a la partie du fichier2
typedef struct
{
    int new_indice;
    int offset_supp;
}SectionMap;

// Étape 7 : Table de renumérotation des symboles (pour chaque fichier d'entrée)
// L'index du tableau correspond à l'ancien index du symbole dans le fichier initial
// La valeur correspond au nouvel index du symbole dans la table globale fusionnée
typedef int* SymbolMap;

void print_remapping_table(SectionMap *map, int size) ;
char* fusion_string_table(char*shstrtab_s1,char *shstrtab_s2,int size_s1,int size_s2);

int est_section_debug(char *nom_section);

int section_utile(Elf32_Shdr *sections,Elf32_Ehdr *header,char *shstrtab,Elf32_Shdr *section_clean);

int fusioner_section(Elf32_Ehdr *header_fusion,Elf32_Shdr *sections1,int taille_s1,Elf32_Shdr *sections2,int taille_s2,
                    Elf32_Shdr * section_headers_fusion,int taille_string_table_s1,char* shstrtab_fusion,SectionMap *Map_f1, SectionMap *Map_f2, char *** sections_content, FILE * f1, FILE * f2);

void charger_donnees_symboles(FILE *f, Elf32_Ehdr *hdr, Elf32_Shdr *shdr, char *shstrtab, Elf32_Sym **syms, int *nb_syms, char **strtab) ;
void afficher_table_symboles_memoire(Elf32_Ehdr *header, Elf32_Sym *symtab, int nb_symboles, char *strtab, char *shstrtab, Elf32_Shdr *sections);

int fusioner_symbols(FILE *f1, Elf32_Ehdr *h1, Elf32_Shdr *sh1, char *shstrtab1, FILE *f2, Elf32_Ehdr *h2, Elf32_Shdr *sh2, char *shstrtab2, SectionMap *map_f1, SectionMap *map_f2, 
    Elf32_Sym **sym_out, char **str_out, int *info_global, int *taille_strtab_out, Elf32_Sym *sym1, Elf32_Sym *sym2, char *str1, char *str2, int nb_sym1, int nb_sym2, SymbolMap symMap1, SymbolMap symMap2);

int fusioner_reloc(RelocSection * reloc_fusion, int * rf_length, RelocSection * r1, int r1_length, RelocSection * r2, int r2_length,
                    SectionMap * r1_secMap, SectionMap * r2_secMap, SymbolMap symMap1, SymbolMap symMap2, 
                    Elf32_Sym * r1_symtab, Elf32_Sym * r2_symtab ,Elf32_Sym * symtab_fusion, char ** sections_content, Elf32_Shdr * section_hdr_f1, Elf32_Shdr * section_hdr_f2);
void ajouter_section_header_symtab(Elf32_Shdr *section_header_symtab,int nb_sym_total,Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,int sh_info);

void ajouter_section_header_str_table(Elf32_Shdr *section_header_symtab,Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,int taille_strtab_fusion);

void ajouter_section_header_str_table(Elf32_Shdr *section_header_strtab,Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,int size_str);

void ajouter_section_header_reloc_table(FILE *f1,Elf32_Ehdr *header_f1,Elf32_Shdr *section_header_f1,
    FILE *f2,Elf32_Ehdr *header_f2,Elf32_Shdr *section_header_f2,char *shstrtab_f1,int taille_str_s1,char* shstrtab_f2,
    Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,RelocSection *reloc_fusion,int nb_reloc_fusion,char* shstrtab);

void ajouter_section_header_string_table(Elf32_Ehdr *header_f1,Elf32_Ehdr *header,Elf32_Shdr *section_header_f1,Elf32_Shdr *section_header_fusion,int taille_shstrtab_fusion,char*shstrtab_fusion,char**section_contenue);

void fusion_fichier_resultat(Elf32_Ehdr *header_fusion,char **contenue,Elf32_Shdr *section_header_fusion,Elf32_Sym *symbols_fusion,int nb_sym_total,RelocSection *reloc_fusion,char*strtab,char*shstrtab);


#endif