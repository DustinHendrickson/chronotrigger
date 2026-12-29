/* rift_finds.c: the pages of what there is to take: the cards, gear and who puts it on, and the shop; and what they have. */
#include <stdio.h>
#include <string.h>

#include "data/items_tables.h"
#include "data/text_tables.h"
#include "menu/menu.h"
#include "menu/menu_gear.h"
#include "rift/rift_pages.h"
#include "rift/rift_paint.h"

enum { TEXT = 64, SECOND_RULE_Y = 190, INFO_Y = 196 };
enum { QUEEN_ZEAL = 37, ZEALS_MASK = 176 };     /* enemies */

/* ---- names ---- */

static const char *item_name(char text[TEXT], u8 item)
{
    return paint_name(text, item_names[item], NAME_ROW);
}

void rift_enemies(char *names, size_t size, const ArenaWave *wave)
{
    size_t length = 0;

    names[0] = 0;
    for (unsigned n = 0; n < wave->count; n++) {
        unsigned many = 0, first = n;
        char name[TEXT], number[8] = "";

        for (unsigned other = 0; other < wave->count; other++) {
            if (wave->kinds[other] == wave->kinds[n]) {
                many++;
                first = other < first ? other : first;
            }
        }
        paint_name(name, enemy_names[wave->kinds[n]], NAME_ROW);
        if (wave->kinds[n] == QUEEN_ZEAL || wave->kinds[n] == ZEALS_MASK) {     /* both are just "Zeal" */
            snprintf(name, sizeof name, wave->kinds[n] == QUEEN_ZEAL ? "Queen Zeal" : "Zeal's mask");
        }
        if (first != n || length >= size || name[strspn(name, " ")] == 0) {     /* the second part of a boss has no name */
            continue;
        }
        if (many > 1) {
            snprintf(number, sizeof number, " x%u", many);
        }
        length += (size_t)snprintf(names + length, size - length, "%s%s%s", length != 0 ? ", " : "", name, number);
    }
}

static const char *item_kind(u8 item)
{
    static const char *const kinds[] = {
        [CLASS_WEAPON] = "Weapon", [CLASS_ARMOUR] = "Armor", [CLASS_HELMET] = "Helmet", [CLASS_ACCESSORY] = "Accessory",
        [CLASS_OTHER] = "Item"
    };

    return kinds[MenuItemClass(item)];
}

/* What a thing is good for; `text` has room for it. */
static const char *item_does(char text[TEXT], u8 item)
{
    static const struct { u8 item; const char *does; } known[] = {
        { 0xBD, "Restores 50 HP" }, { 0xBE, "Restores 200 HP" }, { 0xBF, "Restores 500 HP" }, { 0xC0, "Restores 10 MP" },
        { 0xC1, "Restores 30 MP" }, { 0xC2, "Restores 60 MP" }, { 0xC3, "Restores all HP and MP" },
        { 0xC4, "Restores all MP" }, { 0xC5, "All HP and MP, for everybody" }, { 0xC6, "Cures ailments" },
        { 0xC7, "Raises a fallen ally" }, { 0xCA, "Heals everybody" }, { 0xCB, "Less damage from magic" },
        { 0xCC, "Less damage from blows" }, { 0xCD, "Power up for good" }, { 0xCE, "Magic up for good" },
        { 0xCF, "Speed up for good" }
    };
    const ItemFacts *facts = &item_facts[item];
    u8 class = MenuItemClass(item);

    for (unsigned n = 0; n < COUNT(known); n++) {
        if (known[n].item == item) {
            return known[n].does;
        }
    }
    if (class == CLASS_ACCESSORY) {
        return "Put it on from the menu";
    }
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);

        if ((facts->wearers & (0x80 >> who->number)) && class < WORN_PLACES) {
            snprintf(text, TEXT, "%s: %s %u, now %u", rift_names[who->number], class == CLASS_WEAPON ? "attack" : "defense",
                     facts->strength, item_facts[*worn_item(who, (ItemClass)class)].strength);
            return text;
        }
    }
    return "Put it on from the menu";
}

