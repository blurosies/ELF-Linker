#include <stdio.h>
#include "read_elf_get.h"
#include "fusion_elf_functions.h"
#include <stdlib.h>
#include "util.h"
#include "read_elf_print.h"


void manuel_utilisation_fusion(){}

int main(int argc, char * argv[]){
    // gestion d'erreur
    if (argc!= 3)
    {
        manuel_utilisation_fusion();
        return 0;
    }

    // récupération du fichier
    FILE *f1; FILE *f2;
    f1=fopen(argv[1],"rb");
    f2=fopen(argv[2],"rb");
    
    // gestion d'erreur
    if (f1==NULL || f2==NULL)
    {
        printf("Erreur lors de la lecture du fichier.\nExecutez './fusioner' pour le manuel d'utilisation.\n");
        return 1;
    }

    int erreur;

    Elf32_Ehdr header_f1, header_f2;
    erreur = lire_entete(f1, &header_f1);
    erreur = lire_entete(f2, &header_f2);
    if(erreur) return 1 ;
    //Le header résultat de la fusion
    Elf32_Ehdr *header_fusion = malloc(sizeof(Elf32_Ehdr));

    //--------------------------------------------- ----
    // Etape 6 : Fusion et renumérotation des sections
    //-------------------------------------------------
    Elf32_Shdr * section_header_f1 = NULL;
    Elf32_Shdr * section_header_f2 = NULL;
    if (recuperer_section_header(f1,&header_f1,&section_header_f1,0,header_f1.e_shnum)!=0) return 1;
    if (recuperer_section_header(f2,&header_f2,&section_header_f2,0,header_f2.e_shnum)!=0) return 1;
    char *shstrtab_s1 = NULL;
    if (lire_contenu_section_numero(f1, &shstrtab_s1, &header_f1, header_f1.e_shstrndx) != 0) {
        fclose(f1);
        return 1;
    }
    char *shstrtab_s2 = NULL;
    if (lire_contenu_section_numero(f2, &shstrtab_s2, &header_f2, header_f2.e_shstrndx) != 0) {
        fclose(f1);
        return 1;
    }
    //Fusionne la string table
    int taille_string_table_s1=reverse_4(section_header_f1[header_f1.e_shstrndx].sh_size);
    char*shstrtab_fusion=fusion_string_table(shstrtab_s1,shstrtab_s2,taille_string_table_s1,reverse_4(section_header_f2[header_f2.e_shstrndx].sh_size));
    Elf32_Shdr * section_header_clean_f1 = malloc(sizeof(Elf32_Shdr)*header_f1.e_shnum);
    if(section_header_clean_f1==NULL) return 1;
    Elf32_Shdr * section_header_clean_f2 = malloc(sizeof(Elf32_Shdr)*header_f2.e_shnum);
    if(section_header_clean_f2==NULL) return 1;
    int taille_s1=section_utile(section_header_f1,&header_f1,shstrtab_s1,section_header_clean_f1);
    if(taille_s1==-1) return 1;
    int taille_s2=section_utile(section_header_f2,&header_f2,shstrtab_s2,section_header_clean_f2);
    if(taille_s2==-1) return 1;
    Elf32_Shdr * section_headers_fusion = malloc(sizeof(Elf32_Shdr)*(header_f1.e_shnum+header_f2.e_shnum));

    SectionMap *secMapF1 = malloc(sizeof(SectionMap)*header_f1.e_shnum);
    for(int i=0;i<header_f1.e_shnum;i++){ secMapF1[i].new_indice=-1; secMapF1[i].new_indice=-1;}
    SectionMap *secMapF2 = malloc(sizeof(SectionMap)*header_f2.e_shnum);
    for(int i=0;i<header_f2.e_shnum;i++){ secMapF2[i].new_indice=-1; secMapF2[i].offset_supp=-1;}
    char ** sections_content = malloc(sizeof(char *)*(header_f1.e_shnum+header_f2.e_shnum));
    fusioner_section(header_fusion,section_header_clean_f1,taille_s1,section_header_clean_f2,taille_s2,
                     section_headers_fusion,taille_string_table_s1,shstrtab_fusion, secMapF1, secMapF2, &sections_content, f1, f2);
    //pour debug
    print_remapping_table(secMapF2,header_f2.e_shnum);
    affiche_table_section(header_fusion,section_headers_fusion,shstrtab_fusion);

    //-------------------------------------------------------------
    // Etape 7 : Fusion, renumérotation et correction des symboles 
    //-------------------------------------------------------------

    SymbolMap symbols_fusion = NULL;
    Elf32_Sym * r1_symtab = NULL;
    Elf32_Sym * r2_symtab = NULL;

    //-------------------------------------------------------------
    // Etape 8 : Fusion et correction des tables de réimplantations
    //-------------------------------------------------------------
    RelocSection reloc_f1[header_f1.e_shnum], reloc_f2[header_f2.e_shnum];
    int nb_reloc_f1, nb_reloc_f2, nb_reloc_fusion;
    nb_reloc_fusion = nb_reloc_f1+nb_reloc_f2;
    erreur = lire_reloc(f1, header_f1.e_shnum, section_header_f1, reloc_f1, &nb_reloc_f1);
    erreur = lire_reloc(f2, header_f2.e_shnum, section_header_f2, reloc_f2, &nb_reloc_f2);
    RelocSection reloc_fusion[nb_reloc_fusion]; // très probable que le nmbr de section apres fusion est < (nb_reloc_f1+nb_reloc_f2)
    
    erreur = fusioner_reloc(reloc_fusion, &nb_reloc_fusion, reloc_f1, nb_reloc_f1, reloc_f2, nb_reloc_f2,
                    secMapF1, secMapF2, symbols_fusion, 
                    r1_symtab, r2_symtab, sections_content, section_header_f1, section_header_f2);
    if (erreur==1){
        return erreur;
    }
    // afficher_toutes_relocations(reloc_fusion, nb_reloc_fusion, symbols_fusion, nb_symb, strtab, shstrtab_fusion, section_headers_fusion, header_fusion)
    
    //-------------------------------------------------------------
    // Etape 9 : Production d’un fichier résultat au format ELF
    //-------------------------------------------------------------
    return 0;
}