/*
 * halls.c - See halls.h.
 */
#include "world/halls.h"

#include <stddef.h>

void halls_event(Halls *halls, HallsEventKind what, Vec2 at)
{
    if (halls != NULL && halls->event_count < MAX_HALLS_EVENTS) {
        halls->events[halls->event_count++] = (HallsEvent){ what, at };
    }
}
