#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "StringVector.h"

void
string_vector_init( struct StringVector *this, size_t capacity )
{
    this->capacity = capacity;
    this->size     = 0;
    this->strings  = malloc( capacity * sizeof( char * ) );
}

void
string_vector_free( struct StringVector *this )
{
    for ( int i = 0; i < (int)( this->size ); i++ ) {
        free( this->strings[i] );
    }
    free( this->strings );
}

void
string_vector_add( struct StringVector *this, const char *begin, const char *end )
{
    // tableau plein donc on double sa taille
    if ( this->capacity == this->size ) {
        this->capacity *= 2;
        this->strings = realloc( this->strings, this->capacity * sizeof( char * ) );
    }
    // begin à NULL sert à mettre un NULL en fin de tableau pour execvp
    if ( NULL == begin )
        this->strings[this->size++] = NULL;
    else
        this->strings[this->size++] = strndup( begin, end - begin );
}

size_t
string_vector_size( const struct StringVector *this )
{
    return this->size;
}

char *
string_vector_get( const struct StringVector *this, size_t index )
{
    return this->strings[index];
}

struct StringVector
split_line( char *line )
{
    struct StringVector tokens;
    string_vector_init( &tokens, 8 );

    // début du mot en cours et NULL quand on n est pas dans un mot
    char *start = NULL;
    for ( char *p = line; *p != '\0'; p++ ) {
        if ( ( start == NULL ) && !isspace( *p ) ) {
            // on entre dans un nouveau mot
            start = p;
        }
        else if ( ( start != NULL ) && isspace( *p ) ) {
            // on sort du mot donc on le garde
            string_vector_add( &tokens, start, p );
            start = NULL;
        }
    }
    // dernier mot quand la ligne ne finit pas par un espace ou un retour à la ligne
    if ( start != NULL ) {
        string_vector_add( &tokens, start, start + strlen( start ) );
    }
    return tokens;
}

char *
strjoinarray( char *dest, const struct StringVector *this, size_t first, size_t last, char *glue )
{
    *dest = '\0';
    for ( size_t i = first; i < last; i++ ) {
        // le séparateur va entre deux mots et jamais avant le premier
        if ( i > first ) {
            strcat( dest, glue );
        }
        strcat( dest, this->strings[i] );
    }
    return dest;
}
