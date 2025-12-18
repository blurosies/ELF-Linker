#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "elf.h"
#include "util.h"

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

// Affiche l'entete prise en paramètre
void afficher_entete(Elf32_Ehdr *header){
    /* affichage du header (à partir de
    la page 1-4 dans la doc)*/
    printf("ELF Header:\n  Magic:   ");
    for (int i = 0; i < 16; i++)
    {
        // identifiant, 16 indices (page 1-6)
        printf("%02x ",header->e_ident[i]);
    }
    printf("\n");
    // EI_CLASS (page 1-7)
    printf("%-37s", "  Class:");
    switch (header->e_ident[EI_CLASS])
    {
    case ELFCLASSNONE:
        printf("Invalid Class\n");
        break;
    case ELFCLASS32:
        printf("ELF32\n");
        break;
    case ELFCLASS64:
        printf("ELF64\n");
        break;
    default:
        printf("\n");
        break;
    }

    // EI_DATA (page 1-7)
    printf("%-37s", "  Data:");
    switch (header->e_ident[EI_DATA])
    {
    case ELFDATANONE:
        printf("Invalid Data Coding\n");
        break;
    case ELFDATA2LSB:
        printf("2's complement, little endian\n");
        break;
    case ELFDATA2MSB:
        printf("2's complement, big endian\n");
        break;
    default:
        printf("\n");
        break;
    }
    
    // EI_VERSION (page 1-7)
    printf("%-36s %d ", "  Version:" , header->e_ident[EI_VERSION]);
    switch (header->e_ident[EI_VERSION])
    {
    case EV_CURRENT:
        printf("(current)\n");
        break;
    case EV_NONE:
        printf("(invalid)\n");
    default:
        printf("\n");
        break;
    }

    printf("%-37s", "  OS/ABI:");
    // OS/ABI (en utilisant la definition de elf.h)
    /*il y a 15+ OS/ABI definis dans elf.h , mais on ne mets que ceux concernés 
    dans le projet.*/
    switch (header->e_ident[EI_OSABI])
    {
    case ELFOSABI_NONE:
        printf("UNIX - System V\n");
        break;
    case ELFOSABI_GNU:
        printf("UNIX - GNU\n");
        break;
    case ELFOSABI_ARM_AEABI:
        printf("UNIX - ARM EABI\n");
        break;
    case ELFOSABI_ARM:
        printf("UNIX - ARM\n");
        break;
    default:
        printf("Autre\n");
        break;
    }
    // ABI Version 
    printf("%-36s %d\n", "  ABI Version:" , header->e_ident[EI_ABIVERSION]);

    printf("%-37s", "  Type:");
    // Type (d'après la definition de elf.h)
    switch (header->e_type)
    {
    case ET_NONE:
        printf("NONE (No file type)\n");
        break;
    case ET_REL:
        printf("REL (Relocatable file)\n");
        break;
    case ET_EXEC:
        printf("EXEC (Executable file)\n");
        break;
    case ET_DYN:
        printf("DYN (Shared object file)\n");
        break;
    case ET_CORE:
        printf("CORE (Core file)\n");
        break;
    default:
    printf("\n");
        break;
    }

    // Machine
    printf("%-37s", "  Machine:");
    switch (header->e_machine)
    {
    case EM_NONE:
        printf("No Machine\n");
        break;
    case EM_ARM:
        printf("ARM\n");
        break;
    case EM_AARCH64:
        printf ("ARM AARCH64\n");
        break;
    default:
        printf("Autre\n");
        break;
    }

    // Version 
    printf("%-37s", "  Version:");
    switch (header->e_version)
    {
    case EV_NONE:
        printf("0x0 (Invalid ELF Version)\n");
        break;
    case EV_CURRENT:
        printf("0x%x\n", EV_CURRENT);
        break;
    default:
        printf("\n");
        break;
    }
    // Entry point adress
    printf("%-36s 0x%x\n", "  Entry point address: ", header->e_entry);

    // Start of program headers
    printf("%-36s %d", "  Start of program headers:", header->e_phoff);
    printf(" (bytes into file)\n");

    // Start of section headers
    printf("%-36s %d", "  Start of section headers:", header->e_shoff);
    printf(" (bytes into file)\n");

    // Flags
    printf("%-36s 0x%x", "  Flags:", header->e_flags);
    if (header->e_flags == 0x5000000) { 
        printf(", Version5 EABI\n");
    } else {
        printf("\n");
    } 

    // Size of this header:
    printf("%-36s %d", "  Size of this headers:", header->e_ehsize);
    printf(" (bytes)\n");

    // Size of program headers
    printf("%-36s %d", "  Size of program headers:", header->e_phentsize);
    printf(" (bytes)\n");

    // Number of program headers
    printf("%-36s %d\n", "  Number of program headers:", header->e_phnum);

    // Size of section headers
    printf("%-36s %d", "  Size of section headers:", header->e_shentsize);
    printf(" (bytes)\n");

    // Number of section headers
    printf("%-36s %d\n", "  Number of section headers:", header->e_shnum);

    // Section header string table index
    printf("%-36s %d\n", "  Section header string table index:", header->e_shstrndx);
}

