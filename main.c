/* main.c - point d'entree du Carnet de contacts (application Windows C).
 *
 * Role : declarer le mode DPI, charger le carnet enregistre, ouvrir la
 * fenetre, faire tourner la boucle de messages. Tout le reste vit dans :
 *   src/donnees.c        lecture / ecriture des contacts
 *   src/peripheriques.c  liste des peripheriques connectes
 *   src/interface.c      fenetre, dessin, clics et saisies
 */
#include <windows.h>
#include <commctrl.h>

#include "src/gdi_dyn.h"    /* gdi32/comctl32 chargees a l'execution */
#include "src/donnees.h"
#include "src/interface.h"

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE ancien, PWSTR cmd, int nCmdShow)
{
    MSG msg;
    HWND fenetre;
    (void)ancien;
    (void)cmd;

    /* Ecran net sur les PC a forte resolution (125 %, 150 %...) */
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    /* Fonctions de dessin et controles communs, chargees a l'execution :
     * l'application se lie ainsi avec n'importe quel compilateur, sans
     * option -lgdi32 / -lcomctl32 a ajouter. */
    if (!gdi_charger()) {
        MessageBoxW(NULL, L"Impossible de charger gdi32.dll / comctl32.dll.",
                    L"Carnet de contacts", MB_OK | MB_ICONERROR);
        return 1;
    }

    /* Contact initial : le carnet enregistre sur ce PC */
    if (donnees_charger() < 0) {
        MessageBoxW(NULL,
            L"Le fichier des contacts est illisible. Un carnet vide est ouvert ;\n"
            L"l'ancien fichier n'a pas ete modifie.",
            L"Carnet de contacts", MB_OK | MB_ICONWARNING);
    }

    fenetre = interface_creer(instance, nCmdShow);
    if (!fenetre) return 1;

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}

/* Point d'entree ANSI, en plus de wWinMain ci-dessus.
 *
 * Pourquoi les deux : avec Visual Studio, ou avec gcc -municode, Windows
 * appelle wWinMain (version Unicode). Sans -municode (c'est le cas de la
 * commande utilisee par l'atelier "Sur cet ordinateur"), le crt de MinGW
 * cherche WinMain : sans cette fonction, l'edition de liens echoue avec
 * "undefined reference to WinMain". WinMain recoit la ligne de commande en
 * ANSI (souvent vide pour cette application) et appelle wWinMain. */
#ifdef __GNUC__
int WINAPI WinMain(HINSTANCE instance, HINSTANCE ancien, LPSTR cmd, int nCmdShow)
{
    (void)cmd;
    return wWinMain(instance, ancien, NULL, nCmdShow);
}
#endif
