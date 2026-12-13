#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "Shell.h"
#include "StringVector.h"

typedef void (*Action)(struct Shell *, const struct StringVector *);

static void do_exit(struct Shell *this, const struct StringVector *args);
static void do_cd(struct Shell *this, const struct StringVector *args);
static void do_pwd(struct Shell *this, const struct StringVector *args);
static void do_help(struct Shell *this, const struct StringVector *args);
static void do_system(struct Shell *this, const struct StringVector *args);
static void do_rappel(struct Shell *this, const struct StringVector *args);
static void do_wait(struct Shell *this, const struct StringVector *args);
static void do_jobs(struct Shell *this, const struct StringVector *args);
static void do_execute(struct Shell *this, const struct StringVector *args);

static struct {
    const char *name;
    Action action;
} actions[] = {
    {.name = "exit",   .action = do_exit},
    {.name = "cd",     .action = do_cd},
    {.name = "pwd",    .action = do_pwd},
    {.name = "help",   .action = do_help},
    {.name = "?",      .action = do_help},
    {.name = "!",      .action = do_system},
    {.name = "rappel", .action = do_rappel},
    {.name = "wait",   .action = do_wait},
    {.name = "jobs",   .action = do_jobs},
    {.name = NULL,     .action = do_execute}
};

static Action get_action(const char *name)
{
    int i = 0;
    while (actions[i].name != NULL && strcmp(actions[i].name, name) != 0) {
        i++;
    }
    return actions[i].action;
}

static char *join_tokens_alloc(const struct StringVector *args, size_t first, size_t last)
{
    if (first >= last) {
        char *empty = malloc(1);
        if (empty != NULL) {
            empty[0] = '\0';
        }
        return empty;
    }

    size_t total_len = 1;
    for (size_t i = first; i < last; i++) {
        total_len += strlen(string_vector_get(args, i));
        if (i > first) {
            total_len += 1;
        }
    }

    char *buf = malloc(total_len);
    if (buf == NULL) {
        return NULL;
    }
    strjoinarray(buf, args, first, last, " ");
    return buf;
}

static void shell_add_job(struct Shell *this, pid_t pid, const char *command)
{
    if (this->job_count >= MAX_JOBS) {
        fprintf(stderr, "jobs: table pleine (max %d)\n", MAX_JOBS);
        return;
    }
    char *copy = strdup(command);
    if (copy == NULL) {
        perror("strdup");
        return;
    }
    this->jobs[this->job_count].pid = pid;
    this->jobs[this->job_count].command = copy;
    this->job_count++;
}

static void shell_remove_job(struct Shell *this, pid_t pid)
{
    for (size_t i = 0; i < this->job_count; i++) {
        if (this->jobs[i].pid == pid) {
            free(this->jobs[i].command);
            for (size_t j = i; j + 1 < this->job_count; j++) {
                this->jobs[j] = this->jobs[j + 1];
            }
            this->job_count--;
            return;
        }
    }
}

// shell utilisé par la fonction du signal sigchld qui ne reçoit que le numéro du signal
static struct Shell *shell_courant = NULL;

// récupère les jobs terminés sans bloquer et les retire de la table
// renvoie le nombre de jobs terminés
static int verifier_jobs(struct Shell *this)
{
    int nb_termines = 0;
    size_t i = 0;
    while (i < this->job_count) {
        pid_t pid = this->jobs[i].pid;
        int status = 0;
        // wnohang renvoie tout de suite 0 si le fils tourne encore
        if (waitpid(pid, &status, WNOHANG) == pid) {
            printf("\n[%d] terminé : %s\n", (int)pid, this->jobs[i].command);
            shell_remove_job(this, pid);
            nb_termines++;
        } else {
            i++;
        }
    }
    return nb_termines;
}

// appelée à chaque fois qu un fils s arrête
static void on_sigchld(int sig)
{
    // on remet la fonction car sur certains systèmes signal ne marche qu une fois
    signal(sig, on_sigchld);
    if (shell_courant == NULL) {
        return;
    }
    // si un job s est terminé on réaffiche le prompt
    if (verifier_jobs(shell_courant) > 0) {
        printf("%d> ", shell_courant->line_number);
    }
    fflush(stdout);
}

static void do_exit(struct Shell *this, const struct StringVector *args)
{
    (void)args;
    this->running = false;
}

static void do_help(struct Shell *this, const struct StringVector *args)
{
    (void)this;
    (void)args;
    printf("-> commands: exit, cd, pwd, help, ?, !, rappel, wait, jobs.\n");
}

