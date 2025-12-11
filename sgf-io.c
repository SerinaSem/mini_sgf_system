
/************************************************************
 *
 *  FONCTIONS DE LECTURE/ECRITURE DANS UN FICHIER
 *
 ************************************************************/


#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "sgf-header.h"
#include "sgf-impl.h"


void sgf_read_block(OFILE* file, int block_number);


/************************************************************
 *  Initialisation du SGF
 ************************************************************/

void init_sgf(void) {
    init_sgf_fat();
    init_sgf_dir();
}


/************************************************************
 Lire un caractère dans un fichier ouvert. Cette fonction 
 renvoie -1 si elle trouve la fin du fichier.
 
 Description :
   - si la fin du fichier est atteinte (comparaison entre ptr
     et la taille), renvoyer -1
   - si le buffer est vide (test à faire sur ptr % BLOCK_SIZE)
     appeler la fonction sgf_read_block pour le remplir
   - renvoyer le caractère dans la bonne position du buffer
     (position à calculer en fonction de ptr).
 ************************************************************/

int sgf_getc(OFILE* file) {
  /*fin du fichier*/
  if (file->ptr >= file->inode.size)
  {
    return -1;
  }
  
  /*determiner num du bloc*/
  int logical_block = file->ptr / BLOCK_SIZE;

  /*changer un bloc si on rentre dedans*/
  if (file->ptr % BLOCK_SIZE == 0)
  {
    sgf_read_block(file, logical_block);
  }
  
  /*lire le car dans le buffer*/
  int offset = file->ptr % BLOCK_SIZE;
  unsigned char c = file->buffer[offset];

  file->ptr++;

  return c;
}


/************************************************************
 Déplacer le pointeur associé au fichier ouvert en lecture
 (ptr donc) en utilisant le paramètre pos.
 
 Description :
   - vérifier le mode d'ouverture du fichier
   - tester le débordement (renvoyer -1 en cas d'échec)
   - si la position n'est pas un multiple de la taille des blocs
      - charger le bon bloc dans le buffer (fonction sgf_read_block)
   - affecter le pointeur courant
   - renvoyer 0

 Attention : prenez soin de limiter la lecture de bloc
 notamment quand la nouvelle position concerne le même bloc
 que la position précédente.
 ************************************************************/

int sgf_seek(OFILE* file, int pos) {

  if (file->mode != READ_MODE)
  {
    return -1;
  }

  if (pos < 0 || pos > file ->inode.size)
  {
    return -1;
  }
  
  int new_block = pos / BLOCK_SIZE;
  int old_block = file->ptr / BLOCK_SIZE;

  if (new_block != old_block && pos % BLOCK_SIZE != 0)
  {
    sgf_read_block(file, new_block);
  }
  
  file ->ptr = pos;

  return 0;

}


/************************************************************
 Lire dans le "buffer" le bloc logique "block_number" 
 dans le fichier ouvert "file".
 
 Description :
   - il faut calculer l'adresse du bloc physique qui contient
     le bloc logique de numéro "block_number"
   - pour ce faire, il faut partir de first (adresse physique
     du premier bloc disponible dans l'INODE) et parcourir
     le chainage de la FAT block_number fois.
   - une fois l'adresse trouvée, il faut lire le bloc
     dans le buffer 
 ************************************************************/

void sgf_read_block(OFILE* file, int block_number) {
    int phys = file->inode.first;

    /*Parcourir le chainage FAT Block_number fois*/
    for (int i = 0; i < block_number; i++)
    {
      int next = get_fat(phys);
      if (next < 0)
      {
        return;
      }
      phys = next;
      
    }

    /*lire le bloc physique dans le buffer du fichier*/
    read_block(phys, &file->buffer);
}


/************************************************************
 Ajouter le bloc contenu dans le tampon au fichier 
 ouvert décrit par "file".
 
 Description :
 - allouer un bloc libre (fonction alloc_block)
 - écrire le buffer dans ce bloc
 - écrire la valeur EOF dans la FAT pour ce bloc
 - si ce bloc est le premier (test sur first/last),
     - mettre à jour first et last de l'INODE
     - écrire l'INODE sur disque
 - sinon
     - il y a donc déjà un dernier bloc (devenu l'avant dernier)
     - mettre à jour la FAT pour que l'avant dernier bloc
       pointe sur le dernier
     - mettre à jour last de l'INODE
     - écrire l'INODE sur disque
 ************************************************************/


