/* rift_cards.c: what is found on the way: figures, techniques of anybody's, powers for all, and things. */
#include <string.h>

#include "battle/battle_party.h"
#include "data/items_tables.h"
#include "menu/menu.h"
#include "menu/menu_gear.h"
#include "rift/rift_parts.h"

const char *const rift_names[CHARACTERS] = { "Crono", "Marle", "Lucca", "Robo", "Frog", "Ayla", "Magus" };
const char *const figure_names[RIFT_FIGURES] = {
    [FIGURE_POWER] = "Power", [FIGURE_MAGIC] = "Magic", [FIGURE_SPEED] = "Speed", [FIGURE_STAMINA] = "Stamina",
    [FIGURE_HIT] = "Hit", [FIGURE_EVADE] = "Evade", [FIGURE_WARD] = "Magic def.", [FIGURE_LIFE] = "Max HP",
    [FIGURE_MIND] = "Max MP"
};
const PowerText power_texts[POWERS] = {
    [POWER_BREATH] = { "Second Wind", "Heal 12% HP after each battle" },
    [POWER_SPRING] = { "Mana Spring", "Regain 15% MP after each battle" },
    [POWER_EDGE] = { "Keen Edge", "All your attacks deal 15% more" },
    [POWER_SKIN] = { "Thick Skin", "Take 12% less damage" },
    [POWER_GOLD] = { "Gold Sense", "Battles bring 50% more money" },
    [POWER_STUDY] = { "Quick Study", "Battles bring 50% more exp" },
    [POWER_GIANTS] = { "Giant Killer", "25% more to elites and bosses" },
    [POWER_CRYSTALS] = { "Crystal Eye", "25% more Time Crystals" },
    [POWER_FRIEND] = { "Old Friend", "Shops are 25% cheaper" },
    [POWER_SANDS] = { "Time Sands", "Rise again once when beaten" },
    [POWER_WARD] = { "Time Ward", "Shield and Barrier in battle" },
    [POWER_EYE] = { "Sharp Eye", "20% more critical hits" }
};

/* By the technique's number; what they are for a player who has never had them. */
const SkillText skill_texts[1 + CHARACTERS * OWN_SKILLS] = {
    { "", "", 0 },
    { "Cyclone", "Spin slash, enemies close by", 1 }, { "Slash", "Sword wave in a line", 1 },
    { "Lightning", "Lightning on one enemy", 1 }, { "Spincut", "A mighty leaping blow", 2 },
    { "Lightning 2", "Lightning on all enemies", 2 }, { "Life", "Raise a fallen ally", 2 },
    { "Confuse", "Four fierce blows on one", 3 }, { "Luminaire", "Huge lightning on all", 3 },
    { "Aura", "Heal one ally a little", 1 }, { "Provoke", "Confuse one enemy", 1 },
    { "Ice", "Ice on one enemy", 1 }, { "Cure", "Heal one ally", 1 },
    { "Haste", "One ally acts much faster", 2 }, { "Ice 2", "Ice on all enemies", 2 },
    { "Cure 2", "Heal one ally a lot", 2 }, { "Life 2", "Raise a fallen ally, full HP", 3 },
    { "Flame Toss", "Flames in a line", 1 }, { "Hypno Wave", "Put enemies to sleep", 1 },
    { "Fire", "Fire on one enemy", 1 }, { "Napalm", "Fire bomb on an area", 1 },
    { "Protect", "One ally takes less damage", 2 }, { "Fire 2", "Fire on all enemies", 2 },
    { "Mega Bomb", "Great bomb on an area", 3 }, { "Flare", "Huge fire on all enemies", 3 },
    { "Rocket Punch", "Strong punch from afar", 1 }, { "Cure Beam", "Heal one ally", 1 },
    { "Laser Spin", "Shadow beams on all enemies", 1 }, { "Robo Tackle", "Ram one enemy hard", 2 },
    { "Heal Beam", "Heal all allies", 2 }, { "Uzzi Punch", "A hail of punches on one", 3 },
    { "Area Bomb", "Blast all enemies close by", 3 }, { "Shock", "Huge shock on all enemies", 3 },
    { "Slurp", "Heal one ally a little", 1 }, { "Slurp Cut", "Pull one enemy in and cut", 1 },
    { "Water", "Water on one enemy", 1 }, { "Heal", "Heal all allies a little", 1 },
    { "Leap Slash", "Leap and slash one enemy", 2 }, { "Water 2", "Water on all enemies", 2 },
    { "Cure 2", "Heal one ally a lot", 2 }, { "Frog Squash", "Stronger the lower your HP", 3 },
    { "Kiss", "Heal one ally, cure ailments", 1 }, { "Rollo Kick", "Rolling kick on one enemy", 1 },
    { "Cat Attack", "Pounce on one enemy", 1 }, { "Rock Throw", "Throw a boulder", 2 },
    { "Charm", "Steal an item", 1 }, { "Tail Spin", "Whirl through enemies close by", 2 },
    { "Dino Tail", "Quake; stronger at low HP", 3 }, { "Triple Kick", "Three mighty kicks on one", 3 },
    { "Lightning 2", "Lightning on all enemies", 2 }, { "Ice 2", "Ice on all enemies", 2 },
    { "Fire 2", "Fire on all enemies", 2 }, { "Dark Bomb", "Shadow blast on an area", 2 },
    { "Magic Wall", "One ally resists magic", 2 }, { "Dark Mist", "Shadow on all enemies", 2 },
    { "Black Hole", "May swallow enemies whole", 3 }, { "Dark Matter", "Huge shadow on all enemies", 3 }
};

