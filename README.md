# c-posix-shell (`myshell`)

*Read this in [Français](README.fr.md)*

Lightweight POSIX Unix shell written in C for an academic systems programming project (SAÉ 3.04 / R3.05).

**Authors:** Zakaria Sabri & Thomas Lableigne *(building on TD corrections by Joachim Rosseel)*.

## Build & Run

Compiles on Linux, macOS, and Windows (via WSL):

```bash
make          # Compile and produce the myshell executable
make run      # Build if needed and launch the shell
make clean    # Remove build/ and myshell
```

You can also run `./myshell` directly after `make`, and exit with `exit` or `Ctrl-D`.

## Architecture

```text
include/Shell.h         # struct Shell, struct Job, and public shell functions
src/Shell.c             # Main loop, dispatch table, built-ins, execution, pipes, redirections
include/StringVector.h  # Dynamic string array interface
src/StringVector.c      # Line tokenization into words
src/main.c              # Initializes, runs, and frees the shell
Makefile                # Build rules
```

Each input line is tokenized into words. The first token is looked up in an action dispatch table (`get_action`); if it does not match a built-in, the line is executed as an external command via `do_execute`.

*Repository workflow:* individual starting branches (`zakaria` and `lableigne`) were merged into `main`, where features were integrated incrementally.

## Implemented Features

- **Numbered prompt, `help`, `?`, and `exit`:** displays the command counter and lists built-in commands (`exit, cd, pwd, help, ?, !, rappel, wait, jobs`).
- **`cd` and `pwd`:** `cd` without arguments jumps to `$HOME`; errors are reported cleanly.
- **`Ctrl-D` (EOF):** terminates the shell on an empty line, equivalent to `exit`.
- **`!` and subshell:** `! <cmd>` invokes `system()`; bare `!` spawns `$SHELL` (falling back to `/bin/bash`).
- **External commands:** executed in a child process via `fork`, `execvp`, and `waitpid`.
- **Background jobs (`&`), `jobs`, and `SIGCHLD`:** appends running background jobs to the job table and reaps finished children asynchronously on `SIGCHLD` to avoid zombie processes.
- **`wait <pid>`:** waits for a tracked background job and prints its exit code.
- **`rappel <seconds> <message>`:** spawns a non-blocking background reminder tracked in the job table.
- **Redirections (`<` and `>`):** opens the target file in the child process and binds stdin/stdout with `dup2` before `execvp`.
- **Pipelines (`|`):** connects multi-stage commands with `pipe` and supports redirections inside a pipeline.

### Sample Execution

```text
* Shell started
1> help
-> commands: exit, cd, pwd, help, ?, !, rappel, wait, jobs.
2> sleep 2 &
[12] sleep 2
3> jobs
[12] sleep 2
4> wait 12
le processus 12 s'est terminé avec le code de retour 0
5> < test1.txt sort | uniq > uniques.txt
6> cat uniques.txt
banane
cerise
kiwi
pomme
7> exit
* Shell stopped
```

## Not Implemented

- `Ctrl-C` (`SIGINT`) handling
- Aliases
- Append redirection (`>>`)

## Known Limitations

- `Ctrl-C` terminates the shell along with background jobs.
- Redirections do not apply to built-in commands (e.g., `pwd > pwd.txt`).
- In a background pipeline (`sleep 1 | sleep 1 &`), only the last PID is tracked in the job table; the first child can remain a zombie.
- Quotes are not parsed (e.g., `echo "two words"` preserves the quotes).
- `rappel abc message` fires immediately because `atoi("abc")` evaluates to `0`.
- The `SIGCHLD` handler calls `printf` and mutates the job table (not async-signal-safe).
- `help` does not mention redirections or pipelines, and its message is in English.
