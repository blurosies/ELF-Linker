#include "fusion_elf_functions.h"
#include "read_elf_get.h"
#include "read_elf_print.h"
#include "string.h"
#include "util.h"
#include <stdlib.h>

//--------------------------------------------- ----
// Etape 6 : Fusion et renumérotation des sections
//-------------------------------------------------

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
// On suppose que les sections ne contiennent ici que les sections utiles
int fusioner_section(Elf32_Ehdr *header_fusion,Elf32_Shdr *sections1, int taille_s1, Elf32_Shdr *sections2, int taille_s2, 
                Elf32_Shdr *section_headers_fusion, int taille_string_table_s1, char* shstrtab_fusion,
                SectionMap *Map_f1, SectionMap *Map_f2, char ***section_content, FILE *f1, FILE *f2){
    int offset = sizeof(Elf32_Ehdr);

    // gestion d'erreur
    section_headers_fusion[0] = sections1[0];
    (*section_content)[0] = NULL;

    int nb_sections_header = 1;
    int j = 0;
    uint32_t indice2;

    for (int i = 1; i < taille_s1; i++){
        uint32_t indice = reverse_4(sections1[i].sh_name);

        if (reverse_4(sections1[i].sh_type) == SHT_PROGBITS ||
            reverse_4(sections1[i].sh_type) == SHT_NOBITS)
        {
            if (strstr(shstrtab_fusion + indice, "comment") != NULL) {
                section_headers_fusion[nb_sections_header] = sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset = reverse_4(offset);

                lire_contenu_section_header(f1,
                             &((*section_content)[nb_sections_header]),
                            &sections1[i]
                        );

                offset += reverse_4(sections1[i].sh_size);
                nb_sections_header++;
            }
            else {
                section_headers_fusion[nb_sections_header] = sections1[i];
                section_headers_fusion[nb_sections_header].sh_offset = reverse_4(offset);

                Map_f1[i].new_indice = nb_sections_header;
                Map_f1[i].offset_supp = 0;

                uint32_t size1 = reverse_4(sections1[i].sh_size);

                // on cherche une section de nom identique dans le fichier 2
                j = 1;
                while (j < taille_s2) {
                    indice2 = reverse_4(sections2[j].sh_name);
                    if (strcmp(shstrtab_fusion + indice,
                               (shstrtab_fusion + taille_string_table_s1) + indice2) == 0)
                        break;
                    j++;
                }

                //Si fusion on ajuste la taille de la section
                // printf("find %d\n",j);
                if (j < taille_s2) {
                    // printf("taille : %d\n",reverse_4(sections2[j].sh_size));
                    Map_f2[j].new_indice = nb_sections_header;
                    Map_f2[j].offset_supp = size1;

                    uint32_t size2 = reverse_4(sections2[j].sh_size);
                    section_headers_fusion[nb_sections_header].sh_size =
                        reverse_4(size1 + size2);

                    if (reverse_4(sections1[i].sh_type) == SHT_PROGBITS) {
                        char *p1 = NULL;
                        char *p2 = NULL;

                        lire_contenu_section_header(f1, &p1, &sections1[i]);
                        lire_contenu_section_header(f2, &p2, &sections2[j]);

                        (*section_content)[nb_sections_header] = malloc(size1 + size2);
                        memcpy((*section_content)[nb_sections_header], p1, size1);
                        memcpy((*section_content)[nb_sections_header] + size1, p2, size2);

                        free(p1);
                        free(p2);
                    } else {
                        (*section_content)[nb_sections_header] = NULL;
                    }

                    offset += size1 + size2;
                }
                else {
                    if (reverse_4(sections1[i].sh_type) == SHT_PROGBITS) {
                        lire_contenu_section_header(
                            f1,
                            &((*section_content)[nb_sections_header]),
                            &sections1[i]
                        );
                    } else {
                        (*section_content)[nb_sections_header] = NULL;
                    }

                    offset += size1;
                }

                nb_sections_header++;
            }
        }
    }

    int nb_section_apres_s1 = nb_sections_header;

    for (int i = 1; i < taille_s2; i++) {
        uint32_t indice_nom_s2 = reverse_4(sections2[i].sh_name);

        if ((reverse_4(sections2[i].sh_type) == SHT_PROGBITS ||
             reverse_4(sections2[i].sh_type) == SHT_NOBITS) &&
            Map_f2[i].new_indice == -1)
        {
            int existe_dans_s1 = 0;

            for (int k = 0; k < nb_section_apres_s1; k++) {
                uint32_t indice_nom_s1 = reverse_4(section_headers_fusion[k].sh_name);
                if (strcmp(shstrtab_fusion + indice_nom_s1,
                           (shstrtab_fusion + taille_string_table_s1) + indice_nom_s2) == 0) {
                    existe_dans_s1 = 1;
                    break;
                }
            }
            //Si fusion on ajuste la taille de la section
            if (!existe_dans_s1) {
                section_headers_fusion[nb_sections_header] = sections2[i];

                int alignement = reverse_4(sections2[i].sh_addralign);
                if (alignement > 0 && offset % alignement != 0)
                    offset += alignement - (offset % alignement);

                section_headers_fusion[nb_sections_header].sh_offset = reverse_4(offset);
                section_headers_fusion[nb_sections_header].sh_name =
                    reverse_4(taille_string_table_s1 + reverse_4(sections2[i].sh_name));

                Map_f2[i].new_indice = nb_sections_header;
                Map_f2[i].offset_supp = 0;
                if(i==5) printf("nb_sections_header = %d\n\n\n", nb_sections_header);

                uint32_t size2 = reverse_4(sections2[i].sh_size);

                if (reverse_4(sections2[i].sh_type) == SHT_PROGBITS) {
                    lire_contenu_section_header(
                        f2,
                        &((*section_content)[nb_sections_header]),
                        &sections2[i]
                    );
                } else {
                    (*section_content)[nb_sections_header] = NULL;
                }

                offset += size2;
                nb_sections_header++;
            }
        }
    }

    header_fusion->e_shnum = nb_sections_header;
    return 0;
}


