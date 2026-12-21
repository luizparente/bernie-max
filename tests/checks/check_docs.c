/*
 * check_docs.c - CLAUDE.md is loaded into every session: past a certain size its rules are not read. Stage history goes in docs/stages/.
 */
#include <stdio.h>

#include "checks.h"

#define CLAUDE_MD_MAX_BYTES 32000

void check_docs(void)
{
    long size = -1;
    FILE *file = fopen("CLAUDE.md", "rb");
    if (file != NULL) {
        if (fseek(file, 0, SEEK_END) == 0) {
            size = ftell(file);
        }
        fclose(file);
    }
    char why[96];
    snprintf(why, sizeof why, "%ld bytes, the budget is %d: move history to docs/", size, CLAUDE_MD_MAX_BYTES);
    check_rule("docs:claude-md-size", size > 0 && size <= CLAUDE_MD_MAX_BYTES, why);
}
