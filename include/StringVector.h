#ifndef STRINGVECTOR_H
#define STRINGVECTOR_H

#include <stdio.h>

// tableau dynamique de chaînes
struct StringVector {
    size_t capacity;
    size_t size;
    char **strings;
};

void string_vector_init( struct StringVector *this, size_t capacity );
void string_vector_free( struct StringVector *this );

void   string_vector_add( struct StringVector *this, const char *start, const char *end );
size_t string_vector_size( const struct StringVector *this );
char * string_vector_get( const struct StringVector *this, size_t index );

// découpe une ligne en mots séparés par des espaces
struct StringVector split_line( char *line );

// colle les chaînes de first à last exclu dans dest avec glue entre chaque chaîne
// dest doit être assez grand pour tout recevoir
char *              strjoinarray( char *dest,
                                  const struct StringVector *this,
                                  size_t first,
                                  size_t last,
                                  char * glue );

#endif
