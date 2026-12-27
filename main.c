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

    /* Controles communs (boutons natifs, si besoin plus tard) */
    InitCommonControls();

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
