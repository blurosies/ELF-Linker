#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elf.h"
#include "read_elf_get.h"
#include "read_elf_print.h"
#include <unistd.h>
#include <getopt.h>

void manuel_utilisation(){
    printf("\n                               ==MANUEL D'UTILISATION:==\n\n");
    printf("        • Affichage de l’en-tête:                 ./read_elf -h NomFichier.o \n\n");
    printf("        • Affichage de la table des sections:     ./read_elf -S NomFichier.o \n\n");
    printf("        • Affichage du contenu d’une section:     ./read_elf -c NomSection NomFichier.o\n");
    printf("                                                  ./read_elf -n NumSection NomFichier.o\n\n");
    printf("        • Affichage de la table des symboles:     ./read_elf -s NomFichier.o \n\n");
    printf("        • Affichage des tables de réimplantation: ./read_elf -r NomFichier.o \n\n");
}

int main(int argc, char *argv[]) {
    int opt;
    char *section_name = NULL;
    int section_num = -1;
    
    // flagslire_contenu_section_header(FILE*f,char **contenu_section,const Elf32_Shdr *section_header)
    int do_header = 0, do_sections = 0, do_symbols = 0, do_reloc = 0;
    int do_content_name = 0, do_content_num = 0;

    while ((opt = getopt(argc, argv, "hSsrc:n:")) != -1) {
        switch (opt) {
            case 'h': do_header = 1; break;
            case 'S': do_sections = 1; break;
            case 's': do_symbols = 1; break;
            case 'r': do_reloc = 1; break;
            case 'c': 
                do_content_name = 1; 
                section_name = optarg; 
                break;
            case 'n': 
                do_content_num = 1; 
                section_num = atoi(optarg); 
                break;
            default:
                manuel_utilisation();
                return 1;
        }
    }

    // gestion d'erreur
    if (optind >= argc) {
        fprintf(stderr, "Erreur: Fichier ELF manquant.\n");
        manuel_utilisation();
        return 1;
    }
    // récupération du fichier
    FILE *f = fopen(argv[optind], "rb");
    if (f == NULL) {
        perror("Erreur lors de la lecture du fichier");
        return 1;
    }
    // lecture du header
    Elf32_Ehdr header;
    if (lire_entete(f, &header) != 0) {
        fclose(f);
        return 1;
    }
    // recupère la section avec tous les noms des sections.
    char *shstrtab = NULL;
    if (lire_contenu_section_numero(f, &shstrtab, &header, header.e_shstrndx) != 0) {
        fclose(f);
        return 1;
    }
    //----------------------------------
    // Etape 1 : Affichage de l’en-tête
    //----------------------------------
    if (do_header) {
        afficher_entete(&header);
    }

    //----------------------------------------------
    // Etape 2 : Affichage de la table des sections
    //----------------------------------------------
    if (do_sections) {
        Elf32_Shdr *sections; 
        if (recuperer_section_header(f, &header, &sections, 0, header.e_shnum) == 0) {
            affiche_table_section(&header, sections, shstrtab);
            free(sections);
        }
    }
    
    //----------------------------------------------
    // Etape 3 : Affichage du contenu d’une section
    //----------------------------------------------
    if (do_content_name || do_content_num) {
        int target = section_num;
        if (do_content_name) {
            target = trouver_numero_section(f, section_name, &header, shstrtab);
        }

        if (target >= 0 && target < header.e_shnum) {
            Elf32_Shdr *sec_hdr;
            if (recuperer_section_header(f, &header, &sec_hdr, target, 1) == 0) {
                char *data;
                if (lire_contenu_section_header(f, &data, sec_hdr) == 0) {
                    afficherSection(data, sec_hdr, shstrtab);
                    free(data);
                }
                free(sec_hdr);
            }
        } else {
            fprintf(stderr, "Section invalide.\n");
        }
    }

    // On récupère les sections symtab et strtab pour les etapes 4 et 5
    if (do_symbols || do_reloc) {
        Elf32_Sym *symtab = NULL;
        char *strtab_data = NULL;
        int nb_sym = 0;

        symtab = lecture_symboles(f, &header, shstrtab, &nb_sym);
        int num_strtab = trouver_numero_section(f, ".strtab", &header, shstrtab);
        
        if (num_strtab != -1 && symtab != NULL) {
            lire_contenu_section_numero(f, &strtab_data, &header, num_strtab);
            Elf32_Shdr *sections_headers; 
            if (recuperer_section_header(f, &header, &sections_headers, 0, header.e_shnum) == 0) {
                //----------------------------------------------
                // Etape 4 : Affichage de la table des symboles
                //----------------------------------------------
                if (do_symbols) {
                        afficher_table_symboles(&header, symtab, nb_sym, strtab_data, shstrtab, sections_headers);
                }

                //--------------------------------------------------
                // Etape 5 : Affichage des tables de réimplantation
                //--------------------------------------------------
                if (do_reloc) {
                    
                        RelocSection rs[header.e_shnum];
                        int n_section_reloc;
                        if (lire_reloc(f, header.e_shnum, sections_headers, rs, &n_section_reloc) == 0) {
                            afficher_toutes_relocations(rs, n_section_reloc, symtab, nb_sym, strtab_data, shstrtab, sections_headers, &header);
                        }
                        free(sections_headers);
                    }
                }
            free(strtab_data);
            free(symtab);
        }
    }

    free(shstrtab);
    fclose(f);
    return 0;
}