#ifndef EVENTS_H
#define EVENTS_H
#include <stddef.h>
typedef enum
{
    EV_MOVE_USED,
    EV_MISS,
    EV_DODGE,
    EV_HIT,
    EV_CRIT,
    EV_BURN_APPLIED,
    EV_BURN_TICK,
    EV_STUNNED,
    EV_STUN_SKIP,
    EV_LIFESTEAL,
    EV_REST,
    EV_LEVEL_UP,
    EV_SKILL_LEARNED,
    EV_GEAR_EQUIPPED,
    EV_NUKE,
    EV_FAINT,
    EV_ROUND,
    EV_XP
} EventType;
typedef struct
{
    EventType type;
    char actor, target;
    int amount, moveId;
} BattleEvent;
typedef struct
{
    BattleEvent *items;
    size_t count, capacity;
    int failed;
} EventQueue;
// Only the active window listens. The terminal and profile loader run with no sink.
void events_set_sink(EventQueue *q);
// The queue events go to now, or NULL.
EventQueue *events_get_sink(void);
void events_emit(BattleEvent e);
void events_free(EventQueue *q);
#endif
