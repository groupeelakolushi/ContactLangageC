# Carnet de contacts — CNDCI (application Windows en C)

## Objectif

Une application Windows à interface graphique, écrite en **C natif (API Win32)**,
pour gérer un carnet d'adresses :

- créer, modifier et supprimer des contacts (CRUD) ;
- rechercher un contact par son nom ;
- enregistrer les contacts automatiquement sur le PC ;
- afficher, d'un clic, la liste des **périphériques connectés** à l'ordinateur
  (claviers, souris, imprimantes, audio, réseau…).

## Consignes

> « fais de ce projet créer une application windows avec interface graphie pour gerer
> les contact, un crud, une interface moderne, ajoute aussi un bouton qui permet de
> les peripherique connecté à l'ordinateur »

## Architecture

```
main.c                  Point d'entrée (wWinMain + WinMain ANSI) : DPI, chargement, boucle de messages
src/donnees.h/.c        Carnet d'adresses : lecture/écriture dans %APPDATA%\CarnetDeContacts\contacts.tsv
src/peripheriques.h/.c  Liste des périphériques connectés (setupapi.dll chargée à l'exécution)
src/interface.h/.c      Fenêtre, dessin, clics, saisies (toute l'interface)
src/gdi_dyn.h/.c        gdi32/comctl32 chargées à l'exécution (inclus dans interface.c)
app.manifest            Manifeste : DPI par moniteur + contrôles visuels modernes
build.bat               Compilation (Visual Studio cl.exe) -> build\CarnetContacts.exe
lancer.bat              Compile si besoin puis ouvre l'application
tests.bat               Compile et lance les tests du module de données
test_donnees.c          Tests unitaires du module de données (sans fenêtre)
```

### Données

Un fichier texte UTF-8, une ligne par contact, champs séparés par une tabulation :

```
id <TAB> nom <TAB> telephone <TAB> email <TAB> adresse
```

- emplacement : `%APPDATA%\CarnetDeContacts\contacts.tsv`
  (ex. `C:\Users\<vous>\AppData\Roaming\CarnetDeContacts\contacts.tsv`) ;
- le contact est enregistré **automatiquement** après chaque ajout, modification
  ou suppression ;
- l'écriture passe par un fichier temporaire puis renommage (`MoveFileEx`) :
  une coupure pendant l'écriture ne détruit pas le carnet ;
- les tabulations et retours à la ligne saisis dans un champ sont remplacés par
  un espace : le format du fichier ne peut jamais être cassé par une saisie.

## Lancer le projet

Double-cliquer **`lancer.bat`** (compilation la première fois, puis ouverture).

À la main :

```bat
build.bat
build\CarnetContacts.exe
```

Tests du carnet (sans interface) : double-cliquer **`tests.bat`**
(compile `test_donnees.c` avec `src\donnees.c`, puis exécute les 11 vérifications).

## Décisions

- **C + API Win32, aucune dépendance externe** : le projet est en C, l'accès à
  l'ordinateur (périphériques) et l'interface native sont plus fiables sans
  bibliothèque tierce. Tout est livré dans un seul `.exe`.
- **Interface sombre et arrondie**, police Segoe UI, accent bleu : rendu moderne
  dessiné à la main avec GDI et un double tampon (pas de scintillement).
- **Mise à l'échelle DPI** : toutes les tailles sont écrites en unités logiques et
  multipliées par le facteur de l'écran (150 % sur ce PC). La fenêtre s'ouvre à
  1120 × 660 unités logiques, agrandie au DPI réel.
- **Périphériques** : `SetupDiGetClassDevs(NULL, ..., DIGCF_PRESENT | DIGCF_ALLCLASSES)`
  énumère les appareils présents ; le nom vient de `SPDRP_FRIENDLYNAME`, le
  fabricant de `SPDRP_MFG`, la catégorie de `SPDRP_CLASS` traduite en français.
  Aucun droit administrateur n'est nécessaire.
- **setupapi, gdi32 et comctl32 chargées à l'exécution** (`LoadLibrary` +
  `GetProcAddress`) : aucune option d'édition de liens à ajouter, donc la même
  source compile avec Visual Studio (build.bat), avec gcc/MinGW (GitHub Actions)
  **et** avec la commande gcc de l'atelier « Sur cet ordinateur »
  (`gcc main.c src\donnees.c src\peripheriques.c src\interface.c -Isrc -o prog.exe`,
  sans `-lgdi32`, `-lcomctl32` ni `-municode`).
  - Les fonctions Setup vivent dans `src/peripheriques.c`.
  - Les fonctions GDI et `InitCommonControls` sont dans `src/gdi_dyn.h/.c` :
    chaque nom d'API (`CreateSolidBrush`, `SelectObject`, `DrawTextW`…) est un
    pointeur résolu au démarrage par `gdi_charger()` ; `DrawTextW` vient de
    `user32.dll` (liée d'office), pas de `gdi32.dll`.
  - `src/gdi_dyn.c` est **inclus** dans `src/interface.c` (avec `GDI_DYN_INCLUS`) :
    il ne doit pas être compilé en même temps comme fichier séparé.
  - `main.c` fournit `wWinMain` (MSVC, gcc `-municode`) **et** un `WinMain` ANSI
    qui l'appelle (cas de la commande de l'atelier, sans `-municode`).
