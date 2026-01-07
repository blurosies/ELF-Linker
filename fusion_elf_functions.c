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

                (*section_content)[nb_sections_header] = NULL;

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
                    reverse_4(taille_string_table_s1) + sections2[i].sh_name;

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


int fusioner_symbols(FILE *f1, Elf32_Ehdr *h1, Elf32_Shdr *sh1, char *shstrtab1, 
                    FILE *f2, Elf32_Ehdr *h2, Elf32_Shdr *sh2, char *shstrtab2, 
                    SectionMap *map_f1, SectionMap *map_f2, 
                    Elf32_Sym **sym_out, char **str_out,
                    Elf32_Sym * sym1, Elf32_Sym * sym2, char * str1, char * str2, 
                    int nb_sym1, int nb_sym2, SymbolMap symMap1, SymbolMap symMap2) {

    // on alloue la memoire pour la nouvelle table de symbole
    int total_sym = nb_sym1 + nb_sym2;
    *sym_out = malloc(total_sym * sizeof(Elf32_Sym));
    
    // on alloue la memoire pour la nouvelle strtab (str_out)
    int size_str = 0;
    int cap_str = 1024; // taille petite choisi (elle sera agrandie a fur et a mesure si besoin)
    *str_out = malloc(cap_str);
    
    // on ajoute un sym vide dans str_out afin de suivre le format ELF (case 0 de str_out : "/0")
    ajouter_chaine(str_out, &size_str, &cap_str, ""); 

    // pour eviter d'ecraser les symboles du fixhier 1
    int index_out = 0;

    // parcours fichier 1 :
    //on parcours chaque symbole du fichier 1 et pour chaque symbole :
    // 1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab, 
    // 3: appel fonction corriger_symbole
    for (int i = 0; i < nb_sym1; i++) {
        uint16_t shndx = reverse_2(sym1[i].st_shndx);
        // on check si la valeur de l'indice est -1 (un symbol elimine par la partie precedente)
        if (shndx > 0 && shndx < SHN_LORESERVE && map_f1[shndx].new_indice == -1) {
            symMap1[i] = -1; 
            continue;
        }

        char *nom_actuel = str1 + reverse_4(sym1[i].st_name); // 1
        int new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel); // 2
        corriger_symbole(&(*sym_out)[index_out], &sym1[i], map_f1, new_name_off); // 3
        
        symMap1[i] = index_out; // On garde l'index pour les relocalisations
        index_out++;
    }

    //parcours fichier 2 :
    //on parcours chaque symbole du fichier 2 et pour chaque symbole :
    //1: on cherche l'ancien nom, 2: on ajoute le nom a la nouvelle strtab en recuperant l'adresse (appel fonction de john), 3: appel fonction corriger_symbole qui copie le 
    //symbole en considerant les nouvelles sections et offset
    for (int i = 1; i < nb_sym2; i++) {
        uint16_t shndx = reverse_2(sym2[i].st_shndx);
        
        // meme resonnement que pour le fiohier 1 (par rapport au -1)
        if (shndx > 0 && shndx < SHN_LORESERVE && map_f2[shndx].new_indice == -1) {
            symMap2[i] = -1;
            continue; 
        }

        char *nom_actuel = str2 + reverse_4(sym2[i].st_name);

        //on gere ici les doublons (sections)
        //si c'est un symbole de type section (STT_SECTION)
        if (ELF32_ST_TYPE(sym2[i].st_info) == STT_SECTION) {
            int new_idx_f2 = map_f2[shndx].new_indice;
            int deja_present_dans_f1 = 0;
            int k = 0;
            //on parcourt la map du fichier 1 pour voir si une section de f1 pointe déjà vers cet index final
            for ( k = 0; k < h1->e_shnum; k++) {
                 //si une section de F1 (non supprimee) a le meme index que notre section de f2:
                if (map_f1[k].new_indice == new_idx_f2 && map_f1[k].new_indice != -1) {
                    deja_present_dans_f1 = 1;
                    break;
                }
            }

            if (deja_present_dans_f1) {
                symMap2[i] = k;
                continue; 
            }
        }

        int symbole_traite = 0; 

        //on gere ici la presence de deux symboles avec un d'index defini (d'un fichier) et l'autre d'un 
        //index non defini (de l'autre fichier) : resolution
        //on ne fait la resolution que pour les symboles GLOBAUX
        if (ELF32_ST_BIND(sym2[i].st_info) == STB_GLOBAL) {
            //on cherche si ce symbole existe dans la table fusionnee (venant de F1)
            for (int k = 0; k < index_out; k++) {
                char *nom_existant = (*str_out) + reverse_4((*sym_out)[k].st_name);

                if (strcmp(nom_actuel, nom_existant) == 0 && 
                    ELF32_ST_BIND((*sym_out)[k].st_info) == STB_GLOBAL) {
                    
                    int est_und_existant = (reverse_2((*sym_out)[k].st_shndx) == SHN_UNDEF);
                    int est_und_nouveau  = (shndx == SHN_UNDEF);
                    
                    //cas ou ancien UND et le nouv DEF
                    if (est_und_existant && !est_und_nouveau) {
                        // on remplace le UND de f1 avec la def de f2
                        int existing_name_off = reverse_4((*sym_out)[k].st_name);
                        corriger_symbole(&(*sym_out)[k], &sym2[i], map_f2, existing_name_off);
                    }
                    //cas ou l'ancien DEF et nou UND
                    symMap2[i] = k; 
                    symbole_traite = 1; 
                    break; 
                }
            }
        }

        if (symbole_traite) {
            continue;
        }

        // Si on arrive ici, c'est un nouveau symbole unique
        int new_name_off = ajouter_chaine(str_out, &size_str, &cap_str, nom_actuel); // 2
        corriger_symbole(&(*sym_out)[index_out], &sym2[i], map_f2, new_name_off); // 3
        
        symMap2[i] = index_out; // On enregistre le nouvel index
        index_out++;
    }

    return index_out;
}


