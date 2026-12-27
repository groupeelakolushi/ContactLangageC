/* gdi_dyn.c - charge gdi32.dll et comctl32.dll a l'execution.
 *
 * Chaque fonction de dessin utilisee par l'interface (pinceaux, polices,
 * bitmaps, texte) est resolue ici par GetProcAddress au lieu d'etre liee.
 * Les macros "#define Nom g_Nom" font que le code de l'interface appelle la
 * fonction comme d'habitude : interface.c n'est pas modifie.
 *
 * Celles de user32 (fenetres, messages) restent liees : mingw les lie d'office
 * et Visual Studio les recoit par pragma comment(lib, "user32.lib").
 */
#include "gdi_dyn.h"

#include <stdio.h>

/* Ce fichier est conçu pour être INCLUS dans interface.c (voir plus haut
 * dans interface.c, qui pose GDI_DYN_INCLUS juste avant de l'inclure).
 * Si un outil compile aussi src/gdi_dyn.c comme source séparée (cas de
 * GitHub, qui ramasse tous les .c du projet), le contenu ne doit pas être
 * compilé deux fois : sans GDI_DYN_INCLUS il est donc vide. */
#ifdef GDI_DYN_INCLUS

/* --- Declarations des pointeurs (memes signatures que l'API Windows) ----- */

static HBRUSH  (WINAPI *g_CreateSolidBrush)(COLORREF);
static HPEN    (WINAPI *g_CreatePen)(int, int, COLORREF);
static HFONT   (WINAPI *g_CreateFontW)(int, int, int, int, int, DWORD, DWORD,
                                       DWORD, DWORD, DWORD, DWORD, DWORD,
                                       DWORD, LPCWSTR);
static HGDIOBJ (WINAPI *g_SelectObject)(HDC, HGDIOBJ);
static BOOL    (WINAPI *g_DeleteObject)(HGDIOBJ);
static BOOL    (WINAPI *g_DeleteDC)(HDC);
static int     (WINAPI *g_SetTextColor)(HDC, COLORREF);
static int     (WINAPI *g_SetBkColor)(HDC, COLORREF);
static int     (WINAPI *g_SetBkMode)(HDC, int);
static int     (WINAPI *g_DrawTextW)(HDC, LPCWSTR, int, LPRECT, UINT);
static int     (WINAPI *g_GetDeviceCaps)(HDC, int);
static int     (WINAPI *g_IntersectClipRect)(HDC, int, int, int, int);
static int     (WINAPI *g_SelectClipRgn)(HDC, HRGN);
static BOOL    (WINAPI *g_RoundRect)(HDC, int, int, int, int, int, int);
static HDC     (WINAPI *g_CreateCompatibleDC)(HDC);
static HBITMAP (WINAPI *g_CreateCompatibleBitmap)(HDC, int, int);
static BOOL    (WINAPI *g_BitBlt)(HDC, int, int, int, int, HDC, int, int, DWORD);
static void    (WINAPI *g_InitCommonControls)(void);

/* --- Resolution --------------------------------------------------------- */

/* Cherche une fonction dans une DLL chargee ; affiche un message clair et
 * rend NULL si elle manque (Windows trop ancien ?). */
static void *resoudre(HMODULE dll, const char *nom)
{
    void *p = (void *)GetProcAddress(dll, nom);
    if (!p) {
        wchar_t message[160];
        swprintf_s(message, 160, L"Fonction indisponible : %hs", nom);
        MessageBoxW(NULL, message, L"Carnet de contacts", MB_OK | MB_ICONERROR);
    }
    return p;
}

int gdi_charger(void)
{
    HMODULE gdi = LoadLibraryW(L"gdi32.dll");
    HMODULE com = LoadLibraryW(L"comctl32.dll");
    if (!gdi || !com) return 0;

    g_CreateSolidBrush         = resoudre(gdi, "CreateSolidBrush");
    g_CreatePen                = resoudre(gdi, "CreatePen");
    g_CreateFontW              = resoudre(gdi, "CreateFontW");
    g_SelectObject             = resoudre(gdi, "SelectObject");
    g_DeleteObject             = resoudre(gdi, "DeleteObject");
    g_DeleteDC                 = resoudre(gdi, "DeleteDC");
    g_SetTextColor             = resoudre(gdi, "SetTextColor");
    g_SetBkColor               = resoudre(gdi, "SetBkColor");
    g_SetBkMode                = resoudre(gdi, "SetBkMode");
    /* DrawTextW habite user32.dll (liee d'office), pas gdi32.dll. */
    g_DrawTextW                = resoudre(GetModuleHandleW(L"user32.dll"), "DrawTextW");
    g_GetDeviceCaps            = resoudre(gdi, "GetDeviceCaps");
    g_IntersectClipRect        = resoudre(gdi, "IntersectClipRect");
    g_SelectClipRgn            = resoudre(gdi, "SelectClipRgn");
    g_RoundRect                = resoudre(gdi, "RoundRect");
    g_CreateCompatibleDC       = resoudre(gdi, "CreateCompatibleDC");
    g_CreateCompatibleBitmap   = resoudre(gdi, "CreateCompatibleBitmap");
    g_BitBlt                   = resoudre(gdi, "BitBlt");
    g_InitCommonControls       = resoudre(com, "InitCommonControls");

    return g_CreateSolidBrush && g_CreatePen && g_CreateFontW && g_SelectObject &&
           g_DeleteObject && g_DeleteDC && g_SetTextColor && g_SetBkColor &&
           g_SetBkMode && g_DrawTextW && g_GetDeviceCaps && g_IntersectClipRect &&
           g_SelectClipRgn && g_RoundRect && g_CreateCompatibleDC &&
           g_CreateCompatibleBitmap && g_BitBlt && g_InitCommonControls;
}

/* --- Redirection des noms d'API vers les pointeurs ------------------------ */
/* A placer APRES les declarations ci-dessus ; s'applique au code qui suit
 * cette inclusion (donc dans interface.c et main.c). */

#define CreateSolidBrush        g_CreateSolidBrush
#define CreatePen               g_CreatePen
#define CreateFontW             g_CreateFontW
#define SelectObject            g_SelectObject
#define DeleteObject            g_DeleteObject
#define DeleteDC                g_DeleteDC
#define SetTextColor            g_SetTextColor
#define SetBkColor              g_SetBkColor
#define SetBkMode               g_SetBkMode
#define DrawTextW               g_DrawTextW
#define GetDeviceCaps           g_GetDeviceCaps
#define IntersectClipRect       g_IntersectClipRect
#define SelectClipRgn           g_SelectClipRgn
#define RoundRect                g_RoundRect
#define CreateCompatibleDC      g_CreateCompatibleDC
#define CreateCompatibleBitmap  g_CreateCompatibleBitmap
#define BitBlt                  g_BitBlt
#define InitCommonControls      g_InitCommonControls

#endif /* GDI_DYN_INCLUS */
