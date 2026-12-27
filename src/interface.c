/* interface.c - fenetre principale du carnet de contacts (Win32, dessin GDI).
 *
 * Interface sombre et moderne, dessinee a la main (aucune bibliotheque) :
 *   - barre laterale : titre, nombre de contacts, bouton "Peripheriques"
 *   - liste des contacts a gauche (recherche + liste cliquable)
 *   - fiche du contact a droite (nom, telephone, email, adresse)
 *   - boutons Nouveau / Enregistrer / Supprimer
 * Toute la disposition est recalculee a la taille de la fenetre (calculer_rects).
 */
#include "interface.h"
#include "donnees.h"
#include "peripheriques.h"

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* Fonctions GDI/controles communs chargées à l'exécution (voir gdi_dyn.c).
 * Leur inclusion ici redirige les appels (CreateSolidBrush, SelectObject...)
 * vers des pointeurs : aucune bibliothèque à lier pour dessiner. */
#define GDI_DYN_INCLUS      /* marque : le contenu est bien compilé ici */
#include "gdi_dyn.c"

/* --- Identifiants -------------------------------------------------------- */

#define IDI_APP              1
#define ID_CHAMP_NOM         101
#define ID_CHAMP_TEL         102
#define ID_CHAMP_EMAIL       103
#define ID_CHAMP_ADRESSE     104
#define ID_CHAMP_RECHERCHE   105
#define ID_BTN_NOUVEAU       201
#define ID_BTN_ENREGISTRER   202
#define ID_BTN_SUPPRIMER     203
#define ID_BTN_PERIPHERIQUES 204
#define ID_BTN_FERMER_PERIPH  205

/* --- Couleurs de l'interface -------------------------------------------- */

#define C_FOND        RGB(18, 20, 28)      /* fond general */
#define C_PANNEAU     RGB(26, 29, 40)      /* panneaux et liste */
#define C_PANNEAU2    RGB(34, 38, 53)      /* survol, element selectionne */
#define C_BORDURE     RGB(48, 53, 72)      /* traits de separation */
#define C_TEXTE       RGB(238, 241, 250)   /* texte principal */
#define C_TEXTE_DOUX  RGB(150, 158, 180)   /* texte secondaire */
#define C_ACCENT      RGB(88, 130, 255)    /* bleu principal */
#define C_DANGER      RGB(226, 84, 84)     /* rouge supprimer */
#define C_VERT        RGB(76, 195, 138)    /* etat connecte */

/* --- Etat de l'interface ------------------------------------------------ */

typedef struct Etat {
    HWND  hwnd;
    HFONT font, font_titre, font_petit, font_gras;

    /* donnees affichees */
    int   id_selectionne;                 /* 0 = nouveau contact */
    wchar_t recherche[80];
    int   nb_contacts_visibles;

    /* rectangles (recalcules au redimensionnement) */
    RECT  r_entete, r_liste, r_fiche, r_pied;
    RECT  r_btn_nouveau, r_btn_enregistrer, r_btn_supprimer, r_btn_periph;
    RECT  r_periph;                       /* panneau des peripheriques */
    int   periph_visible;

    /* controles natifs : champs de saisie */
    HWND  champ_nom, champ_tel, champ_email, champ_adresse, champ_recherche;

    /* survol / focus */
    int   survol;                         /* 0 = aucun, sinon ID du bouton */
    int   focus_champ;                    /* 0 = aucun, sinon ID du champ */
    int   y_defilement;                   /* position de la liste */
} Etat;

static Etat g;

/* --- Utilitaires de dessin ---------------------------------------------- */

static void remplir(HDC dc, RECT r, COLORREF c)
{
    HBRUSH pinceau = CreateSolidBrush(c);
    FillRect(dc, &r, pinceau);
    DeleteObject(pinceau);
}

/* Rectangle a coins arrondis (rempli). */
static void remplir_arrondi(HDC dc, RECT r, int rayon, COLORREF c)
{
    HBRUSH pinceau = CreateSolidBrush(c);
    HPEN plume = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ vieux_p = SelectObject(dc, pinceau);
    HGDIOBJ vieux_n = SelectObject(dc, plume);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, rayon, rayon);
    SelectObject(dc, vieux_p);
    SelectObject(dc, vieux_n);
    DeleteObject(pinceau);
    DeleteObject(plume);
}

