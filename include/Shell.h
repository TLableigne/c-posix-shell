#ifndef SHELL_H
#define SHELL_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_JOBS 64

// Travail lance en arriere-plan
struct Job {
    pid_t pid;
    char *command;
};

// Structure shell
struct Shell {
    // Savoir si le shell est en cours d'exécution
    bool running;
    // Numéro de la ligne lue
    int line_number;
    // Tampon pour stocker la ligne lue
    char *buffer;
    // Taille du tampon
    size_t buffer_size;
    // Table des travaux en arrière-plan
    struct Job jobs[MAX_JOBS];
    // Nombre de travaux enregistrés
    size_t job_count;
};

// Initialisation d'un shell
void shell_init(struct Shell *s);

// Execution des commandes lues dans le shell
void shell_run(struct Shell *s);

// Fin d'un shell : libération de l'espace mémoire
void shell_free(struct Shell *s);

// Lire une ligne reçue dans le shell
void shell_read_line(struct Shell *s);

// Exécuter une ligne lue dans le shell
void shell_execute_line(struct Shell *s);

#endif
