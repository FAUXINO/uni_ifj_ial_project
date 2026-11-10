#include "error.h"
#include <stdio.h>
#include <stdlib.h>

void error_exit(ErrorCode code, int line, const char* message)
{
    if(line > 0) {
        fprintf(stderr, "Error (code %d) at line %d: %s\n", code, line, message);
    } else {
        fprintf(stderr, "Error (code %d): %s\n", code, message);
    }
    exit(code);
}
