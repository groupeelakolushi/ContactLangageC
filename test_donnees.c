/* test_donnees.c - test rapide du module de donnees (hors interface).
 *
 * L'atelier (et GitHub) compilent tous les .c du projet ensemble : ce fichier
 * ne doit donc fournir le main() QUE dans le mode test, sinon il y aurait deux
 * points d'entree (celui de main.c et le sien) et la liaison echouerait.
 * On l'active par -DCNDCI_TEST (c'est ce que fait tests.bat).
 */
#ifdef CNDCI_TEST

#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "src/donnees.h"

static int echecs = 0;

static void verifier(const char *nom, int condition)
{
    printf("%-45s %s\n", nom, condition ? "OK" : "ECHEC");
    if (!condition) echecs++;
}

int main(void)
{
    Contact c;
    int nb = 0;

    /* On repart d'un carnet vide : on supprime le fichier, puis on recharge. */
    _wremove(donnees_chemin());
    donnees_charger();
    donnees_liste(&nb);
    verifier("carnet vide au depart", nb == 0);

    memset(&c, 0, sizeof(c));
    wcscpy_s(c.nom, CONTACT_NOM_MAX + 1, L"Test Utilisateur");
    wcscpy_s(c.telephone, CONTACT_TELEPHONE_MAX + 1, L"+225 01 02 03 04");
    wcscpy_s(c.email, CONTACT_EMAIL_MAX + 1, L"test@exemple.com");
    wcscpy_s(c.adresse, CONTACT_ADRESSE_MAX + 1, L"Abidjan");
    verifier("ajout d'un contact", donnees_ajouter(&c) > 0);
    verifier("un contact en liste", donnees_liste(&nb) && nb == 1);

    wcscpy_s(c.nom, CONTACT_NOM_MAX + 1, L"");
    verifier("refus d'un contact sans nom", donnees_ajouter(&c) == 0);

    verifier("enregistrement du fichier", donnees_enregistrer() == 1);
    printf("Fichier : %ls\n", donnees_chemin());

    donnees_charger();
    verifier("relecture apres enregistrement", donnees_liste(&nb) && nb == 1);
    verifier("nom conserve", nb > 0 && wcscmp(donnees_liste(&nb)[0].nom,
                                              L"Test Utilisateur") == 0);

    if (nb > 0) {
        c = donnees_liste(&nb)[0];
        wcscpy_s(c.telephone, CONTACT_TELEPHONE_MAX + 1, L"+225 99 99 99 99");
        verifier("modification du contact", donnees_modifier(&c) == 1);
        verifier("suppression du contact", donnees_supprimer(c.id) == 1);
        donnees_liste(&nb);
        verifier("carnet vide apres suppression", nb == 0);
    }
    printf("\n%d echec(s)\n", echecs);
    return echecs ? 1 : 0;
}

#else

/* Hors mode test : aucun code compile, aucun main() a lier. */
typedef int test_donnees_fichier_vide;

#endif /* CNDCI_TEST */