/* ---- figures ---- */

static u8 *figure_of(Abilities *of, RiftFigure figure)
{
    switch (figure) {
    case FIGURE_POWER: return &of->power;
    case FIGURE_MAGIC: return &of->magic;
    case FIGURE_SPEED: return &of->speed;
    case FIGURE_STAMINA: return &of->stamina;
    case FIGURE_HIT: return &of->accuracy;
    case FIGURE_EVADE: return &of->evasion;
    default: return &of->magic_defence;
    }
}

static int within(int value, int most)
{
    return value < 1 ? 1 : value > most ? most : value;
}

/* For good: what he has at the first level is raised too, from which his figures grow. */
void rift_raise(Character *who, RiftFigure figure, int amount)
{
    enum { MOST_FIGURE = 99, MOST_SPEED = 16, MOST_HP = 999, MOST_MP = 99 };
    int most = figure == FIGURE_SPEED ? MOST_SPEED : MOST_FIGURE;

    if (figure == FIGURE_LIFE) {
        who->hp_most = (u16)within(who->hp_most + amount, MOST_HP);
        who->hp = amount > 0 && who->hp != 0 ? (u16)within(who->hp + amount, MOST_HP) : who->hp;
    } else if (figure == FIGURE_MIND) {
        who->mp_most = (u16)within(who->mp_most + amount, MOST_MP);
        who->mp = amount > 0 ? (u16)within(who->mp + amount, MOST_MP) : who->mp;
    } else {
        u8 *first = figure_of(&who->raised, figure), *now = figure_of(&who->abilities, figure);

        *first = (u8)within(*first + amount, most);
        *now = (u8)within(*now + amount, most);
    }
}

void rift_level_up(void)
{
    for (unsigned place = 0; place < rift_members(); place++) {
        character_next_level(member_of(place));
    }
    MenuUpdateAllValues();
}

/* ---- gear ---- */

bool rift_can_wear(const Character *who, u8 item)
{
    enum { FIRST = 0x80 };

    return MenuItemClass(item) < WORN_PLACES && (item_facts[item].wearers & (FIRST >> who->number)) != 0;
}

u8 rift_wearer(unsigned n)
{
    for (u8 place = 0; place < rift_members(); place++) {
        if (rift_can_wear(member_of(place), rift.found) && n-- == 0) {
            return place;
        }
    }
    return PARTY;
}

void rift_put_on(Character *who, u8 item)
{
    MenuPutOn(who, MenuItemClass(item), item);
    MenuUpdateAllValues();
}

bool rift_better_there(void)
{
    for (unsigned n = 0; n < COUNT(game.bag_items); n++) {
        u8 item = game.bag_items[n];

        for (unsigned place = 0; item != 0 && game.bag_counts[n] != 0 && place < rift_members(); place++) {
            Character *who = member_of(place);

            if (rift_can_wear(who, item) && MenuItemClass(item) != CLASS_ACCESSORY
                && item_facts[item].strength > item_facts[*worn_item(who, MenuItemClass(item))].strength) {
                return true;
            }
        }
    }
    return false;
}

/* ---- techniques ---- */

static bool has_skill(u8 character, u8 technique)
{
    return memchr(rift.run.skills[character], technique, OWN_SKILLS) != NULL;
}

/* Two characters have a Lightning 2 of their own, and so with Ice 2, Fire 2 and Cure 2. For the player that is one skill. */
static bool same_skill(u8 one, u8 other)
{
    return strcmp(skill_texts[one].name, skill_texts[other].name) == 0;
}

bool rift_knows(u8 character, u8 technique)
{
    for (unsigned place = 0; place < OWN_SKILLS; place++) {
        u8 skill = rift.run.skills[character][place];

        if (skill != 0 && same_skill(skill, technique)) {
            return true;
        }
    }
    return false;
}