/* Texte dans un rectangle (haut-gauche, ou centre si centre != 0). */
static void texte(HDC dc, RECT r, const wchar_t *s, COLORREF c,
                  HFONT police, int centre, int milieu)
{
    HGDIOBJ vieux = SelectObject(dc, police);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    UINT drapeaux = DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS;
    if (centre) drapeaux |= DT_CENTER;
    if (milieu) drapeaux |= DT_VCENTER;
    DrawTextW(dc, s, -1, &r, drapeaux);
    SelectObject(dc, vieux);
}

static int contient(RECT r, int x, int y)
{
    POINT p; p.x = x; p.y = y;
    return PtInRect(&r, p) != 0;
}

/* --- Positions ---------------------------------------------------------- */

/* Facteur d'agrandissement de l'affichage (1.0 en 96 dpi, 1.5 en 150 %).
 * Toutes les tailles de la mise en page sont ecrites en unites logiques et
 * multipliees par ce facteur : l'interface reste lisible sur tout ecran. */
static double g_echelle = 1.0;

/* Convertit une unite logique (96 dpi) en pixels de l'ecran. */
static int U(int logique)
{
    return (int)(logique * g_echelle + 0.5);
}

/* Recalcule tous les rectangles selon la taille de la fenetre. */
static void calculer_rects(int larg, int haut)
{
    const int marge = U(18), colonne = U(330), largeur_bouton = U(118),
              h_bouton = U(36);
    int pied_haut = haut - U(62);

    SetRect(&g.r_entete, marge, U(16), larg - marge, U(70));
    SetRect(&g.r_liste, marge, U(82), marge + colonne, pied_haut - U(12));
    SetRect(&g.r_fiche, marge + colonne + U(16), U(82), larg - marge,
            pied_haut - U(12));
    SetRect(&g.r_pied, marge, pied_haut, larg - marge, haut - U(14));

    /* boutons du pied, alignes a droite */
    SetRect(&g.r_btn_supprimer, larg - marge - largeur_bouton, pied_haut + U(14),
            larg - marge, pied_haut + U(14) + h_bouton);
    SetRect(&g.r_btn_enregistrer, g.r_btn_supprimer.left - U(10) - U(150),
            pied_haut + U(14), g.r_btn_supprimer.left - U(10),
            pied_haut + U(14) + h_bouton);
    SetRect(&g.r_btn_nouveau, g.r_btn_enregistrer.left - U(10) - largeur_bouton,
            pied_haut + U(14), g.r_btn_enregistrer.left - U(10),
            pied_haut + U(14) + h_bouton);

    /* bouton "Peripheriques" en haut a droite */
    SetRect(&g.r_btn_periph, larg - marge - U(190), U(22), larg - marge, U(62));

    /* panneau des peripheriques (s'ouvre par-dessus la liste) */
    SetRect(&g.r_periph, marge, U(82), marge + U(430), pied_haut - U(12));
}

/* --- Champs de saisie --------------------------------------------------- */

/* Cree un champ de saisie dans le parent hwnd. */
static HWND creer_champ(HWND hwnd, int id, const wchar_t *invite, int max)
{
    HWND h = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_LEFT,
        0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(h, EM_SETLIMITTEXT, (WPARAM)max, 0);
    SendMessageW(h, WM_SETFONT, (WPARAM)g.font, TRUE);
    SetPropW(h, L"invite", (HANDLE)invite);
    return h;
}

/* Place les champs de la fiche dans le panneau de droite. */
static void placer_champs(void)
{
    int x = g.r_fiche.left + U(26), large = g.r_fiche.right - g.r_fiche.left - U(52);
    int y = g.r_fiche.top + U(74), pas = U(68);

    MoveWindow(g.champ_nom, x, y, large, U(30), TRUE);           y += pas;
    MoveWindow(g.champ_tel, x, y, large, U(30), TRUE);           y += pas;
    MoveWindow(g.champ_email, x, y, large, U(30), TRUE);         y += pas;
    MoveWindow(g.champ_adresse, x, y, large, U(30), TRUE);
}

/* Hauteur d'une ligne de la liste (pixels) et hauteur de la zone de liste. */
#define H_LIGNE 52
#define ENTETE_LISTE 84

/* Positionne les champs a la creation de la fenetre (dpi connu a ce moment) */
static void maj_echelle(HWND hwnd)
{
    HDC dc = GetDC(hwnd);
    if (dc) {
        int dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(hwnd, dc);
        if (dpi > 0) g_echelle = (double)dpi / 96.0;
    }
}

