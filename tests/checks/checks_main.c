/*
 * checks_main.c - The runner of `make checks` (checks.h): the report against known_failures.txt. `--sheet STAGE DIR` draws an art sheet instead (sheet.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "checks.h"
#include "sheet.h"

#define KNOWN_FILE "tests/checks/known_failures.txt"
#define MAX_RULES 2048
#define ID_LENGTH 96

int g_test_checks;              /* test.h's CHECK, used by tests/foes.c when it stands a creature up */
int g_test_failures;

typedef struct Rule {
    char id[ID_LENGTH];
    char why[128];
    bool ok;
    bool known;
} Rule;

static Rule g_rules[MAX_RULES];
static int g_count;

void check_rule(const char *id, bool ok, const char *why)
{
    if (g_count >= MAX_RULES) {
        fprintf(stderr, "checks: too many rules, raise MAX_RULES\n");
        exit(2);
    }
    Rule *rule = &g_rules[g_count++];
    snprintf(rule->id, sizeof rule->id, "%s", id);
    snprintf(rule->why, sizeof rule->why, "%s", why == NULL ? "" : why);
    rule->ok = ok;
    rule->known = false;
}

/* Reads the list: one id a line, `#` starts a comment. Returns how many listed ids were not asked at all. */
static int read_known(void)
{
    FILE *file = fopen(KNOWN_FILE, "r");
    if (file == NULL) {
        return 0;
    }
    int stale = 0;
    char line[256];
    while (fgets(line, sizeof line, file) != NULL) {
        char id[ID_LENGTH];
        if (line[0] == '#' || sscanf(line, "%95s", id) != 1) {
            continue;
        }
        bool asked = false;
        for (int i = 0; i < g_count; i++) {
            if (strcmp(g_rules[i].id, id) == 0) {
                g_rules[i].known = true;
                asked = true;
            }
        }
        if (!asked) {
            printf("STALE  %s: listed in %s but no longer asked; remove the line\n", id, KNOWN_FILE);
            stale++;
        }
    }
    fclose(file);
    return stale;
}

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "--sheet") == 0) {
        return draw_sheet(argv[2], argv[3]) ? 0 : 1;
    }
    check_creatures();
    check_pictures();
    check_props();
    check_weapons();
    check_docs();

    int bad = read_known();
    int known = 0;
    for (int i = 0; i < g_count; i++) {
        const Rule *rule = &g_rules[i];
        if (!rule->ok && !rule->known) {
            printf("FAIL   %s: %s\n", rule->id, rule->why);
            bad++;
        } else if (rule->ok && rule->known) {
            printf("FIXED  %s: remove it from %s\n", rule->id, KNOWN_FILE);
            bad++;
        } else if (!rule->ok) {
            known++;
        }
    }
    if (g_test_failures != 0) {
        printf("FAIL   %d creature(s) could not be stood up (tests/foes.c)\n", g_test_failures);
        bad++;
    }
    printf("checks: %d rules, %d known failures, %d new\n", g_count, known, bad);
    return bad == 0 ? 0 : 1;
}