//-------------------------------------------------------------
// Etape 7 : Fusion, renumérotation et correction des symboles 
//-------------------------------------------------------------

//ajoute la chaine donnee en argument a la table dynamique et retourne son offset
//size_str utilise comme un curseur dans la table alors que cap_str est la taille max dans le tableau
int ajouter_chaine(char **str_out, int *size_str, int *cap_str, const char *nouvelle_chaine) {
    int len = strlen(nouvelle_chaine) + 1; //+1 pour le caractère nul '\0'
    
    //dans le cas ou il y a pas assez de place allouee, on agrandit 
    if (*size_str + len > *cap_str) {
        *cap_str = (*size_str + len) * 2; 
        *str_out = realloc(*str_out, *cap_str);
    }
    
    strcpy(*str_out + *size_str, nouvelle_chaine); //on ecrit la chaine a la fin
    int offset = *size_str;                        //on cherche l'offset en memorisant le size 
    *size_str += len;                              //on met a jour le size en l'incrementant par len, le length de la nouvelle chaine ajoutee
    return offset; 
}

//copie un symbole src vers dest en mettant à jour sa section et sa valeur
void corriger_symbole(Elf32_Sym *dest, const Elf32_Sym *src, SectionMap *map, int name_offset) {
    *dest = *src;
    dest->st_name = reverse_4(name_offset);

    //si le symbole est associé à une section (et n'est pas SHN_UNDEF ou spécial)
    if (reverse_2(src->st_shndx) != SHN_UNDEF && reverse_2(src->st_shndx) < SHN_LORESERVE) {
        if (map[reverse_2(src->st_shndx)].new_indice == -1) {
            dest->st_shndx = reverse_2(SHN_UNDEF);
            dest->st_value = 0;
        } else {
            dest->st_shndx = reverse_2(map[reverse_2(src->st_shndx)].new_indice);
            uint32_t old_val = reverse_4(src->st_value);
            dest->st_value = reverse_4(old_val + map[reverse_2(src->st_shndx)].offset_supp);
        }
    }   
}

void charger_donnees_symboles(FILE *f, Elf32_Ehdr *hdr, Elf32_Shdr *shdr, char *shstrtab, Elf32_Sym **syms, int *nb_syms, char **strtab) {
    *syms = lecture_symboles(f, hdr, shstrtab, nb_syms);
    *strtab = NULL;

    //si on a des symboles, on cherche la section de texte associée (strtab)
    if (*syms != NULL && *nb_syms > 0) {
        for(int i = 0; i < hdr->e_shnum; i++) {
            if (reverse_4(shdr[i].sh_type) == SHT_SYMTAB) {
                int strtab_index = reverse_4(shdr[i].sh_link);
                lire_contenu_section_numero(f, strtab, hdr, strtab_index);
                break;
            }
        }
    }
    //chaine vide si rien trouve
    if (*strtab == NULL) {
        *strtab = malloc(1);
        (*strtab)[0] = '\0';
    }
}
//---------------------------------------

