#!/bin/sh
# Atelier CNDCI : lancement du projet. Dans un terminal ouvert dans ce dossier : sh lancer.sh
cd "$(dirname "$0")" || exit 1
command -v gcc >/dev/null 2>&1 || { echo "GCC (compilateur C et C++) est introuvable. Installez-le : https://gcc.gnu.org/"; exit 1; }
gcc "main.c" "src/donnees.c" "src/peripheriques.c" "src/interface.c" "test_donnees.c" "src/gdi_dyn.c" -I"src" -o prog && ./prog
