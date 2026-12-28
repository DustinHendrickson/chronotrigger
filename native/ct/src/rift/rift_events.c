/* rift_events.c: what happens on the way. Each choice says what it costs and brings, and how likely it is. */
#include <stdio.h>

#include "rift/rift_parts.h"

#define NOTHING { NULL, 0, 0, 0, 0 }
const RiftEvent rift_events[] = {
    { "The old fountain", { "Clear water rises from a", "crack in time. It hums." }, {
        { "Drink: heal 40%", 100, { "Cool and sweet.", DOES_HEAL, 40, 0, 0 }, NOTHING },
        { "Dive in: 60% great gift", 60, { "Something waits below!", DOES_CARDS, CARDS_FINE, 0, 0 },
          { "Cold hands pull you down.", DOES_HURT, 25, 0, 0 } },
        { "Leave it", 100, { "You walk on.", 0, 0, 0, 0 }, NOTHING } } },
    { "Melchior's cart", { "An old smith mends a wheel", "and asks you for a hand." }, {
        { "Help: 15% HP for a level", 100, { "Hard work makes you strong.", DOES_HURT, 15, DOES_LEVEL, 1 }, NOTHING },
        { "Buy a tale: learn a skill", 100, { "He knows every old trick.", DOES_MONEY, -10, DOES_CARDS, CARDS_SKILLS }, NOTHING },
        { "Walk past", 100, { "He grumbles and hammers on.", 0, 0, 0, 0 }, NOTHING } } },
    { "The Nu", { "A Nu sleeps on the path.", "Something shines below it." }, {
        { "Scratch it: 50% crystals", 50, { "It giggles and rolls over.", DOES_CRYSTALS, 5, 0, 0 },
          { "Nu! It slaps everybody.", DOES_HURT, 30, 0, 0 } },
        { "Wait: heal 20%", 100, { "You nap beside it.", DOES_HEAL, 20, 0, 0 }, NOTHING },
        { "Go around", 100, { "It snores.", 0, 0, 0, 0 }, NOTHING } } },
    { "Norstein's bet", { "Double or nothing, says a", "man with a silver point." }, {
        { "Bet: 50% win", 50, { "Heads! He pays up.", DOES_MONEY, 12, 0, 0 },
          { "Tails. He laughs.", DOES_MONEY, -12, 0, 0 } },
        { "Tip the table: fight", 100, { "His friends stand up.", DOES_FIGHT, 0, 0, 0 }, NOTHING },
        { "Not today", 100, { "Come back richer, he says.", 0, 0, 0, 0 }, NOTHING } } },
    { "A torn gate", { "Blue light flickers. Beyond", "it stands another you." }, {
        { "Trade life for power", 100, { "It takes 12% max HP.", DOES_LIFE, -12, DOES_CARDS, CARDS_FINE }, NOTHING },
        { "Trade power for life", 100, { "You feel larger, not wiser.", DOES_LIFE, 12, DOES_FIGURE, -2 }, NOTHING },
        { "Look away", 100, { "The gate closes.", 0, 0, 0, 0 }, NOTHING } } },
    { "The lost child", { "A child cries for a cat.", "Growls come from the wood." }, {
        { "Search: fight an elite", 100, { "It was no cat.", DOES_FIGHT, 0, 0, 0 }, NOTHING },
        { "Pay for a new cat", 100, { "A smile, and a lucky charm.", DOES_MONEY, -6, DOES_FIGURE, 2 }, NOTHING },
        { "Hurry on", 100, { "The crying fades.", 0, 0, 0, 0 }, NOTHING } } },
    { "Ozzie's toll", { "A green guard blocks a", "bridge. Pay the great me!" }, {
        { "Pay the toll: heal 25%", 100, { "He even has tea.", DOES_MONEY, -8, DOES_HEAL, 25 }, NOTHING },
        { "Push him: 65% find money", 65, { "He drops his purse.", DOES_MONEY, 14, 0, 0 },
          { "A trap door opens!", DOES_HURT, 25, 0, 0 } },
        { "Swim across: lose 10% HP", 100, { "Wet, but across.", DOES_HURT, 10, 0, 0 }, NOTHING } } },
    { "The black altar", { "Cold flames ask for blood", "and offer a power." }, {
        { "Give 35% HP: a power", 100, { "The flames go out.", DOES_HURT, 35, DOES_POWER, 1 }, NOTHING },
        { "Break it: crystals, hurts", 100, { "Splinters fly.", DOES_CRYSTALS, 5, DOES_HURT, 15 }, NOTHING },
        { "Back away", 100, { "The flames watch you go.", 0, 0, 0, 0 }, NOTHING } } },
    { "Gato's song", { "A singing robot wants to", "spar. Beat me up, it sings." }, {
        { "Spar: a level for 20% HP", 100, { "Win or lose, you learn.", DOES_HURT, 20, DOES_LEVEL, 1 }, NOTHING },
        { "Sing along: 70% money", 70, { "Silver points for all!", DOES_MONEY, 10, 0, 0 },
          { "Out of tune. How sad.", DOES_NONE, 0, 0, 0 } },
        { "Cover your ears", 100, { "La la la...", 0, 0, 0, 0 }, NOTHING } } },
    { "The time egg", { "An egg ticks in the sand.", "It is warm." }, {
        { "Keep it warm: 50% a power", 50, { "It hatches into light.", DOES_POWER, 1, 0, 0 },
          { "It hatches and bites.", DOES_HURT, 20, 0, 0 } },
        { "Sell it", 100, { "A trader takes it gladly.", DOES_MONEY, 9, 0, 0 }, NOTHING },
        { "Bury it again", 100, { "The ticking stops.", 0, 0, 0, 0 }, NOTHING } } },
    { "Mystic camp", { "Imps play cards around a", "fire and wave at you." }, {
        { "Join them: 60% money", 60, { "You clean them out.", DOES_MONEY, 12, 0, 0 },
          { "They clean you out.", DOES_MONEY, -8, 0, 0 } },
        { "Share the fire: heal 25%", 100, { "Good stew, for imps.", DOES_HEAL, 25, 0, 0 }, NOTHING },
        { "Attack: fight an elite", 100, { "Their chief wakes up.", DOES_FIGHT, 0, 0, 0 }, NOTHING } } },
    { "Zeal's library", { "Books float by. One opens", "all by itself." }, {
        { "Read it: learn a skill", 75, { "The words stay with you.", DOES_CARDS, CARDS_SKILLS, 0, 0 },
          { "The words burn!", DOES_HURT, 20, 0, 0 } },
        { "Study: a level for 15% HP", 100, { "Your eyes hurt.", DOES_LEVEL, 1, DOES_HURT, 15 }, NOTHING },
        { "Close the book", 100, { "It sighs.", 0, 0, 0, 0 }, NOTHING } } },
    { "The wishing bell", { "Leene's bell stands here,", "out of its time." }, {
        { "Ring it: max HP up 8%", 100, { "Its sound goes through you.", DOES_LIFE, 8, 0, 0 }, NOTHING },
        { "Chip it: 6 crystals", 100, { "It was full of crystal.", DOES_CRYSTALS, 6, 0, 0 }, NOTHING },
        { "Listen: heal 35%", 100, { "Peace, for a while.", DOES_HEAL, 35, 0, 0 }, NOTHING } } },
    { "A locked chest", { "It has a black seal, and", "it hums as you come near." }, {
        { "Force it, for 25% HP", 100, { "The seal burns, then gives.", DOES_HURT, 25, DOES_CARDS, CARDS_FINE }, NOTHING },
        { "Pay a locksmith", 100, { "Click. He asks nothing.", DOES_MONEY, -14, DOES_CARDS, CARDS_FINE }, NOTHING },
        { "Leave it", 100, { "Some seals are for good.", 0, 0, 0, 0 }, NOTHING } } }
};

