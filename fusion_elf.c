#include <stdio.h>
#include "read_elf_get.h"
#include "fusion_elf_functions.h"

void manuel_utilisation_fusion(){}

int main(int argc, char * argv[]){
    // gestion d'erreur
    if (argc!= 3 && argc != 4)
    {
        void manuel_utilisation_fusion();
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
    //--------------------- ---------------------------
    // Etape 6 : Fusion et renumérotation des sections
    //------------------------------------------------
    Elf32_Shdr * section_headers_f1 = NULL;
    Elf32_Shdr * section_headers_f2 = NULL;
    Elf32_Shdr * section_headers_fusion = NULL;
    // a cette etape le tableau section_headers_fusion ne pas complet : 
    // par exemple il manque les adresses reelles sur sh_offset. 
    // Ce tableau sera completé à l'étape 9

    //-------------------------------------------------------------
    // Etape 7 : Fusion, renumérotation et correction des symboles 
    //-------------------------------------------------------------

    SymbolMap symbols_fusion = NULL;

    //-------------------------------------------------------------
    // Etape 8 : Fusion et correction des tables de réimplantations
    //-------------------------------------------------------------
    RelocSection reloc_f1[header_f1.e_shnum], reloc_f2[header_f2.e_shnum];
    int nb_reloc_f1, nb_reloc_f2, nb_reloc_fusion;
    erreur = lire_reloc(f1, header_f1.e_shnum, section_headers_f1, reloc_f1, &nb_reloc_f1);
    erreur = lire_reloc(f2, header_f2.e_shnum, section_headers_f2, reloc_f2, &nb_reloc_f2);
    RelocSection reloc_fusion[nb_reloc_f1+nb_reloc_f2]; // très probable que le nmbr de section apres fusion est < (nb_reloc_f1+nb_reloc_f2)
    erreur = fusioner_reloc(reloc_fusion, nb_reloc_fusion, reloc_f1, nb_reloc_f1, reloc_f2, nb_reloc_f2,
                    r1_secMap, r2_secMap, symMap, 
                    f, r1_symtab, r2_symtab, section_content, section_hdr);
    if (erreur==1){
        return erreur;
    }
    //-------------------------------------------------------------
    // Etape 9 : Production d’un fichier résultat au format ELF
    //-------------------------------------------------------------

}