static void do_cd(struct Shell *this, const struct StringVector *args)
{
    (void)this;
    const char *chemin;
    if (string_vector_size(args) == 1) {
        chemin = getenv("HOME");
    } else {
        chemin = string_vector_get(args, 1);
    }
    if (chemin == NULL) {
        fprintf(stderr, "cd: HOME non defini\n");
        return;
    }
    if (chdir(chemin) != 0) {
        perror("cd");
    }
}

static void do_pwd(struct Shell *this, const struct StringVector *args)
{
    (void)this;
    (void)args;
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
    } else {
        perror("pwd");
    }
}

static void do_system(struct Shell *this, const struct StringVector *args)
{
    (void)this;
    size_t nb_args = string_vector_size(args);
    if (nb_args == 1) {
        const char *shell_path = getenv("SHELL");
        if (shell_path == NULL) {
            shell_path = "/bin/bash";
        }
        printf("* Starting sub shell\n");
        system(shell_path);
        printf("* Ending sub shell\n");
    } else {
        char *commande = join_tokens_alloc(args, 1, nb_args);
        if (commande == NULL) {
            perror("malloc");
            return;
        }
        system(commande);
        free(commande);
    }
}

static void do_rappel(struct Shell *this, const struct StringVector *args)
{
    (void)this;
    size_t nb_args = string_vector_size(args);
    if (nb_args < 3) {
        printf("Usage: rappel <secondes> <message>\n");
        return;
    }

    int delay = atoi(string_vector_get(args, 1));
    if (delay < 0) {
        printf("Usage: rappel <secondes> <message>\n");
        return;
    }

    char *msg = join_tokens_alloc(args, 2, nb_args);
    if (msg == NULL) {
        perror("malloc");
        return;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        free(msg);
        return;
    }
    if (pid == 0) {
        sleep((unsigned int)delay);
        printf("\nRAPPEL : %s\n", msg);
        fflush(stdout);
        free(msg);
        _exit(EXIT_SUCCESS);
    }

    // le rappel tourne en arrière plan donc on le range dans la table des jobs
    // comme ça sigchld le récupère quand il finit et il ne reste pas en zombie
    char *cmd = join_tokens_alloc(args, 0, nb_args);
    if (cmd != NULL) {
        shell_add_job(this, pid, cmd);
        free(cmd);
    }
    free(msg);
}

static void do_jobs(struct Shell *this, const struct StringVector *args)
{
    (void)args;
    for (size_t i = 0; i < this->job_count; i++) {
        printf("[%d] %s\n", (int)this->jobs[i].pid, this->jobs[i].command);
    }
}