/* Place le champ de recherche en haut de la liste. */
static void placer_recherche(void)
{
    MoveWindow(g.champ_recherche, g.r_liste.left + U(14), g.r_liste.top + U(50),
               g.r_liste.right - g.r_liste.left - U(28), U(28), TRUE);
}

/* --- Remplissage des champs -------------------------------------------- */

static void vider_champs(void)
{
    SetWindowTextW(g.champ_nom, L"");
    SetWindowTextW(g.champ_tel, L"");
    SetWindowTextW(g.champ_email, L"");
    SetWindowTextW(g.champ_adresse, L"");
}

static void afficher_contact(const Contact *c)
{
    if (!c) { vider_champs(); return; }
    SetWindowTextW(g.champ_nom, c->nom);
    SetWindowTextW(g.champ_tel, c->telephone);
    SetWindowTextW(g.champ_email, c->email);
    SetWindowTextW(g.champ_adresse, c->adresse);
}

/* --- Liste des contacts ------------------------------------------------- */

/* Cherche la sous-chaine aiguille dans texte (insensible a la casse pour
 * l'ASCII). Rend 1 si trouvee. */
static int contient_texte(const wchar_t *texte, const wchar_t *aiguille)
{
    size_t n = wcslen(aiguille), i, j;
    if (n == 0) return 1;
    for (i = 0; texte[i]; ++i) {
        for (j = 0; j < n; ++j) {
            wchar_t a = texte[i + j], b = aiguille[j];
            if (a >= L'A' && a <= L'Z') a += 32;
            if (b >= L'A' && b <= L'Z') b += 32;
            if (a != b) break;
        }
        if (j == n) return 1;
    }
    return 0;
}

/* Indice dans la liste du contact situe a la hauteur y (dans r_liste), ou -1.
 * On tient compte du filtre de recherche et du defilement. */
static int contact_sous_la_souris(int y)
{
    int nb = 0, i;
    int ligne = (y - (g.r_liste.top + U(ENTETE_LISTE)) + g.y_defilement) /
                U(H_LIGNE);
    const Contact *liste = donnees_liste(&nb);
    int vue = 0;
    (void)liste;
    if (ligne < 0) return -1;
    for (i = 0; i < nb; ++i) {
        const Contact *c = &liste[i];
        if (g.recherche[0] && !contient_texte(c->nom, g.recherche)) continue;
        if (vue == ligne) return c->id;
        ++vue;
    }
    return -1;
}

/* Contact d'indice affiche "ligne" (0 = premier de la liste filtree). */
static const Contact *contact_de_ligne(int ligne)
{
    int nb = 0, i, vue = 0;
    const Contact *liste = donnees_liste(&nb);
    for (i = 0; i < nb; ++i) {
        const Contact *c = &liste[i];
        if (g.recherche[0] && !contient_texte(c->nom, g.recherche)) continue;
        if (vue == ligne) return c;
        ++vue;
    }
    return NULL;
}

/* Nombre de contacts affiches (apres filtre de recherche). */
static int nb_affiches(void)
{
    int nb = 0, i, n = 0;
    const Contact *liste = donnees_liste(&nb);
    for (i = 0; i < nb; ++i) {
        if (g.recherche[0] && !contient_texte(liste[i].nom, g.recherche)) continue;
        ++n;
    }
    return n;
}

/* --- Dessin des parties -------------------------------------------------- */