static const char *card_does(char text[TEXT], const RiftCard *card)
{
    static const char *const figures[RIFT_FIGURES] = {
        [FIGURE_POWER] = "Attacks do more damage", [FIGURE_MAGIC] = "Magic does more", [FIGURE_SPEED] = "Acts more often",
        [FIGURE_STAMINA] = "Takes less damage from attacks", [FIGURE_HIT] = "Attacks miss less often",
        [FIGURE_EVADE] = "Dodges more attacks", [FIGURE_WARD] = "Takes less damage from magic",
        [FIGURE_LIFE] = "Can take more damage", [FIGURE_MIND] = "Can use more skills"
    };

    switch ((CardKind)card->kind) {
    case CARD_SKILL:
        return skill_texts[card->value].does;
    case CARD_POWER:
        return power_texts[card->value].does;
    case CARD_ITEM:
        return item_does(text, card->value);
    default:
        return figures[card->value];
    }
}

/* ---- cards ---- */

enum { CARDS_ROWS = 17 };

typedef struct CardInk { const char *kind; u16 light, dark; } CardInk;

static CardInk ink_of(const RiftCard *card)
{
    static const CardInk inks[] = {
        [CARD_FIGURE] = { "Stats", RGB(12, 25, 12), RGB(3, 9, 5) }, [CARD_SKILL] = { "Skill", RGB(11, 19, 31), RGB(3, 5, 14) },
        [CARD_POWER] = { "Power", RGB(24, 13, 31), RGB(8, 3, 13) }, [CARD_ITEM] = { "Item", RGB(27, 18, 10), RGB(10, 5, 3) }
    };
    CardInk ink = inks[card->kind];

    if (card->kind == CARD_ITEM) {
        ink.kind = MenuItemClass(card->value) == CLASS_ACCESSORY ? "Extra" : item_kind(card->value);     /* it is narrow */
    }
    return ink;
}

static void card_name(char text[TEXT], const RiftCard *card)
{
    char name[TEXT];

    switch ((CardKind)card->kind) {
    case CARD_SKILL:
        snprintf(text, TEXT, "%s", skill_texts[card->value].name);
        break;
    case CARD_POWER:
        snprintf(text, TEXT, "%s", power_texts[card->value].name);
        break;
    case CARD_ITEM:
        (void)item_name(name, card->value);
        if (card->amount > 1) {
            snprintf(text, TEXT, "%u %.40s%s", card->amount, name, name[strlen(name) - 1] == 's' ? "" : "s");
        } else {
            snprintf(text, TEXT, "%s", name);
        }
        break;
    default:
        snprintf(text, TEXT, "%s +%u", figure_names[card->value], card->amount);
        break;
    }
}

/* In the middle, over two lines when one is too narrow. */
static void name_over_lines(int middle, int y, int wide, const char *name, u16 colour)
{
    char first[TEXT];
    size_t at = strlen(name);

    snprintf(first, sizeof first, "%s", name);
    while (paint_width(first) > wide && at > 0) {
        while (at > 0 && name[--at] != ' ') {
        }
        if (at > 0) {
            first[at] = 0;
        }
    }
    if (first[strlen(name)] == 0 && strlen(first) == strlen(name)) {
        paint_middle(middle, y + 6, name, colour);
        return;
    }
    paint_middle(middle, y, first, colour);
    paint_middle(middle, y + 13, name + strlen(first) + 1, colour);
}

/* What the widest word of the name takes. */
static int least_width(const RiftCard *card)
{
    enum { LEAST = 48, AROUND = 5 };
    char name[TEXT];
    int widest = LEAST - AROUND;

    card_name(name, card);
    for (char *word = strtok(name, " "); word != NULL; word = strtok(NULL, " ")) {
        int wide = paint_width(word);

        widest = wide > widest ? wide : widest;
    }
    return widest + AROUND;
}

