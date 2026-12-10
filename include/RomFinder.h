#ifndef NDS_H
#define NDS_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TAILLE_BANNIERE 0x840


/* Lit la bannière de la ROM dans b. Retourne 1 si réussi, 0 sinon. */
int lire_banniere(const char *chemin, uint8_t b[TAILLE_BANNIERE]);

/* Affiche le titre français du jeu. */
void afficher_titre(const uint8_t b[TAILLE_BANNIERE]);

/* Crée l'icône en BMP. Retourne 1 si réussi, 0 sinon. */
int ecrire_icone(const char *chemin, const uint8_t b[TAILLE_BANNIERE]);

void lire_titre(const uint8_t b[TAILLE_BANNIERE], char *out, size_t taille);


#ifdef __cplusplus
}
#endif

#endif