/* peripheriques.c - enumeration des peripheriques connectes (API Setup).
 *
 * Windows tient a jour une base d'appareils (le gestionnaire de
 * peripheriques). SetupDiGetClassDevs(NULL, ...) la parcourt ; pour chaque
 * appareil present on lit son nom (SPDRP_FRIENDLYNAME), son fabricant
 * (SPDRP_MFG) et sa classe d'installation (SPDRP_CLASS), qui donne la
 * categorie affichee. Aucun droit administrateur n'est necessaire.
 */
#include "peripheriques.h"

#include <initguid.h>
#include <devguid.h>
#include <setupapi.h>

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* Demande la bibliotheque setupapi a l'editeur de liens, quel que soit l'outil.
 * MSVC la recoit aussi par build.bat ; gcc/MinGW (GitHub, MinGW local) ne lit
 * pas les options de build.bat et a besoin de cette directive pour trouver
 * SetupDiGetClassDevsW et ses compagnes. */
#if defined(_MSC_VER)
#  pragma comment(lib, "setupapi.lib")
#else
#  pragma comment(lib, "setupapi")
#endif

/* Traduit une classe d'installation (chaine anglaise de Windows) en
 * categorie lisible. Rend "Autres" si inconnue. */
static const wchar_t *traduire_classe(const wchar_t *classe)
{
    static const struct { const wchar_t *classe; const wchar_t *texte; } t[] = {
        { L"Keyboard",  L"Claviers" },
        { L"Mouse",     L"Souris" },
        { L"Media",     L"Audio" },
        { L"Image",     L"Scanners et webcams" },
        { L"Printer",   L"Imprimantes" },
        { L"Net",       L"Reseau" },
        { L"Display",   L"Ecrans" },
        { L"DiskDrive", L"Stockage" },
        { L"Bluetooth", L"Bluetooth" },
        { L"USB",       L"Controleurs USB" },
        { L"Monitor",   L"Moniteurs" },
        { L"HIDClass",  L"Peripheriques HID" },
        { L"Ports",     L"Ports COM et LPT" },
        { L"Modem",     L"Modems" },
        { L"Battery",   L"Batteries" },
        { L"System",    L"Systeme" },
        { L"Volume",    L"Volumes" },
    };
    int i;
    if (!classe || !classe[0]) return L"Autres";
    for (i = 0; i < (int)(sizeof(t) / sizeof(t[0])); ++i) {
        if (_wcsicmp(t[i].classe, classe) == 0) return t[i].texte;
    }
    return L"Autres";
}

/* Lit une propriete texte (SPDRP_*) d'un appareil. Rend 1 si trouvee. */
static int lire_propriete(HDEVINFO devs, SP_DEVINFO_DATA *donnees,
                          DWORD propriete, wchar_t *sortie, size_t taille)
{
    DWORD type = 0;
    DWORD octets = 0;
    if (!SetupDiGetDeviceRegistryPropertyW(devs, donnees, propriete, &type,
                                           (PBYTE)sortie,
                                           (DWORD)(taille * sizeof(wchar_t)),
                                           &octets)) {
        sortie[0] = 0;
        return 0;
    }
    sortie[taille - 1] = 0;
    return sortie[0] != 0;
}

/* Ajoute un peripherique a la liste, en agrandissant le tableau si besoin. */
static int ajouter(ListePeripheriques *liste, const Peripherique *p, int *capacite)
{
    if (liste->nb >= *capacite) {
        int nouvelle = *capacite ? *capacite * 2 : 64;
        Peripherique *q = (Peripherique *)realloc(
            liste->items, (size_t)nouvelle * sizeof(Peripherique));
        if (!q) return 0;
        liste->items = q;
        *capacite = nouvelle;
    }
    liste->items[liste->nb++] = *p;
    return 1;
}

int peripheriques_lister(ListePeripheriques *liste)
{
    HDEVINFO devs;
    SP_DEVINFO_DATA donnees;
    int capacite = 0, ok = 1;
    DWORD index = 0;

    if (!liste) return 0;
    memset(liste, 0, sizeof(*liste));

    /* NULL = toutes les classes d'appareils (claviers, souris, audio...) */
    devs = SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (devs == INVALID_HANDLE_VALUE) return 0;

    donnees.cbSize = sizeof(donnees);
    while (SetupDiEnumDeviceInfo(devs, index, &donnees)) {
        Peripherique p;
        wchar_t classe[64] = L"";
        wchar_t nom[PERIPH_NOM_MAX + 1] = L"";

        ++index;
        memset(&p, 0, sizeof(p));

        /* Nom d'affichage ; a defaut, la description suffit. */
        if (!lire_propriete(devs, &donnees, SPDRP_FRIENDLYNAME, nom,
                            PERIPH_NOM_MAX + 1)) {
            if (!lire_propriete(devs, &donnees, SPDRP_DEVICEDESC, nom,
                                PERIPH_NOM_MAX + 1)) {
                continue;                      /* appareil sans nom : ignore */
            }
        }
        wcsncpy_s(p.nom, PERIPH_NOM_MAX + 1, nom, _TRUNCATE);
        lire_propriete(devs, &donnees, SPDRP_MFG, p.fabricant,
                       PERIPH_FABRICANT_MAX + 1);
        lire_propriete(devs, &donnees, SPDRP_CLASS, classe, 64);
        wcsncpy_s(p.categorie, 64, traduire_classe(classe), _TRUNCATE);

        if (!ajouter(liste, &p, &capacite)) { ok = 0; break; }
    }
    SetupDiDestroyDeviceInfoList(devs);

    if (!ok) { peripheriques_liberer(liste); return 0; }
    return 1;
}

void peripheriques_liberer(ListePeripheriques *liste)
{
    if (!liste) return;
    free(liste->items);
    liste->items = NULL;
    liste->nb = 0;
}
