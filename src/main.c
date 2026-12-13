#include <stdlib.h>

#include "Shell.h"

int main(void)
{
    // on crée le shell on le lance puis on le libère
    struct Shell shell;
    shell_init( &shell );
    shell_run( &shell );
    shell_free( &shell );
    return EXIT_SUCCESS;
}
