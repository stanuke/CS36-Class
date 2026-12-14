#include "events.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
static EventQueue *sink;
void events_set_sink(EventQueue *q) { sink = q; }
EventQueue *events_get_sink(void) { return sink; }
void events_emit(BattleEvent e)
{
    EventQueue *q = sink;
    if (!q || q->failed)
        return;
    if (q->count == q->capacity)
    {
        size_t n = q->capacity ? q->capacity * 2 : 64;
        BattleEvent *items = n <= q->capacity || n > SIZE_MAX / sizeof *items
                                 ? NULL
                                 : realloc(q->items, n * sizeof *items);
        if (!items)
        {
            q->failed = 1;
            fprintf(stderr, "Battle log full.\n");
            return;
        }
        q->items = items;
        q->capacity = n;
    }
    q->items[q->count++] = e;
}
void events_free(EventQueue *q)
{
    if (sink == q)
        sink = NULL;
    free(q->items);
    *q = (EventQueue){0};
}
