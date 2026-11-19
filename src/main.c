#include "scanner.h"
#include <stdio.h>

int main(void) {
    //! Not on a stdin basis !!
    FILE *input = fopen("./ifj26.txt", "r");
    if (input == NULL) {
        fprintf(stderr, "Error: Could not open ifj26.txt\n");
        return 1;
    }

    scanner_init();

    struct Token t;

    do {
        t = next_token(input);

        // Parser
        // Semantics
        // Code gen

    } while (t.type != TOK_EOF);

    scanner_free();
    fclose(input);

    return 0;
}
