#ifndef __MY_READELF__
#define __MY_READELF__
#include "elf.h"
#include <stdio.h>

typedef struct {
    Elf32_Shdr *hdr;        // en-tête de la section de réimplantation
    Elf32_Shdr *target;     // section cible (indiquée par sh_info)
    void       *entries;    // tableau de Elf32_Rel ou Elf32_Rela
    int         count;      // nombre d’entrées
    int         is_rela;    // 1 si RELA, 0 si REL
} RelocSection;

// Modifie header par effet de bord
int lire_entete(FILE *f , Elf32_Ehdr *header);

// Recupere nb_sections header  section en commençant a l'indice numero par effet de bord
int recuperer_section_header(FILE*f,const Elf32_Ehdr *header,Elf32_Shdr **section_header,int numero, int nb_sections);

// Fonction permettant de recuperer le numero d'une section connaissant sont nom
int trouver_numero_section(FILE*f,char*nom_section,Elf32_Ehdr *header,char* shstrtab);

//renvoie dans une chaine de caractere le contenue d'une section a l'aide d'un section header
//Attention cette fonction prend l'adresse d'un pointeur en parametre ceci et modifier la valeur du pointeur
//par effet de bord Cela permet de differencier
//Le cas ou contenu section est NULL a cause d'une erreur ou si le contenu est juste vide
//La fonction renvoie 0 si aucune erreur et 1 sinon
int lire_contenu_section_header(FILE*f,char **contenu_section,const Elf32_Shdr *section_header);

//Renvoie le contenue d'une section en prenant en parametre le numero de la section et l'adresse
//D'un pointeur correspond au résultat completer par effet de bord
//Renvoie 1 si erreur 0 sinon
int lire_contenu_section_numero(FILE *f,char **contenu_section,Elf32_Ehdr *header,int numero);

//fonction qui retourne tab_sym un pointeur qui pointe vers un tableau de symboles (aka table de symboles) et 
//remplit la variable pointee par nb_symboles avec le nombre nbr de symboles calcule
Elf32_Sym* lecture_symboles(FILE *f, Elf32_Ehdr *header, char *shstrtab, int *nb_symboles);

int lire_bloc(FILE *f, long offset, void *buf, size_t size);

// Recupere les relocation de f dans le tableau de RelocSection
int lire_reloc(FILE *f, Elf32_Half e_shnum, Elf32_Shdr *sections, RelocSection *out_array, int *count);

#endif