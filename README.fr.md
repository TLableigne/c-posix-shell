# c-posix-shell (`myshell`)

*Read this in [English](README.md)*

MiniShell écrit en C dans le cadre de la SAÉ 3.04 (module R3.05 — Programmation système).

**Auteurs :** Zakaria Sabri et Thomas Lableigne *(avec l'aide des corrections de TD de Joachim Rosseel)*.

## Compilation et lancement

Le projet se compile sous Linux, macOS ou Windows (avec WSL) :

```bash
make          # Compile et produit l'exécutable myshell
make run      # Compile si besoin puis lance le shell
make clean    # Supprime build/ et myshell
```

On peut aussi lancer le shell directement avec `./myshell` après `make`, et le quitter avec `exit` ou `Ctrl-D`.

## Organisation du code

```text
include/Shell.h         # struct Shell, struct Job et fonctions publiques du shell
src/Shell.c             # Boucle du shell, table des actions, commandes internes, exécution
include/StringVector.h  # Tableau dynamique de chaînes
src/StringVector.c      # Découpage d'une ligne en mots
src/main.c              # Crée le shell, le lance puis le libère
Makefile                # Fichier Makefile pour compiler le projet
```

Chaque ligne lue est découpée en mots. Le premier mot sert à chercher l'action dans une table qui associe un nom de commande à une fonction (`get_action`). Si le nom n'est pas dans la table, la ligne est exécutée comme une commande externe par `do_execute`.

*Organisation du dépôt :* une branche par membre (`zakaria` et `lableigne`) avec le code de départ de chacun, puis `main`, où les deux codes ont été fusionnés et où les fonctionnalités ont été ajoutées progressivement.

## Fonctionnalités et traces d'exécution

Les traces ci-dessous ont été obtenues en lançant `myshell` dans un dossier contenant un fichier `test1.txt` de 5 lignes. Les numéros de processus changent à chaque exécution.

### Prompt numéroté, `help`, `?` et `exit`

```text
* Shell started
1> help
-> commands: exit, cd, pwd, help, ?, !, rappel, wait, jobs.
2> ?
-> commands: exit, cd, pwd, help, ?, !, rappel, wait, jobs.
3> truc
truc: No such file or directory
4> exit
* Shell stopped
```

### `cd` et `pwd`

`cd` sans argument va dans le dossier défini par `HOME`.

```text
* Shell started
1> pwd
/tmp/demo
2> cd /tmp
3> pwd
/tmp
4> cd
5> pwd
/tmp/demo
6> cd inexistant
cd: No such file or directory
7> exit
* Shell stopped
```

### `Ctrl-D`

`Ctrl-D` sur une ligne vide arrête le shell, comme `exit`.

```text
* Shell started
1> 
* Shell stopped
```

### Commande `!` et sous-shell

`! commande` exécute la commande avec `system()`. `!` seul lance un sous-shell (`SHELL` ou `/bin/bash` par défaut).

```text
* Shell started
1> ! echo bonjour depuis system
bonjour depuis system
2> !
* Starting sub shell
$ echo dans le sous shell
dans le sous shell
$ exit
* Ending sub shell
3> exit
* Shell stopped
```

### Commandes externes

Toute commande qui n'est pas interne est lancée dans un processus fils avec `fork` et `execvp`. Le shell attend la fin du fils avec `waitpid`.

```text
* Shell started
1> ls
test1.txt
2> echo bonjour le monde
bonjour le monde
3> wc -l test1.txt
5 test1.txt
4> exit
* Shell stopped
```

### Arrière-plan (`&`), `jobs` et `SIGCHLD`

Avec `&` en dernier mot, le shell n'attend pas le fils : il affiche son PID et le range dans la table des jobs (`jobs`). Quand un fils se termine, le signal `SIGCHLD` prévient le shell, qui affiche la commande terminée, la retire de la table et récupère le fils pour éviter qu'il ne reste en zombie.

```text
* Shell started
1> sleep 3 &
[24] sleep 3
2> jobs
[24] sleep 3
3> 
[24] terminé : sleep 3
3> jobs
4> exit
* Shell stopped
```

### `wait`

`wait <pid>` attend la fin d'un job et affiche son code de retour.

```text
* Shell started
1> sleep 2 &
[12] sleep 2
2> jobs
[12] sleep 2
3> wait 12
le processus 12 s'est terminé avec le code de retour 0
4> jobs
5> wait 99999
waitpid: No child processes
6> exit
* Shell stopped
```

### `rappel`

`rappel <secondes> <message>` crée un fils qui attend le délai puis affiche le message sans bloquer le shell. Le rappel est rangé dans la table des jobs.

```text
* Shell started
1> rappel 2 pause cafe
2> jobs
[26] rappel 2 pause cafe
3> 
RAPPEL : pause cafe

[26] terminé : rappel 2 pause cafe
3> exit
* Shell stopped
```

### Redirections `<` et `>`

Dans le fils, avant `execvp`, le fichier est ouvert avec `open` puis branché sur l'entrée ou la sortie standard avec `dup2`. `>` crée le fichier s'il n'existe pas et remplace son contenu.

```text
* Shell started
1> ls > liste.txt
2> cat liste.txt
liste.txt
test1.txt
3> < test1.txt sort
banane
cerise
kiwi
pomme
pomme
4> < test1.txt sort > tri.txt
5> cat tri.txt
banane
cerise
kiwi
pomme
pomme
6> cat < inexistant
inexistant: No such file or directory
7> ls >
redirection sans nom de fichier
8> exit
* Shell stopped
```

### Tubes `|`

Chaque commande du tube est lancée dans son propre fils. Un `pipe` relie la sortie de chaque commande à l'entrée de la suivante. Les redirections fonctionnent aussi à l'intérieur d'un tube.

```text
* Shell started
1> cat test1.txt | sort
banane
cerise
kiwi
pomme
pomme
2> cat test1.txt | sort | uniq | wc -l
4
3> < test1.txt sort | uniq > uniques.txt
4> cat uniques.txt
banane
cerise
kiwi
pomme
5> ls |
syntaxe de pipe invalide
6> exit
* Shell stopped
```

## Ce qui n'est pas fait

- **Gestion de `Ctrl-C` (`SIGINT`)**
- **Alias**
- **Redirection `>>`**

## Bugs connus

- **`Ctrl-C`** ferme le shell et tue aussi les jobs en arrière-plan.
- **Redirections sur les commandes internes** : `pwd > pwd.txt` affiche à l'écran et ne crée pas de fichier.
- **Tube en arrière-plan** : avec `sleep 1 | sleep 1 &`, seul le dernier PID est rangé dans les jobs, le premier `sleep` reste en zombie.
- **Guillemets** non gérés : `echo "deux mots"` affiche les guillemets.
- **`rappel`** : `rappel abc message` se lance immédiatement car `atoi("abc")` vaut `0`.
- **`SIGCHLD`** : le gestionnaire de signal utilise `printf` et modifie la table des jobs (non async-signal-safe).
- **`help`** ne cite pas les redirections et les tubes, et son message est en anglais.