void sgf_append_block(OFILE* file) {

    if (file->mode == APPEND_MODE) {

        int last = file->inode.last;

        write_block(last, &file->buffer);

        file->inode.size = file->ptr;
        write_inode(file->adr_inode, file->inode);

        file->mode = WRITE_MODE;

        return;
    }

    int new_block = alloc_block();
    if (new_block < 0) panic("Plus de blocs libres");

    write_block(new_block, &file->buffer);

    if (file->inode.first == FAT_EOF) {
        file->inode.first = new_block;
        file->inode.last  = new_block;
    } else {
        set_fat(file->inode.last, new_block);
        file->inode.last = new_block;
    }

    set_fat(new_block, FAT_EOF);

    file->inode.size = file->ptr;
    write_inode(file->adr_inode, file->inode);
}



/************************************************************
 Ecrire le caractère "c" dans le fichier ouvert
 décrit par "file".
 
 Description :
 - il y a toujours de la place dans le buffer (postulat)
 - placer le caractère dans le buffer (en fonction de ptr)
 - si le buffer est plein (test sur ptr % BLOCK_SIZE),
   ajouter le bloc au fichier (sgf_append_block)
 ************************************************************/

void sgf_putc(OFILE* file, char  c) {
    assert(file->mode == WRITE_MODE);

    int offset = file->ptr % BLOCK_SIZE;

    file->buffer[offset] = c;

    file -> ptr++;

    if (file->ptr % BLOCK_SIZE == 0)
    {
      sgf_append_block(file);
    }
}


/************************************************************
 Écrire la chaîne de caractère "s" dans un fichier ouvert 
 en écriture décrit par "file".
 ************************************************************/

void sgf_puts(OFILE* file, char* s) {
    assert (file->mode == WRITE_MODE);
    
    for (; (*s != '\0'); s++) {
        sgf_putc(file, *s);
    }
}


/************************************************************
 Détruire un fichier.
 
 Description :
 - lire l'INODE et le libérer (FAT_FREE dans la FAT)
 - parcours le chaînage et libérer tous les blocs
 ************************************************************/

void sgf_remove(int  adr_inode) {
    INODE inode = read_inode(adr_inode);

    int b = inode.first;
    while (b != FAT_EOF && b != FAT_FREE) {
        int next = get_fat(b);
        set_fat(b, FAT_FREE);
        b = next;
    }

    set_fat(adr_inode, FAT_FREE);

    int libres = 0;
    for (int i = 0; i < get_disk_size(); i++) {
        if (get_fat(i) == FAT_FREE) libres++;
    }

    printf("\n== ÉTAT DU DISQUE APRÈS sgf_remove ==\n");
    printf("Blocs libres : %d\n", libres);

}


/************************************************************
 Créer un inode vide, initialiser l'INODE passé en paramètre
 et renvoyer l'adresse. (renvoie -1 en cas d'erreur)

 Description :
 - allouer un bloc libre (fonction alloc_block)
 - initialiser les champs de l'INODE (0 et FAT_EOF)
 - sauver l'INODE et mettre à jour la FAT
 ************************************************************/

static int create_inode(void) {
    return create_inode_impl();
}


/************************************************************
 Ouvrir un fichier (NULL si échec).
 ************************************************************/

OFILE*  sgf_open(const char* name, MODE mode) {
    /* Allouer une structure OFILE */
    OFILE *file = malloc(sizeof(OFILE));
    if (file == NULL) return (NULL);
    
    int adr_inode = -1;
    switch (mode) {
        case READ_MODE:
            /* Chercher le fichier dans le répertoire */
            adr_inode = find_inode(name);
            if (adr_inode < 0) return NULL;
            break;
        case WRITE_MODE:
            /* créer un i-node vide sur le disque */
            adr_inode = create_inode();
            if (adr_inode < 0) return NULL;

            /* mettre à jour le répertoire */
            int oldinode = add_inode(name, adr_inode);
            if (oldinode > 0) sgf_remove(oldinode);
            break;
          case APPEND_MODE:
            adr_inode = find_inode(name);
            if (adr_inode < 0) return NULL;   
        default:
            return NULL;
    }
    
    /* lire l'INODE */
    INODE inode = read_inode(adr_inode);

    file->inode     = inode;
    file->adr_inode = adr_inode;
    file->mode      = mode;

    if (mode == APPEND_MODE)
    {
      file -> ptr = inode.size;
      if (inode.size > 0)
      {
        int last_bloc = inode.last;
        read_block(last_bloc, &file->buffer);
      }
      return file;
      
    }

    file->ptr       = 0;
    
    return (file);
}


/************************************************************
 Fermer un fichier ouvert.

 Description :
 - si le fichier est ouvert en écriture et que le buffer
   n'est pas vide (ptr % BLOCK_SIZE), ajouter le dernier bloc
   au fichier (fonction sgf_append_block)
 ************************************************************/

void sgf_close(OFILE* file) {
    if (file->mode == WRITE_MODE)
    {
      if (file->ptr % BLOCK_SIZE != 0)
      {
        sgf_append_block(file);
      }
      
    }
    
}