/* All alike, unless a long word needs more; then the others give it. */
static void share_out(int widths[MOST_CARDS], int count, int across)
{
    enum { MOST = 68 };
    int alike = across / count < MOST ? across / count : MOST, over = 0;

    for (int n = 0; n < count; n++) {
        int least = least_width(&rift.cards[n]);

        widths[n] = least > alike ? least : alike;
        over += widths[n] - alike;
    }
    for (int n = 0, tries = 0; over > 0 && tries < count * MOST; n = (n + 1) % count, tries++) {
        if (widths[n] > least_width(&rift.cards[n])) {
            widths[n]--;
            over--;
        }
    }
}

/* Side by side in the middle. */
void rift_card_places(int x[MOST_CARDS], int wide[MOST_CARDS])
{
    enum { ACROSS = 222, GAP = 2 };
    int count = rift.card_count != 0 ? rift.card_count : 1, from = SCREEN_WIDTH / 2;

    share_out(wide, count, ACROSS - GAP * (count - 1));
    for (int n = 0; n < count; n++) {
        from -= (wide[n] + (n != 0 ? GAP : 0)) / 2;
    }
    for (int n = 0; n < count; n++) {
        x[n] = from;
        from += wide[n] + GAP;
    }
}

/* Whoever puts it on is seen on the card of a piece of gear. */
static u8 seen_on(const RiftCard *card)
{
    if (card->kind == CARD_POWER) {
        return CHARACTERS;
    }
    if (card->kind != CARD_ITEM) {
        return card->who;
    }
    for (unsigned place = 0; place < rift_members(); place++) {
        if (rift_can_wear(member_of(place), card->value)) {
            return member_of(place)->number;
        }
    }
    return CHARACTERS;
}

static void draw_card(int x, int y, int wide, const RiftCard *card, bool chosen)
{
    const CardInk ink = ink_of(card);
    u16 frame = chosen ? white : card->rare ? gold : ink.light;
    int middle = x + wide / 2;
    u8 who = seen_on(card);
    char name[TEXT];

    for (int down = 0; down < CARD_HIGH && y + down < stage_foot; down++) {
        for (int across = 0; across < wide; across++) {
            int side = across < wide - 1 - across ? across : wide - 1 - across;
            int end = down < CARD_HIGH - 1 - down ? down : CARD_HIGH - 1 - down;
            int rim = side < end ? side : end;

            if (side + end < 2) {
                continue;
            }
            art_dot(paint_to, x + across, y + down, rim == 0 || side + end == 2 ? RGB(1, 1, 4) : rim == 1 ? frame
                    : rim == 2 ? paint_mixed(frame, ink.dark, 9) : down < 17 ? paint_mixed(ink.dark, ink.light, 7)
                    : down == 17 ? RGB(1, 1, 4) : paint_mixed(ink.dark, ink.light, (unsigned)(down < 56 ? (56 - down) / 7 : 0)));
        }
    }
    if (y + CARD_HIGH > stage_foot) {
        return;                         /* still on its way */
    }
    if (who < CHARACTERS) {
        paint_shadow(middle, y + 57, 9);
        paint_figure(&character_looks[who], middle, y + 57, chosen ? CHEERS : STANDS, FACES_DOWN, 0, 0);
        if (card->kind == CARD_ITEM) {
            paint_icon(x + wide - ICON - 6, y + 22, NODE_CHEST, false);
        }
    } else {
        paint_glow(middle, y + 38, ink.light);
        paint_icon_large(middle, y + 21, card->kind == CARD_POWER ? NODE_SHRINE : NODE_CHEST, 3);
    }
    paint_middle(middle, y + 3, ink.kind, card->rare ? gold : white);
    card_name(name, card);
    name_over_lines(middle, y + 61, wide - 4, name, white);
}

static const Scene cards_scene = {
    RGB(3, 2, 10), RGB(16, 8, 24), RGB(6, 4, 14), RGB(9, 7, 16), true, MOTES_LIGHTS, 0, { { 0 } }
};

/* When there is too little left to learn, something else lies beside it. */
static bool only_skills(void)
{
    for (unsigned n = 0; n < rift.card_count; n++) {
        if (rift.cards[n].kind != CARD_SKILL) {
            return false;
        }
    }
    return rift.sort == CARDS_SKILLS;
}