static void do_wait(struct Shell *this, const struct StringVector *args)
{
    if (string_vector_size(args) < 2) {
        printf("Usage: wait <pid>\n");
        return;
    }

    pid_t target = (pid_t)atoi(string_vector_get(args, 1));
    if (target <= 0) {
        printf("Usage: wait <pid>\n");
        return;
    }
    // on coupe sigchld pendant l attente
    // sinon la fonction du signal récupère le fils avant nous
    signal(SIGCHLD, SIG_DFL);
    int status = 0;
    pid_t res = waitpid(target, &status, 0);
    signal(SIGCHLD, on_sigchld);
    if (res == -1) {
        perror("waitpid");
        verifier_jobs(this);
        return;
    }

    shell_remove_job(this, target);
    // d autres jobs ont pu finir pendant l attente
    verifier_jobs(this);
    if (WIFEXITED(status)) {
        printf("le processus %d s'est terminé avec le code de retour %d\n",
               (int)target, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("le processus %d a été interrompu par le signal %d\n",
               (int)target, WTERMSIG(status));
    }
}

static void do_execute(struct Shell *this, const struct StringVector *args)
{
    size_t nb_args = string_vector_size(args);
    bool background = false;

    if (nb_args > 0 && strcmp(string_vector_get(args, nb_args - 1), "&") == 0) {
        background = true;
        nb_args--;
    }
    if (nb_args == 0) {
        return;
    }

    char **argv = malloc((nb_args + 1) * sizeof(char *));
    if (argv == NULL) {
        perror("malloc");
        return;
    }

    // fichiers des redirections et NULL s il n y en a pas
    char *entree = NULL;
    char *sortie = NULL;

    // on range les mots dans argv sauf les redirections
    // un < ou un > est suivi du nom du fichier qu on garde à part
    size_t nb_argv = 0;
    for (size_t i = 0; i < nb_args; i++) {
        char *mot = string_vector_get(args, i);
        if (strcmp(mot, "<") == 0 || strcmp(mot, ">") == 0) {
            if (i + 1 >= nb_args) {
                fprintf(stderr, "redirection sans nom de fichier\n");
                free(argv);
                return;
            }
            if (mot[0] == '<') {
                entree = string_vector_get(args, i + 1);
            } else {
                sortie = string_vector_get(args, i + 1);
            }
            // on saute le nom du fichier
            i++;
        } else {
            argv[nb_argv] = mot;
            nb_argv++;
        }
    }
    argv[nb_argv] = NULL;

    // il ne reste que des redirections donc pas de commande à lancer
    if (nb_argv == 0) {
        fprintf(stderr, "redirection sans commande\n");
        free(argv);
        return;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        free(argv);
        return;
    }
    if (pid == 0) {
        // redirection de l entrée
        // la commande lit dans le fichier au lieu du terminal
        if (entree != NULL) {
            // ouverture du fichier à lire
            int fdInput = open(entree, O_RDONLY);
            if (fdInput == -1) {
                perror(entree);
                _exit(1);
            }
            // l entrée standard pointe maintenant sur le fichier
            dup2(fdInput, STDIN_FILENO);
            // on ferme le fichier une fois la redirection faite
            close(fdInput);
        }

        // redirection de la sortie
        // la commande écrit dans le fichier au lieu du terminal
        if (sortie != NULL) {
            // o_creat crée le fichier s il n existe pas
            // o_wronly ouvre le fichier en écriture seulement
            // o_trunc remplace ce qui est déjà écrit dans le fichier
            // 0644 donne les droits comme avec chmod
            int fdOut = open(sortie, O_CREAT | O_WRONLY | O_TRUNC, 0644);
            if (fdOut == -1) {
                perror(sortie);
                _exit(1);
            }
            // la sortie standard pointe maintenant sur le fichier
            dup2(fdOut, STDOUT_FILENO);
            // on ferme le fichier une fois la redirection faite
            close(fdOut);
        }

        // on lance la commande qui garde les redirections
        execvp(argv[0], argv);
        perror(argv[0]);
        _exit(127);
    }

    free(argv);
    if (background) {
        char *cmd = join_tokens_alloc(args, 0, nb_args);
        if (cmd != NULL) {
            printf("[%d] %s\n", (int)pid, cmd);
            shell_add_job(this, pid, cmd);
            free(cmd);
        } else {
            printf("[%d]\n", (int)pid);
        }
    } else {
        int status = 0;
        // waitpid peut être coupé par sigchld quand un job finit
        // dans ce cas errno vaut eintr et on recommence l attente
        while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {
        }
    }
}

void shell_init(struct Shell *s)
{
    s->running = false;
    s->line_number = 0;
    s->buffer_size = 100;
    s->buffer = malloc(s->buffer_size * sizeof(char));
    s->job_count = 0;

    // on branche la fonction on_sigchld sur le signal envoyé quand un fils s arrête
    shell_courant = s;
    signal(SIGCHLD, on_sigchld);
}

void shell_run(struct Shell *s)
{
    if (!s) {
        return;
    }
    s->running = true;
    printf("* Shell started\n");
    while (s->running) {
        // un job a pu finir avant d être rangé dans la table donc on vérifie à chaque tour
        verifier_jobs(s);
        shell_read_line(s);
        if (s->running) {
            shell_execute_line(s);
        }
    }
    printf("* Shell stopped\n");
}

void shell_free(struct Shell *s)
{
    free(s->buffer);
    for (size_t i = 0; i < s->job_count; i++) {
        free(s->jobs[i].command);
    }
    s->job_count = 0;
}

void shell_read_line(struct Shell *s)
{
    s->line_number++;
    printf("%d> ", s->line_number);
    fflush(stdout);

    ssize_t nread;
    // getline peut être coupé par sigchld quand un job finit pendant la saisie
    // dans ce cas errno vaut eintr et on relit la ligne au lieu de quitter
    do {
        errno = 0;
        nread = getline(&(s->buffer), &(s->buffer_size), stdin);
        if (nread == -1 && errno == EINTR) {
            clearerr(stdin);
        }
    } while (nread == -1 && errno == EINTR);

    if (nread == -1) {
        s->running = false;
        s->buffer[0] = '\0';
        printf("\n");
    }
}

void shell_execute_line(struct Shell *s)
{
    struct StringVector tokens = split_line(s->buffer);
    size_t nb_tokens = string_vector_size(&tokens);

    if (nb_tokens > 0) {
        char *name = string_vector_get(&tokens, 0);
        Action action = get_action(name);
        action(s, &tokens);
    }

    string_vector_free(&tokens);
}
