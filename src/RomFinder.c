/* Usage : ./nds jeu.nds  ->  affiche le titre et crée icone.bmp */
#include "RomFinder.h"

static void le32(FILE *f, uint32_t v) {            /* écrit 4 octets */
    for (int i = 0; i < 4; i++) fputc(v >> 8 * i & 255, f);
}

int lire_banniere(const char *chemin, uint8_t b[TAILLE_BANNIERE]) {
    uint8_t o[4];
    FILE *f = fopen(chemin, "rb");
    if (!f) return 0;

    /* La position de la bannière est à l'adresse 0x68 */
    int ok = !fseek(f, 0x68, SEEK_SET) && fread(o, 1, 4, f) == 4
        && !fseek(f, o[0] | o[1] << 8 | o[2] << 16 | (long)o[3] << 24, SEEK_SET)
        && fread(b, 1, TAILLE_BANNIERE, f) == TAILLE_BANNIERE;
    fclose(f);
    return ok;
}

void afficher_titre(const uint8_t b[TAILLE_BANNIERE]) {
    /* Titre français (0x440) : UTF-16 vers UTF-8 */
    for (int i = 0x440; i < 0x540; i += 2) {
        int c = b[i] | b[i + 1] << 8;
        if (!c) break;
        if (c < 0x80) putchar(c);
        else if (c < 0x800) printf("%c%c", 0xC0 | c >> 6, 0x80 | (c & 63));
        else printf("%c%c%c", 0xE0 | c >> 12, 0x80 | (c >> 6 & 63), 0x80 | (c & 63));
    }
    putchar('\n');
}

int ecrire_icone(const char *chemin, const uint8_t b[TAILLE_BANNIERE]) {
    FILE *f = fopen(chemin, "wb");
    if (!f) return 0;

    /* En-tête BMP : 32x32, 4 bits par pixel, 16 couleurs */
    fputs("BM", f);
    le32(f, 630); le32(f, 0); le32(f, 118);        /* taille, réservé, début image */
    le32(f, 40); le32(f, 32); le32(f, -32);        /* hauteur < 0 : haut en bas */
    le32(f, 1 | 4 << 16);                          /* 1 plan, 4 bits */
    for (int i = 0; i < 6; i++) le32(f, 0);

    /* Palette : BGR555 (NDS) vers BGR888 (BMP) */
    for (int i = 0x220; i < 0x240; i += 2) {
        int c = b[i] | b[i + 1] << 8;
        for (int d = 10; d >= 0; d -= 5) fputc((c >> d & 31) * 255 / 31, f);
        fputc(0, f);
    }

    /* Pixels : remet les tuiles 8x8 en lignes et inverse les demi-octets */
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 16; x++) {
            uint8_t p = b[0x20 + (y / 8 * 4 + x / 4) * 32 + y % 8 * 4 + x % 4];
            fputc((p << 4 | p >> 4) & 255, f);
        }
    return fclose(f) == 0;
}

void lire_titre(const uint8_t b[TAILLE_BANNIERE], char *out, size_t taille)
{
    size_t n = 0;

    for (int i = 0x440; i < 0x540; i += 2)
    {
        int c = b[i] | b[i + 1] << 8;
        if (!c) break;

        if (c < 0x80)
        {
            if (n + 1 >= taille) break;
            out[n++] = (char)c;
        }
        else if (c < 0x800)
        {
            if (n + 2 >= taille) break;
            out[n++] = (char)(0xC0 | c >> 6);
            out[n++] = (char)(0x80 | (c & 63));
        } else 
        { 
            if (n + 3 >= taille) break;
            out[n++] = (char)(0xE0 | c >> 12);
            out[n++] = (char)(0x80 | (c >> 6 & 63));
            out[n++] = (char)(0x80 | (c & 63));
        }
        
    }
        out[n] = '\0';
}