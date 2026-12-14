#include "anim.h"
#include "scene.h"
#include "stage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

// Frame index at tick N for each loop mode (plan 4.3: 60 ticks = 1 second).
static void clips(void)
{
    Clip loop = {"idle", 4, 10, LOOP}, once = {"attack", 4, 5, ONCE}, hold = {"faint", 3, 8, HOLD};
    assert(clip_length(&loop) == 40 && clip_length(&once) == 20);
    const int ticks[] = {0, 9, 10, 39, 40, 85};
    const int expect[] = {0, 0, 1, 3, 0, 0};
    for (int i = 0; i < 6; i++)
        assert(clip_frame(&loop, ticks[i]) == expect[i]);
    assert(clip_frame(&once, 0) == 0 && clip_frame(&once, 19) == 3 && clip_frame(&once, 20) == -1);
    assert(clip_frame(&hold, 7) == 0 && clip_frame(&hold, 16) == 2 && clip_frame(&hold, 999) == 2);
    assert(clip_frame(&loop, -5) == 0);
}
// idle -> attack -> idle, hit, faint holds, victory loops.
static void machine(void)
{
    Manifest m;
    anim_default(&m);
    assert(m.count == ANIM_STATES && manifest_clip(&m, "faint")->mode == HOLD);
    assert(!manifest_clip(&m, "dance"));
    Animator a = {0};
    assert(anim_update(&a, &m, 25) == 2 && a.state == ANIM_IDLE);
    anim_play(&a, ANIM_ATTACK, 100);
    assert(anim_update(&a, &m, 100) == 0 && anim_update(&a, &m, 115) == 3);
    assert(a.state == ANIM_ATTACK);
    assert(anim_update(&a, &m, 120) == 0 && a.state == ANIM_IDLE && a.start == 120);
    anim_play(&a, ANIM_HIT, 200);
    assert(anim_update(&a, &m, 206) == 1 && a.state == ANIM_HIT);
    anim_update(&a, &m, 212);
    assert(a.state == ANIM_IDLE);
    anim_play(&a, ANIM_FAINT, 300);
    assert(anim_update(&a, &m, 1000) == 2 && a.state == ANIM_FAINT);
    anim_play(&a, ANIM_VICTORY, 0);
    assert(anim_update(&a, &m, 12) == 1 && anim_update(&a, &m, 24) == 0);
    assert(a.state == ANIM_VICTORY);

    // A manifest without some clips borrows the built-in ones.
    Manifest only = {1, {{"idle", 2, 30, LOOP}}};
    Animator b = {ANIM_HIT, 0};
    assert(anim_update(&b, &only, 11) == 1 && anim_update(&b, &only, 12) == 0);
    assert(b.state == ANIM_IDLE);
    assert(anim_update(&b, &only, 12 + 30) == 1);
}
// The idle bob moves 2-4px, and the two fighters are out of step.
static void bob(void)
{
    Manifest m;
    anim_default(&m);
    Animator a = {0};
    int lo = 0, hi = 0, differ = 0;
    for (int t = 0; t < 128; t++)
    {
        Pose p = anim_pose(&a, &m, t, 0, 1), q = anim_pose(&a, &m, t, 4, -1);
        assert(p.dx == 0 && p.dy == scene_bob_offset(t / 8, 0));
        lo = p.dy < lo ? p.dy : lo;
        hi = p.dy > hi ? p.dy : hi;
        differ += p.dy != q.dy;
    }
    assert(hi - lo >= 2 && hi - lo <= 4 && differ > 64);
    // Attack lunges toward the foe, hit leans away, faint sinks.
    anim_play(&a, ANIM_ATTACK, 0);
    assert(anim_pose(&a, &m, 1, 0, 1).dx < 0 && anim_pose(&a, &m, 12, 0, 1).dx > 0);
    assert(anim_pose(&a, &m, 12, 0, -1).dx < 0);
    anim_play(&a, ANIM_HIT, 0);
    assert(anim_pose(&a, &m, 1, 0, 1).dx < 0);
    anim_play(&a, ANIM_FAINT, 0);
    assert(anim_pose(&a, &m, 100, 0, 1).dy == 16);
}
// Events start the animations; manifests load from <class>/<view>/anim.txt.
static void stage(void)
{
    Mage mg = {.mName = "Merlin", .mHealth = 10, .maxHealth = 10};
    Warrior w = {.wName = "Conan", .wHealth = 10, .maxHealth = 10};
    Stage s;
    stage_init(&s, "sprites", &mg, &w);
    assert(s.clips[0][1].count == ANIM_STATES); // no anim.txt yet: the built-in clips
    stage_react(&s, &(BattleEvent){EV_MOVE_USED, 'M', 'W', 5, 0}, 10);
    stage_react(&s, &(BattleEvent){EV_HIT, 'M', 'W', 5, 0}, 12);
    assert(s.anim[0].state == ANIM_ATTACK && s.anim[1].state == ANIM_HIT && s.anim[1].start == 12);
    stage_react(&s, &(BattleEvent){EV_FAINT, 'M', 'W', 0, 0}, 14);
    stage_react(&s, &(BattleEvent){EV_BURN_TICK, 'M', 'W', 3, 0}, 15);
    assert(s.anim[1].state == ANIM_FAINT); // a fainted fighter stays down
    stage_close(&s);

    mkdir("build/anim", 0755);
    mkdir("build/anim/mage", 0755);
    mkdir("build/anim/mage/back", 0755);
    FILE *f = fopen("build/anim/mage/back/anim.txt", "w");
    assert(f);
    fputs("# name frames ticks loop\nidle 4 10 loop\nattack 6 3 once\n", f);
    fclose(f);
    stage_init(&s, "build/anim", &mg, &w);
    assert(s.clips[0][1].count == 2 && manifest_clip(&s.clips[0][1], "attack")->count == 6);
    assert(s.clips[0][0].count == ANIM_STATES && s.clips[1][1].count == ANIM_STATES);
    stage_close(&s);
}
int main(void)
{
    clips();
    machine();
    bob();
    stage();
    puts("test_anim: all passed");
    return 0;
}