void rift_draw_cards(void)
{
    enum { RISES = 20, NEXT = 7 };
    int count = rift.card_count != 0 ? rift.card_count : 1, widths[MOST_CARDS], x[MOST_CARDS];
    bool on_card = rift.chosen < rift.card_count;
    const RiftCard *card = &rift.cards[on_card ? rift.chosen : 0];
    u16 tint = soft;
    char text[TEXT];

    rift_card_places(x, widths);
    paint_scene(&cards_scene, CARDS_ROWS, 23, false);
    paint_title(rift.sort == CARDS_ITEMS ? "Take one of these" : only_skills() ? "Learn a skill" : "Choose an upgrade");
    for (int n = 0; n < count; n++) {
        int late = n * NEXT + RISES - (int)paint_clock, y = CARD_TOP - (n == rift.chosen ? 3 : 0);

        draw_card(x[n], y + (late > 0 ? late * late / 4 : 0), widths[n], &rift.cards[n], n == rift.chosen);
    }
    paint_window(CARDS_ROWS * 8, 11);
    if (on_card) {
        card_name(text, card);
        paint_text(TEXT_X, 144, text, card->rare ? gold : white);
        if (card->kind == CARD_SKILL) {
            /* one that is still growing says how far it is, and what this character makes of it */
            unsigned own = rift_trait_skill(card->who, card->value), now = rift_skill_now(card->value) * own / 100;
            unsigned cost = rift_trait_cost(card->who, card->value, 0);

            tint = own > 100 ? good_green : own < 100 ? bad_red : soft;
            if (now != 100) {
                snprintf(text, sizeof text, "%u MP, power %u%%", cost, now);
            } else {
                snprintf(text, sizeof text, "%s, %u MP", rift_names[card->who], cost);
            }
        } else {
            snprintf(text, sizeof text, "%s", card->kind == CARD_POWER ? "For everybody" : card->kind == CARD_ITEM
                     ? item_kind(card->value) : rift_names[card->who]);
        }
        paint_right(TEXT_RIGHT, 144, text, tint);
        paint_text(TEXT_X, 159, card_does(text, card), sky_blue);
    } else {
        paint_text(TEXT_X, 144, rift.chosen == rift_line_redraw() ? "Draw again" : "Take nothing", gold);
        paint_text(TEXT_X, 159, rift.chosen == rift_line_redraw() ? "See other choices instead of these"
                   : "Go on without any of these", white);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 178);
    snprintf(text, sizeof text, "Draw again");
    paint_choice(TEXT_X, TEXT_RIGHT, 183, rift.chosen == rift_line_redraw(), rift.run.redraws != 0, text);
    snprintf(text, sizeof text, "%u left", rift.run.redraws);
    paint_right(TEXT_RIGHT, 183, text, rift.run.redraws != 0 ? white : soft);
    paint_choice(TEXT_X, TEXT_RIGHT, 199, rift.chosen == rift_line_nothing(), true, "Take nothing");
}

/* ---- gear that was just taken: who puts it on, and what that changes ---- */

static const Scene wear_scene = {
    RGB(6, 5, 12), RGB(20, 14, 12), RGB(9, 7, 11), RGB(12, 9, 9), false, MOTES_LIGHTS, 0,
    { { false, 183, 212, 0, FACES_DOWN, STANDS, ON_GROUND, 11 } }
};

