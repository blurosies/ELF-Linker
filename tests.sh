#!/bin/bash

commande_fusion="./fusion_elf"
commande_affiche="./read_elf"
commande_oracle="./compar_elf"
commande_oracle_of="arm-none-eabi-ld -EB -r -S"
OUTPUT="res.o"
OUTPUT_oracle="officiel.o"

ex_prof="Examples_fusion"
ex_personalise="TESTS"

menu_oracle() {
    clear
    f1=$1
    f2=$2

    echo ""
    echo "--- GÉNÉRATION DE LA RÉFÉRENCE ---"
    echo "Commande : $commande_oracle -o $OUTPUT_oracle $f1 $f2"
    $commande_oracle_of -o $OUTPUT_oracle "$f1" "$f2" 
    while true; do
        echo ""
        echo "             +--------------------------------------+"
        echo "             |          ANALYSE AVEC ORACLE         |"
        echo "             +--------------------------------------+"
        echo "             | 1. Comparer les headers.             |"            
        echo "             | 2. Comparer les Sections.            |"   
        echo "             | 3. Comparer le contenu des sections. |"
        echo "             | 4. Comparer les tables de symboles   |"
        echo "             | q. Quitter (Retour au menu principal)|"
        echo "             +--------------------------------------+"
        read -p " > " choix_oracle

        case $choix_oracle in
            1) $commande_oracle -h "$OUTPUT_oracle" "$OUTPUT" ;;
            2) $commande_oracle -S "$OUTPUT_oracle" "$OUTPUT" ;;
            3) $commande_oracle -s "$OUTPUT_oracle" "$OUTPUT" ;;
            4) $commande_oracle -y "$OUTPUT_oracle" "$OUTPUT" ;;
            q|Q) 
                echo "Retour..."
                break 
                ;;
            *) echo "Option invalide." ;;
        esac
        read -p "[Entrée pour continuer]"
        clear
    done
}

menu_analyse() {
    while true; do
        clear
        echo ""
        echo "             +--------------------------------------+"
        echo "             |     ANALYSE DU FICHIER RESULTAT      |"
        echo "             +--------------------------------------+"
        echo "             | 1. Afficher l'en-tête (-h)           |"            
        echo "             | 2. Afficher les sections (-S)        |"   
        echo "             | 3. Afficher les symboles (-s)        |"
        echo "             | 4. Afficher les réimplantations (-r) |"
        echo "             | 5. Lancer L'Oracle                   |"
        echo "             | q. Quitter (Retour au menu principal)|"
        echo "             +--------------------------------------+"
        read -p " > " choix_analyse

        case $choix_analyse in
            1) $commande_affiche -h "$OUTPUT" ;;
            2) $commande_affiche -S "$OUTPUT" ;;
            3) $commande_affiche -s "$OUTPUT" ;;
            4) $commande_affiche -r "$OUTPUT" ;;
            5) menu_oracle "$f1" "$f2" ;;
            q|Q) 
                echo "Retour..."
                break 
                ;;
            *) echo "Option invalide." ;;
        esac
        
        echo ""
        read -p "[Entrée pour retourner]"
    done
}

run_fusion() {
    f1=$1
    f2=$2
    
    echo ""
    echo ">>> Exécution : $commande_fusion $f1 $f2"
    $commande_fusion "$f1" "$f2"
    
    if [ -f "$OUTPUT" ]; then
        echo ">>> Fichier résultat généré."
        menu_analyse
    else
        echo ">>> Erreur lors de la fusion des fichiers."
        read -p "[Entrée pour retourner]"
    fi
}

while true; do
    clear
    echo "              =========================================="
    echo "             ||             MENU PRINCIPAL             ||"          
    echo "             ||========================================||"
    echo "             ||  1. Tests fournis                      ||"                     
    echo "             ||  2. Tests Etape 6/7                    ||"
    echo "             ||  3. Tests Relocation                   ||"
    echo "             ||  q. Quitter le script                  ||"
    echo "              =========================================="
    read -p " > " choix_main

    case $choix_main in
        1)
            echo ""
            echo "         --- Choix ---"
            echo "        1- file1.o / file2.o"
            echo "        2- exemple1.o / exemple2.o"
            echo "        r- Retour"
            read -p " > " choix_prof
            
            case $choix_prof in
                1) run_fusion "$ex_prof/file1.o" "$ex_prof/file2.o" ;;
                2) run_fusion "$ex_prof/exemple1.o" "$ex_prof/exemple2.o" ;;
                r|R) ;; 
                *) echo "Choix invalide"; sleep 1 ;;
            esac
            ;;
            
        2)
            echo ""
            echo "          --- Choix ---"
            echo "         1- Fusion de deux fichiers normaux (Test général)."
            echo "         2- Fusion de deux fichiers vides."
            echo "         3- Structure de Calculatrice."
            echo "         4- Test de Detection de doublon."
            echo "         5- Test avec .bss non vide."
            echo "         6- Test de symbole défini dans un des deux fichiers."
            echo "         7- Test de symbole non défini."
            echo "         8- Test de symbole présent dans un des deux fichier."
            echo "         r. Retour"
            read -p " > " choix_perso
            
            case $choix_perso in
                1) run_fusion "$ex_personalise/test1.1.o" "$ex_personalise/test1.2.o" ;;
                2) run_fusion "$ex_personalise/testvide1.o" "$ex_personalise/testvide2.o" ;;
                3) run_fusion "$ex_personalise/calctest1.o" "$ex_personalise/calctest2.o" ;;
                4) run_fusion "$ex_personalise/test_doublon.o" "$ex_personalise/test_doublon.o" ;;
                5) run_fusion "$ex_personalise/bsstest1.o" "$ex_personalise/bsstest2.o" ;;
                6) run_fusion "$ex_personalise/test_syma1.o" "$ex_personalise/test_syma2.o" ;;
                7) run_fusion "$ex_personalise/test_symb1.o" "$ex_personalise/test_symb2.o" ;;
                8) run_fusion "$ex_personalise/test_symc1.o" "$ex_personalise/test_symc2.o" ;;
                r|R) ;;
                *) echo "Choix invalide"; sleep 1 ;;
            esac
            ;;   
        3)
            echo ""
            echo "          --- Choix ---"
            echo "         1- Différents types de relocations pour STT_SECTION. "
            echo "         2- Relocations vers section fusionnée ."
            echo "         3- Relocations vers section non fusionnée."
            echo "         4- Plusieurs relocations dans une même section."
            echo "         5- Ordre des relocations conservé ."
            echo "         r. Retour"
            read -p " > " choix_reloc
            
            case $choix_reloc in
                1) run_fusion "$ex_personalise/test_relocation_sec_types_a.o" "$ex_personalise/test_relocation_sec_types_b.o" ;;
                2) run_fusion "$ex_personalise/test_relocation_sec_fusion_data_a.o" "$ex_personalise/test_relocation_sec_fusion_data_b.o" ;;
                3) run_fusion "$ex_personalise/relocation_sec_nofusion_a.o" "$ex_personalise/relocation_sec_nofusion_b.o" ;;
                4) run_fusion "$ex_personalise/test_relocation_multi_reloc_a.o" "$ex_personalise/test_relocation_multi_reloc_a.o" ;;
                5) run_fusion "$ex_personalise/test_relocation_order_a.o" "$ex_personalise/test_relocation_order_b.o" ;;
                r|R) ;;
                *) echo "Choix invalide"; sleep 1 ;;
            esac
            ;;
        q|Q)
            echo ". . ."
            exit 0
            ;;
            
        *)
            echo "Choix invalide."
            sleep 1
            ;;
    esac
done