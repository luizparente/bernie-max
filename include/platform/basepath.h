/*
 * basepath.h - Where the game's own files live: the folder the executable is in.
 */
#ifndef BERNIE_BASEPATH_H
#define BERNIE_BASEPATH_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Writes the path of the file `name` in the executable's folder into `out`
 * (terminated). False, with `out` empty, when the folder is not known or the
 * path does not fit.
 */
bool platform_path_beside_exe(const char *name, char *out, size_t capacity);

#endif /* BERNIE_BASEPATH_H */
