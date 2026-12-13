#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>
#include <unistd.h>

// état du shell
struct Shell {
    // vrai tant que le shell tourne
    bool running;
    // numéro de la ligne lue
    int line_number;
    // tampon où on range la ligne lue
    char * buffer;
    // taille du tampon
    size_t buffer_size;
};

// prépare le shell
void shell_init(struct Shell *s);

// boucle principale qui lit et lance les commandes
void shell_run(struct Shell *s);

// libère la mémoire du shell
void shell_free(struct Shell *s);

// lit une ligne au clavier
void shell_read_line(struct Shell *s);

// lance la ligne qui vient d être lue
void shell_execute_line(struct Shell *s);

#endif
