/* rift_events.c: what happens on the way. Each choice says what it costs and brings, and how likely it is. */
#include <stdio.h>

#include "rift/rift_parts.h"

#define NOTHING { NULL, DOES_NONE, 0, DOES_NONE, 0 }
const RiftEvent rift_events[] = {
    { "The Old Fountain",
      "Clear water wells up from a crack in time, humming softly.", {
        { "Drink the water", 100,
          { "The water is cool and sweet. Everyone feels better.", DOES_HEAL, 40, DOES_NONE, 0 },
          NOTHING },
        { "Dive to the bottom", 60,
          { "Something bright is waiting for you down there!", DOES_CARDS, CARDS_FINE, DOES_NONE, 0 },
          { "Cold hands grab at you from the dark!", DOES_HURT, 25, DOES_NONE, 0 } },
        { "Leave it alone", 100,
          { "You decide not to risk it.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Melchior's Cart",
      "Melchior the swordsmith is stuck in the mud. Can you help him out?", {
        { "Push the cart", 100,
          { "It takes all your strength, and you come out stronger.", DOES_HURT, 15, DOES_LEVEL, 1 },
          NOTHING },
        { "Buy a fighting lesson", 100,
          { "The old man knows every trick there is.", DOES_MONEY, -10, DOES_CARDS, CARDS_SKILLS },
          NOTHING },
        { "Wish him luck", 100,
          { "He grumbles and goes back to work.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "The Sleeping Nu",
      "A Nu is fast asleep in the road. Something glitters underneath it.", {
        { "Scratch its back", 50,
          { "It giggles and rolls over. Crystals!", DOES_CRYSTALS, 5, DOES_NONE, 0 },
          { "Nu! It wakes up and slaps everyone.", DOES_HURT, 30, DOES_NONE, 0 } },
        { "Take a nap beside it", 100,
          { "Its snoring is strangely soothing.", DOES_HEAL, 20, DOES_NONE, 0 },
          NOTHING },
        { "Tiptoe around it", 100,
          { "It mumbles something and sleeps on.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Norstein Bekkler",
      "A mask floats out of the dark. Care for a little wager?", {
        { "Take the bet", 50,
          { "You win! The mask pays up with a scowl.", DOES_MONEY, 12, DOES_NONE, 0 },
          { "You lose! The mask howls with laughter.", DOES_MONEY, -12, DOES_NONE, 0 } },
        { "Call him a cheat", 100,
          { "You will regret that! His guards step out of the dark.", DOES_FIGHT, 0, DOES_NONE, 0 },
          NOTHING },
        { "Walk away", 100,
          { "Come back when you feel lucky, he calls.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "The Torn Gate",
      "A time gate flickers before you. On the other side stands another you.", {
        { "Offer some of your life", 100,
          { "The other you nods, and hands you something.", DOES_LIFE, -12, DOES_CARDS, CARDS_FINE },
          NOTHING },
        { "Offer some of your skill", 100,
          { "You feel tougher, but a little less sure of yourself.", DOES_LIFE, 12, DOES_FIGURE, -2 },
          NOTHING },
        { "Step back", 100,
          { "The gate folds shut without a sound.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "The Lost Cat",
      "A child is crying for a lost cat. Something growls in the bushes.", {
        { "Search the bushes", 100,
          { "That was definitely not a cat!", DOES_FIGHT, 0, DOES_NONE, 0 },
          NOTHING },
        { "Buy the child a new cat", 100,
          { "The child beams, and gives you a lucky charm.", DOES_MONEY, -6, DOES_FIGURE, 2 },
          NOTHING },
        { "Keep walking", 100,
          { "The crying fades behind you.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Ozzie's Toll",
      "The Great Ozzie blocks the bridge. Nobody crosses for free!", {
        { "Pay the toll", 100,
          { "Ozzie is so pleased that he serves you tea.", DOES_MONEY, -8, DOES_HEAL, 25 },
          NOTHING },
        { "Shove him aside", 65,
          { "He runs off and drops his purse!", DOES_MONEY, 14, DOES_NONE, 0 },
          { "He pulls a lever, and the floor drops away!", DOES_HURT, 25, DOES_NONE, 0 } },
        { "Swim across instead", 100,
          { "The water is freezing, but you make it.", DOES_HURT, 10, DOES_NONE, 0 },
          NOTHING } } },
    { "The Black Altar",
      "Cold flames, and a dark statue. It wants blood, and offers power.", {
        { "Offer your blood", 100,
          { "The flames go out. Something new stirs in you.", DOES_HURT, 35, DOES_POWER, 1 },
          NOTHING },
        { "Smash the statue", 100,
          { "It bursts into sharp, glittering splinters.", DOES_CRYSTALS, 5, DOES_HURT, 15 },
          NOTHING },
        { "Back away slowly", 100,
          { "The flames seem to watch you leave.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Gato Wants to Play",
      "A big robot rolls up, singing. He would love a sparring match!", {
        { "Spar with Gato", 100,
          { "He hits hard, but you learn a lot.", DOES_HURT, 20, DOES_LEVEL, 1 },
          NOTHING },
        { "Sing along", 70,
          { "What a duet! He showers you with coins.", DOES_MONEY, 10, DOES_NONE, 0 },
          { "You are badly out of tune. Gato looks hurt.", DOES_NONE, 0, DOES_NONE, 0 } },
        { "Cover your ears", 100,
          { "He sings even louder as you leave.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "The Ticking Egg",
      "A warm egg lies in the sand. It is ticking like a clock.", {
        { "Keep it warm", 50,
          { "It hatches into a burst of pure light!", DOES_POWER, 1, DOES_NONE, 0 },
          { "It hatches, and whatever it is, it bites!", DOES_HURT, 20, DOES_NONE, 0 } },
        { "Sell it to a trader", 100,
          { "The trader does not ask any questions.", DOES_MONEY, 9, DOES_NONE, 0 },
          NOTHING },
        { "Bury it again", 100,
          { "The ticking slowly fades away.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Imps at the Fire",
      "Some imps are playing cards by a fire. They wave you over.", {
        { "Join the card game", 60,
          { "You win every single hand!", DOES_MONEY, 12, DOES_NONE, 0 },
          { "They were cheating the whole time!", DOES_MONEY, -8, DOES_NONE, 0 } },
        { "Share their stew", 100,
          { "It is surprisingly good, for imp cooking.", DOES_HEAL, 25, DOES_NONE, 0 },
          NOTHING },
        { "Attack the camp", 100,
          { "Their chief was only pretending to sleep!", DOES_FIGHT, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "The Library of Zeal",
      "Books drift through the air. One of them opens right in front of you.", {
        { "Read the glowing page", 75,
          { "The words burn themselves into your memory.", DOES_CARDS, CARDS_SKILLS, DOES_NONE, 0 },
          { "The page bursts into flames!", DOES_HURT, 20, DOES_NONE, 0 } },
        { "Study all night", 100,
          { "You are exhausted, but much wiser.", DOES_LEVEL, 1, DOES_HURT, 15 },
          NOTHING },
        { "Close the book", 100,
          { "It sighs and floats away.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } },
    { "Leene's Bell",
      "A great bell hangs here, far from its own time. The air is calm.", {
        { "Ring the bell", 100,
          { "The sound goes right through you, and stays.", DOES_LIFE, 8, DOES_NONE, 0 },
          NOTHING },
        { "Chip off a piece", 100,
          { "The metal is full of time crystals!", DOES_CRYSTALS, 6, DOES_NONE, 0 },
          NOTHING },
        { "Sit and listen", 100,
          { "For a moment, everything is at peace.", DOES_HEAL, 35, DOES_NONE, 0 },
          NOTHING } } },
    { "The Sealed Chest",
      "A chest with a black seal. It hums louder as you come closer.", {
        { "Force it open", 100,
          { "The seal burns your hands, then gives way.", DOES_HURT, 25, DOES_CARDS, CARDS_FINE },
          NOTHING },
        { "Pay a locksmith", 100,
          { "One click, and it is open.", DOES_MONEY, -14, DOES_CARDS, CARDS_FINE },
          NOTHING },
        { "Leave it sealed", 100,
          { "Some things are sealed for a reason.", DOES_NONE, 0, DOES_NONE, 0 },
          NOTHING } } }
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

static void add_told(Deed deed, bool good, const char *format, unsigned amount, const char *name)
{
    if (rift.told_lines < COUNT(rift.told)) {
        rift.told_deed[rift.told_lines] = (u8)deed;
        rift.told_good[rift.told_lines] = good;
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
        add_told(deed, true, "Everyone recovers %u%% HP%s", size, "");
        break;
    case DOES_HURT:
        hurt(size);
        add_told(deed, false, "Everyone loses %u%% HP%s", size, "");
        break;
    case DOES_MONEY:
        if (amount < 0) {
            money = money < game.money ? money : game.money;
            game.money -= money;
        } else {
            game.money = game.money + money < MOST_MONEY ? game.money + money : MOST_MONEY;
        }
        add_told(deed, amount > 0, amount < 0 ? "You pay %u G%s" : "You gain %u G%s", (unsigned)money, "");
        break;
    case DOES_CRYSTALS:
        rift.run.crystals += (u16)size;
        add_told(deed, true, "You find %u Time Crystals%s", size, "");
        break;
    case DOES_LEVEL:
        rift_level_up();
        add_told(deed, true, "Everyone gains %u level%s", 1, "");
        break;
    case DOES_LIFE:
        change_life(amount);
        add_told(deed, amount > 0, amount < 0 ? "Max HP goes down by %u%%%s" : "Max HP goes up by %u%%%s", size, "");
        break;
    case DOES_FIGURE: {
        RiftFigure figure = (RiftFigure)rift_draw_below(FIGURE_WARD + 1);

        for (unsigned place = 0; place < rift_members(); place++) {
            rift_raise(member_of(place), figure, amount);
        }
        add_told(deed, amount > 0, amount < 0 ? "Everyone loses %u %s" : "Everyone gains %u %s", size, figure_names[figure]);
        break;
    }
    case DOES_POWER: {
        Power power = (Power)rift_draw_below(POWERS);

        for (unsigned n = 0; n < POWERS && (power == POWER_SANDS || rift_has(power)); n++) {
            power = (Power)((power + 1) % POWERS);
        }
        rift.run.powers |= 1u << power;
        add_told(deed, true, "New power%.0u: %s", 0, power_texts[power].name);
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