/* Of two that are the same he gets his own, which the techniques of two and three ask for. */
static u8 as_his_own(u8 character, u8 technique)
{
    for (unsigned n = 0; n < OWN_SKILLS; n++) {
        u8 own = (u8)(1 + OWN_SKILLS * character + n);

        if (same_skill(own, technique)) {
            return own;
        }
    }
    return technique;
}

/* What two or three have together needs one certain technique of each one's own. */
static void groups_learn(void)
{
    for (unsigned number = 0; number < GROUPS_THAT_LEARN; number++) {
        const TechniqueGroup *group = &technique_groups[number];

        for (unsigned n = 0; n < group->count; n++) {
            bool all = !technique_records[group->first + n].needs_leave;

            for (unsigned part = 0; part < COUNT(group->characters) && group->characters[part] != CHARACTER_NONE; part++) {
                u8 character = group->characters[part];

                all = all && has_skill(character, (u8)(OWN_SKILLS * character + group->needs[n][part]));
            }
            if (all) {
                game.techniques[CHARACTERS + number] |= 0x80 >> n;
            }
        }
    }
}

bool rift_learn(u8 character, u8 technique)
{
    u8 *skills = rift.run.skills[character];
    unsigned place = 0, own;

    technique = as_his_own(character, technique);
    own = (technique - 1u) % OWN_SKILLS;
    while (place < OWN_SKILLS && skills[place] != 0) {
        place++;
    }
    if (place == OWN_SKILLS || rift_knows(character, technique)) {
        return false;
    }
    skills[place] = technique;
    if ((technique - 1u) / OWN_SKILLS == character) {
        u8 counted = 0;

        game.techniques[character] |= 0x80 >> own;
        while (counted < OWN_SKILLS && (game.techniques[character] & (0x80 >> counted))) {
            counted++;
        }
        game.techniques_counted[character] = counted;
        groups_learn();
    }
    return true;
}

/* A run that was saved when the same skill could be learned twice: it is there once, and the place is free again. */
void rift_drop_twins(void)
{
    for (u8 character = 0; character < CHARACTERS; character++) {
        u8 had[OWN_SKILLS];

        memcpy(had, rift.run.skills[character], sizeof had);
        memset(rift.run.skills[character], 0, sizeof had);
        for (unsigned place = 0; place < OWN_SKILLS; place++) {
            if (had[place] != 0) {
                (void)rift_learn(character, had[place]);
            }
        }
    }
}

/* ---- the cards ---- */

static u8 any_member(void)
{
    return member_of(rift_draw_below(rift_members()))->number;
}

static RiftCard figure_card(bool rare)
{
    static const struct { u8 usual, fine, an_act; } amounts[RIFT_FIGURES] = {
        [FIGURE_POWER] = { 4, 8, 2 }, [FIGURE_MAGIC] = { 4, 8, 2 }, [FIGURE_SPEED] = { 1, 2, 0 },
        [FIGURE_STAMINA] = { 5, 10, 2 }, [FIGURE_HIT] = { 6, 12, 2 }, [FIGURE_EVADE] = { 5, 10, 1 },
        [FIGURE_WARD] = { 6, 12, 2 }, [FIGURE_LIFE] = { 30, 60, 25 }, [FIGURE_MIND] = { 6, 12, 3 }
    };
    u8 figure = (u8)rift_draw_below(RIFT_FIGURES);

    return (RiftCard){
        .kind = CARD_FIGURE, .value = figure, .who = any_member(), .rare = rare,
        .amount = (u8)((rare ? amounts[figure].fine : amounts[figure].usual) + amounts[figure].an_act * rift.run.act)
    };
}

static bool alike(const RiftCard *one, const RiftCard *other)
{
    return one->kind == other->kind && one->who == other->who
        && (one->kind == CARD_SKILL ? same_skill(one->value, other->value) : one->value == other->value);
}

static bool lies_there(const RiftCard *card, unsigned cards)
{
    for (unsigned n = 0; n < cards; n++) {
        if (alike(&rift.cards[n], card)) {
            return true;
        }
    }
    return false;
}

