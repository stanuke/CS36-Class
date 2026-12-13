// Tests for issue #32: rarity tiers, skill offers, the AI's pick, and the
// burn / stun / lifesteal effects.

#include <assert.h>
#include <stdio.h>

#include "battle.h"
#include "combat.h"
#include "moves.h"
#include "skills.h"
#include "turn.h"

static const double ALL_PASS[RARITY_COUNT] = {0, 0, 0, 0, 0};
static const double NONE_PASS[RARITY_COUNT] = {0.99, 0.99, 0.99, 0.99, 0.99};
static const double FIRST[RARITY_COUNT] = {0, 0, 0, 0, 0};

// ---------- the table ----------
static void test_table_has_three_per_tier(void)
{
    const char classes[2] = {CLASS_MAGE, CLASS_WARRIOR};
    for (int c = 0; c < 2; c++)
    {
        for (int tier = 0; tier < RARITY_COUNT; tier++)
        {
            int n = 0;
            for (int id = 0; id < MOVE_COUNT; id++)
            {
                const Move *mv = getMove(id);
                n += (mv->cls == classes[c] && (int)mv->rarity == tier);
            }
            assert(n >= 3);
        }
    }
    // chances from the issue: 40 / 20 / 8 / 3 / 1 %
    assert(RARITY_CHANCE_PCT[RARITY_COMMON] == 40);
    assert(RARITY_CHANCE_PCT[RARITY_UNCOMMON] == 20);
    assert(RARITY_CHANCE_PCT[RARITY_RARE] == 8);
    assert(RARITY_CHANCE_PCT[RARITY_EPIC] == 3);
    assert(RARITY_CHANCE_PCT[RARITY_LEGENDARY] == 1);
}

// ---------- offers ----------
static void test_offer_rolls(void)
{
    int known[] = {MOVE_ARCANE_BOLT, MOVE_FIREBALL};
    int offers[MAX_OFFERS];

    // nothing passes: no offers
    assert(rollOffers(CLASS_MAGE, known, 2, NONE_PASS, FIRST, offers) == 0);

    // everything passes: capped at 3, rarest tiers first
    assert(rollOffers(CLASS_MAGE, known, 2, ALL_PASS, FIRST, offers) == MAX_OFFERS);
    assert(getMove(offers[0])->rarity == RARITY_LEGENDARY);
    assert(getMove(offers[1])->rarity == RARITY_EPIC);
    assert(getMove(offers[2])->rarity == RARITY_RARE);
    for (int i = 0; i < MAX_OFFERS; i++)
    {
        assert(getMove(offers[i])->cls == CLASS_MAGE);
    }

    // a roll just under the chance passes, exactly at the chance doesn't
    double rare[RARITY_COUNT] = {0.99, 0.99, 0.0799, 0.99, 0.99};
    assert(rollOffers(CLASS_MAGE, known, 2, rare, FIRST, offers) == 1);
    assert(getMove(offers[0])->rarity == RARITY_RARE);
    rare[RARITY_RARE] = 0.08;
    assert(rollOffers(CLASS_MAGE, known, 2, rare, FIRST, offers) == 0);

    // the pick roll chooses within the tier
    double common[RARITY_COUNT] = {0.0, 0.99, 0.99, 0.99, 0.99};
    double last[RARITY_COUNT] = {0.999, 0, 0, 0, 0};
    assert(rollOffers(CLASS_WARRIOR, NULL, 0, common, FIRST, offers) == 1);
    assert(offers[0] == MOVE_SWING);
    assert(rollOffers(CLASS_WARRIOR, NULL, 0, common, last, offers) == 1);
    assert(offers[0] == MOVE_JAB);
}

static void test_offers_skip_known(void)
{
    // knows every common mage skill: a common-only roll offers nothing
    int known[] = {MOVE_ARCANE_BOLT, MOVE_FIREBALL, MOVE_FROST_SHARD};
    double common[RARITY_COUNT] = {0.0, 0.99, 0.99, 0.99, 0.99};
    int offers[MAX_OFFERS];
    assert(rollOffers(CLASS_MAGE, known, 3, common, FIRST, offers) == 0);

    // and never offers the same skill twice or one it knows
    for (int trial = 0; trial < 200; trial++)
    {
        int n = randomOffers(CLASS_WARRIOR, known, 3, offers);
        assert(n >= 0 && n <= MAX_OFFERS);
        for (int i = 0; i < n; i++)
        {
            assert(getMove(offers[i])->cls == CLASS_WARRIOR);
            for (int j = i + 1; j < n; j++)
            {
                assert(offers[i] != offers[j]);
            }
        }
    }
}