void rift_draw_wear(void)
{
    enum { FIRST_Y = 122, DOWN = 16, FIRST_X = 56, APART = 44 };
    ItemClass class = MenuItemClass(rift.found);
    unsigned line = 0, strength = item_facts[rift.found].strength;
    char text[TEXT];
    u8 place;

    paint_scene(&wear_scene, 11, 13, false);
    paint_window(WINDOW_Y, 16);
    paint_text(TEXT_X, 98, item_name(text, rift.found), white);
    if (class != CLASS_ACCESSORY) {
        snprintf(text, sizeof text, "%s %u", class == CLASS_WEAPON ? "Attack" : "Defense", strength);
        paint_right(TEXT_RIGHT, 98, text, gold);
    } else {
        paint_right(TEXT_RIGHT, 98, "Accessory", soft);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 116);
    for (; (place = rift_wearer(line)) != PARTY; line++) {
        Character *who = member_of(place);
        unsigned worn = item_facts[*worn_item(who, class)].strength;
        bool chosen = rift.chosen == line;
        int y = FIRST_Y + (int)line * DOWN, x = FIRST_X + (int)line * APART;

        paint_shadow(x, stage_floor, 8);
        if (chosen) {
            paint_glow(x, stage_floor - 16, RGB(31, 25, 10));
        }
        paint_figure(&character_looks[who->number], x, stage_floor, chosen ? CHEERS : STANDS, FACES_DOWN, 0, chosen ? 0 : 5);
        paint_choice(TEXT_X, TEXT_RIGHT, y, chosen, true, rift_names[who->number]);
        paint_text(100, y, item_name(text, *worn_item(who, class)), soft);
        if (class != CLASS_ACCESSORY) {
            snprintf(text, sizeof text, "%u", strength);
            paint_right(TEXT_RIGHT, y, text, strength > worn ? good_green : strength < worn ? bad_red : white);
            paint_arrow(TEXT_RIGHT - 28, y + 3, ARROW_RIGHT, soft);
            snprintf(text, sizeof text, "%u", worn);
            paint_right(TEXT_RIGHT - 32, y, text, white);
        }
    }
    paint_choice(TEXT_X, TEXT_RIGHT, FIRST_Y + (int)line * DOWN, rift.chosen == line, true, "Keep it in the bag");
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    paint_text(TEXT_X, INFO_Y, rift.chosen == line ? "Put it on later with Equip" : "The old piece goes into your bag", soft);
    paint_title("Put it on now?");
}

/* ---- the shop ---- */

static const Scene shop_scene = {
    RGB(9, 5, 5), RGB(23, 13, 6), RGB(12, 7, 5), RGB(14, 9, 6), false, MOTES_DUST, RGB(31, 22, 10),
    { { false, 25, 170, 0, FACES_LEFT, STANDS, ON_GROUND, 9 }, { false, 108, 200, 0, FACES_DOWN, STANDS, ON_GROUND, 13 } }
};

static void draw_price(int y, u32 price)
{
    char text[TEXT];

    snprintf(text, sizeof text, "%u G", (unsigned)price);
    paint_right(TEXT_RIGHT, y, text, price <= game.money ? gold : bad_red);
}

void rift_draw_shop(void)
{
    enum { FIRST_Y = 97, DOWN = 18 };
    static const struct { const char *label, *says; } lines[SHOP_LINES] = {
        [SHOP_GOODS] = { "Buy and sell", "Weapons, armor and items" },
        [SHOP_CARDS] = { "Buy an upgrade", "Choose a skill, stats or a power" },
        [SHOP_HEAL] = { "Healing", "Everyone recovers 50% HP and MP" },
        [SHOP_PARTY] = { "Equipment and items", "Put on what you have bought" },
        [SHOP_LEAVE] = { "Leave", "Back to the map" }
    };
    const char *says = lines[rift.chosen % SHOP_LINES].says;

    paint_scene(&shop_scene, 11, 17, false);
    paint_party(true, STANDS);
    paint_title("Traveling merchant");
    paint_money();
    paint_window(WINDOW_Y, 16);
    for (unsigned n = 0; n < SHOP_LINES; n++) {
        int y = FIRST_Y + (int)n * DOWN;

        paint_choice(TEXT_X, TEXT_RIGHT, y, n == rift.chosen, n != SHOP_CARDS || !rift.cards_bought, lines[n].label);
        if (n == SHOP_CARDS && rift.cards_bought) {
            paint_right(TEXT_RIGHT, y, "Sold", soft);
        } else if (n == SHOP_CARDS || n == SHOP_HEAL) {
            draw_price(y, n == SHOP_CARDS ? rift_cards_price() : rift_heal_price());
        }
    }
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
    paint_text(TEXT_X, INFO_Y, rift.says != NULL ? rift.says : says, rift.says != NULL ? gold : soft);
}

