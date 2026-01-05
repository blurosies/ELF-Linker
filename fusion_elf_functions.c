#include "fusion_elf_functions.h"
#include "read_elf_get.h"
#include "string.h"
#include "util.h"
#include <stdlib.h>

void print_remapping_table(Remapping *map, int size) {
    printf("\n=== TABLE DE REMAPPING (Fusion) ===\n");
    printf("+-------+------------+--------------+\n");
    printf("| Old # | New Index  | Offset Supp  |\n");
    printf("+-------+------------+--------------+\n");

    for (int i = 0; i < size; i++) {
        // %-5d : aligne à gauche sur 5 espaces
        // %04X : affiche en hexadécimal sur 4 chiffres
        printf("| [%3d] | %-10d | + 0x%-8X |\n", 
               i, 
               map[i].new_indice, 
               map[i].offset_supp);
    }

    printf("+-------+------------+--------------+\n");
}

char* fusion_string_table(char*shstrtab_s1,char *shstrtab_s2,int size_s1,int size_s2){
    char *new_string_table=malloc(sizeof(char)*(size_s1+size_s2));
    memcpy(new_string_table,shstrtab_s1,size_s1);
    memcpy(new_string_table+size_s1,shstrtab_s2,size_s2);
    return new_string_table;
}

int est_section_debug(char *nom_section){
    if(nom_section == NULL) return 0;
    if (strstr(nom_section, "debug")!=NULL) return 1;
    return 0;
}
// Supression des sections debug et renvoie la taille du nouveau tableau de sections
int section_utile(Elf32_Shdr *sections,Elf32_Ehdr *header,char *shstrtab,Elf32_Shdr *section_clean){
    uint32_t indice;
    int taille = 0 ;
    for (int i = 0; i < header->e_shnum; i++)
    {
        indice = reverse_4(sections[i].sh_name);
        if(!est_section_debug(shstrtab+indice)){
            section_clean[taille]=sections[i];
            taille++;
        }
    }
    return taille ;
}

// On suppose que les sections ne contiennent ici que les sections utiles
int fusioner_section(Elf32_Ehdr *header_fusion,Elf32_Shdr *sections1,int taille_s1,Elf32_Shdr *sections2,int taille_s2,Elf32_Shdr * section_headers_fusion,int taille_string_table_s1,char* shstrtab_fusion,Remapping *Map_f2){
    int offset=sizeof(Elf32_Ehdr);
    // gestion d'erreur
    section_headers_fusion[0]=sections1[0];
    int nb_sections_header = 1;
    int j=0;
    uint32_t indice2;
    for (int i = 0; i < taille_s1; i++)
    {
        // printf("type: %d \n",reverse_4(sections1[i].sh_type));
        // triage des sections on garde que les PROGBITS
        uint32_t indice= reverse_4(sections1[i].sh_name);
        if (reverse_4(sections1[i].sh_type)==SHT_PROGBITS)
        {
            if(strstr(shstrtab_fusion+indice,"comment")!=NULL){
                section_headers_fusion[nb_sections_header]=sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset=reverse_4(offset);
                offset+=reverse_4(sections1[i].sh_size);
                nb_sections_header++;
            }
            else {
                section_headers_fusion[nb_sections_header]=sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset=reverse_4(offset);
                offset+=reverse_4(sections1[i].sh_size);
                // on cherche une section de nom identique dans le fichier 2
                j=0;
                indice2= reverse_4(sections2[j].sh_name);
                while (strcmp(shstrtab_fusion+indice,(shstrtab_fusion+taille_string_table_s1)+indice2)!=0 && j<taille_s2)
                {
                    j++;
                    indice2=reverse_4(sections2[j].sh_name);
                }
                //Si fusion on ajuste la taille de la section
                // printf("find %d\n",j);
                if(j!=taille_s2){
                    // printf("taille : %d\n",reverse_4(sections2[j].sh_size));
                    Map_f2[j].new_indice=nb_sections_header;
                    Map_f2[j].offset_supp=offset+=reverse_4(sections1[i].sh_size);
                    section_headers_fusion[nb_sections_header].sh_size+=sections2[j].sh_size;
                    offset+=reverse_4(sections2[j].sh_size);
                }
                nb_sections_header++;
            }
        }  
    }
    int nb_section_apres_s1 = nb_sections_header;
    for(int i=0;i<taille_s2;i++){
        uint32_t indice_nom_s2= reverse_4(sections2[i].sh_name);
        if (reverse_4(sections2[i].sh_type)==SHT_PROGBITS)
        {
            printf("progbit de f2 :%s \n",(shstrtab_fusion+taille_string_table_s1)+indice_nom_s2);
            j=0;
            int existe_dans_s1=0;
            int k = 0;
            for (k=0; k < nb_section_apres_s1; k++)
            {
                uint32_t indice_nom_s1=reverse_4(section_headers_fusion[k].sh_name);
                if(strcmp(shstrtab_fusion+indice_nom_s1,(shstrtab_fusion+taille_string_table_s1)+indice_nom_s2)==0){
                    existe_dans_s1=1;
                    printf("progbit de f1 :%s \n",(shstrtab_fusion+taille_string_table_s1)+indice_nom_s2);
                    break;
                }
            }
            //Si fusion on ajuste la taille de la section
            if(!existe_dans_s1){
                section_headers_fusion[nb_sections_header]=sections2[i];
                int alignement = reverse_4(sections2[i].sh_addralign); 
                if((offset%alignement)!=0) // gestion des alignements
                    offset+=alignement-offset%alignement;
                section_headers_fusion[nb_sections_header].sh_offset=reverse_4(offset);
                section_headers_fusion[nb_sections_header].sh_name=reverse_4(taille_string_table_s1)+sections2[i].sh_name;
                (Map_f2+i)->new_indice=nb_sections_header;
                offset+=reverse_4(sections2[i].sh_size);
                nb_sections_header++;
            }
        }
    }
    header_fusion->e_shnum=nb_sections_header;
    return 0;
}

int fusioner_symbols(){
    return 0;
}

int fusioner_reloc(RelocSection * r1, RelocSection * r2, Elf32_Shdr * section_headers, Elf32_Sym * symbols, RelocSection * out){
    return 0;
}