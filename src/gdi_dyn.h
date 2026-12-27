/* gdi_dyn.h - fonctions GDI et controles communs charges a l'execution.
 *
 * Pourquoi : selon l'outil qui compile, la liste des bibliotheques liees
 * differe. Visual Studio (build.bat) et GitHub lient gdi32/comctl32/uxtheme ;
 * la commande gcc de l'atelier ("Sur cet ordinateur") ne passe ni -lgdi32
 * ni -lcomctl32, d'ou des erreurs "undefined reference to __imp_...".
 *
 * Solution : ces fonctions sont demandees a Windows au demarrage
 * (LoadLibrary + GetProcAddress) au lieu d'etre liees. Chaque nom d'API est
 * alors un pointeur de fonction : le code de l'interface reste inchange.
 * Consequence : la meme source se compile partout, sans option particuliere.
 */
#ifndef GDI_DYN_H
#define GDI_DYN_H

#include <windows.h>

/* Charge gdi32.dll et comctl32.dll et resout les pointeurs. Rend 1 si OK. */
int gdi_charger(void);

#endif /* GDI_DYN_H */
