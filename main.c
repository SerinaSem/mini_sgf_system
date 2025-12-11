
/************************************************************
Utilisation du SGF
************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include "sgf-header.h"

int main()
{
    init_sgf();
    printf("\nLISTE DES FICHIERS\n\n");
    list_directory();
    printf("\nCONTENU DE essai.txt\n\n");
    OFILE *file = sgf_open("essai.txt", READ_MODE);
    for (int c; ((c = sgf_getc(file)) > 0);)
    {
        putchar(c);
    }
    sgf_close(file);

    printf("\n\n== TEST SEEK : positions multiples de 1 ==\n");

    OFILE *f_seek1 = sgf_open("essai.txt", READ_MODE);
    if (!f_seek1)
    {
        printf("Impossible d'ouvrir essai.txt\n");
        return EXIT_SUCCESS;
    }

    for (int i = 0; i < f_seek1->inode.size; i++)
    {
        sgf_seek(f_seek1, i);
        int c = sgf_getc(f_seek1);
        putchar(c);
    }
    sgf_close(f_seek1);

    printf("\n\n== TEST SEEK : positions multiples de 8 ==\n");

    OFILE *f_seek8 = sgf_open("essai.txt", READ_MODE);
    if (!f_seek8)
    {
        printf("Impossible d'ouvrir essai.txt\n");
        return EXIT_SUCCESS;
    }

    for (int i = 0; i < f_seek8->inode.size; i += 8)
    {
        sgf_seek(f_seek8, i);
        int c = sgf_getc(f_seek8);
        printf("pos %d -> %c\n", i, c);
    }
    sgf_close(f_seek8);

    printf("\n== FIN DES TESTS SEEK ==\n");

    OFILE *fileW = sgf_open("essai.txt", WRITE_MODE);
    sgf_puts(fileW, "Ceci est un petit texte qui occupe\n");
    sgf_puts(fileW, "quelques blocs sur ce disque fictif.\n");
    sgf_puts(fileW, "Le bloc faisant 128 octets, il faut\n");
    sgf_puts(fileW, "que je remplisse pour utiliser\n");
    sgf_puts(fileW, "plusieurs blocs.\n");
    sgf_close(fileW);

    printf("\n-Affichage du fichier (version originale) -\n");

    OFILE *r1 = sgf_open("essai.txt", READ_MODE);
    for (int c; (c = sgf_getc(r1)) > 0;)
    {
        putchar(c);
    }
    sgf_close(r1);

    printf("\n==TEXTE MODIFIÉ ==\n");

    OFILE *file2 = sgf_open("essai.txt", WRITE_MODE);

    sgf_puts(file2, "Ceci est un petit texte qui occupe\n");
    sgf_puts(file2, "quelques blocs sur ce disque fictif.\n");
    sgf_puts(file2, "Le bloc faisant 128 octets, il faut\n");
    sgf_puts(file2, "que je remplace pour utiliser\n");
    sgf_puts(file2, "plusieurs blocs.\n");

    sgf_close(file2);

    printf("\n-Affichage du fichier (version modifiée) -\n");

    OFILE *r2 = sgf_open("essai.txt", READ_MODE);
    for (int c; (c = sgf_getc(r2)) > 0;)
    {
        putchar(c);
    }
    sgf_close(r2);

    /* ======================================================
       TEST APPEND_MODE : ajouter 300 caractères 'A'
       ====================================================== */

    printf("\n=== TEST MODE APPEND ===\n");

    /* 1) Vider le fichier en écriture */
    OFILE *fclear = sgf_open("append.txt", WRITE_MODE);
    sgf_close(fclear);

    /* 2) L'ouvrir 300 fois en mode ajout */
    for (int i = 0; i < 300; i++)
    {
        OFILE *fa = sgf_open("append.txt", APPEND_MODE);
        sgf_putc(fa, 'A'); // un seul caractère ajouté
        sgf_close(fa);
    }

    /* 3) Relire le fichier append.txt */
    printf("\n--- Contenu de append.txt ---\n");

    OFILE *freadA = sgf_open("append.txt", READ_MODE);
    for (int c; (c = sgf_getc(freadA)) > 0;)
    {
        putchar(c);
    }
    sgf_close(freadA);

    printf("\n=== FIN TEST APPEND ===\n");

    return (EXIT_SUCCESS);
}