unsigned rift_event_drawn(void)
{
    unsigned drawn;

    if (rift.run.events_seen == (1u << COUNT(rift_events)) - 1) {
        rift.run.events_seen = 0;
    }
    do {
        drawn = rift_draw_below(COUNT(rift_events));
    } while (rift.run.events_seen & (1u << drawn));
    rift.run.events_seen |= 1u << drawn;
    return drawn;
}

u32 rift_event_money(int amount)
{
    return (u32)(amount < 0 ? -amount : amount) * (10u + 5u * arena.wave);
}

static void hurt(unsigned percent)
{
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);
        unsigned loss = who->hp_most_with_gear * percent / 100;

        who->hp = (u16)(who->hp > loss ? who->hp - loss : 1);
    }
}

static void change_life(int percent)
{
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);

        rift_raise(who, FIGURE_LIFE, who->hp_most * percent / 100);
        who->hp = who->hp > who->hp_most ? who->hp_most : who->hp;
    }
}

static void add_told(const char *format, unsigned amount, const char *name)
{
    if (rift.told_lines < COUNT(rift.told)) {
        snprintf(rift.told[rift.told_lines++], sizeof rift.told[0], format, amount, name);
    }
}

static void do_deed(Deed deed, int amount)
{
    unsigned size = (unsigned)(amount < 0 ? -amount : amount);
    u32 money = rift_event_money(amount);

    switch (deed) {
    case DOES_HEAL:
        rift_heal(size);
        add_told("Everybody heals %u%%.%s", size, "");
        break;
    case DOES_HURT:
        hurt(size);
        add_told("Everybody loses %u%% HP.%s", size, "");
        break;
    case DOES_MONEY:
        if (amount < 0) {
            money = money < game.money ? money : game.money;
            game.money -= money;
        } else {
            game.money = game.money + money < MOST_MONEY ? game.money + money : MOST_MONEY;
        }
        add_told(amount < 0 ? "You pay %u G.%s" : "You get %u G.%s", (unsigned)money, "");
        break;
    case DOES_CRYSTALS:
        rift.run.crystals += (u16)size;
        add_told("You find %u crystals.%s", size, "");
        break;
    case DOES_LEVEL:
        rift_level_up();
        add_told("Everybody gains %u level.%s", 1, "");
        break;
    case DOES_LIFE:
        change_life(amount);
        add_told(amount < 0 ? "Max HP falls by %u%%.%s" : "Max HP rises by %u%%.%s", size, "");
        break;
    case DOES_FIGURE: {
        RiftFigure figure = (RiftFigure)rift_draw_below(FIGURE_WARD + 1);

        for (unsigned place = 0; place < rift_members(); place++) {
            rift_raise(member_of(place), figure, amount);
        }
        add_told(amount < 0 ? "All lose %u %s." : "All gain %u %s.", size, figure_names[figure]);
        break;
    }
    case DOES_POWER: {
        Power power = (Power)rift_draw_below(POWERS);

        for (unsigned n = 0; n < POWERS && (power == POWER_SANDS || rift_has(power)); n++) {
            power = (Power)((power + 1) % POWERS);
        }
        rift.run.powers |= 1u << power;
        add_told("New power%.0u: %s.", 0, power_texts[power].name);
        break;
    }
    case DOES_CARDS:
        rift.follows = NODE_SHRINE;
        rift.sort = (CardSort)amount;
        break;
    case DOES_FIGHT:
        rift.follows = NODE_ELITE;
        break;
    default:
        break;
    }
}

void rift_event_choose(unsigned chosen)
{
    const EventChoice *choice = &rift_events[rift.event].choices[chosen];
    const Outcome *out = rift_draw_below(100) < choice->odds ? &choice->good : &choice->bad;

    rift.event_says = out->says;
    rift.follows = NODE_NONE;
    rift.told_lines = 0;
    do_deed((Deed)out->deed, out->amount);
    do_deed((Deed)out->deed_2, out->amount_2);
}
