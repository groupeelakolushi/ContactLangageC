/* donnees.h - carnet d'adresses : modele et stockage.
 *
 * Les contacts vivent dans un fichier texte (une ligne = un contact, champs
 * separes par une tabulation), ecrit dans le dossier de donnees de
 * l'utilisateur : %APPDATA%\CarnetDeContacts\contacts.tsv
 */
#ifndef DONNEES_H
#define DONNEES_H

#include <windows.h>

/* Longueurs maximales (en caracteres, sans le zero terminal). */
#define CONTACT_NOM_MAX       80
#define CONTACT_TELEPHONE_MAX 32
#define CONTACT_EMAIL_MAX     120
#define CONTACT_ADRESSE_MAX   200

typedef struct Contact {
    int     id;                           /* identifiant unique, > 0 */
    wchar_t nom[CONTACT_NOM_MAX + 1];
    wchar_t telephone[CONTACT_TELEPHONE_MAX + 1];
    wchar_t email[CONTACT_EMAIL_MAX + 1];
    wchar_t adresse[CONTACT_ADRESSE_MAX + 1];
} Contact;

/* Charge le carnet depuis le disque. Rend le nombre de contacts, ou -1 si le
 * fichier est illisible (le carnet est alors vide, pas perdu). */
int donnees_charger(void);

/* Liste du carnet (lecture seule). *nb recoit le nombre de contacts. */
const Contact *donnees_liste(int *nb);

/* Ajoute un contact. Rend l'identifiant attribue, ou 0 (nom vide / memoire). */
int donnees_ajouter(const Contact *c);

/* Met a jour le contact d'identifiant c->id. Rend 1 si trouve, 0 sinon. */
int donnees_modifier(const Contact *c);

/* Supprime un contact. Rend 1 si trouve, 0 sinon. */
int donnees_supprimer(int id);

/* Ecrit tout le carnet dans le fichier. Rend 1 en cas de succes. */
int donnees_enregistrer(void);

/* Chemin complet du fichier de donnees. */
const wchar_t *donnees_chemin(void);

#endif /* DONNEES_H */
