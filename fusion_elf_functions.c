#include "fusion_elf_functions.h"
#include "read_elf_get.h"
#include "read_elf_print.h"
#include "string.h"
#include "util.h"
#include <stdlib.h>

void print_remapping_table(SectionMap *map, int size) {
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
int fusioner_section(Elf32_Ehdr *header_fusion,Elf32_Shdr *sections1,int taille_s1,Elf32_Shdr *sections2,int taille_s2,Elf32_Shdr * section_headers_fusion,
                        int taille_string_table_s1,char* shstrtab_fusion, SectionMap *Map_f1, SectionMap *Map_f2,
                    char *** sections_content, FILE * f1, FILE * f2){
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
        if (reverse_4(sections1[i].sh_type)==SHT_PROGBITS){
            if(strstr(shstrtab_fusion+indice,"comment")!=NULL){
                section_headers_fusion[nb_sections_header]=sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset=reverse_4(offset);
                offset+=reverse_4(sections1[i].sh_size);
                nb_sections_header++;
            } else {
                section_headers_fusion[nb_sections_header]=sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset=reverse_4(offset);
                offset+=reverse_4(sections1[i].sh_size);

                Map_f1[i].new_indice = nb_sections_header;
                Map_f1[i].offset_supp = 0;


                Map_f1[i].new_indice = nb_sections_header;
                Map_f1[i].offset_supp = 0;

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
                    Map_f2[j].offset_supp = reverse_4(sections1[i].sh_size);
                    section_headers_fusion[nb_sections_header].sh_size+=sections2[j].sh_size;
                    offset+=reverse_4(sections2[j].sh_size);

                    sections_content[nb_sections_header] = malloc(sections1[i].sh_size + sections2[j].sh_size);
                    if(lire_contenu_section_header(f1, sections_content[nb_sections_header],&sections1[i])) return 1;
                    if(lire_contenu_section_header(f2,sections_content[nb_sections_header] + sections1[i].sh_size,&sections2[j])) return 1;
                }else{
                    if(lire_contenu_section_header(f1,sections_content[nb_sections_header],&sections1[i])) return 1;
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
                (Map_f2+i)->offset_supp=0;
                offset+=reverse_4(sections2[i].sh_size);
                if(lire_contenu_section_header(f2,sections_content[nb_sections_header],&sections2[i])) return 1;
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

int reloc_update_and_write(RelocSection * dest, RelocSection * src, int idx_start,
                          SectionMap * secMap, SymbolMap symMap, Elf32_Sym * old_symtab, char ** section_contenu) {
    // si secMap==NULL alors on est en train de recopier le r1, donc pas de decalages à affectuer
    if(secMap==NULL){
        // copier dans dest->entries, commençant depuis idx_start, src->count relocations depuis src
        for(int i=0; i<src->count; i++){
            // Mise à jour de r_offset
            dest->entries[i+idx_start].r_offset = src->entries[i].r_offset;

            // Mise à jour de r_info (index du symbole)
            int old_sym_idx = ELF32_R_SYM(src->entries[i].r_info);
            int type = ELF32_R_TYPE(src->entries[i].r_info);
            dest->entries[i+idx_start].r_info = ELF32_R_INFO(symMap[old_sym_idx], type);
        }
    }
    // sinon : corriger les offsets de relocations
    else{
        for(int i=0; i<src->count; i++){
            // On utilise l'index de la section cible pour trouver le bon offset
            Elf32_Addr section_offset = secMap[src->shdr_idx].offset_supp;
            // Mise à jour de r_offset
            dest->entries[i+idx_start].r_offset = src->entries[i].r_offset + section_offset;

            // Mise à jour de r_info (index du symbole)
            int old_sym_idx = ELF32_R_SYM(src->entries[i].r_info);
            int type = ELF32_R_TYPE(src->entries[i].r_info);
            dest->entries[i+idx_start].r_info = ELF32_R_INFO(symMap[old_sym_idx], type);

            // Correction de l'addend (que pour les symboles de type SECTION)
            if (ELF32_ST_TYPE(old_symtab[old_sym_idx].st_info) == STT_SECTION) {
                Elf32_Addr offset_addend = secMap[old_symtab[old_sym_idx].st_shndx].offset_supp;

                if (offset_addend > 0) {
                    // Accès direct aux 4 octets de l'instruction/donnée dans le buffer fusionné
                    uint32_t *instruction_ptr = (uint32_t *)(section_contenu[old_symtab[old_sym_idx].st_shndx] + dest->entries[i+idx_start].r_offset);
                    uint32_t val = reverse_4(*instruction_ptr);

                    if (type == R_ARM_CALL || type == R_ARM_JUMP24) {
                        // Extraction de l'immédiat sur 24 bits (signé)
                        int32_t addend = val & 0x00FFFFFF;
                        if (addend & 0x00800000) addend |= 0xFF000000; // Extension de signe

                        // Correction de l'addend (division par 4 car l'immédiat compte en mots de 4 octets)
                        addend += (offset_addend / 4);
                        
                        // Réinsertion dans l'instruction sans modifier l'opcode (les 8 bits de poids fort)
                        val = (val & 0xFF000000) | (addend & 0x00FFFFFF);
                    } else {
                        // Pour R_ARM_ABS32 : correction directe
                        val += offset_addend;
                    }
                    *instruction_ptr = reverse_4(val);
                }
            }
        }
    }
    
    return 0;
}

int trouver_index_dans_RelocSection_par_nom(RelocSection * r, int r_length, Elf32_Word sh_name, Elf32_Shdr * section_hdr){
    for(int i=0; i<r_length; i++){
        if(section_hdr[r[i].shdr_idx].sh_name == sh_name) return i;
    }
    return -1;
}

int fusioner_reloc(RelocSection * reloc_fusion, int * rf_length, RelocSection * r1, int r1_length, RelocSection * r2, int r2_length,
                    SectionMap * r1_secMap, SectionMap * r2_secMap, SymbolMap symMap, 
                    Elf32_Sym * r1_symtab, Elf32_Sym * r2_symtab, char ** section_content, 
                    Elf32_Shdr * section_header_f1, Elf32_Shdr * section_header_f2){    
    int c = 0;
    int r2_section_was_added[r2_length];
    for(int i=0; i<r2_length; i++){r2_section_was_added[i]=0; }

    // pour chaque section de r1
    for(int i=0; i<r1_length; i++){
        // chercher la meme section dans r2
        int r2_section_idx = trouver_index_dans_RelocSection_par_nom(r2, r2_length, section_header_f1[r1[i].shdr_idx].sh_name, section_header_f2);
        // si ça existe, ajouter dans reloc_fusion les relocations de r1 et de r2
        if(r2_section_idx != -1){
            r2_section_was_added[r2_section_idx] = 1;
            reloc_fusion[c].entries = malloc((r1[i].count + r2[r2_section_idx].count) * sizeof(Elf32_Rel));
            if(!reloc_fusion[c].entries){
                fprintf(stderr, "Erreur : malloc echoué\n");
                return 1;
            }
            // mis à jour de count
            reloc_fusion[c].count = r1[i].count + r2[r2_section_idx].count;
            // mis à jour de entries
            reloc_update_and_write(&(reloc_fusion[c]), &(r1[i]), 0, NULL, symMap, r1_symtab, section_content);
            reloc_update_and_write(&(reloc_fusion[c]), &(r2[r2_section_idx]), r1[i].count, r2_secMap, symMap, r2_symtab, section_content);
        }
        // sinon, ajouter dans reloc_fusion les relocations de r1
        else{
            reloc_fusion[c].entries = malloc(r1[i].count * sizeof(Elf32_Rel));
            if(!reloc_fusion[c].entries){
                fprintf(stderr, "Erreur : malloc echoué\n");
                return 1;
            }
            reloc_fusion[c].count = r1[i].count;
            reloc_update_and_write(&(reloc_fusion[c]), &(r1[i]), 0, NULL, symMap, r1_symtab, section_content);
        }
        // mis à jour de shdr_idx
        reloc_fusion[c].shdr_idx = r1_secMap[r1[i].shdr_idx].new_indice;
        reloc_fusion[c].target_idx = r1_secMap[r1[i].target_idx].new_indice;
        c++;
    }

    // ajouter dans reloc_fusion les restes de sections de r2
    for(int i=0; i<r2_length; i++){
        if(r2_section_was_added[i]!=1){
            reloc_fusion[c].entries = malloc(r2[i].count * sizeof(Elf32_Rel));
            if(!reloc_fusion[c].entries){
                fprintf(stderr, "Erreur : malloc echoué\n");
                return 1;
            }
            reloc_update_and_write(&(reloc_fusion[c]), &(r2[i]), 0, r2_secMap, symMap, r2_symtab, section_content);
            reloc_fusion[c].count = r2[i].count;
            reloc_fusion[c].shdr_idx = r2_secMap[r2[i].shdr_idx].new_indice;
            reloc_fusion[c].target_idx = r2_secMap[r2[i].target_idx].new_indice;
            c++;
        }
    }
    *rf_length = c;
    return 0;
}