#include "read_elf_get.h"
#include "util.h"
#include <string.h>
#include <stdlib.h>

// Modifie header par effet de bord
int lire_entete(FILE *f , Elf32_Ehdr *header){
     // lecture 
    int res=fread(header,sizeof(Elf32_Ehdr),1,f);
    if (res == 1)
    {
        // On reverse le contenu de header pour minimiser les appels aux fonctions reverse après.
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
        return 0;
    } else {
        printf("Erreur lors de l'éxecution de la fonction 'lire_entete'\n");
        return 1;
    }
    
}
// Recupere nb_sections header  section en commençant a l'indice numero par effet de bord
int recuperer_section_header(FILE*f,const Elf32_Ehdr *header,Elf32_Shdr **section_header,int numero, int nb_sections){
    if(numero>=header->e_shnum){
        fprintf(stderr,"Le numero de section n'existe pas\n");
        return 1 ;
    }
    //Place le curseur au niveau du header de la section qu'on souhaite lire
    // avec offset_section+index*size_section puis lecture
    int error=0;
    Elf32_Shdr *temp = malloc(sizeof(Elf32_Shdr)*nb_sections) ; 
    if(temp == NULL){
        printf("Erreur de l'allocation du header \n") ; 
        return 1 ; 
    }
    
    fseek(f,header->e_shoff+numero*header->e_shentsize,SEEK_SET); //On met notre curseur au niveau de la premiere section
    error=fread(temp,sizeof(*temp),nb_sections,f);
    if(error != nb_sections){
        fprintf(stderr,"%d",error);
        fprintf(stderr,"Erreur pendant la lecture du header de la section\n");
        free(temp) ; 
        return 1;
    }
    *section_header = temp ; 
    return 0 ; 
}

// Recupere nb_sections header  section en commençant a l'indice numero par effet de bord
int recuperer_section_header(FILE*f,const Elf32_Ehdr *header,Elf32_Shdr **section_header,int numero, int nb_sections){
    if(numero>=header->e_shnum){
        fprintf(stderr,"Le numero de section n'existe pas\n");
        return 1 ;
    }
    //Place le curseur au niveau du header de la section qu'on souhaite lire
    // avec offset_section+index*size_section puis lecture
    int error=0;
    Elf32_Shdr *temp = malloc(sizeof(Elf32_Shdr)*nb_sections) ; 
    if(temp == NULL){
        printf("Erreur de l'allocation du header \n") ; 
        return 1 ; 
    }
    
    fseek(f,header->e_shoff+numero*header->e_shentsize,SEEK_SET); //On met notre curseur au niveau de la premiere section
    error=fread(temp,sizeof(*temp),nb_sections,f);
    if(error != nb_sections){
        fprintf(stderr,"%d",error);
        fprintf(stderr,"Erreur pendant la lecture du header de la section\n");
        free(temp) ; 
        return 1;
    }
    *section_header = temp ; 
    return 0 ; 
}

// Fonction permettant de recuperer le numero d'une section connaissant sont nom
int trouver_numero_section(FILE*f,char*nom_section,Elf32_Ehdr *header,char* shstrtab){
    int numero_section=0;
    char *current;
    Elf32_Shdr *section_header;
    while (numero_section<header->e_shnum)
    {
       recuperer_section_header(f,header,&section_header,numero_section,1);
       current=shstrtab+reverse_4(section_header->sh_name);
        if(strcmp(current,nom_section)==0){
            return numero_section;
        }
       numero_section++;
    }
    printf("readelf: Warning: Section '%s' was not dumped because it does not exist\n",nom_section);
    return -1;
}

//renvoie dans une chaine de caractere le contenue d'une section a l'aide d'un section header
//Attention cette fonction prend l'adresse d'un pointeur en parametre ceci et modifier la valeur du pointeur
//par effet de bord Cela permet de differencier
//Le cas ou contenu section est NULL a cause d'une erreur ou si le contenu est juste vide
//La fonction renvoie 0 si aucune erreur et 1 sinon
int lire_contenu_section_header(FILE*f,char **contenu_section,const Elf32_Shdr *section_header){
    int error;
    //Le pointeur est intialisé a NULL
    *contenu_section=NULL;
    uint32_t taille_section = reverse_4(section_header->sh_size);
    uint32_t type_section = reverse_4(section_header->sh_type);
    //Si la taille est 0 ou une nobits(sans contenue) alors on laisse le pointeur a NULL et pas d'erreur
    if(taille_section==0 ||type_section==SHT_NOBITS){
        return 0;
    }
    char*tmp=malloc(sizeof(char)*(taille_section+1));
    if(tmp==NULL){ //Erreur d'alloc renvoie 1
        fprintf(stderr,"Erreur d'allocation mémoire pendant la création de la chaine du contenue");
        return 1;
    }
    //On place le curseur au niveau de la section et on lit le bon nombre de bits
    uint32_t section_offset=reverse_4(section_header->sh_offset) ;
    fseek(f,section_offset,SEEK_SET);
    error=fread(tmp,sizeof(char),taille_section,f) ;
    if(error != taille_section){
        fprintf(stderr,"Erreur pendant la lecture du contenue de la section\n");
        free(tmp);
        return 1;
    }
    tmp[taille_section]='\0';
    *contenu_section=tmp;
    return 0;
}

