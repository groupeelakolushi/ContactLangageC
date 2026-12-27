/* donnees.c - stockage du carnet d'adresses dans un fichier texte.
 *
 * Format : une ligne par contact, champs separes par une tabulation :
 *     id <TAB> nom <TAB> telephone <TAB> email <TAB> adresse
 * Les tabulations et retours a la ligne saisis dans un champ sont remplaces
 * par un espace, pour ne jamais casser la structure du fichier.
 * Ecrit en UTF-8 dans %APPDATA%\CarnetDeContacts\contacts.tsv
 */
#include "donnees.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static Contact *g_contacts = NULL;
static int      g_nb = 0;
static int      g_capacite = 0;
static int      g_prochain_id = 1;
static wchar_t  g_chemin[MAX_PATH] = L"";

/* --- Aides texte -------------------------------------------------------- */

static void copier(wchar_t *dst, size_t taille, const wchar_t *src)
{
    if (taille == 0) return;
    if (!src) { dst[0] = 0; return; }
    wcsncpy_s(dst, taille, src, _TRUNCATE);
}

/* Remplace tabulation / CR / LF par un espace, retire les espaces aux
 * extremites. Rend 0 si la valeur nettoyee est vide. */
static int nettoyer(wchar_t *dst, size_t taille, const wchar_t *src)
{
    size_t i = 0, debut = 0, fin, len;
    if (!src) { dst[0] = 0; return 0; }
    for (; *src && i + 1 < taille; ++src) {
        wchar_t c = *src;
        if (c == L'\t' || c == L'\r' || c == L'\n') c = L' ';
        dst[i++] = c;
    }
    dst[i] = 0;
    while (dst[debut] == L' ') ++debut;
    fin = i;
    while (fin > debut && dst[fin - 1] == L' ') --fin;
    len = fin - debut;
    if (debut > 0) memmove(dst, dst + debut, len * sizeof(wchar_t));
    dst[len] = 0;
    return dst[0] != 0;
}

/* Reserve la place pour un contact de plus. Rend 1 si OK. */
static int reserver(void)
{
    int nouvelle;
    Contact *p;
    if (g_nb < g_capacite) return 1;
    nouvelle = g_capacite ? g_capacite * 2 : 16;
    p = (Contact *)realloc(g_contacts, (size_t)nouvelle * sizeof(Contact));
    if (!p) return 0;
    g_contacts = p;
    g_capacite = nouvelle;
    return 1;
}

/* Tri alphabetique sur le nom, insensible a la casse. */
static int comparer_noms(const void *a, const void *b)
{
    return _wcsicmp(((const Contact *)a)->nom, ((const Contact *)b)->nom);
}

static void trier(void)
{
    if (g_nb > 1) qsort(g_contacts, (size_t)g_nb, sizeof(Contact), comparer_noms);
}

/* --- Chemin et lecture -------------------------------------------------- */

const wchar_t *donnees_chemin(void)
{
    if (g_chemin[0] == 0) {
        wchar_t dossier[MAX_PATH];
        if (GetEnvironmentVariableW(L"APPDATA", dossier, MAX_PATH) == 0) {
            GetTempPathW(MAX_PATH, dossier);        /* repli si APPDATA absent */
        }
        swprintf_s(g_chemin, MAX_PATH, L"%ls\\CarnetDeContacts", dossier);
        CreateDirectoryW(g_chemin, NULL);           /* deja present : sans effet */
        swprintf_s(g_chemin, MAX_PATH,
                   L"%ls\\CarnetDeContacts\\contacts.tsv", dossier);
    }
    return g_chemin;
}

/* Decoupe une ligne en champs autour des tabulations. Modifie la ligne. */
static void decouper(wchar_t *ligne, wchar_t **champs, int nb_champs)
{
    int i;
    wchar_t *p = ligne;
    for (i = 0; i < nb_champs; ++i) champs[i] = L"";
    for (i = 0; i < nb_champs && p; ++i) {
        wchar_t *tab;
        champs[i] = p;
        tab = wcschr(p, L'\t');
        if (tab) { *tab = 0; p = tab + 1; } else break;
    }
}

