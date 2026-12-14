# myshell

MiniShell écrit en C dans cadre de laa SAE 3.4, du module de R3.05 Programmation système .

Auteurs : Zakaria SABRI et Thomas LABLEIGNE _Avec l'aide des corrections de TD de Joachim ROSSEEL_

## Compilation et lancement

Le projet se compile sous Linux, sous macOS ou sous Windows (ave WSL). 

```
make          # compile et produit l'exécutable myshell
make run      # compile si besoin puis lance le shell
make clean    # supprime build/ et myshell
```

On peut aussi lancer le shell directement avec `./myshell` après `make`. On le quitte avec `exit` ou Ctrl-D.

## Organisation du code

```
include/Shell.h         struct Shell, struct Job et les fonctions publiques du shell
src/Shell.c             boucle du shell, table des actions, commandes internes, exécution
include/StringVector.h  tableau dynamique de chaînes
src/StringVector.c      découpage d'une ligne en mots
src/main.c              crée le shell, le lance puis le libère
Makefile                fichier makefile qui compile le code
```

Chaque ligne lue est découpée en mots. Le premier mot sert à chercher l'action dans une table qui associe un nom de commande à une fonction (`get_action`). Si le nom n'est pas dans la table, la ligne est exécutée comme une commande externe par `do_execute`.

orga du dépôt : une branche par membre (`zakaria` et `lableigne`) avec le code de départ de chacun, puis `main`, où les deux codes ont été fuisionnéé et où les fonctionnalités ont été ajoutées une par une.

## Fonctionnalités et traces d'exécution

Les traces ci-dessous ont été obtenues en lançant `myshell` dans un dossier qui contient un fichier `test1.txt` de 5 lignes. Les numéros de processus changent à chaque exécution.

### Prompt numéroté, help, ? et exit

Le texte affiche le numéro de la ligne. `help` et `?` listent les commandes internes. Une commande qui n'existe pas est signalée par `execvp`.

```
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

### cd et pwd

`cd` sans argument va dans le dossier de la variable `HOME`.

```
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

### Ctrl-D

Ctrl-D sur une ligne vide arrête le shell, comme `exit`.

```
* Shell started
1> 
* Shell stopped
```

### Commande ! et sous-shell

`! commande` exécute la commande avec `system()`. `!` seul lance un sous-shell, celui de la variable `SHELL` ou `/bin/bash` par défaut.

```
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

Toute commande qui n'est pas interne est lancée par un processus fils avec `fork` et `execvp`. Le shell attend la fin du fils avec `waitpid`.

```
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

### Arrière-plan, jobs et SIGCHLD

Avec `&` en dernier mot, le shell n'attend pas le fils. Il affiche son PID et le range dans la table des jobs, que `jobs` affiche. Quand un fils se termine, le signal `SIGCHLD` prévient le shell : il affiche la commande terminée, la retire de la table et récupère le fils pour qu'il ne reste pas en zombie.

```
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

### wait

`wait <pid>` attend la fin d'un job et affiche son code de retour.

```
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

### rappel

`rappel <secondes> <message>` crée un fils qui attend le délai puis affiche le message, sans bloquer le shell. Le rappel est rangé dans la table des jobs.

```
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

### Redirections < et >

Dans le fils, avant `execvp`, le fichier est ouvert avec `open` puis branché sur l'entrée ou la sortie standard avec `dup2`. `>` crée le fichier s'il n'existe pas et remplace son contenu.

```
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

### Tubes |

Chaque commande du tube est lancée dans son propre fils. Un `pipe` relie la sortie de chaque commande à l'entrée de la suivante. Les redirections marchent aussi dans un tube.

```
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

- **Gestion de Ctrl-C (SIGINT).** 
- **Alias** 
- **Redirection `>>`** 

## Bugs connus

- **Ctrl-C** ferme le shell et tue aussi les jobs en arrière-plan
- **Redirections sur les commandes internes** : `pwd > pwd.txt` affiche à l'écran et crée pas de fichier
- **Tube en arrière-plan** : avec `sleep 1 | sleep 1 &` seul le dernier PID est rangé dans les jobs, le premier `sleep` reste en zombie
- **Guillemets** pas gérés : `echo "deux mots"` affiche les guillemets
- **rappel** : `rappel abc message` se lance direct car `atoi("abc")` vaut 0
- **SIGCHLD** : la fonction du signal utilise `printf` et modifie la table des jobs, pas sûr en théorie
- **help** cite pas les redirections et les tubes, et le message est en anglais