//Renvoie le contenue d'une section en prenant en parametre le numero de la section et l'adresse
//D'un pointeur correspond au résultat completer par effet de bord
//Renvoie 1 si erreur 0 sinon
int lire_contenu_section_numero(FILE *f,char **contenu_section,Elf32_Ehdr *header,int numero){
    Elf32_Shdr *section_header;
    int erreur=recuperer_section_header(f,header,&section_header,numero,1);
    if(erreur){return 1;}
    return lire_contenu_section_header(f,contenu_section,section_header);
}

//fonction qui retourne tab_sym un pointeur qui pointe vers un tableau de symboles (aka table de symboles) et 
//remplit la variable pointee par nb_symboles avec le nombre nbr de symboles calcule
Elf32_Sym* lecture_symboles(FILE *f, Elf32_Ehdr *header, char *shstrtab, int *nb_symboles) {
    
    //on cherche le num de la section de symtab avec la fct de floflo
    int num_symtab = trouver_numero_section(f, ".symtab", header, shstrtab);
    
    if (num_symtab == -1) {
        printf("Erreur: Section .symtab pas trouve\n");
        *nb_symboles = 0;
        return NULL;
    }

    //on cherche la header de la section symtab
    Elf32_Shdr *symtab_shdr;
    recuperer_section_header(f, header, &symtab_shdr, num_symtab, 1); //j'ajoute des choses pour adapter le changement des parametres de la fonction de floflo

    //calcul du nombre de symboles
    int nb = reverse_4(symtab_shdr->sh_size) / sizeof(Elf32_Sym);
    *nb_symboles = nb;

    //lecture de tab_sym
    Elf32_Sym *tab_sym = malloc(nb * sizeof(Elf32_Sym));
    if (tab_sym == NULL) {
        return NULL; 
    }
    fseek(f, reverse_4(symtab_shdr->sh_offset), SEEK_SET);
    if (fread(tab_sym, sizeof(Elf32_Sym), nb, f) != nb) {
        free(tab_sym);
        return NULL; 
    }

    return tab_sym;
}

int lire_bloc(FILE *f, long offset, void *buf, size_t size) {
    if (fseek(f, offset, SEEK_SET) != 0) return 1;
    if (fread(buf, 1, size, f) != size) return 1;
    return 0;
}

int lire_reloc(FILE *f, Elf32_Half e_shnum, Elf32_Shdr *sections, RelocSection *out_array, int *count){
    *count = 0; // nombre de sections de réimplantation remplies
    for (int i = 0; i < e_shnum; i++) {
        Elf32_Shdr *sec = &sections[i];
        if (reverse_4(sec->sh_type) == SHT_REL) {
            RelocSection *rs = &out_array[*count];
            rs->shdr_idx = i;

            // Nombre d’entrées
            Elf32_Word sh_size = reverse_4(sec->sh_size);
            int size_of_entry = sizeof(Elf32_Rel);
            int rs_count = sh_size / size_of_entry;
            rs->count = rs_count;
            // Charger les entrées
            rs->entries = malloc(sh_size);
            if (!rs->entries) {
                fprintf(stderr, "Allocation de RelocSection échouée pour la section %d\n", i);
                return 1;
            }
            Elf32_Off sh_offset = reverse_4(sec->sh_offset);

            Elf32_Addr addr; Elf32_Word info; int e;
            for(int j=0; j<rs_count; j++){ // pour chaque entree dans la section courrante
                e = 0;
                e += lire_bloc(f, sh_offset + j*size_of_entry, &addr, 4);
                e += lire_bloc(f, sh_offset + j*size_of_entry + 4, &info, 4);
                if (e != 0) {
                    fprintf(stderr, "Lecture échouée pour la section %d\n", i);
                    free(rs->entries);
                    rs->entries = NULL;
                    return 1;
                }
                rs->entries[j].r_offset = reverse_4(addr);
                rs->entries[j].r_info   = reverse_4(info);
            }
            (*count)+=1;
        }
    }
    return 0; 
}