// Recupere le header de la section numero par effet de bord
int recuperer_section_header(FILE*f,const Elf32_Ehdr *header,Elf32_Shdr *section_header,int numero){
    if(numero>=header->e_shnum){
        fprintf(stderr,"Le numero de section n'existe pas\n");
        return 1 ;
    }
    //Place le curseur au niveau du header de la section qu'on souhaite lire
    // avec offset_section+index*size_section puis lecture
    int error=0;
    fseek(f,header->e_shoff+numero*header->e_shentsize,SEEK_SET); //On met notre curseur au niveau de la premiere section
    error=fread(section_header,sizeof(*section_header),1,f);
    if(error != 1){
        fprintf(stderr,"%d",error);
        fprintf(stderr,"Erreur pendant la lecture du header de la section\n");
        section_header = NULL;
        return 1;
    }
    return 0 ; 
}

// Affiche le nom de la section en prenant en parametre le header de la section
void affiche_nom(const Elf32_Shdr *section_header,char* shstrtab){
    //On recupere l'indice du nom de la section choisi
    uint32_t indice =reverse_4(section_header->sh_name);
    printf("'%s'",shstrtab+indice);
}

// Affiche dans la sortie standard le contenue de la section
// La premiere colonne est l'offset dans la section
// Les 4 couples de 8 valeurs suivant sont les 16 elements afficher avec 2 nombre en hexadecimal
// Puis on a l'ecriture en imprimable si possible
// Si les symbole sont non imprimable ont les remplace par un .
void afficherSection(char*section_contenue,const Elf32_Shdr *section_header,char* shstrtab){
    uint32_t taille_section = reverse_4(section_header->sh_size);
    uint32_t type_section = reverse_4(section_header->sh_type);
    //SI le contenue est vide deux cas soit c'est vide car section sans contenu ou section de type special
    //Soit erreur d'alloc ou lecture du contenue
    if(section_contenue==NULL && (taille_section==0 || type_section==SHT_NOBITS)){
            printf("Section ");
            affiche_nom(section_header,shstrtab);
            printf(" has no data to dump\n");
            return;
    }
    printf("\nHex dump of section");
    affiche_nom(section_header,shstrtab);
    printf(":\n");
    printf(" NOTE: This section has relocations against it, but these have NOT been applied to this dump.\n");
    char current;
    uint32_t offset_current=0;
    for(int i = 0;i<taille_section;i++){
        //On affiche d'abord les valeurs en hexadecimale
        if(i%16==0){
            printf("\n");
            printf("   %08x",offset_current);
            offset_current+=16;
            for(int j=0;j<16;j++){
                if(j%4==0){
                    printf(" ");
                }
                if( i+j<taille_section)//Gestion de l'alignement des colonnes
                    printf("%02x",section_contenue[i+j] & 0xff);//Affiche au moins 2 chiffre et au pire 2 avec le masquage 0xff
                else
                    printf("  ");
            }
            printf(" ");
        }
        current=section_contenue[i];
        //Affichage avec des symboles
        if(current>=32 && current<=126){
            printf("%c",current);
        }
        else
            printf(".");
    }
        printf("\n\n");
}