/* Convertit un tampon UTF-8 en texte UTF-16 (a liberer avec free). */
static wchar_t *vers_utf16(const char *brut)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, brut, -1, NULL, 0);
    wchar_t *texte;
    if (n <= 0) return NULL;
    texte = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
    if (texte) MultiByteToWideChar(CP_UTF8, 0, brut, -1, texte, n);
    return texte;
}

/* Lit le fichier entier en memoire (texte UTF-8, termine par 0). */
static char *lire_fichier(const wchar_t *chemin)
{
    FILE *f = NULL;
    char *brut = NULL;
    __int64 taille = 0;

    if (_wfopen_s(&f, chemin, L"rb") != 0 || !f) return NULL;
    if (_fseeki64(f, 0, SEEK_END) == 0) taille = _ftelli64(f);
    if (taille > 0 && taille < 16 * 1024 * 1024) {
        rewind(f);
        brut = (char *)malloc((size_t)taille + 1);
        if (brut) {
            size_t lu = fread(brut, 1, (size_t)taille, f);
            brut[lu] = 0;
        }
    }
    fclose(f);
    return brut;
}

int donnees_charger(void)
{
    char *brut = lire_fichier(donnees_chemin());
    wchar_t *texte, *suite = NULL, *ligne;
    int resultat = 0;

    /* Recharger remplace le carnet en memoire (on ne double pas les contacts). */
    g_nb = 0;
    g_prochain_id = 1;

    if (!brut) return 0;                     /* premier lancement : carnet vide */
    texte = vers_utf16(brut);
    free(brut);
    if (!texte) return -1;
    if (texte[0] == 0xFEFF) memmove(texte, texte + 1, wcslen(texte) * sizeof(wchar_t));

    for (ligne = wcstok_s(texte, L"\r\n", &suite); ligne;
         ligne = wcstok_s(NULL, L"\r\n", &suite)) {
        wchar_t *champs[5];
        Contact *c;
        decouper(ligne, champs, 5);
        if (champs[0][0] == 0 || champs[1][0] == 0) continue;   /* vide / sans nom */
        if (!reserver()) { resultat = -1; break; }
        c = &g_contacts[g_nb];
        memset(c, 0, sizeof(*c));
        c->id = _wtoi(champs[0]);
        if (c->id <= 0) c->id = g_prochain_id;
        copier(c->nom, CONTACT_NOM_MAX + 1, champs[1]);
        copier(c->telephone, CONTACT_TELEPHONE_MAX + 1, champs[2]);
        copier(c->email, CONTACT_EMAIL_MAX + 1, champs[3]);
        copier(c->adresse, CONTACT_ADRESSE_MAX + 1, champs[4]);
        if (c->id >= g_prochain_id) g_prochain_id = c->id + 1;
        g_nb++;
    }
    free(texte);
    trier();
    return resultat;
}

/* --- Consultation et modifications ------------------------------------- */

const Contact *donnees_liste(int *nb)
{
    if (nb) *nb = g_nb;
    return g_contacts;
}

static int indice_de(int id)
{
    int i;
    for (i = 0; i < g_nb; ++i) {
        if (g_contacts[i].id == id) return i;
    }
    return -1;
}

int donnees_ajouter(const Contact *c)
{
    Contact *dst;
    if (!c || !reserver()) return 0;
    dst = &g_contacts[g_nb];
    memset(dst, 0, sizeof(*dst));
    if (!nettoyer(dst->nom, CONTACT_NOM_MAX + 1, c->nom)) return 0;  /* nom obligatoire */
    nettoyer(dst->telephone, CONTACT_TELEPHONE_MAX + 1, c->telephone);
    nettoyer(dst->email, CONTACT_EMAIL_MAX + 1, c->email);
    nettoyer(dst->adresse, CONTACT_ADRESSE_MAX + 1, c->adresse);
    dst->id = g_prochain_id++;
    g_nb++;
    trier();
    return dst->id;
}