static void test_full_list_gets_no_offers(void)
{
    Mage m = {0};
    Warrior w = {0};
    for (int id = MOVE_ARCANE_BOLT; m.moveCount < MAX_KNOWN_MOVES; id++)
    {
        learnMove(m.moves, &m.moveCount, id);
    }
    int offers[MAX_OFFERS];
    assert(rollSkillOffers(CLASS_MAGE, &m, &w, offers) == 0);
}

static void test_ai_pick(void)
{
    int offers[] = {MOVE_CLEAVE, MOVE_WHIRLWIND, MOVE_SHIELD_BASH};
    assert(aiPickOffer(offers, 3, 20) == MOVE_WHIRLWIND); // rare beats uncommon; more damage
    assert(aiPickOffer(offers, 1, 20) == MOVE_CLEAVE);
    assert(aiPickOffer(offers, 0, 20) == NO_MOVE);
}

// ---------- effects ----------
static void test_burn(void)
{
    Status s = {0};
    int hp = 50;
    applyEffect(EFFECT_BURN, 40, 30, "A", &hp, 100, "B", &s);
    assert(s.burnTurns == BURN_TURNS && s.burnDamage == 40 * BURN_PCT / 100);

    int health = 100;
    for (int i = 0; i < BURN_TURNS; i++)
    {
        assert(burnTick("B", &health, &s) == 8);
    }
    assert(health == 100 - 3 * 8);
    assert(burnTick("B", &health, &s) == 0); // burned out

    // a tick never takes health below 0
    s.burnTurns = 1;
    s.burnDamage = 50;
    health = 5;
    assert(burnTick("B", &health, &s) == 5 && health == 0);

    // a miss sets nothing
    Status miss = {0};
    applyEffect(EFFECT_BURN, MISSED, 0, "A", &hp, 100, "B", &miss);
    assert(miss.burnTurns == 0);
}

static void test_stun_and_cooldown(void)
{
    Mage m = {.mName = "M", .mHealth = 100, .mMana = 100, .spellPower = 20};
    Warrior w = {.wName = "W", .wHealth = 100, .attack = 20};
    giveStarterMoves(&m, &w);
    BattleRound r = {0};

    int hp = 100;
    applyEffect(EFFECT_STUN, 20, 20, "M", &hp, 100, "W", &w.status);
    assert(w.status.stunned == 1);
    assert(warriorTurn(&m, &w, MOVE_SWING) == 0); // loses the move
    assert(w.status.stunned == 0 && w.stamina == WARRIOR_MAX_STAMINA);
    endRound(&m, &w, &r);

    // the very next round it can't be stunned again
    applyEffect(EFFECT_STUN, 20, 20, "M", &hp, 100, "W", &w.status);
    assert(w.status.stunned == 0);
    endRound(&m, &w, &r);

    // the round after, it can
    applyEffect(EFFECT_STUN, 20, 20, "M", &hp, 100, "W", &w.status);
    assert(w.status.stunned == 1);

    // a stunned player isn't asked for a move
    assert(askPlayerMove(CLASS_WARRIOR, &m, &w) == NO_MOVE);
}

static void test_lifesteal(void)
{
    Status s = {0};
    int hp = 50;
    applyEffect(EFFECT_LIFESTEAL, 40, 30, "A", &hp, 100, "B", &s);
    assert(hp == 50 + 30 * LIFESTEAL_PCT / 100);

    hp = 95;
    applyEffect(EFFECT_LIFESTEAL, 40, 30, "A", &hp, 100, "B", &s);
    assert(hp == 100); // capped at max health

    hp = 95;
    applyEffect(EFFECT_LIFESTEAL, 40, 30, "A", &hp, 0, "B", &s);
    assert(hp == 110); // max 0: no cap
}

static void test_burn_counts_for_the_attacker(void)
{
    Mage m = {.mName = "M", .mHealth = 100};
    Warrior w = {.wName = "W", .wHealth = 100, .maxStamina = WARRIOR_MAX_STAMINA};
    w.status.burnTurns = 1;
    w.status.burnDamage = 7;
    BattleRound r = {0};
    endRound(&m, &w, &r);
    assert(r.mageDamage == 7 && r.warriorDamage == 0 && w.wHealth == 93);
    assert(w.stamina == STAMINA_REGEN);
}

int main(void)
{
    test_table_has_three_per_tier();
    test_offer_rolls();
    test_offers_skip_known();
    test_full_list_gets_no_offers();
    test_ai_pick();
    test_burn();
    test_stun_and_cooldown();
    test_lifesteal();
    test_burn_counts_for_the_attacker();
    puts("test_skills: all passed");
    return 0;
}
