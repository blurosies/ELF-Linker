#ifndef __READ_ELF_PRINT_H__
#define __READ_ELF_PRINT_H__
#include "elf.h"
#include "read_elf_get.h"
#include <stdio.h>
#include <stdlib.h>

// Affiche l'entete prise en paramètre
void afficher_entete(Elf32_Ehdr *header);

// Recupere nb_sections header  section en commençant a l'indice numero par effet de bord
int recuperer_section_header(FILE*f,const Elf32_Ehdr *header,Elf32_Shdr **section_header,int numero, int nb_sections);

void affiche_table_section(FILE *f , Elf32_Ehdr *header , Elf32_Shdr *sections, char *noms) ;

// Affiche le nom de la section en prenant en parametre le header de la section
void affiche_nom(const Elf32_Shdr *section_header,char* shstrtab);

// Affiche dans la sortie standard le contenue de la section
// La premiere colonne est l'offset dans la section
// Les 4 couples de 8 valeurs suivant sont les 16 elements afficher avec 2 nombre en hexadecimal
// Puis on a l'ecriture en imprimable si possible
// Si les symbole sont non imprimable ont les remplace par un .
void afficherSection(char*section_contenue,const Elf32_Shdr *section_header,char* shstrtab);

//ref a la page 1-19 de documentaTion de elf
const char* f_type(unsigned char info) ;

//ref a la page 1-20 de documentaTion de elf
const char* f_bind(unsigned char info) ;

const char* f_vis(unsigned char other) ;

void afficher_table_symboles(FILE *f, Elf32_Ehdr *header, Elf32_Sym *symtab, int nb_symboles, char *strtab, char *shstrtab);

void afficher_toutes_relocations(RelocSection* rs, int n_rs, Elf32_Sym *symbols, int nb_symbols, 
                                char *strtab, char *shstrtab, Elf32_Shdr *sections, Elf32_Ehdr *header);
#endif