int donnees_modifier(const Contact *c)
{
    int i;
    Contact copie;
    Contact *dst;
    if (!c) return 0;
    i = indice_de(c->id);
    if (i < 0) return 0;

    /* On prepare le contact nettoye a part : si le nom est vide, le contact
     * enregistre n'est pas abime. */
    memset(&copie, 0, sizeof(copie));
    copie.id = c->id;
    if (!nettoyer(copie.nom, CONTACT_NOM_MAX + 1, c->nom)) return 0;
    nettoyer(copie.telephone, CONTACT_TELEPHONE_MAX + 1, c->telephone);
    nettoyer(copie.email, CONTACT_EMAIL_MAX + 1, c->email);
    nettoyer(copie.adresse, CONTACT_ADRESSE_MAX + 1, c->adresse);

    dst = &g_contacts[i];
    *dst = copie;
    trier();
    return 1;
}

int donnees_supprimer(int id)
{
    int i = indice_de(id);
    if (i < 0) return 0;
    if (i < g_nb - 1) {
        memmove(&g_contacts[i], &g_contacts[i + 1],
                (size_t)(g_nb - i - 1) * sizeof(Contact));
    }
    g_nb--;
    return 1;
}

/* --- Ecriture ----------------------------------------------------------- */

/* Conversion UTF-16 -> UTF-8 ; rend un tampon a liberer avec free(), ou NULL. */
static char *vers_utf8(const wchar_t *texte)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, texte, -1, NULL, 0, NULL, NULL);
    char *out;
    if (n <= 0) return NULL;
    out = (char *)malloc((size_t)n);
    if (out) WideCharToMultiByte(CP_UTF8, 0, texte, -1, out, n, NULL, NULL);
    return out;
}

int donnees_enregistrer(void)
{
    const wchar_t *chemin = donnees_chemin();
    wchar_t tempo[MAX_PATH];
    wchar_t *ligne;
    FILE *f = NULL;
    int ok = 1, i;
    const size_t taille_ligne = CONTACT_NOM_MAX + CONTACT_TELEPHONE_MAX +
                                CONTACT_EMAIL_MAX + CONTACT_ADRESSE_MAX + 64;

    /* On ecrit un fichier temporaire puis on le renomme : une coupure pendant
     * l'ecriture ne detruit pas le carnet existant. */
    swprintf_s(tempo, MAX_PATH, L"%ls.tmp", chemin);
    if (_wfopen_s(&f, tempo, L"wb") != 0 || !f) return 0;

    if (g_nb > 0) fputs("\xEF\xBB\xBF", f);     /* BOM : Notepad reconnait l'UTF-8 */

    ligne = (wchar_t *)malloc(taille_ligne * sizeof(wchar_t));
    if (!ligne) ok = 0;

    for (i = 0; ok && i < g_nb; ++i) {
        const Contact *c = &g_contacts[i];
        char *utf8;
        size_t n;
        swprintf_s(ligne, taille_ligne, L"%d\t%ls\t%ls\t%ls\t%ls\r\n",
                   c->id, c->nom, c->telephone, c->email, c->adresse);
        utf8 = vers_utf8(ligne);
        if (!utf8) { ok = 0; break; }
        n = strlen(utf8);
        if (fwrite(utf8, 1, n, f) != n) ok = 0;
        free(utf8);
    }
    free(ligne);
    if (fclose(f) != 0) ok = 0;
    if (!ok) { _wremove(tempo); return 0; }

    if (!MoveFileExW(tempo, chemin, MOVEFILE_REPLACE_EXISTING)) {
        _wremove(tempo);
        return 0;
    }
    return 1;
}