/* ---- what they have ---- */

static const Scene members_scene = {
    RGB(3, 4, 12), RGB(11, 10, 22), RGB(6, 7, 15), RGB(8, 10, 15), true, MOTES_LIGHTS, 0, { { 0 } }
};

/* That there are more pages on both sides. */
static void draw_turns(void)
{
    int push = (int)(paint_clock / 12 % 3);

    paint_arrow(STAGE_LEFT + 5 - push, STAGE_TOP + 24, ARROW_LEFT, white);
    paint_arrow(STAGE_RIGHT - 9 + push, STAGE_TOP + 24, ARROW_RIGHT, white);
}

static void draw_powers(void)
{
    enum { FIRST_Y = 81, DOWN = 15, COLUMN = 106 };
    unsigned shown = 0;
    char text[TEXT];

    paint_scene(&members_scene, 9, 31, false);
    paint_text(STAGE_LEFT + 18, STAGE_TOP + 9, "Powers", gold);
    paint_text(STAGE_LEFT + 18, STAGE_TOP + 25, "For everybody", soft);
    for (unsigned n = 0; n < rift_members(); n++) {
        int x = STAGE_RIGHT - 28 - (int)n * 26;

        paint_shadow(x, stage_floor, 8);
        paint_figure(&character_looks[member_of(n)->number], x, stage_floor, STANDS, FACES_DOWN, 0, 0);
    }
    draw_turns();
    paint_window(72, 19);
    for (unsigned power = 0; power < POWERS; power++) {
        if (rift_has((Power)power)) {
            int x = TEXT_X + (int)(shown / 6) * COLUMN, y = FIRST_Y + (int)(shown % 6) * DOWN;

            if (shown == rift.chosen) {
                paint_band(x, x + COLUMN - 10, y - 2, 16);
                art_hand(paint_to, x + 14, y);
                paint_text(TEXT_X, INFO_Y, power_texts[power].does, sky_blue);
            }
            paint_text(x + 18, y, power_texts[power].name, white);
            shown++;
        }
    }
    if (shown == 0) {
        paint_lines(TEXT_X, FIRST_Y, TEXT_RIGHT, "None yet. Shrines, elites and some events have them.", soft, ALL_LETTERS);
    }
    snprintf(text, sizeof text, "Rise again: %u", rift.run.returns);
    paint_text(TEXT_X, 175, text, white);
    snprintf(text, sizeof text, "Draw again: %u", rift.run.redraws);
    paint_right(TEXT_RIGHT, 175, text, white);
    paint_rule(TEXT_X, TEXT_RIGHT, SECOND_RULE_Y);
}

static void draw_measure(int x, int y, const char *name, unsigned now, unsigned most, u16 colour)
{
    char text[TEXT];

    paint_text(x, y, name, soft);
    snprintf(text, sizeof text, "%u/%u", now, most);
    paint_right(x + 80, y, text, white);
    paint_bar(x, y + 13, 80, now, most, colour);
}

static void draw_figures(const Character *who)
{
    enum { FIRST_Y = 78, DOWN = 13 };
    static const struct { u8 x, end; } columns[] = { { 24, 80 }, { 94, 150 }, { 164, 232 } };
    const struct { const char *name; unsigned much; } figures[] = {
        { "Power", who->with_gear.power }, { "Magic", who->with_gear.magic }, { "Speed", who->with_gear.speed },
        { "Hit", who->with_gear.accuracy }, { "Evade", who->with_gear.evasion }, { "Stamina", who->with_gear.stamina }
    };
    char text[TEXT];

    for (unsigned n = 0; n < COUNT(figures); n++) {
        int y = FIRST_Y + (int)(n / 3) * DOWN;

        paint_text(columns[n % 3].x, y, figures[n].name, soft);
        snprintf(text, sizeof text, "%u", figures[n].much);
        paint_right(columns[n % 3].end, y, text, white);
    }
}

