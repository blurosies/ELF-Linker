#include "util.h"
#include "read_elf_get.h"
#include "read_elf_print.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>


int trouver_numero_symbole(Elf32_Sym *sym , char *name_section , char *names , Elf32_Shdr *header_sym, int nb_sym){

    int no_sym = 0 ; 
    for(int i=0 ; i<nb_sym ; i++){
        //printf("%d\n",reverse_4(sym[i].st_name)) ; 
        if(strcmp(names+reverse_4(sym[i].st_name),name_section)==0){
            return i ; 
        }
    }
    return -1 ; // si le symbole de nom nom_symbole n'existe pas dans la table des symboles ; 
}

/////////////////////////////// Fonction de comparaison des différentes sections ////////////////////////////////////

/* Comparaison des header de section de deux fichiers */
int comparer_section_header(Elf32_Shdr s1, Elf32_Shdr s2, char* name){
    int error = 0;
    if(s1.sh_type != s2.sh_type)      { printf("[%s] Erreur Type\n", name); error = 1; }
    if(s1.sh_flags != s2.sh_flags)    { printf("[%s] Erreur Flags\n", name); error = 1; }
    if(s1.sh_size != s2.sh_size)      { printf("[%s] Erreur Taille: %u vs %u\n", name, s1.sh_size, s2.sh_size); error = 1; }
    if(s1.sh_addralign != s2.sh_addralign) { printf("[%s] Erreur Align\n", name); error = 1; }

    if(!error) printf("[%s] Headers identiques\n", name);
    return error;
}

/* Comparaison des headers */
int comparer_headers(Elf32_Ehdr header1 , Elf32_Ehdr header2){

    if(header1.e_ehsize != header2.e_ehsize){
        printf("Erreur de taille \n") ; 
        return 1 ; 
    }
    if(header1.e_type!=header2.e_type){
        printf("Erreur de type \n") ; 
        return 1 ; 
    }
    if(header1.e_machine!=header2.e_machine){
        printf("Architecture différents \n") ; 
        return 1 ; 
    }
    if(header1.e_version!=header2.e_version){
        printf("Erreur de version \n") ; 
        return 1 ; 
    }
    if(header1.e_entry!=header2.e_entry){
        printf("Erreur d'adresse du point d'entrée e_entry \n") ; 
        return 1 ; 
    }
    if(header1.e_shnum!=header2.e_shnum){
        printf("Nombre de sections différents %d vs %d \n",header1.e_shnum , header2.e_shnum) ; 
        return 1 ;
    }

    else{printf("Headers compatibles \n");
        return 0 ; }
}

/* Comparaison du contenu des sections */
int comparer_contenu_section(Elf32_Shdr section1 , Elf32_Shdr section2 , FILE *f1 , FILE *f2 , char *name){

    int s = 1 ; 
    char *data1 = malloc(section1.sh_size) ; 
    char *data2 = malloc(section2.sh_size) ; // initialisation des char * du contenu 

    lire_contenu_section_header(f1,&data1,&section1) ;
    lire_contenu_section_header(f2,&data2,&section2) ; 

    for(int i=0 ; i<reverse_4(section1.sh_size) ; i++){
        if(data1[i]!=data2[i]){
            s = 0 ; 
        }
    }

    if(s==0){
        printf("Le contenu de la section %s diffère !\n",name) ; 
        return 1 ; 
    }

    printf("Le contenu de la section %s est identique.\n",name) ; 
    return 0 ; 
}

int comparer_symbole(Elf32_Sym sym1 , Elf32_Sym sym2){
    
    if(sym1.st_info != sym2.st_info){
        printf("Erreur info : %c vs %c \n",sym1.st_info,sym2.st_info) ; 
        return 1 ; 
    }

    if(sym1.st_value!=sym2.st_value){
        printf("Erreur value : %d vs %d \n",sym1.st_value,sym2.st_value) ; 
        return 1 ; 
    }

    if(sym1.st_size != sym2.st_size){
        printf("Erreur de taille : %d vs %d \n",sym1.st_size,sym2.st_size) ; 
        return 1 ; 
    }

    // char *nom_section1 ; char *nom_section2 ; 

    else{
        printf("Les symboles sont compatibles \n");
        return 0; 
    }
}

// int comparer_relocation(RelocSection *reloc1 , RelocSection *reloc2, int nb_relocation_section){

//     if(reloc1.count != reloc2.count){
//         printf("Erreur de nb d'entrées %d vs %d \n",reloc1.count,reloc2.count) ; 
//     }

//     if(reloc1.is_rela != reloc2.is_rela){
//         printf("Erreur de rela %d vs %d \n",reloc1.is_rela,reloc2.is_rela) ; 
//     }

//     // Comparaison brute des relocations 

// }

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Fonction principale pour selectionner le type de test que l'on veut effectuer et qui affiche les résulats de l'oracle 
// Penser a automatiser avec un script bash 

