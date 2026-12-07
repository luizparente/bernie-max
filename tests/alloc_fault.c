#include "alloc_fault.h"

#include <stddef.h>

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);

static long g_countdown = -1;       /* allocations still to pass before the failure; -1: not armed */
static int g_injected;
static long g_seen;                 /* allocations made while armed or counting */

static int should_fail(void)
{
    g_seen++;
    if (g_countdown < 0) {
        return 0;
    }
    if (g_countdown == 0) {
        g_countdown = -1;
        g_injected++;
        return 1;
    }
    g_countdown--;
    return 0;
}

void *__wrap_malloc(size_t size);
void *__wrap_calloc(size_t count, size_t size);

void *__wrap_malloc(size_t size)
{
    return should_fail() ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t count, size_t size)
{
    return should_fail() ? NULL : __real_calloc(count, size);
}

void alloc_fail_nth(long n)
{
    g_countdown = n;
    g_injected = 0;
}

int alloc_fail_done(void)
{
    g_countdown = -1;
    return g_injected;
}

long alloc_sweep(void (*body)(void *arg, int failed), void *arg, long limit)
{
    g_seen = 0;
    g_countdown = -1;
    body(arg, 0);
    const long total = g_seen;
    for (long n = 0; n < total && (limit == 0 || n < limit); n++) {
        alloc_fail_nth(n);
        body(arg, 1);
        (void)alloc_fail_done();
    }
    return total;
}
