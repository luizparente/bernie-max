/*
 * alloc_fault.h - Makes the n-th allocation fail, to test every "out of memory" path.
 *
 * The test binary is linked with --wrap=malloc --wrap=calloc (Makefile), so every
 * allocation made by the game's code goes through here first. Normally it passes
 * straight on; after alloc_fail_nth(n) the n-th allocation from then on (0 is the
 * very next) returns NULL, once. alloc_sweep() runs a function again and again,
 * failing each allocation it makes in turn, until a run in which nothing failed
 * (the function has no more allocations to fail): after each run the function must
 * have cleaned up, which the sanitizer run (leaks) proves.
 */
#ifndef BERNIE_TEST_ALLOC_FAULT_H
#define BERNIE_TEST_ALLOC_FAULT_H

/* Arms the failure of the n-th allocation from now (0: the next one). */
void alloc_fail_nth(long n);

/* Disarms it; returns whether a failure was actually injected since it was armed. */
int alloc_fail_done(void);

/*
 * Runs `body(arg, failed)` once with no failure and then once per allocation it
 * makes, with that allocation failing (`failed` is true then). Returns how many
 * allocations the unfailed run made. At most `limit` allocations are failed (0: all).
 */
long alloc_sweep(void (*body)(void *arg, int failed), void *arg, long limit);

#endif /* BERNIE_TEST_ALLOC_FAULT_H */