- **Sécurité** : aucune donnée sensible écrite en dur ; les chaînes reçues des
  champs sont recopiées avec `wcsncpy_s` / `swprintf_s` (bornées), jamais de
  `strcpy` ; les identifiants de contacts sont des entiers attribués par le
  programme, pas des pointeurs ; le fichier de contacts n'est jamais exécuté.
- **Fichier lisible par tous** : UTF-8 avec BOM, ouvrable avec le Bloc-notes.

## Historique

- **27/12/2026** — Demande : transformer le « Bonjour CNDCI » en application Windows
  de gestion de contacts (CRUD, interface moderne, bouton périphériques).
  Fait : modèle + stockage (`src/donnees.*`), énumération des périphériques
  (`src/peripheriques.*`), interface Win32 complète (`src/interface.*`), point
  d'entrée (`main.c`), manifeste DPI, `build.bat`, `lancer.bat`, `tests.bat`,
  tests du module de données (11 vérifications, 0 échec). Compilation avec Visual
  Studio 2022 validée (0 avertissement) ; application lancée et vérifiée par
  capture d'écran (liste, fiche, bouton Périphériques qui ouvre la liste groupée
  par catégorie). Mise à l'échelle DPI corrigée (mise en page en unités
  logiques × facteur de l'écran : 150 % sur ce PC).

- **27/12/2026** — Échec « Exécution sur GitHub » : `undefined reference to
  __imp_SetupDiGetClassDevsW` (gcc/MinGW n'a pas reçu `-lsetupapi`, la directive
  `#pragma comment(lib, ...)` n'étant lue que par MSVC). Corrigé : setupapi.dll
  est chargée à l'exécution (`LoadLibrary` + `GetProcAddress`) dans
  `src/peripheriques.c`, plus aucune dépendance à l'édition de liens ;
  `setupapi.lib` retirée de `build.bat`. GitHub : compilation + 11 tests OK.

- **27/12/2026** — Échec avec gcc de MSYS2 (« Sur cet ordinateur ») :
  `undefined reference to __imp_CreateSolidBrush` (etc.) : la commande gcc de
  l'atelier ne lie ni `gdi32` ni `comctl32`, et n'ajoute pas `-municode` (d'où
  `WinMain` manquant). Corrigé : `src/gdi_dyn.h/.c` charge `gdi32.dll` et
  `comctl32.dll` à l'exécution (17 fonctions GDI + `InitCommonControls`),
  `main.c` ajoute un `WinMain` ANSI, `src/gdi_dyn.c` protégé par
  `#ifdef GDI_DYN_INCLUS` (inclus dans `interface.c`). Vérifié : gcc avec la
  commande exacte de l'atelier OK (fenêtre + captures), Visual Studio OK,
  GitHub Actions OK (11 tests, 0 échec). Fichier de test `build/verif.c` supprimé
  (il était ramassé par la compilation GitHub).

## Reprendre la main

**État** : l'application compile et fonctionne.

- `build.bat` → `build\CarnetContacts.exe` (aboutit sans erreur ni avertissement).
- `tests.bat` → 11 vérifications OK : ajout, refus d'un contact sans nom,
  enregistrement, relecture, modification, suppression.
- Vérifié à l'écran : fenêtre « Carnet de contacts - CNDCI », panneaux sombres,
  champs de saisie, bouton « Périphériques connectes » qui ouvre le panneau des
  appareils détectés (pastilles vertes, groupés par catégorie).

**Pièges connus**

- `build.bat` doit être lancé depuis le dossier du projet (il utilise `cl` après
  `vcvars64.bat`). Un message « vswhere.exe n'est pas reconnu » est sans gravité :
  il vient de `vcvars64.bat`, la compilation aboutit. Le script se lance par
  `.\build.bat` dans cmd (double-clic sur `lancer.bat` pour l'application).
- La mise en page est en **unités logiques** : toute nouvelle taille doit passer
  par `U(...)` dans `src/interface.c` (sinon elle sera trop grande en 150 %).
- `donnees_charger()` remplace entièrement la liste en mémoire (elle remet le
  compteur à zéro avant de relire) : on peut l'appeler autant de fois que
  nécessaire, mais elle ne renvoie pas les modifications non enregistrées.
- `donnees_liste()` renvoie `NULL` tant qu'aucun contact n'a été ajouté : tester
  `nb == 0` plutôt que le pointeur.
- **Toute nouvelle fonction d'API Windows autre que `user32`/`kernel32` doit être
  ajoutée à `src/gdi_dyn.h/.c`** (pointeur + `resoudre(...)` dans `gdi_charger()`),
  sinon le lien échoue avec gcc MSYS2 (la commande de l'atelier ne passe aucune
  option `-l`). Vérifier aussi que le nom est dans la bonne DLL (`DrawTextW` est
  dans `user32.dll`).
- `src/gdi_dyn.c` est inclus par `interface.c` ; ne pas le lister comme source
  supplémentaire dans `build.bat`. `main.c` ne déclare que `gdi_charger()` via
  `gdi_dyn.h`.
- Ne pas laisser de `.c` de test dans `build/` : GitHub compile tous les `.c` du
  dépôt (un second `main()` fait échouer la liaison).

**Idées suivantes** : export CSV, tri par colonne, photo du contact,
rafraîchissement automatique des périphériques, portage de l'interface sur
d'autres langages.