/* Dessine la liste des contacts dans son rectangle. */
static void dessiner_liste(HDC dc)
{
    RECT r = g.r_liste;
    int nb = 0, i, n_aff = 0, y;
    const Contact *liste = donnees_liste(&nb);
    wchar_t ligne[64];

    remplir_arrondi(dc, r, U(14), C_PANNEAU);

    SetRect(&r, r.left + U(16), r.top + U(14), r.right - U(16), r.top + U(40));
    texte(dc, r, L"CARNET D'ADRESSES", C_TEXTE_DOUX, g.font_petit, 0, 1);

    SetRect(&r, g.r_liste.left + U(16), g.r_liste.top + U(88),
            g.r_liste.right - U(16), g.r_liste.top + U(112));
    swprintf_s(ligne, 64, L"%d contact%s", nb_affiches(), nb_affiches() > 1 ? L"s" : L"");
    texte(dc, r, ligne, C_TEXTE_DOUX, g.font_petit, 0, 1);

    /* zone de la liste (sous la recherche) */
    SetRect(&r, g.r_liste.left + U(8), g.r_liste.top + U(128),
            g.r_liste.right - U(8), g.r_liste.bottom - U(8));
    IntersectClipRect(dc, r.left, r.top, r.right, r.bottom);

    y = r.top - g.y_defilement;
    for (i = 0; i < nb; ++i) {
        const Contact *c = &liste[i];
        RECT ligne_r;
        if (g.recherche[0] && !contient_texte(c->nom, g.recherche)) continue;
        SetRect(&ligne_r, r.left, y, r.right, y + U(H_LIGNE) - U(4));
        if (c->id == g.id_selectionne) {
            remplir_arrondi(dc, ligne_r, U(10), C_PANNEAU2);
        }
        {
            RECT t = ligne_r;
            t.left += U(12);
            t.right -= U(10);
            InflateRect(&t, 0, -U(8));
            /* pastille avec l'initiale du nom */
            {
                RECT pastille = { t.left, t.top + U(2), t.left + U(28), t.top + U(30) };
                remplir_arrondi(dc, pastille, U(14), C_ACCENT);
                texte(dc, pastille, (wchar_t[2]){ c->nom[0], 0 }, C_TEXTE,
                      g.font_gras, 1, 1);
            }
            t.left += U(38);
            {
                RECT haut = t, bas = t;
                haut.bottom = t.top + U(18);
                bas.top = t.top + U(18);
                texte(dc, haut, c->nom, C_TEXTE, g.font_gras, 0, 1);
                texte(dc, bas, c->telephone[0] ? c->telephone : L"Pas de telephone",
                      C_TEXTE_DOUX, g.font_petit, 0, 1);
            }
        }
        y += U(H_LIGNE);
        ++n_aff;
    }
    SelectClipRgn(dc, NULL);

    if (n_aff == 0) {
        RECT vide = r;
        vide.top = g.r_liste.top + U(180);
        texte(dc, vide, nb == 0 ? L"Aucun contact.\nCliquez sur \u00ab Nouveau \u00bb."
                                : L"Aucun resultat pour cette recherche.",
              C_TEXTE_DOUX, g.font_petit, 1, 1);
    }
}

/* Dessine la fiche du contact (panneau de droite). */
static void dessiner_fiche(HDC dc)
{
    RECT r = g.r_fiche, t;
    remplir_arrondi(dc, r, U(14), C_PANNEAU);

    t = r;
    t.left += U(26); t.top += U(18); t.right -= U(26); t.bottom = t.top + U(26);
    texte(dc, t, g.id_selectionne ? L"MODIFIER LE CONTACT" : L"NOUVEAU CONTACT",
          C_TEXTE_DOUX, g.font_petit, 0, 1);

    /* invites des champs */
    {
        static const wchar_t *invites[4] = {
            L"Nom complet *", L"Telephone", L"Adresse e-mail", L"Adresse postale"
        };
        int i, y = r.top + U(48);
        for (i = 0; i < 4; ++i) {
            RECT lr = { r.left + U(26), y, r.right - U(26), y + U(20) };
            texte(dc, lr, invites[i], C_TEXTE_DOUX, g.font_petit, 0, 1);
            y += U(68);
        }
    }
}

/* Dessine un bouton (fond, contour, texte centre) et rend 1 s'il est survole. */
static void dessiner_bouton(HDC dc, RECT r, const wchar_t *label, COLORREF fond,
                            COLORREF fond_survol, COLORREF couleur_texte, int id)
{
    int surv = (g.survol == id);
    remplir_arrondi(dc, r, U(10), surv ? fond_survol : fond);
    texte(dc, r, label, couleur_texte, g.font_gras, 1, 1);
}

/* Dessine la barre du haut : titre, sous-titre, bouton Peripheriques. */
static void dessiner_entete(HDC dc)
{
    RECT t = g.r_entete;
    SetRect(&t, g.r_entete.left, g.r_entete.top, g.r_btn_periph.left - U(20),
            g.r_entete.top + U(30));
    texte(dc, t, L"Carnet de contacts", C_TEXTE, g.font_titre, 0, 1);
    SetRect(&t, g.r_entete.left, g.r_entete.top + U(30),
            g.r_btn_periph.left - U(20), g.r_entete.top + U(50));
    texte(dc, t, L"CNDCI \u00b7 gerer, rechercher et enregistrer vos contacts",
          C_TEXTE_DOUX, g.font_petit, 0, 1);

    dessiner_bouton(dc, g.r_btn_periph, L"  Peripheriques connectes",
                    g.periph_visible ? C_ACCENT : C_PANNEAU,
                    g.periph_visible ? RGB(106, 146, 255) : C_PANNEAU2,
                    C_TEXTE, ID_BTN_PERIPHERIQUES);
}

