#!/bin/bash

commande_fusion="./fusion_elf"
commande_affiche="./read_elf"
OUTPUT="res.o"

ex_prof="Examples_fusion"
ex_personalise="Examples_fusion/Tests"

menu_analyse() {
    while true; do
        echo ""
        echo "             +--------------------------------------+"
        echo "             |     ANALYSE DU FICHIER RESULTAT      |"
        echo "             +--------------------------------------+"
        echo "             | 1. Afficher l'en-tête (-h)           |"            
        echo "             | 2. Afficher les sections (-S)        |"   
        echo "             | 3. Afficher les symboles (-s)        |"
        echo "             | 4. Afficher les réimplantations (-r) |"
        echo "             | q. Quitter (Retour au menu principal)|"
        echo "             +--------------------------------------+"
        read -p " > " choix_analyse

        case $choix_analyse in
            1) $commande_affiche -h "$OUTPUT" ;;
            2) $commande_affiche -S "$OUTPUT" ;;
            3) $commande_affiche -s "$OUTPUT" ;;
            4) $commande_affiche -r "$OUTPUT" ;;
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
    echo "             ||  2. Tests Crées                        ||"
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
            echo "         r. Retour"
            read -p " > " choix_perso
            
            case $choix_perso in
                1) run_fusion "$ex_personalise/test1.1.o" "$ex_personalise/test1.2.o" ;;
                2) run_fusion "$ex_personalise/testvide1.o" "$ex_personalise/testvide2.o" ;;
                3) run_fusion "$ex_personalise/calctest1.o" "$ex_personalise/calctest2.o" ;;
                4) run_fusion "$ex_personalise/test_doublon.o" "$ex_personalise/test_doublon.o" ;;
                5) run_fusion "$ex_personalise/bsstest1.o" "$ex_personalise/bsstest2.o" ;;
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