/* What somebody can still learn: the techniques of the characters who were opened with crystals, up to a grade. */
static unsigned to_learn(u8 who, unsigned first, unsigned last, unsigned cards, u8 found[])
{
    unsigned count = 0;

    for (u8 technique = 1; technique < COUNT(skill_texts) && rift.run.skills[who][OWN_SKILLS - 1] == 0; technique++) {
        const RiftCard card = { .kind = CARD_SKILL, .value = technique, .who = who };
        bool raises = technique == 6 || technique == 16;        /* Life and Life 2 */
        bool twice = false;

        for (unsigned n = 0; n < count; n++) {
            twice = twice || same_skill(found[n], technique);
        }
        if (rift_owned((u8)((technique - 1u) / OWN_SKILLS)) && skill_texts[technique].grade >= first
            && skill_texts[technique].grade <= last && !twice && !rift_knows(who, technique) && !(raises && rift_members() == 1)
            && !lies_there(&card, cards)) {
            found[count++] = as_his_own(who, technique);
        }
    }
    return count;
}

/* A technique for one of them, not one of the `cards` that lie there already. The strongest are rare in the third age, and
   usual in the last. Who came to learn sees stronger ones too before there is nothing left. */
static RiftCard skill_card(bool rare, bool only_skills, unsigned cards)
{
    enum { STRONGEST = 3 };
    static const u8 grades[2][RIFT_ACTS] = { { 1, 2, 2, 3 }, { 2, 2, 3, 3 } };
    unsigned latest = grades[rare][rift.run.act], members = rift_members(), from = rift_draw_below(members);
    u8 found[COUNT(skill_texts)];

    for (unsigned last = latest; last <= (only_skills ? STRONGEST : latest); last++) {
        for (unsigned first = rare && last == latest ? latest : 1;; first = 1) {
            for (unsigned n = 0; n < members; n++) {
                u8 who = member_of((from + n) % members)->number;
                unsigned count = to_learn(who, first, last, cards, found);

                if (count != 0) {
                    return (RiftCard){ .kind = CARD_SKILL, .value = found[rift_draw_below(count)], .who = who, .rare = rare };
                }
            }
            if (first == 1) {
                break;
            }
        }
    }
    return figure_card(rare);
}

static RiftCard power_card(void)
{
    for (unsigned tries = 0; tries < 2 * POWERS; tries++) {
        u8 power = (u8)rift_draw_below(POWERS);

        if (power == POWER_SANDS ? rift.run.returns == 0 : !rift_has((Power)power)) {
            return (RiftCard){ .kind = CARD_POWER, .value = power, .rare = true };
        }
    }
    return figure_card(true);
}

/* One of the better things that the shops have a little later. */
static RiftCard item_card(void)
{
    enum { LATER = 4, CHEAP = 40, SEVERAL = 3, TRIES = 30 };
    u8 wares[64];
    u16 wave = arena.wave;
    unsigned count;
    u8 item = 0;

    arena.wave = (u16)(wave + LATER);
    count = arena_wares(wares, sizeof wares);
    arena.wave = wave;
    for (unsigned tries = 0; tries < TRIES && (item == 0 || arena_price(item) < CHEAP * (2u + wave)); tries++) {
        item = wares[rift_draw_below(count)];
    }
    return (RiftCard){ .kind = CARD_ITEM, .value = item, .amount = MenuItemClass(item) == CLASS_OTHER ? SEVERAL : 1 };
}

static RiftCard draw_card(CardSort sort, unsigned cards)
{
    bool rare = rift_draw_below(100) < (sort == CARDS_FINE ? 60u : 15u);
    unsigned drawn = rift_draw_below(100);

    if (sort == CARDS_ITEMS) {
        return item_card();
    }
    if (sort == CARDS_SKILLS || drawn < 45) {
        return skill_card(rare, sort == CARDS_SKILLS, cards);
    }
    return drawn < (sort == CARDS_FINE ? 75u : 60u) ? power_card() : figure_card(rare);
}

void rift_deal(CardSort sort)
{
    enum { TRIES = 40, USUAL = 3 };

    rift.sort = sort;
    rift.card_count = (u8)(USUAL + (rift_gift(GIFT_INSIGHT) != 0));
    for (unsigned n = 0; n < rift.card_count; n++) {
        unsigned tries = 0;

        do {
            rift.cards[n] = draw_card(sort, n);
        } while (lies_there(&rift.cards[n], n) && ++tries < TRIES);
    }
}

void rift_take(const RiftCard *card)
{
    switch ((CardKind)card->kind) {
    case CARD_FIGURE:
        rift_raise(&game.characters[card->who], (RiftFigure)card->value, card->amount);
        break;
    case CARD_SKILL:
        (void)rift_learn(card->who, card->value);
        break;
    case CARD_POWER:
        if (card->value == POWER_SANDS) {
            rift.run.returns++;
        } else {
            rift.run.powers |= 1u << card->value;
        }
        break;
    case CARD_ITEM:
        MenuBagAdd(card->value, card->amount);
        break;
    default:
        break;
    }
    MenuUpdateAllValues();
}
