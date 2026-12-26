#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mojibaked.h"

static void test_score(void)
{
    assert(mojibaked_score_utf8("plain ASCII") == 0);
    assert(mojibaked_looks_mojibake("caf\xc3\x83\xc2\xa9") != 0);
}

static void test_fix(void)
{
    const char *broken = "caf\xc3\x83\xc2\xa9";
    const char *expected = "caf\xc3\xa9";
    char out[64];
    size_t n = mojibaked_fix_utf8(broken, out, sizeof out);

    assert(n != MOJIBAKED_SIZE_ERROR);
    assert(strcmp(out, expected) == 0);
}

static void test_small_buffer(void)
{
    char out[2] = {'X', 'Y'};
    size_t n = mojibaked_fix_utf8("caf\xc3\x83\xc2\xa9", out, sizeof out);
    assert(n == strlen("caf\xc3\xa9"));
    assert(out[0] == 'X' && out[1] == 'Y');
}

int main(void)
{
    test_score();
    test_fix();
    test_small_buffer();
    puts("All mojibaked tests passed.");
    return 0;
}
