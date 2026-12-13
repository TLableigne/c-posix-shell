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
    int status = 0;
    pid_t res = waitpid(target, &status, 0);
    if (res == -1) {
        perror("waitpid");
        return;
    }

    shell_remove_job(this, target);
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
    for (size_t i = 0; i < nb_args; i++) {
        argv[i] = string_vector_get(args, i);
    }
    argv[nb_args] = NULL;

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        free(argv);
        return;
    }
    if (pid == 0) {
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
        waitpid(pid, &status, 0);
    }
}

void shell_init(struct Shell *s)
{
    s->running = false;
    s->line_number = 0;
    s->buffer_size = 100;
    s->buffer = malloc(s->buffer_size * sizeof(char));
    s->job_count = 0;
}

void shell_run(struct Shell *s)
{
    if (!s) {
        return;
    }
    s->running = true;
    printf("* Shell started\n");
    while (s->running) {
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

    ssize_t nread = getline(&(s->buffer), &(s->buffer_size), stdin);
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
