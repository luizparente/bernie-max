#include "platform/basepath.h"

#include <SDL.h>
#include <stdio.h>

bool platform_path_beside_exe(const char *name, char *out, size_t capacity)
{
    if (capacity > 0) {
        out[0] = '\0';
    }
    char *base = SDL_GetBasePath();         /* ends with the path separator */
    if (base == NULL) {
        return false;
    }
    const int length = snprintf(out, capacity, "%s%s", base, name);
    SDL_free(base);
    if (length < 0 || (size_t)length >= capacity) {
        if (capacity > 0) {
            out[0] = '\0';
        }
        return false;
    }
    return true;
}
