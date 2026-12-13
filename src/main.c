#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "StringVector.h"

#include "Shell.h"


int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    struct Shell shell;
    shell_init(& shell);
    shell_run(& shell);
    shell_free(& shell);
    return (EXIT_SUCCESS);
}