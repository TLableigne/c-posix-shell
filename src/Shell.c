#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#include "Shell.h"
#include "StringVector.h"

void shell_init(struct Shell *s)
{
    s->running = false;
    s->line_number = 0;
    s->buffer_size = 100;
    s->buffer = (char *)malloc( s->buffer_size * sizeof( char ) );
}

void shell_run(struct Shell *s)
{
    // rien à faire si on n a pas de shell
    if ( !s )
        return;
    s->running = true;
    printf( "* Shell started\n" );
    // on lit une ligne et on la lance tant que personne ne tape exit
    while ( s->running ) {
        shell_read_line( s );
        shell_execute_line( s );
    }
    printf( "* Shell stopped\n" );
}

void shell_free(struct Shell *s)
{
    free( s->buffer );
}

void shell_read_line(struct Shell *s)
{
    // getline renvoie -1 en fin de fichier quand on tape ctrl d
    // dans ce cas on arrête le shell et on vide la ligne
    if ( getline( &( s->buffer ), &( s->buffer_size ), stdin ) == -1 ) {
        s->running = false;
        s->buffer[0] = '\0';
        printf( "\n" );
    }
}

void shell_execute_line(struct Shell *s)
{
    // on découpe la ligne en mots
    struct StringVector lignes_mots = split_line( s->buffer );

    // une ligne vide ne fait rien
    if ( string_vector_size( &lignes_mots ) == 0 ) {
        string_vector_free( &lignes_mots );
        return;
    }

    // le premier mot donne la commande
    char *premier_mot = string_vector_get( &lignes_mots, 0 );

    // exit arrête le shell
    if ( strcmp( premier_mot, "exit" ) == 0 ) {
        s->running = false;
    }

    // help affiche l aide
    else if ( strcmp( premier_mot, "help" ) == 0 ) {
        printf( "tapez exit pour arrêter\n" );
    }

    // commande qui commence par !
    else if ( strcmp( premier_mot, "!" ) == 0 ) {
        // ! tout seul lance un sous shell
        if ( string_vector_size( &lignes_mots ) == 1 ) {
            // on prend le shell de la variable SHELL et bash si elle n existe pas
            char *bash = getenv( "SHELL" );
            if ( bash == NULL )
                bash = "/bin/bash";
            printf( "* Starting sub shell\n" );
            system( bash );
            printf( "* Ending sub shell\n" );
        }

        // ! suivi de mots lance la commande avec fork execvp et waitpid
        else {
            // vrai si la commande finit par & et doit tourner en arrière plan
            bool ex_back = false;

            // nombre de mots de la ligne
            size_t nbArgs = string_vector_size( &lignes_mots );

            // le & doit être un mot à lui tout seul en fin de ligne
            // on ne le donne pas à la commande
            if ( strcmp( string_vector_get( &lignes_mots, nbArgs - 1 ), "&" ) == 0 ) {
                ex_back = true;
                nbArgs--;
            }

            // s il ne reste que le ! il n y a rien à lancer
            if ( nbArgs > 1 ) {
                // on vide le tampon de sortie avant le fork
                // sinon le fils hérite du texte pas encore affiché et le réécrit
                fflush( stdout );
                pid_t pfils = fork();

                if ( pfils == -1 ) {
                    perror( "fork" );
                }
                else if ( pfils == 0 ) {
                    // le fils range les mots après le ! dans le tableau d arguments
                    // execvp veut un tableau qui finit par NULL donc on en ajoute un à la fin
                    struct StringVector args_cmd;
                    string_vector_init( &args_cmd, nbArgs );
                    for ( size_t i = 1; i < nbArgs; i++ ) {
                        char *mot = string_vector_get( &lignes_mots, i );
                        string_vector_add( &args_cmd, mot, mot + strlen( mot ) );
                    }
                    string_vector_add( &args_cmd, NULL, NULL );

                    // le code du fils est remplacé par celui de la commande
                    execvp( args_cmd.strings[0], args_cmd.strings );

                    // on arrive ici seulement si execvp a raté
                    // le fils s arrête pour ne pas continuer comme un deuxième shell
                    perror( args_cmd.strings[0] );
                    exit( EXIT_FAILURE );
                }
                // le père attend le fils sauf si la commande tourne en arrière plan
                else if ( ex_back == false ) {
                    int statut;
                    waitpid( pfils, &statut, 0 );
                }
            }
        }
    }

    // cd change de dossier
    else if ( strcmp( premier_mot, "cd" ) == 0 ) {
        char *chemin;
        // sans argument on va dans le dossier de la variable HOME
        if ( string_vector_size( &lignes_mots ) == 1 ) {
            chemin = getenv( "HOME" );
        }
        // sinon on va dans le dossier donné en deuxième mot
        else {
            chemin = string_vector_get( &lignes_mots, 1 );
        }
        if ( chemin == NULL || chdir( chemin ) == -1 ) {
            perror( "cd" );
        }
    }

    // tout le reste est une commande inconnue
    else {
        printf( "commande inconnue\n" );
    }

    // on libère les mots de la ligne
    string_vector_free( &lignes_mots );
}