/* Dessine le pied : nombre de contacts et boutons d'action. */
static void dessiner_pied(HDC dc)
{
    RECT t = g.r_pied;
    t.right = g.r_btn_nouveau.left - U(20);
    texte(dc, t, L"Les contacts sont enregistres automatiquement sur ce PC.",
          C_TEXTE_DOUX, g.font_petit, 0, 1);

    dessiner_bouton(dc, g.r_btn_nouveau, L"+  Nouveau", C_PANNEAU, C_PANNEAU2,
                    C_TEXTE, ID_BTN_NOUVEAU);
    dessiner_bouton(dc, g.r_btn_enregistrer, L"Enregistrer",
                    C_ACCENT, RGB(106, 146, 255), C_TEXTE, ID_BTN_ENREGISTRER);
    dessiner_bouton(dc, g.r_btn_supprimer, L"Supprimer",
                    g.id_selectionne ? C_DANGER : C_PANNEAU,
                    RGB(240, 106, 106), C_TEXTE, ID_BTN_SUPPRIMER);
}

/* --- Panneau des peripheriques ------------------------------------------ */

/* Regroupe la liste des peripheriques par categorie pour un affichage propre. */
static int comparer_categorie(const void *a, const void *b)
{
    const Peripherique *p = (const Peripherique *)a, *q = (const Peripherique *)b;
    int c = _wcsicmp(p->categorie, q->categorie);
    if (c != 0) return c;
    return _wcsicmp(p->nom, q->nom);
}

/* Affiche le panneau : titre, nombre d'appareils, liste groupee par categorie. */
static void dessiner_peripheriques(HDC dc)
{
    ListePeripheriques lp;
    RECT r = g.r_periph, t;
    wchar_t titre[96];
    int i, y;
    wchar_t cat_courante[64] = L"";

    remplir_arrondi(dc, r, U(14), C_PANNEAU);
    SetRect(&r, r.left, r.top, r.right, r.bottom);

    if (!peripheriques_lister(&lp)) {
        SetRect(&t, r.left + U(20), r.top + U(20), r.right - U(20), r.top + U(60));
        texte(dc, t, L"Impossible de lire la liste des peripheriques.",
              C_DANGER, g.font_gras, 0, 1);
        return;
    }
    if (lp.nb > 1) {
        qsort(lp.items, (size_t)lp.nb, sizeof(Peripherique), comparer_categorie);
    }

    SetRect(&t, r.left + U(20), r.top + U(18), r.right - U(20), r.top + U(44));
    texte(dc, t, L"PERIPHERIQUES CONNECTES", C_TEXTE_DOUX, g.font_petit, 0, 1);

    swprintf_s(titre, 96, L"%d appareil%s detecte%s", lp.nb,
               lp.nb > 1 ? L"s" : L"", lp.nb > 1 ? L"s" : L"");
    SetRect(&t, r.left + U(20), r.top + U(44), r.right - U(20), r.top + U(70));
    texte(dc, t, titre, C_TEXTE, g.font_gras, 0, 1);

    /* bouton Fermer */
    SetRect(&t, r.right - U(106), r.top + U(16), r.right - U(20), r.top + U(44));
    dessiner_bouton(dc, t, L"Fermer", C_PANNEAU2, C_BORDURE, C_TEXTE,
                    ID_BTN_FERMER_PERIPH);

    /* liste */
    SetRect(&t, r.left + U(8), r.top + U(82), r.right - U(8), r.bottom - U(10));
    IntersectClipRect(dc, t.left, t.top, t.right, t.bottom);
    y = t.top + U(6);
    for (i = 0; i < lp.nb; ++i) {
        const Peripherique *p = &lp.items[i];
        RECT lr, ligne_nom, ligne_fab;
        if (_wcsicmp(p->categorie, cat_courante) != 0) {
            RECT ct = { t.left + U(12), y, t.right - U(12), y + U(24) };
            wcsncpy_s(cat_courante, 64, p->categorie, _TRUNCATE);
            if (y + U(28) > t.top) texte(dc, ct, p->categorie, C_ACCENT,
                                         g.font_petit, 0, 1);
            y += U(28);
        }
        if (y < t.bottom) {
            SetRect(&lr, t.left + U(8), y, t.right - U(8), y + U(40));
            remplir_arrondi(dc, lr, U(8), C_PANNEAU2);
            /* pastille verte = connecte */
            {
                RECT dot = { lr.left + U(14), lr.top + U(15),
                             lr.left + U(24), lr.top + U(25) };
                remplir_arrondi(dc, dot, U(10), C_VERT);
            }
            ligne_nom = lr; ligne_nom.left += U(36); ligne_nom.right -= U(10);
            ligne_nom.top += U(4); ligne_nom.bottom = ligne_nom.top + U(18);
            texte(dc, ligne_nom, p->nom, C_TEXTE, g.font_gras, 0, 1);
            ligne_fab = ligne_nom;
            ligne_fab.top += U(18); ligne_fab.bottom += U(18);
            texte(dc, ligne_fab, p->fabricant[0] ? p->fabricant : L"Fabricant inconnu",
                  C_TEXTE_DOUX, g.font_petit, 0, 1);
        }
        y += U(44);
    }
    SelectClipRgn(dc, NULL);
    peripheriques_liberer(&lp);
}