int main(int argc , char *argv[]){

    int opt;
    int h_flag = 0, s_flag = 0, S_flag = 0 , r_flag = 0 , y_flag = 0 ; 

    // 1. Analyse des options (pas de ':' car les fichiers sont à la fin)
    while ((opt = getopt(argc, argv, "hSsry")) != -1) {
        switch (opt) {
            case 'h': h_flag = 1; break;
            case 'S': S_flag = 1; break;
            case 's': s_flag = 1; break; 
            case 'r': r_flag = 1; break;
            case 'y': y_flag = 1; break; 
        }
    }

    // 2. Récupération des fichiers (les arguments restants)
    // optind est l'index du premier argument après les options
    if (optind + 2 != argc) {
        printf("Erreur : Il faut deux fichiers après les options.\n");
        printf("Manuel d'utilisation\n"); 
        printf("\n") ; 
        printf("./compar_elf -option fichier1.o fichier2.o \n") ; 
        printf("\n") ; 
        printf("Options : \n") ; 
        printf("-h pour comparer les headers \n") ; 
        printf("-S pour comparer la table des sections \n") ; 
        printf("-s pour comparer le contenu des sections \n");
        printf("-r pour comparer les tables des realocations \n") ;
        printf("-y pour comparer les tables de symboles \n") ; 
        return 1;
    }

    char *fichier1 = argv[optind];
    char *fichier2 = argv[optind + 1];

    // 3. Tes fopen utilisent maintenant fichier1 et fichier2
    FILE *f1 = fopen(fichier1, "rb");
    FILE *f2 = fopen(fichier2, "rb");
 

    if(f1==NULL || f2==NULL){
        printf("Erreur lors de l'ouverture des fichiers \n"); 
        return 1 ; 
    }

    //////////////////////////  Lecture des headers /////////////////////////////////////////

    Elf32_Ehdr header1 ;  
    Elf32_Ehdr header2 ; 

    lire_entete(f1,&header1) ; 
    lire_entete(f2,&header2) ; 


    //////////////////////////  Lecture des sections ////////////////////////////////////////

    Elf32_Shdr *section1 ;//= get_section_headers(f1,&header1) ; 
    Elf32_Shdr *section2 ;//= get_section_headers(f2,&header2) ; 

    recuperer_section_header(f1,&header1,&section1,0, header1.e_shnum) ;
    recuperer_section_header(f2,&header2,&section2,0, header2.e_shnum) ;

    //////////////////////////// Récupère les noms ///////////////////////////////////


    //////////////// fichier 1 /////////////////////////////////
    // 1. On récupère l'index depuis le header ELF
    int index_shstrtab1 = header1.e_shstrndx;
    char *names1 ; 
    lire_contenu_section_numero(f1,&names1,&header1,index_shstrtab1) ; 
    
    int index_shstrtab2 = header2.e_shstrndx ; 
    char *names2 ; 
    lire_contenu_section_numero(f2,&names2,&header2,index_shstrtab2) ; 

    int taille = header2.e_shnum ; 


    if(h_flag){
        // compare les headers des deux fichiers 
        printf("Comparaison des headers \n") ; 
        comparer_headers(header1,header2) ; 
        printf("\n") ; 
        printf("\n") ; 
        printf("\n") ; 
    }

    /////////////////////// Compare les entêtes des sections //////////////////////////
    if(S_flag){
        printf("Comparaison des sections headers \n") ; 
        for( int i=0 ; i<header1.e_shnum ; i++){ 
            char *current_name = names1 + reverse_4(section1[i].sh_name); // reccupère le nom de la section courante 
            int numero_section = trouver_numero_section(f2,current_name,&header2,names2) ; // cherhce la position dans le fichier 2 de la section correspondante 
            comparer_section_header(section1[i], section2[numero_section],current_name) ; // comparaison des deux sections
            //printf("%s\n",current_name) ; 
        }
        printf("\n") ; 
        printf("\n") ; 
        printf("\n") ; 
    }

    if(s_flag){
        // compare le contenu des sections 
        printf("Comparaison de la table des symboles \n") ; 

        for( int i=0 ; i<header1.e_shnum ; i++){ 
            char *current_name = names1 + reverse_4(section1[i].sh_name); // reccupère le nom de la section courante 
            int numero_section = trouver_numero_section(f2,current_name,&header2,names2) ; // cherhce la position dans le fichier 2 de la section correspondante 
            if(numero_section!=-1){
                //printf("%s\n",current_name) ; 
                comparer_contenu_section(section1[i], section2[numero_section],f1,f2,current_name) ; // comparaison des deux sections
            }
        }
        printf("\n") ; 
        printf("\n") ; 
        printf("\n") ; 
    }

    if(y_flag){
        // compare les tables tables de symboles 
        printf("Comparaison du contenu des sections \n") ; 

        /////////////////// reccupère le header de la section table de symbole du fichier 2 ////////////////////
        Elf32_Shdr *sym_header; 

        int no = trouver_numero_section(f2,".symtab",&header2,names2) ; // trouve le numero de la section table de symboles 
        recuperer_section_header(f2,&header2,&sym_header,no,1) ; // reccupere la section dans sym_header 

        ////////////////////////////////  Lecture des table de symbole /////////////////////////////////////////

        int nb_symboles1 = 0 , nb_symboles2 = 0 ;

        Elf32_Sym *symtab_hdr1 = lecture_symboles(f1, &header1, names1, &nb_symboles1);
        Elf32_Sym *symtab_hdr2 = lecture_symboles(f2, &header2, names2, &nb_symboles2);

        char *name_sym1 ; 
        int nb_strtab1=trouver_numero_section(f1,".strtab",&header1,names1); // trouve e numero de la section qui contient les noms des symboles 
        lire_contenu_section_numero(f1,&name_sym1,&header1,nb_strtab1) ; // reccupère le contenu de la section strtab donc les nom des sections

        char *name_sym2 ; 
        int nb_strtab2=trouver_numero_section(f2,".strtab",&header2,names2); // trouve e numero de la section qui contient les noms des symboles 
        lire_contenu_section_numero(f2,&name_sym2,&header2,nb_strtab2) ; // reccupère le contenu de la section strtab donc les nom des sections

        char *current_name_sym ; 
        for(int i=0 ; i<nb_symboles1 ; i++){
            // comparaison de chaque symbole apparié 
            current_name_sym = name_sym1+reverse_4(symtab_hdr1[i].st_name) ;  //reccupere le nom du symbole courant dans le fichier 1 
            int no_sym = trouver_numero_symbole(symtab_hdr2,current_name_sym,name_sym2,sym_header,nb_symboles2) ; // reccupere le numero du symbole courant dans le fichier 2
            if(strcmp(current_name_sym,"")!=0 && no_sym!=-1){
                printf("symbole : %s \n",current_name_sym) ;
                comparer_symbole(symtab_hdr1[i],symtab_hdr2[no_sym]) ;
            }
            // else if(strcmp(current_name_sym,"")!=0){
            //     printf("Symbole vide \n") ; 
            // }
            // else{
            //     printf("symbole inexistant dans le fichier2 \n") ; 
            // }
        }
        printf("\n") ; 
        printf("\n") ; 
        printf("\n") ; 
    }


    if(r_flag){
        // compare les tables de relocations 
        printf("Comparaison des tables des relocations \n") ; 

    /////////////////////////// Reccupère les tables de relocations par sections /////////////////////
        
    int nb_relocation_section1 = 0 ; 
    int nb_relocation_section2 = 0 ; 
    RelocSection *reloc1 , *reloc2 ; 

    
    lire_reloc(f1,header1.e_shnum,section1,reloc1,&nb_relocation_section1) ; 
    lire_reloc(f2,header2.e_shnum,section2,reloc2,&nb_relocation_section2) ; 

    if(nb_relocation_section1 != nb_relocation_section2){
        printf("Erreur de nb d'entrées %d vs %d \n",nb_relocation_section1,nb_relocation_section2) ; 
    }

    Elf32_Shdr *header_section1 , *header_section2 , *header_section11 , *header_section22 ; 

    for(int i=0 ; i<nb_relocation_section1 ; i++){
        // reccupère les sections initiale de la relocation 
        recuperer_section_header(f1,&header1,&header_section1,reloc1[i].shdr_idx,1) ; 
        recuperer_section_header(f2,&header2,&header_section2,reloc2[i].shdr_idx,1) ; 

        // recupère les sections d'arrivé de la relocation 
        recuperer_section_header(f1,&header1,&header_section11,reloc1[i].target_idx,1) ; 
        recuperer_section_header(f2,&header2,&header_section22,reloc2[i].target_idx,1) ; 

        // compare les sections initiale 
        if(strcmp(names1+reverse_4(header_section1->sh_name),names2+reverse_4(header_section2->sh_name))!=0){
            printf("Erreur de sections de depart %s vs %s \n",names1+reverse_4(header_section1->sh_name),names2+reverse_4(header_section2->sh_name)) ; 
        }

        if(strcmp(names1+reverse_4(header_section11->sh_name),names2+reverse_4(header_section22->sh_name))!=0){
            printf("Erreur de sections d'arrivé %s vs %s \n",names1+reverse_4(header_section11->sh_name),names2+reverse_4(header_section22->sh_name)) ; 
        }

        // Declaration des types de relocations 

        Elf32_Rel *rel1 , *rel2 ; 

        rel1 = reloc1->entries ; rel2 = reloc2->entries ; 

        for(int j=0 ; j<reloc1->count ; j++){
            if(rel1[i].r_offset != rel2[i].r_offset){
                printf("Erreur de offset %d vs %d \n",rel1[i].r_offset,rel2[i].r_offset) ; 
            }
            if(ELF32_R_TYPE(rel1[i].r_info)!=ELF32_R_TYPE(rel2[i].r_info)){
                printf("Erreur de type \n") ; 
            }

            else{
                printf("Relocation valide \n") ; 
            }
        }

        // compare les sections d'arrivé 

    }
        //comparer_relocation(); 
    }

    // AJOUT : Libération de la mémoire
    free(section1); free(section2);
    free(names1); free(names2);
    fclose(f1); fclose(f2);
    return 0 ; 
}