//fonction pour debug : afficher symtab en utilisantla table de symbole
void afficher_table_symboles_memoire(Elf32_Ehdr *header, Elf32_Sym *symtab, int nb_symboles, char *strtab, char *shstrtab, Elf32_Shdr *sections) {
    
    printf("Symbol table '.symtab' contains %d entries:\n", nb_symboles);
    printf("   Num:    Value  Size Type    Bind   Vis      Ndx Name\n");

    for (int i = 0; i < nb_symboles; i++) {
        Elf32_Sym sym = symtab[i];
        
        char *nom_final = "";
        unsigned char type = ELF32_ST_TYPE(sym.st_info);

        if (type == STT_SECTION) {
            uint16_t ndx = reverse_2(sym.st_shndx);
            if (ndx < header->e_shnum) {
  
                nom_final = shstrtab + reverse_4(sections[ndx].sh_name);
            }
        } else {
            uint32_t name_offset = reverse_4(sym.st_name);
            if (name_offset == 0)
                nom_final = "";
            else 
                nom_final = strtab + name_offset;
        }
    
        
        uint16_t shndx = reverse_2(sym.st_shndx);
        char ndx_str[10];
        if (shndx == SHN_UNDEF) strcpy(ndx_str, "UND");
        else if (shndx == SHN_ABS) strcpy(ndx_str, "ABS");
        else if (shndx == SHN_COMMON) strcpy(ndx_str, "COM");
        else sprintf(ndx_str, "%3d", shndx);

        printf("  %4d: %08x %5d %-7s %-6s %-8s %3s %s\n",
               i,
               reverse_4(sym.st_value),
               reverse_4(sym.st_size),
               f_type(sym.st_info),
               f_bind(sym.st_info),
               f_vis(sym.st_other),
               ndx_str,
               nom_final);
    }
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