// Fonction permettant de recuperer le numero d'une section connaissant sont nom
int trouver_numero_section(FILE*f,char*nom_section,Elf32_Ehdr *header,char* shstrtab){
    int numero_section=0;
    char *current;
    Elf32_Shdr section_header;
    while (numero_section<header->e_shnum)
    {
       recuperer_section_header(f,header,&section_header,numero_section);
       current=shstrtab+reverse_4(section_header.sh_name);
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
    Elf32_Shdr section_header;
    int erreur=recuperer_section_header(f,header,&section_header,numero);
    if(erreur){return 1;}
    return lire_contenu_section_header(f,contenu_section,&section_header);
}

void manuel_utilisation(){
    printf("\n                               ==MANUEL D'UTILISATION:==\n\n");
    printf("        • Affichage de l’en-tête:                 ./read_elf -h NomFichier.o \n\n");
    printf("        • Affichage de la table des sections:     ./read_elf -S NomFichier.o \n\n");
    printf("        • Affichage du contenu d’une section:     ./read_elf -c NomSection NomFichier.o\n");
    printf("                                                  ./read_elf -n NumSection NomFichier.o\n\n");
    printf("        • Affichage de la table des symboles:     ./read_elf -s NomFichier.o \n\n");
    printf("        • Affichage des tables de réimplantation: ./read_elf -r NomFichier.o \n\n");
}

//-----------------------------------------------------------------------
// Programme Principale 
//-----------------------------------------------------------------------

int main(int argc, char *argv[]){
    // gestion d'erreur
    if (argc!= 3 && argc != 4)
    {
        manuel_utilisation();
        return 0;
    }

    // récupération du fichier
    FILE *f;
    if (argc==3){
        f=fopen(argv[2],"rb");
    } else {
        f=fopen(argv[3],"rb");
    }
    // gestion d'erreur
    if (f==NULL)
    {
        printf("Erreur lors de la lecture du fichier.\nExecutez './read_elf' pour le manuel d'utilisation.\n");
        return 1;
    }

    Elf32_Ehdr header;
    // lecture du header
    int erreur=lire_entete(f, &header);
    if (erreur==1)
    {
        return erreur;
    }
    // header contient maintenant le header

    //----------------------------------
    // Etape 1 : Affichage de l’en-tête
    //----------------------------------

    if (strcmp(argv[1],"-h")==0)
    {
        afficher_entete(&header);
        return 0;
    }
    //-----------------------------------------------------

    // recupère la section avec tous les noms des sections.

    char *shstrtab = NULL;
    //paramètre afficher = 0 : n'affiche rien.
    erreur=lire_contenu_section_numero(f,&shstrtab,&header,header.e_shstrndx);
    if(erreur){return 1;}

    //----------------------------------------------
    // Etape 2 : Affichage de la table des sections
    //----------------------------------------------


    //----------------------------------------------
    // Etape 3 : Affichage du contenu d’une section
    //----------------------------------------------

    if (strcmp(argv[1],"-c")==0||strcmp(argv[1],"-n")==0)
    {
        int numero=-1;
        if (strcmp(argv[1],"-c")==0){
            numero=trouver_numero_section(f,argv[2],&header,shstrtab);
            if(numero==-1)
                return 1 ;
        }
        else
            numero=atoi(argv[2]);

        Elf32_Shdr section;
        erreur=recuperer_section_header(f,&header,&section,numero);
        if(erreur){return erreur;}
        char *contenue ;
        erreur=lire_contenu_section_header(f,&contenue,&section);
        if(erreur){return erreur;}
        afficherSection(contenue,&section,shstrtab);
        free(contenue);
        return 0;
    }
    //-----------------------------------------------

    // On récupère les sections symtab et strtab pour les etapes 4 et 5
    // int numsymtab=trouver_numero_section(f , ".symtab" , &header, shstrtab);
    // int numstrtab=trouver_numero_section(f , ".strtab" , &header, shstrtab);

    //----------------------------------------------
    // Etape 4 : Affichage de la table des symboles
    //----------------------------------------------
    

    //--------------------------------------------------
    // Etape 5 : Affichage des tables de réimplantation
    //--------------------------------------------------


    free(shstrtab);
    return 0;
}