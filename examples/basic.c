#include <stdio.h>
#include <stdlib.h>
#include "mojibaked.h"

int main(void)
{
    const char *broken = "Ol\xc3\x83\xc2\xa1! Caf\xc3\x83\xc2\xa9"; /* OlÃ¡! Café */
    size_t needed;
    char *fixed;

    printf("Input: %s\n", broken);
    printf("Mojibake score: %zu\n", mojibaked_score_utf8(broken));
    printf("Looks like mojibake: %s\n",
           mojibaked_looks_mojibake(broken) ? "yes" : "no");

    needed = mojibaked_fix_utf8(broken, NULL, 0);
    if (needed == MOJIBAKED_SIZE_ERROR) {
        fputs("Could not repair input\n", stderr);
        return 1;
    }

    fixed = (char *)malloc(needed + 1);
    if (!fixed)
        return 1;

    if (mojibaked_fix_utf8(broken, fixed, needed + 1) == MOJIBAKED_SIZE_ERROR) {
        free(fixed);
        return 1;
    }

    printf("Repaired: %s\n", fixed);
    free(fixed);
    return 0;
}
