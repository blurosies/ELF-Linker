#include <stdio.h>
#include <stdlib.h>
#include "elf.h"
#include "util.h"

//Recupere le header de la section numero par effet de bord
int recuperer_section_header(FILE*f,Elf32_Ehdr *header,Elf32_Shdr *section_header,int numero){
    //Place le curseur au niveau du header de la section qu'on souhaite lire
    // avec offset_section+index*size_section puis lecture
    int error=0;
    uint32_t section_header_offset = reverse_4(header->e_shoff);
    uint16_t section_header_size=reverse_2(header->e_shentsize);
    fseek(f,section_header_offset+numero*section_header_size,SEEK_SET); //On met notre curseur au niveau de la premiere section
    error=fread(section_header,sizeof(*section_header),1,f);
    if(error != 1){
        fprintf(stderr,"%d",error);
        fprintf(stderr,"Erreur pendant la lecture du header de la section\n");
        return 1;
    }
    return 0 ; 
}
//Recupere le header de la section contenant la string table
//Recupere le tableau qui contient la string table des differents noms des sections
//Pensez a FREE !!!
char *section_string_table(FILE*f, Elf32_Ehdr *header){
    Elf32_Shdr section_header_string_table ;
    int error=0;
    uint16_t string_table_indice=reverse_2(header->e_shstrndx);//Indice de la string table
    //La section header de la string table est en offset+string_table_indice*taille d'une section
    error=recuperer_section_header(f,header,&section_header_string_table,string_table_indice);
    if(error){
        fprintf(stderr,"Erreur dans la lecture du header de la string table");
        return NULL ;
    }
    //On lit le string table qu'on stocke dans une chaine de caractere
    uint32_t taille_section=reverse_4(section_header_string_table.sh_size);
    char *res=malloc(sizeof(char)*taille_section);
    uint32_t offset_string_table=reverse_4(section_header_string_table.sh_offset);
    fseek(f,offset_string_table,SEEK_SET);
    error=fread(res,sizeof(char),taille_section,f);
    if(error!=taille_section){
        fprintf(stderr,"Erreur dans la lecture de la section string table");
    }
    return res;
}

//Affiche le nom de la section selectionner
void affiche_nom(FILE*f,Elf32_Shdr *section_header,Elf32_Ehdr *header){
    //On recupere la string table
    char*string_table=section_string_table(f,header);
    //On recupere l'indice du nom de la section choisi
    uint32_t indice =reverse_4(section_header->sh_name);
    printf("'%s'",string_table+indice);
    free(string_table);
}
//Affiche dans la sortie standard le contenue de la section
//La premiere colonne est l'offset dans la section
//Les 4 couples de 8 valeurs suivant sont les 16 elements afficher avec 2 nombre en hexadecimal
// Puis on a l'ecriture en imprimable si possible
//Si les symbole sont non imprimable ont les remplace par un .
void afficherSection(char*section_contenue,int taille){
    char current;
    uint32_t offset_current=0;
    for(int i = 0;i<taille;i++){
        //On affiche d'abord les valeurs en hexadecimale
        if(i%16==0){
            printf("\n");
            printf("   %08x",offset_current);
            offset_current+=16;
            for(int j=0;j<16;j++){
                if(j%4==0){
                    printf(" ");
                }
                if( i+j<taille)//Gestion de l'alignement des colonnes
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
//Fonction permettant de recuperer le numero d'une section connaissant sont nom
int trouver_numero_section(FILE*f,char*nom_section,Elf32_Ehdr *header){
    int numero_section=0;
    int indice_nom=0;
    int indice_debut_table;
    // int error=0;
    int trouve = 0 ; // Boolean indiquant si on a trouve la valeur ou pas
    char *contenu_section_string_table=section_string_table(f,header);
    if(contenu_section_string_table==NULL){
        return -1;
    }
    char current;
    Elf32_Shdr section_header;
    while (numero_section<reverse_2(header->e_shnum) && !trouve)
    {
        recuperer_section_header(f,header,&section_header,numero_section);
       trouve=1;
       indice_debut_table=reverse_4(section_header.sh_name);
       current=contenu_section_string_table[indice_debut_table];
       indice_nom=0;
       while (current!='\0'&& trouve)
       {
            if(current != nom_section[indice_nom]){
                trouve=0;
            } 
            indice_nom++;
            current=contenu_section_string_table[indice_debut_table+indice_nom];
       }
       if((current == '\0') && (nom_section[indice_nom]=='\0') && trouve){
                free(contenu_section_string_table);
                return numero_section;
            }
        else{
            trouve=0;
        } 
        numero_section++;
    }
    free(contenu_section_string_table);
    return -1;
}

//Renvoie le contenu de la section de numero passé en parametre dans une chaine de caractere
//Renvoie NULL si on trouve pas la section
//Affiche la section si afficher est a 1
char * lire_section(FILE*f,Elf32_Ehdr *header,int numero,int afficher){
    int error;
    if(numero>reverse_2(header->e_shnum)){
        fprintf(stderr,"Le numero de section n'existe pas");
        return NULL ;
    }
    Elf32_Shdr section_header;
    error=recuperer_section_header(f,header,&section_header,numero);
    if(error){
        return NULL;
    }
    //On stocke le contenu de la partie section
    uint32_t taille_section = reverse_4(section_header.sh_size);
    if(taille_section==0){
        if(afficher){
            printf("Section ");
            affiche_nom(f,&section_header,header);
            printf(" has no data to dump\n");
            return 0 ;
        }
    }
    char *section_contenue=malloc(sizeof(char)*(taille_section+1));
    //On place le curseur au niveau de la section et on lit le bon nombre de bits
    uint32_t section_offset=reverse_4(section_header.sh_offset) ;
    fseek(f,section_offset,SEEK_SET);
    error=fread(section_contenue,sizeof(char),taille_section,f) ;
    if(error != taille_section){
        fprintf(stderr,"Erreur pendant la lecture de la section");
        return NULL;
    }
    //SI le parametre afficher est a 1 on affiche la section
    if(afficher){
        printf("\nHex dump of section'");
        affiche_nom(f,&section_header,header);
        printf(":\n");
        printf(" NOTE: This section has relocations against it, but these have NOT been applied to this dump.");
        afficherSection(section_contenue,taille_section);
    }
    return section_contenue;
}
//-c pour chercher un numero
//-n pour cherche avec un nom

int main (int argc,char **argv ){
    if (argc!=4){
        printf("Mauvaise utilisation");
        return 1;
    }
    FILE*f=fopen(argv[3],"rb");
    int error;
    if(f==NULL){
        fprintf(stderr,"Impossible d'ouvrir le fichier !");
        return 1 ;
    }
    Elf32_Ehdr header ;
    error=fread(&header,sizeof(header),1,f);
        if(error != 1){
        fprintf(stderr,"Erreur pendant la lecture du header");
    }
    if(argv[1][0]=='-' && argv[1][1]=='c'){
        lire_section(f,&header,atoi(argv[2]),1);   
    }
    else if(argv[1][0]=='-' && argv[1][1]=='n'){
        int numero=trouver_numero_section(f,argv[2],&header);
        if(numero==-1){
            printf("Warning: Section '%s' was not dumped because it does not exist\n",argv[2]);
            return 1;
        }
        lire_section(f,&header,numero,1);
    }
    else{
        printf("Mauvaise utilisation");
        return 1;
    }
}