/* --- Actions ------------------------------------------------------------- */

static void rafraichir(void)
{
    InvalidateRect(g.hwnd, NULL, FALSE);
}

/* Boite de message simple (information ou erreur). */
static void message(const wchar_t *texte, const wchar_t *titre, UINT icone)
{
    MessageBoxW(g.hwnd, texte, titre, MB_OK | icone);
}

/* Nouveau contact : on vide la fiche et le focus va sur le nom. */
static void action_nouveau(void)
{
    g.id_selectionne = 0;
    vider_champs();
    g.periph_visible = 0;
    SetFocus(g.champ_nom);
    rafraichir();
}

/* Enregistre la fiche : ajout si aucun contact selectionne, sinon modification.
 * Le nom est obligatoire ; l'e-mail, s'il est rempli, doit contenir un @. */
static void action_enregistrer(void)
{
    Contact c;
    wchar_t nom[CONTACT_NOM_MAX + 1], email[CONTACT_EMAIL_MAX + 1];

    GetWindowTextW(g.champ_nom, nom, CONTACT_NOM_MAX + 1);
    GetWindowTextW(g.champ_email, email, CONTACT_EMAIL_MAX + 1);

    if (nom[0] == 0) {
        message(L"Le nom du contact est obligatoire.", L"Champ manquant",
                MB_ICONWARNING);
        SetFocus(g.champ_nom);
        return;
    }
    if (email[0] != 0 && wcschr(email, L'@') == NULL) {
        message(L"L'adresse e-mail n'est pas valide (il manque un \u00ab @ \u00bb).",
                L"Adresse e-mail", MB_ICONWARNING);
        SetFocus(g.champ_email);
        return;
    }

    memset(&c, 0, sizeof(c));
    c.id = g.id_selectionne;
    GetWindowTextW(g.champ_nom, c.nom, CONTACT_NOM_MAX + 1);
    GetWindowTextW(g.champ_tel, c.telephone, CONTACT_TELEPHONE_MAX + 1);
    GetWindowTextW(g.champ_email, c.email, CONTACT_EMAIL_MAX + 1);
    GetWindowTextW(g.champ_adresse, c.adresse, CONTACT_ADRESSE_MAX + 1);

    if (g.id_selectionne == 0) {
        int id = donnees_ajouter(&c);
        if (id == 0) {
            message(L"Le contact n'a pas pu etre ajoute (memoire insuffisante).",
                    L"Erreur", MB_ICONERROR);
            return;
        }
        g.id_selectionne = id;
    } else if (!donnees_modifier(&c)) {
        message(L"Le contact n'a pas pu etre modifie.", L"Erreur", MB_ICONERROR);
        return;
    }

    if (!donnees_enregistrer()) {
        message(L"Le contact est a jour, mais le fichier n'a pas pu etre ecrit.\n"
                L"Verifiez les droits d'ecriture sur %APPDATA%.",
                L"Enregistrement", MB_ICONWARNING);
    }
    rafraichir();
}