int fusioner_symbols(FILE *f1, Elf32_Ehdr *h1, Elf32_Shdr *sh1, char *shstrtab1, FILE *f2, Elf32_Ehdr *h2, Elf32_Shdr *sh2, char *shstrtab2, SectionMap *map_f1, SectionMap *map_f2, 
    Elf32_Sym **sym_out, char **str_out, int *info_global, int *taille_strtab_out, Elf32_Sym *sym1, Elf32_Sym *sym2, char *str1, char *str2, int nb_sym1, int nb_sym2, SymbolMap symMap1, SymbolMap symMap2){


    //on alloue la memoire pour la nouvelle table de symbole
    int total_sym = nb_sym1 + nb_sym2;
    *sym_out = malloc(total_sym * sizeof(Elf32_Sym));
    
    //on alloue la memoire pour la nouvelle strtab (str_out)
    int size_str = 0;
    int cap_str = 1024; //taille petite choisi (elle sera agrandie a fur et a mesure si besoin)
    *str_out = malloc(cap_str);
    
    //on ajoute un sym vide dans str_out afin de suivre le format ELF (case 0 de str_out : "/0")
    ajouter_chaine(str_out, &size_str, &cap_str, ""); 
    memset(&(*sym_out)[0], 0, sizeof(Elf32_Sym));


    //pour eviter d'ecraser les symboles du fixhier 1 (il sera utiliser durant le parcour des deux fichier sans etre reinitialise)
    int index_out = 1;



    //--- ajout des locaux ---



    //parcours fichier 1 : locaux
    //on parcours chaque symbole du fichier 1 et pour chaque symbole :
    //1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab en recuperant l'adresse (appel fonction de john), 
    //3: appel fonction corriger_symbole qui copie le symbole en considerant les nouvelles sections et offset.
    for (int i = 1; i < nb_sym1; i++) {

        //si c'est pas un local on saute le symbol
        if (ELF32_ST_BIND(sym1[i].st_info) != STB_LOCAL) continue;

        //on check si la valeur de l'indice est -1 (un symbol elimine par la partie precedente) si oui on le saute
        uint16_t shndx = reverse_2(sym1[i].st_shndx);
        if (shndx != SHN_UNDEF && shndx < SHN_LORESERVE && map_f1[shndx].new_indice == -1) {
            symMap1[i] = -1;
            continue; 
        }

        char *nom_actuel = str1 + reverse_4(sym1[i].st_name); //1

        int new_name_off;
        if (i == 0) {
            new_name_off = 0; //on force 0 pour le symbole NULL (securite)
        } else {
            new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel);//2
        }

        corriger_symbole(&(*sym_out)[index_out], &sym1[i], map_f1, new_name_off);//3

        symMap1[i] = index_out;
        index_out++;
    }

    //parcours fichier 2 : locaux
    //on parcours chaque symbole du fichier 2 et pour chaque symbole sauf le premier symbol NULL (i=1 pas 0) :
    //1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab en recuperant l'adresse (appel fonction de john), 3: appel fonction corriger_symbole qui copie le 
    //symbole en considerant les nouvelles sections et offset
    for (int i = 1; i < nb_sym2; i++) {

        //si c'est pas un local on saute le symbol
        if (ELF32_ST_BIND(sym2[i].st_info) != STB_LOCAL) continue;

        //meme resonnement que pour le fiohier 1 (par rapport au -1)
        uint16_t shndx = reverse_2(sym2[i].st_shndx);
        if (shndx != SHN_UNDEF && shndx < SHN_LORESERVE && map_f2[shndx].new_indice == -1) {
            symMap2[i] = -1;
            continue; 
        }

        //on gere ici les doublons (sections)
        //si c'est un symbole de type section (STT_SECTION)
        if (ELF32_ST_TYPE(sym2[i].st_info) == STT_SECTION) {
            int new_idx_f2 = map_f2[shndx].new_indice;
            int deja_present_dans_f1 = 0;
            int k =0;
            //on parcourt la map du fichier 1 pour voir si une section de f1 pointe déjà vers cet index final
            for (k = 0; k < h1->e_shnum; k++) {
                 //si une section de F1 (non supprimee) a le meme index que notre section de f2:
                if (map_f1[k].new_indice == new_idx_f2 && map_f1[k].new_indice != -1) {
                    deja_present_dans_f1 = 1;
                    symMap2[i] = k;
                    break;
                }
            }

            if (deja_present_dans_f1) {
                symMap2[i] = map_f1[k].new_indice;
                continue;
            }

        }

        char *nom_actuel = str2 + reverse_4(sym2[i].st_name); //1
        int new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel); //2
        corriger_symbole(&(*sym_out)[index_out], &sym2[i], map_f2, new_name_off);//3

        symMap2[i] = index_out;
        index_out++;
    }
        

        //sort index du premier global : sh_info
        if (info_global != NULL) {
        *info_global = index_out;
    }



    //--- ajout des globaux ---



    //parcours fichier 1 : globaux
    //on parcours chaque symbole du fichier 1 et pour chaque symbole :
    //1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab en recuperant l'adresse (appel fonction de john), 
    //3: appel fonction corriger_symbole qui copie le symbole en considerant les nouvelles sections et offset.
    for (int i = 1; i < nb_sym1; i++) {

        //si c'est pas un global on saute le symbol
        if (ELF32_ST_BIND(sym1[i].st_info) != STB_GLOBAL) continue;

        //on check si la valeur de l'indice est -1 (un symbol elimine par la partie precedente) si oui on le saute
        uint16_t shndx = reverse_2(sym1[i].st_shndx);
        if (shndx != SHN_UNDEF && shndx < SHN_LORESERVE && map_f1[shndx].new_indice == -1) {
            symMap1[i] = -1;
            continue; 
        }

        char *nom_actuel = str1 + reverse_4(sym1[i].st_name); //1
        int new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel);//2
        corriger_symbole(&(*sym_out)[index_out], &sym1[i], map_f1, new_name_off);//3

        symMap1[i] = index_out;
        index_out++;
    }


    //parcours fichier 2 : globaux
    //on parcours chaque symbole du fichier 2 et pour chaque symbole sauf le premier symbol NULL (i=1 pas 0) :
    //1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab en recuperant l'adresse (appel fonction de john), 3: appel fonction corriger_symbole qui copie le 
    //symbole en considerant les nouvelles sections et offset
    for (int i = 1; i < nb_sym2; i++) {

        //si c'est pas un global on saute le symbol
        if (ELF32_ST_BIND(sym2[i].st_info) != STB_GLOBAL) continue;

        //meme resonnement que pour le fiohier 1 (par rapport au -1)
        uint16_t shndx = reverse_2(sym2[i].st_shndx);
        if (shndx != SHN_UNDEF && shndx < SHN_LORESERVE && map_f2[shndx].new_indice == -1) {
            symMap2[i] = -1;
            continue; 
        }

        //on ne gere pas les doublons (sections) car ils sont des locaux (ici on gere les globaux)

        char *nom_actuel = str2 + reverse_4(sym2[i].st_name); //1


        //on gere ici la presence de deux symboles avec un d'index defini (d'un fichier) et l'autre d'un 
        //index non defini (de l'autre fichier) : resolution
        //on ne fait la resolution que pour les symboles GLOBAUX
        int symbole_traite = 0; 

        //on cherche si ce symbole existe dans la table fusionnee (venant de F1)
        for (int k = 0; k < index_out; k++) {
            char *nom_existant = (*str_out) + reverse_4((*sym_out)[k].st_name);

            if (strcmp(nom_actuel, nom_existant) == 0 && 
                ELF32_ST_BIND((*sym_out)[k].st_info) == STB_GLOBAL) {
                    
                int est_und_existant = (reverse_2((*sym_out)[k].st_shndx) == SHN_UNDEF);
                int est_und_nouveau  = (shndx == SHN_UNDEF);
                    
                //cas ou ancien UND et le nouv DEF
                if (est_und_existant && !est_und_nouveau) {
                    //on remplace le UND de f1 avec la def de f2
                    int existing_name_off = reverse_4((*sym_out)[k].st_name);
                    corriger_symbole(&(*sym_out)[k], &sym2[i], map_f2, existing_name_off); //on reutilise l'offset du nom existant
                }
                //cas ou l'ancien DEF et nou UND
                symMap2[i] = k;
                //on garde celui de f1 en ignorant celui de f2
                symbole_traite = 1; 
                break; 
                }
            }
        

        if (symbole_traite) {
            continue;
        }

        int new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel); //2
        corriger_symbole(&(*sym_out)[index_out], &sym2[i], map_f2, new_name_off);//3

        symMap2[i] = index_out;
        index_out++;
    }
    

    if (taille_strtab_out != NULL) {
        *taille_strtab_out = size_str;
    }

    return index_out;
}



