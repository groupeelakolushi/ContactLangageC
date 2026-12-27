/* peripheriques.h - liste des peripheriques connectes a l'ordinateur.
 *
 * Enumeration avec l'API Setup de Windows (SetupDiGetClassDevs), qui
 * interroge le gestionnaire de peripheriques. Chaque appareil est range par
 * categorie grace a sa classe d'installation (clavier, souris, audio...).
 */
#ifndef PERIPHERIQUES_H
#define PERIPHERIQUES_H

#include <windows.h>

#define PERIPH_NOM_MAX       160
#define PERIPH_FABRICANT_MAX 120

typedef struct Peripherique {
    wchar_t nom[PERIPH_NOM_MAX + 1];             /* ex. "Clavier PS/2" */
    wchar_t fabricant[PERIPH_FABRICANT_MAX + 1]; /* ex. "Logitech" */
    wchar_t categorie[64];                       /* "Claviers", "Souris"... */
} Peripherique;

typedef struct ListePeripheriques {
    Peripherique *items;
    int nb;
} ListePeripheriques;

/* Enumere tous les peripheriques presents. Rend 1 si OK. */
int peripheriques_lister(ListePeripheriques *liste);

/* Libere la memoire d'une liste. */
void peripheriques_liberer(ListePeripheriques *liste);

#endif /* PERIPHERIQUES_H */
