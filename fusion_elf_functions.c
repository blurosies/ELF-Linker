#include "fusion_elf_functions.h"
#include "read_elf_get.h"
#include <string.h>
#include "util.h"
#include <stdlib.h>

int fusioner_section_headers();

int fusioner_symbols();

int reloc_update_and_write(RelocSection * dest, RelocSection * src, int idx_start,
                          SectionMap * secMap, SymbolMap symMap, Elf32_Sym * old_symtab, char * section_contenu) {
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
            Elf32_Addr section_offset = secMap[src->shdr_idx].new_offset;
            // Mise à jour de r_offset
            dest->entries[i+idx_start].r_offset = src->entries[i].r_offset + section_offset;

            // Mise à jour de r_info (index du symbole)
            int old_sym_idx = ELF32_R_SYM(src->entries[i].r_info);
            int type = ELF32_R_TYPE(src->entries[i].r_info);
            dest->entries[i+idx_start].r_info = ELF32_R_INFO(symMap[old_sym_idx], type);

            // Correction de l'addend (que pour les symboles de type SECTION)
            if (ELF32_ST_TYPE(old_symtab[old_sym_idx].st_info) == STT_SECTION) {
                Elf32_Addr offset_addend = secMap[old_symtab[old_sym_idx].st_shndx].new_offset;

                if (offset_addend > 0) {
                    // Accès direct aux 4 octets de l'instruction/donnée dans le buffer fusionné
                    uint32_t *instruction_ptr = (uint32_t *)(section_contenu + dest->entries[i+idx_start].r_offset);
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
                    FILE * f, Elf32_Sym * r1_symtab, Elf32_Sym * r2_symtab, char * section_content, Elf32_Shdr * section_hdr){    
    int c = 0;
    int r2_section_was_added[r2_length];
    for(int i=0; i<r2_length; i++){r2_section_was_added[i]=0; }

    // pour chaque section de r1
    for(int i=0; i<r1_length; i++){
        // chercher la meme section dans r2
        int r2_section_idx = trouver_index_dans_RelocSection_par_nom(r2, r2_length, section_hdr[r1[i].shdr_idx].sh_name, section_hdr);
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
        reloc_fusion[c].shdr_idx = r1_secMap[r1[i].shdr_idx].new_index;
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
            reloc_fusion[c].shdr_idx = r2_secMap[r2[i].shdr_idx].new_index;
            c++;
        }
    }
    *rf_length = c;
    return 0;
}