/* Supprime le contact selectionne, apres confirmation. */
static void action_supprimer(void)
{
    if (!g.id_selectionne) return;
    if (MessageBoxW(g.hwnd,
                    L"Supprimer definitivement ce contact ?",
                    L"Confirmer la suppression",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    donnees_supprimer(g.id_selectionne);
    g.id_selectionne = 0;
    vider_champs();
    donnees_enregistrer();
    rafraichir();
}

/* Selectionne le contact d'identifiant id et remplit la fiche. */
static void selectionner(int id)
{
    int nb = 0, i;
    const Contact *liste = donnees_liste(&nb);
    for (i = 0; i < nb; ++i) {
        if (liste[i].id == id) {
            g.id_selectionne = id;
            afficher_contact(&liste[i]);
            rafraichir();
            return;
        }
    }
}

/* Affiche / masque les champs de saisie selon l'onglet actif. */
static void maj_visibilite_champs(void)
{
    int montre = !g.periph_visible;
    ShowWindow(g.champ_nom, montre ? SW_SHOW : SW_HIDE);
    ShowWindow(g.champ_tel, montre ? SW_SHOW : SW_HIDE);
    ShowWindow(g.champ_email, montre ? SW_SHOW : SW_HIDE);
    ShowWindow(g.champ_adresse, montre ? SW_SHOW : SW_HIDE);
    ShowWindow(g.champ_recherche, montre ? SW_SHOW : SW_HIDE);
}

/* --- Procedure de fenetre ----------------------------------------------- */

static LRESULT CALLBACK procedure_fenetre(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        HDC dc = GetDC(hwnd);
        int dpi = GetDeviceCaps(dc, LOGPIXELSY);
        ReleaseDC(hwnd, dc);
        g.hwnd = hwnd;
        maj_echelle(hwnd);            /* l'echelle suit le DPI de l'ecran */

        /* Polices : "Segoe UI" (police moderne de Windows), en 3 tailles */
        g.font = CreateFontW(-MulDiv(10, dpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                             DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                             L"Segoe UI");
        g.font_gras = CreateFontW(-MulDiv(10, dpi, 72), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0,
                                  DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                                  L"Segoe UI");
        g.font_titre = CreateFontW(-MulDiv(19, dpi, 72), 0, 0, 0, FW_BOLD, 0, 0, 0,
                                   DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                                   L"Segoe UI");
        g.font_petit = CreateFontW(-MulDiv(9, dpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                   DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                                   L"Segoe UI");

        g.champ_nom = creer_champ(hwnd, ID_CHAMP_NOM, L"", CONTACT_NOM_MAX);
        g.champ_tel = creer_champ(hwnd, ID_CHAMP_TEL, L"", CONTACT_TELEPHONE_MAX);
        g.champ_email = creer_champ(hwnd, ID_CHAMP_EMAIL, L"", CONTACT_EMAIL_MAX);
        g.champ_adresse = creer_champ(hwnd, ID_CHAMP_ADRESSE, L"", CONTACT_ADRESSE_MAX);
        g.champ_recherche = creer_champ(hwnd, ID_CHAMP_RECHERCHE, L"", 79);
        return 0;
    }
    case WM_SIZE:
        /* WM_SIZE donne des pixels physiques ; la mise en page est calculee
         * en unites logiques (96 dpi) puis agrandie par U(). */
        calculer_rects((int)(LOWORD(lParam) / g_echelle + 0.5),
                       (int)(HIWORD(lParam) / g_echelle + 0.5));
        placer_champs();
        placer_recherche();
        maj_visibilite_champs();
        rafraichir();
        return 0;

    case WM_ERASEBKGND: {
        HDC dc = (HDC)wParam;
        RECT r;
        GetClientRect(hwnd, &r);
        remplir(dc, r, C_FOND);
        return 1;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        int larg, haut;
        RECT cr;

        GetClientRect(hwnd, &cr);
        larg = cr.right; haut = cr.bottom;

        /* double tampon : on dessine sur une image, puis on l'affiche d'un coup
         * (pas de scintillement pendant le redimensionnement) */
        {
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, larg, haut);
            HGDIOBJ ancien = SelectObject(mem, bmp);

            remplir(mem, cr, C_FOND);
            dessiner_entete(mem);
            if (g.periph_visible) {
                dessiner_peripheriques(mem);
            } else {
                dessiner_liste(mem);
                dessiner_fiche(mem);
            }
            dessiner_pied(mem);

            BitBlt(dc, 0, 0, larg, haut, mem, 0, 0, SRCCOPY);
            SelectObject(mem, ancien);
            DeleteObject(bmp);
            DeleteDC(mem);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLOREDIT: {
        /* fond sombre des champs de saisie (pinceau cree une seule fois) */
        static HBRUSH pinceau_champ = NULL;
        HDC dc = (HDC)wParam;
        if (!pinceau_champ) pinceau_champ = CreateSolidBrush(C_PANNEAU2);
        SetTextColor(dc, C_TEXTE);
        SetBkColor(dc, C_PANNEAU2);
        return (LRESULT)pinceau_champ;
    }
    case WM_MOUSEMOVE: {
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam), avant = g.survol;
        g.survol = 0;
        if (contient(g.r_btn_nouveau, x, y)) g.survol = ID_BTN_NOUVEAU;
        else if (contient(g.r_btn_enregistrer, x, y)) g.survol = ID_BTN_ENREGISTRER;
        else if (contient(g.r_btn_supprimer, x, y) && g.id_selectionne)
            g.survol = ID_BTN_SUPPRIMER;
        else if (contient(g.r_btn_periph, x, y)) g.survol = ID_BTN_PERIPHERIQUES;
        if (avant != g.survol) rafraichir();
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);

        if (contient(g.r_btn_periph, x, y)) {
            g.periph_visible = !g.periph_visible;
            maj_visibilite_champs();
            rafraichir();
            return 0;
        }
        if (g.periph_visible) {
            RECT t;
            SetRect(&t, g.r_periph.right - U(106), g.r_periph.top + U(16),
                    g.r_periph.right - U(20), g.r_periph.top + U(44));
            if (contient(t, x, y)) {
                g.periph_visible = 0;
                maj_visibilite_champs();
                rafraichir();
            }
            return 0;
        }
        if (contient(g.r_btn_nouveau, x, y)) { action_nouveau(); return 0; }
        if (contient(g.r_btn_enregistrer, x, y)) { action_enregistrer(); return 0; }
        if (contient(g.r_btn_supprimer, x, y)) { action_supprimer(); return 0; }

        if (contient(g.r_liste, x, y)) {
            int id = contact_sous_la_souris(y);
            if (id > 0) selectionner(id);
        }
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (g.periph_visible) return 0;
        /* defilement de la liste : molette de 120 = 1 cran = 3 lignes */
        {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            int total = U(H_LIGNE) * nb_affiches() -
                        (g.r_liste.bottom - g.r_liste.top - U(140));
            if (total < 0) total = 0;
            g.y_defilement -= (delta / 120) * U(H_LIGNE);
            if (g.y_defilement < 0) g.y_defilement = 0;
            if (g.y_defilement > total) g.y_defilement = total;
            rafraichir();
        }
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE && g.periph_visible) {
            g.periph_visible = 0;
            maj_visibilite_champs();
            rafraichir();
        }
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == ID_CHAMP_RECHERCHE && (code == EN_CHANGE)) {
            GetWindowTextW(g.champ_recherche, g.recherche, 80);
            g.y_defilement = 0;
            rafraichir();
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* --- Creation de la fenetre --------------------------------------------- */

HWND interface_creer(HINSTANCE instance, int nCmdShow)
{
    WNDCLASSEXW wc;
    HWND hwnd;
    RECT r;
    HDC ecran = GetDC(NULL);
    int dpi_systeme = GetDeviceCaps(ecran, LOGPIXELSY);
    int larg, haut;
    ReleaseDC(NULL, ecran);

    /* Taille de depart : 1120 x 660 unites logiques, agrandie au DPI reel. */
    if (dpi_systeme <= 0) dpi_systeme = 96;
    larg = MulDiv(1120, dpi_systeme, 96);
    haut = MulDiv(660, dpi_systeme, 96);
    SetRect(&r, 0, 0, larg, haut);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = procedure_fenetre;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(IDC_ARROW));
    wc.hIcon = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                                 0, 0, LR_DEFAULTSIZE);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"CarnetContactsCNDCI";
    RegisterClassExW(&wc);

    /* taille de la fenetre ajustee pour que le client fasse 1120 x 660 */
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    hwnd = CreateWindowExW(0, wc.lpszClassName, L"Carnet de contacts - CNDCI",
                           WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top,
                           NULL, NULL, instance, NULL);
    if (!hwnd) return NULL;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    return hwnd;
}