void rift_draw_members(void)
{
    enum { X = 46, BARS_X = 70, FIGHTS_X = 158, RIGHT = 226, GEAR_Y = 106, SKILLS_Y = 147, DOWN = 13, COLUMN = 108, HALF = OWN_SKILLS / 2 };
    Character *who;
    char text[TEXT];
    u8 chosen;

    if (rift.member >= rift_members()) {
        draw_powers();
        return;
    }
    who = member_of(rift.member);
    paint_scene(&members_scene, 9, 31, false);
    paint_glow(X, stage_floor - 16, RGB(16, 18, 31));
    paint_shadow(X, stage_floor, 9);
    paint_figure(&character_looks[who->number], X, stage_floor, STANDS, FACES_DOWN, 0, 0);
    paint_text(BARS_X, STAGE_TOP + 3, rift_names[who->number], gold);
    snprintf(text, sizeof text, "Level %u", who->level);
    paint_right(RIGHT, STAGE_TOP + 3, text, white);
    draw_measure(BARS_X, STAGE_TOP + 17, "HP", who->hp, who->hp_most_with_gear, paint_life_colour(who));
    draw_measure(BARS_X, STAGE_TOP + 38, "MP", who->mp, who->mp_most, sky_blue);
    snprintf(text, sizeof text, "%u", who->attack);
    paint_text(FIGHTS_X, STAGE_TOP + 20, "Attack", soft);
    paint_right(RIGHT, STAGE_TOP + 20, text, gold);
    snprintf(text, sizeof text, "%u", who->defence);
    paint_text(FIGHTS_X, STAGE_TOP + 38, "Defense", soft);
    paint_right(RIGHT, STAGE_TOP + 38, text, gold);
    draw_turns();
    paint_window(72, 19);
    draw_figures(who);
    paint_rule(TEXT_X, TEXT_RIGHT, 104);
    for (unsigned class = 0; class < WORN_PLACES; class++) {
        paint_text(TEXT_X + (int)(class % 2) * COLUMN, GEAR_Y + (int)(class / 2) * DOWN,
                   item_name(text, *worn_item(who, (ItemClass)class)), white);
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 132);
    if (rift.chosen == TRAIT_LINE) {
        paint_band(TEXT_X, TEXT_RIGHT, SKILLS_Y - DOWN, DOWN);
        art_hand(paint_to, TEXT_X + 12, SKILLS_Y - DOWN);
    }
    paint_text(TEXT_X + 16, SKILLS_Y - DOWN, trait_texts[who->number].name, violet);
    paint_right(TEXT_RIGHT, SKILLS_Y - DOWN, "Passive", soft);
    for (unsigned n = 0; n < OWN_SKILLS; n++) {
        u8 skill = rift.run.skills[who->number][n];
        int x = TEXT_X + (int)(n / HALF) * COLUMN, y = SKILLS_Y + (int)(n % HALF) * DOWN;

        if (n == rift.chosen) {
            paint_band(x, x + COLUMN - 6, y, 13);
            art_hand(paint_to, x + 12, y);
        }
        if (skill == 0) {
            paint_text(x + 16, y, "-", RGB(10, 11, 14));
        } else {
            unsigned own = rift_trait_skill(who->number, skill);

            paint_text(x + 16, y, skill_texts[skill].name, own > 100 ? good_green : own < 100 ? bad_red : white);
            snprintf(text, sizeof text, "%u", rift_trait_cost(who->number, skill, 0));
            paint_right(x + COLUMN - 6, y, text, sky_blue);
        }
    }
    paint_rule(TEXT_X, TEXT_RIGHT, 201);
    chosen = rift.run.skills[who->number][rift.chosen % OWN_SKILLS];
    paint_text(TEXT_X, 204, rift.chosen == TRAIT_LINE ? trait_texts[who->number].brief
               : chosen != 0 ? skill_texts[chosen].does : "No skills yet", sky_blue);
}