//-------------------------------------------------------------
// Etape 8 : Fusion et correction des tables de réimplantations
//-------------------------------------------------------------


int reloc_update_and_write(RelocSection *dest, RelocSection *src, int idx_start,
                          SectionMap *secMap, SymbolMap symMap, Elf32_Sym *old_symtab, char **section_contenu) {
    int current_pos = idx_start;

    Elf32_Addr offset_supp = 0;
    char *buffer_to_patch = NULL;
    if (secMap != NULL && src->target_idx >= 0) {
        int new_idx = secMap[src->target_idx].new_indice;
        offset_supp = (new_idx != -1) ? secMap[src->target_idx].offset_supp : 0;
        if (new_idx != -1) buffer_to_patch = section_contenu[new_idx];
    }
    // pour chaque relocation de src
    for (int i=0; i<src->count; i++) {
        int old_sym_idx = ELF32_R_SYM(src->entries[i].r_info);
        // regarder si on a gardé ce symbol
        if (old_sym_idx != 0 && symMap[old_sym_idx] == -1) {
            continue;
        }
        // on ajoute à la relocation courante l offset supplementaire
        dest->entries[current_pos].r_offset = src->entries[i].r_offset + offset_supp;
        int type = ELF32_R_TYPE(src->entries[i].r_info);
        int new_sym = (old_sym_idx == 0) ? 0 : symMap[old_sym_idx];
        dest->entries[current_pos].r_info = ELF32_R_INFO(new_sym, type);
        // si le contenu de section correspondante n est pas null
        if (buffer_to_patch != NULL) {
            Elf32_Sym sym = old_symtab[old_sym_idx];
            if (ELF32_ST_TYPE(sym.st_info) == STT_SECTION) {
                uint16_t sym_shndx = reverse_2(sym.st_shndx);
                Elf32_Addr sec_offset = (sym_shndx >= 0 && secMap != NULL) ? secMap[sym_shndx].offset_supp : 0;
                if (sec_offset != 0) {
                    Elf32_Addr *ptr = (Elf32_Addr *)(buffer_to_patch + dest->entries[current_pos].r_offset);
                    Elf32_Addr val = reverse_4(*ptr);
                    // apply patch depending on type
                    if (type == R_ARM_CALL || type == R_ARM_JUMP24) {
                        Elf32_Sword addend = val & 0x00FFFFFF;
                        if (addend & 0x00800000) addend |= 0xFF000000;
                        addend += (sec_offset / 4);
                        val = (val & 0xFF000000) | (addend & 0x00FFFFFF);
                    } else if (type == R_ARM_ABS32) {
                        val += sec_offset;
                    }
                    *ptr = reverse_4(val);
                }
            }
        }

        current_pos++;
        dest->count++;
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
                    SectionMap * r1_secMap, SectionMap * r2_secMap, SymbolMap symMap1, SymbolMap symMap2,  
                    Elf32_Sym * r1_symtab, Elf32_Sym * r2_symtab, Elf32_Sym * symtab_fusion, char ** section_content, 
                    Elf32_Shdr * section_header_f1, Elf32_Shdr * section_header_f2){    
    int c = 0;
    int r2_section_was_added[r2_length];
    for(int i=0; i<r2_length; i++){r2_section_was_added[i]=0; }

    // pour chaque section de r1
    for(int i=0; i<r1_length; i++){
        if(r1_secMap[r1[i].target_idx].new_indice != -1){
            // chercher la meme section dans r2
            int r2_section_idx = trouver_index_dans_RelocSection_par_nom(r2, r2_length, section_header_f1[r1[i].shdr_idx].sh_name, section_header_f2);
            // si ça existe, ajouter dans reloc_fusion les relocations de r1 et de r2
            if(r2_section_idx != -1){
                r2_section_was_added[r2_section_idx] = 1;
                int total_entries = r1[i].count + r2[r2_section_idx].count;
                reloc_fusion[c].entries = calloc(total_entries, sizeof(Elf32_Rel));
                if(!reloc_fusion[c].entries){
                    fprintf(stderr, "Erreur : malloc echoué\n");
                    return 1;
                }
                // mis à jour de count, il sera calculé par effet de bord de reloc_update_and_write
                reloc_fusion[c].count = 0;
                // mis à jour de entries
                reloc_update_and_write(&(reloc_fusion[c]), &(r1[i]), 0, r1_secMap, symMap1, r1_symtab, section_content);
                reloc_update_and_write(&(reloc_fusion[c]), &(r2[r2_section_idx]), reloc_fusion[c].count, r2_secMap, symMap2, r2_symtab, section_content);
            }
            // sinon, ajouter dans reloc_fusion les relocations de r1
            else{
                reloc_fusion[c].entries = calloc(r1[i].count, sizeof(Elf32_Rel));
                if(!reloc_fusion[c].entries){
                    fprintf(stderr, "Erreur : malloc echoué dans fusioner_reloc\n");
                    return 1;
                }
                reloc_fusion[c].count = 0; // sera  modifié par l effet de bord de reloc_update_and_write
                reloc_update_and_write(&(reloc_fusion[c]), &(r1[i]), 0, r1_secMap, symMap1, r1_symtab, section_content);
            }
            // vu que on n a pas encore les section .rel.xxx on peut pas definir le nouveau shdr_idx
            // on y met pour l instant la meme valeur que pour target_idx 
            // et on y mettra la valeur réele à l etape 9
            reloc_fusion[c].shdr_idx = r1_secMap[r1[i].target_idx].new_indice;
            // mis à jour de target_idx
            reloc_fusion[c].target_idx = r1_secMap[r1[i].target_idx].new_indice;
            c++;
        }
    }

    // ajouter dans reloc_fusion les restes de sections de r2
    for(int i=0; i<r2_length; i++){
        if(r2_section_was_added[i]!=1 && r2_secMap[r2[i].target_idx].new_indice!=-1){
            reloc_fusion[c].entries = calloc(r2[i].count, sizeof(Elf32_Rel));
            if(!reloc_fusion[c].entries){
                fprintf(stderr, "Erreur : malloc echoué\n");
                return 1;
            }
            reloc_fusion[c].count = 0;

            reloc_update_and_write(&(reloc_fusion[c]), &(r2[i]), 0, r2_secMap, symMap2, r2_symtab, section_content);
            reloc_fusion[c].shdr_idx =  r2_secMap[r2[i].target_idx].new_indice; 
            // ce n est pas une vraie valeur, mais on est obligé d y mettre qqch pour que afficher_toutes_reloc marche
        
            reloc_fusion[c].target_idx = r2_secMap[r2[i].target_idx].new_indice;
            c++;
        }
    }
    *rf_length = c;
    return 0;
}


//Ajoute le header de symtab dans la liste des sections_header_fusion
void ajouter_section_header_symtab(Elf32_Shdr *section_header_symtab,int nb_sym_total,Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,int sh_info){
    int indice_derniere_section=header->e_shnum-1;
    section_header_fusion[indice_derniere_section+1]=*section_header_symtab;
    header->e_shnum+=1;
    int offset=reverse_4(section_header_fusion[indice_derniere_section].sh_offset)+reverse_4(section_header_fusion[indice_derniere_section].sh_size);
    int alignement = reverse_4(section_header_symtab->sh_addralign); 
    if((offset%alignement)!=0) // gestion des alignements
        offset+=alignement-offset%alignement;
    section_header_fusion[indice_derniere_section+1].sh_offset=reverse_4(offset);
    int size = reverse_4(section_header_fusion[indice_derniere_section+1].sh_entsize)*nb_sym_total;
    section_header_fusion[indice_derniere_section+1].sh_size=reverse_4(size);
    section_header_fusion[indice_derniere_section+1].sh_info=reverse_4(sh_info);
    //On suppose que strtab est toujours la section_header suivante
    section_header_fusion[indice_derniere_section+1].sh_link=reverse_4(indice_derniere_section+2);

}




// Ajoute le header de shstrtab dans la liste des sections_header_fusion
void ajouter_section_header_str_table(Elf32_Shdr *section_header_strtab,Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,int size_str){
    int indice_derniere_section=header->e_shnum-1;
    section_header_fusion[indice_derniere_section+1]=*section_header_strtab;       
    header->e_shnum+=1;
    int offset=reverse_4(section_header_fusion[indice_derniere_section].sh_offset)+reverse_4(section_header_fusion[indice_derniere_section].sh_size);
    int alignement = reverse_4(section_header_strtab->sh_addralign); 
    if((offset%alignement)!=0){ // gestion des alignements
        offset+=alignement-offset%alignement;
    }
    section_header_fusion[indice_derniere_section+1].sh_offset=reverse_4(offset);
    section_header_fusion[indice_derniere_section+1].sh_size=reverse_4(size_str);
    //Le début des sections header est apres le contenue de la derniere section
}




void ajouter_section_header_reloc_table(FILE *f1,Elf32_Ehdr *header_f1,Elf32_Shdr *section_header_f1,
    FILE *f2,Elf32_Ehdr *header_f2,Elf32_Shdr *section_header_f2,char *shstrtab_f1,int taille_str_s1,char* shstrtab_f2,
    Elf32_Ehdr *header,Elf32_Shdr *section_header_fusion,RelocSection *reloc_fusion,int nb_reloc_fusion,char* shstrtab){
    //On suppose que la symtab est toujours 2 section plus haut car strtab avant
    for(int i =0;i<nb_reloc_fusion;i++){
            int section_header_suivant=header->e_shnum;
            int indice_symtab=section_header_suivant-2-i;
            char name[100]=".rel";
            int nom_target=reverse_4(section_header_fusion[reloc_fusion[i].target_idx].sh_name);
            strcat(name,nom_target+shstrtab);
            int indice_section =trouver_numero_section(f1,name,header_f1,shstrtab_f1);
            if(indice_section==-1){
                indice_section =trouver_numero_section(f2,name,header_f2,shstrtab_f2);
                section_header_fusion[section_header_suivant]=section_header_f2[indice_section];
                section_header_fusion[section_header_suivant].sh_name=reverse_4(taille_str_s1+reverse_4(section_header_fusion[section_header_suivant].sh_name));
            }
            else{
                section_header_fusion[section_header_suivant]=section_header_f1[indice_section];
            }
            section_header_fusion[section_header_suivant].sh_size=reverse_4(reloc_fusion[i].count*sizeof(Elf32_Rel));
            section_header_fusion[section_header_suivant].sh_info=reverse_4(reloc_fusion[i].target_idx);
            section_header_fusion[section_header_suivant].sh_link=reverse_4(indice_symtab);
            int offset=reverse_4(section_header_fusion[section_header_suivant-1].sh_offset)+reverse_4(section_header_fusion[section_header_suivant-1].sh_size);
            int alignement = reverse_4(section_header_fusion[section_header_suivant].sh_addralign); 
            if((offset%alignement)!=0) // gestion des alignements
                offset+=alignement-offset%alignement;
            section_header_fusion[section_header_suivant].sh_offset=reverse_4(offset);
            header->e_shnum++;
    }
}


// Ajoute le header de shstrtab dans la liste des sections_header_fusion
void ajouter_section_header_string_table(Elf32_Ehdr *header_f1,Elf32_Ehdr *header,Elf32_Shdr *section_header_f1,Elf32_Shdr *section_header_fusion,int taille_shstrtab_fusion,char*shstrtab_fusion,char**section_contenue){
    int indice_derniere_section=header->e_shnum-1;
    section_header_fusion[indice_derniere_section+1]=section_header_f1[header_f1->e_shstrndx];            
    header->e_shnum+=1;
    header->e_shstrndx=header->e_shnum-1;
    int offset=reverse_4(section_header_fusion[indice_derniere_section].sh_offset)+reverse_4(section_header_fusion[indice_derniere_section].sh_size);
    int alignement = reverse_4(section_header_fusion[indice_derniere_section+1].sh_addralign); 
    if((offset%alignement)!=0) // gestion des alignements
        offset+=alignement-offset%alignement;
    section_header_fusion[indice_derniere_section+1].sh_offset=reverse_4(offset);
    section_header_fusion[indice_derniere_section+1].sh_size=reverse_4(taille_shstrtab_fusion);
    //Le début des sections header est apres le contenue de la derniere section on aligne a 4
    int offset_finale=offset+taille_shstrtab_fusion;
        if((offset_finale%4)!=0){ // gestion des alignements
        offset_finale+=4-offset_finale%4;
    }
    section_contenue[indice_derniere_section+1]=shstrtab_fusion;
    header->e_shoff=offset_finale;
}

#include <stdio.h>
#include <ctype.h> // Pour isprint()


void reverse_header(Elf32_Ehdr *header){
    header->e_type = reverse_2(header->e_type);
        header->e_machine = reverse_2(header->e_machine);
        header->e_version = reverse_4(header->e_version);
        header->e_entry = reverse_4(header->e_entry);
        header->e_phoff = reverse_4(header->e_phoff);
        header->e_shoff= reverse_4(header->e_shoff);
        header->e_flags = reverse_4(header->e_flags);
        header->e_ehsize = reverse_2(header->e_ehsize);
        header->e_phentsize = reverse_2(header->e_phentsize);
        header->e_phnum = reverse_2(header->e_phnum);
        header->e_shentsize = reverse_2(header->e_shentsize);
        header->e_shnum = reverse_2(header->e_shnum);
        header->e_shstrndx = reverse_2(header->e_shstrndx);
}


void fusion_fichier_resultat(Elf32_Ehdr *header_fusion,char **contenue,Elf32_Shdr *section_header_fusion,Elf32_Sym *symbols_fusion,int nb_sym_total,RelocSection *reloc_fusion,char*strtab,char*shstrtab){
    FILE *f=fopen("res.o","wb");
    int nb_section=header_fusion->e_shnum;
    int indice_shstrtab = header_fusion->e_shstrndx;
    Elf32_Ehdr header_ecrit=*header_fusion;
    reverse_header(&header_ecrit);
    fwrite(&header_ecrit,sizeof(Elf32_Ehdr),1,f);
    int offset_actuel = sizeof(Elf32_Ehdr);
    int nb_table_rel=0;
    for(int i=0;i<nb_section;i++){
        int taille_contenue=reverse_4(section_header_fusion[i].sh_size);
        int offset_section=reverse_4(section_header_fusion[i].sh_offset);
        int type_section = reverse_4(section_header_fusion[i].sh_type);
        //On ecrit rien si NOBITS
        if(type_section==SHT_NOBITS || type_section==SHT_NULL){continue;}
        if (offset_actuel > offset_section) {
            printf("ERREUR CRITIQUE: Chevauchement de section à l'index %d (Actuel: %x > Prévu: %x)\n", i, offset_actuel, offset_section);
        }
        if(offset_actuel<offset_section){
            for(int i = 0;i<offset_section-offset_actuel;i++){
                fputc(0,f);
            }
            offset_actuel=offset_section;
        }
        if(type_section==SHT_PROGBITS){
            fwrite(contenue[i],taille_contenue,1,f);
        }
        if(type_section==SHT_SYMTAB){
            fwrite(symbols_fusion,taille_contenue,1,f);
        }
        if(type_section==SHT_STRTAB){
            if(i!=indice_shstrtab){
                fwrite(strtab,taille_contenue,1,f);
            }
            else
                fwrite(shstrtab,taille_contenue,1,f);
        }
        if(type_section == SHT_REL) {
            // Récupération de la table correspondante
            Elf32_Rel *entries = reloc_fusion[nb_table_rel].entries;
            int count = reloc_fusion[nb_table_rel].count;
            
            // On vérifie que la taille correspond pour éviter des décalages
            int taille_calculee = count * sizeof(Elf32_Rel);
            if (taille_calculee != taille_contenue) {
                 printf("ATTENTION: Incohérence taille REL (Header: %d vs Réel: %d)\n", taille_contenue, taille_calculee);
            }

            for (int k = 0; k < count; k++) {
                Elf32_Rel rel_temp;
                
                // 1. On inverse les champs pour le format de fichier cible
                rel_temp.r_offset = reverse_4(entries[k].r_offset);
                rel_temp.r_info   = reverse_4(entries[k].r_info);
                
                // 2. On écrit la structure inversée
                fwrite(&rel_temp, sizeof(Elf32_Rel), 1, f);
            }
            
            // Si jamais il y a du padding prévu dans la taille du header mais pas dans le count (rare)
            if (taille_calculee < taille_contenue) {
                for (int p = 0; p < (taille_contenue - taille_calculee); p++) fputc(0, f);
            }

            nb_table_rel++;
        }
        offset_actuel+=taille_contenue;
    }
    int offset_debut_section_header=header_fusion->e_shoff;
    if(offset_actuel<offset_debut_section_header){
            for(int i = 0;i<offset_debut_section_header-offset_actuel;i++){
                fputc(0,f);
            }
    }
    fwrite(section_header_fusion,sizeof(Elf32_Shdr),nb_section,f);
    fclose(f);
}
