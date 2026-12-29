/* rift.c: the rift's course: the lobby, the way from node to node, what each does, and the end (rift.h). */
#include <stdio.h>
#include <string.h>

#include "arena/arena_touch.h"
#include "battle/battle_party.h"
#include "data/battle_enemies_tables.h"
#include "data/battle_party_tables.h"
#include "field/field.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "input/pads.h"
#include "menu/menu.h"
#include "rift/rift_file.h"
#include "rift/rift_help.h"
#include "rift/rift_parts.h"
#include "sound/sound.h"
#include "system/system.h"

Rift rift;

bool rift_on(void)
{
    return rift.on;
}

void rift_leave(void)
{
    memset(&rift, 0, sizeof rift);
}

/* ---- small things ---- */

unsigned rift_draw_below(unsigned below)
{
    return arena_chance(&rift.chance, below);
}

bool rift_has(Power power)
{
    return (rift.run.powers & (1u << power)) != 0;
}

unsigned rift_members(void)
{
    unsigned count = 0;

    while (count < PARTY && member_there(count)) {
        count++;
    }
    return count;
}

/* Whoever has fallen stands again. */
void rift_heal(unsigned percent)
{
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);
        unsigned hp = who->hp + who->hp_most_with_gear * percent / 100, mp = who->mp + who->mp_most * percent / 100;

        memset(who->states, 0, sizeof who->states);
        who->hp = (u16)(hp == 0 ? 1 : hp < who->hp_most_with_gear ? hp : who->hp_most_with_gear);
        who->mp = (u16)(mp < who->mp_most ? mp : who->mp_most);
    }
}

static unsigned power_now(void)
{
    return 1u + rift.run.act * (unsigned)RIFT_ROWS + rift.run.rows_done;
}

static u32 stirred_by(u32 seed, unsigned number)
{
    u32 mixed = (seed ^ (number + 1) * 0x9E3779B1u) * 0x85EBCA6Bu;

    return mixed ^ mixed >> 15;
}

static u32 chance_of(unsigned node)
{
    return stirred_by(rift.run.seed, node);
}

/* ---- for the arena: places and battles ---- */

unsigned rift_place(void)
{
    static const u8 places[RIFT_ACTS][4] = { { 0, 1, 4, 2 }, { 5, 3, 7, 6 }, { 8, 9, 10, 11 },
                                                 { 12, 13, 14, 15 } };      /* of arena_script.c */

    if (rift.page == PAGE_LOBBY) {
        return 0;
    }
    return places[rift.run.act % RIFT_ACTS][(rift.run.seed + rift.run.rows_done / 2) % 4];
}

/* How much of his hit points and of the strength of his blows a boss has here, in 100: in the story others met him, with
   other techniques. */
typedef struct Boss {
    u8 kinds[2], life, blows;
    u8 place, up;                       /* the second is a part of the first: its place among the enemies, and so many tiles higher */
} Boss;
enum { MOST_BOSSES = 10 };
static const Boss bosses[RIFT_ACTS][MOST_BOSSES] = {
    {
        { { 144, 0 }, 90, 100, 0, 0 },          /* Yakra */
        { { 151, 152 }, 50, 72, 0, 0 },         /* Masa and Mune */
        { { 4, 0 }, 175, 65, 0, 0 },            /* Krawlie */
        { { 169, 0 }, 38, 45, 0, 0 },           /* Heckran */
        { { 179, 180 }, 40, 50, 6, 2 }          /* Zombor */
    }, {
        { { 153, 0 }, 55, 75, 0, 0 },           /* Masa and Mune as one */
        { { 159, 0 }, 48, 75, 0, 0 },           /* Flea */
        { { 158, 0 }, 37, 65, 0, 0 },           /* Slash */
        { { 155, 0 }, 42, 80, 0, 0 },           /* Nizbel */
        { { 154, 0 }, 72, 85, 0, 0 },           /* Azala */
        { { 249, 0 }, 32, 80, 0, 0 },           /* Magus in his castle */
        { { 161, 0 }, 28, 70, 0, 0 }            /* Dalton */
    }, {
        { { 188, 0 }, 36, 80, 0, 0 },           /* Black Tyrano */
        { { 149, 0 }, 55, 42, 0, 0 },           /* Golem */
        { { 186, 187 }, 70, 65, 0, 0 },         /* Super Slash and Flea Plus */
        { { 250, 0 }, 45, 80, 0, 0 },           /* Magus */
        { { 156, 0 }, 50, 80, 0, 0 },           /* Nizbel II */
        { { 162, 0 }, 100, 85, 0, 0 },          /* Dalton Plus */
        { { 149, 149 }, 15, 34, 0, 0 },         /* two Golems */
        { { 188, 154 }, 34, 80, 0, 0 }          /* Black Tyrano and Azala */
    }, {
        { { 199, 0 }, 42, 75, 0, 0 },           /* Yakra XIII */
        { { 189, 0 }, 30, 80, 0, 0 },           /* Rust Tyrano */
        { { 168, 165 }, 125, 105, 0, 0 },       /* Great Ozzie and Super Slash */
        { { 192, 0 }, 110, 80, 0, 0 },          /* Atropos */
        { { 37, 0 }, 20, 65, 0, 0 },            /* Queen Zeal */
        { { 176, 0 }, 22, 42, 0, 0 },           /* and her mask */
        { { 184, 185 }, 62, 62, 4, 0 },         /* Mega Mutant */
        { { 53, 54 }, 28, 72, 4, 0 },           /* Giga Mutant */
        { { 55, 56 }, 27, 80, 6, 0 },           /* Terra Mutant */
        { { 215, 216 }, 40, 50, 6, 0 }          /* Lavos Spawn */
    }
};

static const Boss *boss_here(void)
{
    enum { OF_BOSSES = 500 };
    u32 chance = chance_of(power_now() + OF_BOSSES);

    const Boss *here = bosses[rift.run.act % RIFT_ACTS];
    unsigned count = 0;

    while (count < MOST_BOSSES && here[count].kinds[0] != 0) {
        count++;
    }
    return &here[arena_chance(&chance, count)];
}

bool rift_boss_in_parts(unsigned *place, unsigned *up)
{
    const Boss *boss = boss_here();

    *place = boss->place;
    *up = boss->up;
    return rift.node == NODE_BOSS && boss->place != 0;
}

/* As strong as they are at first, and a little ahead of the steps later on. */
unsigned rift_level(void)
{
    enum { AHEAD = 5, SLOWLY = 4 };
    unsigned ahead = arena.wave / SLOWLY;

    return arena.wave + (ahead < AHEAD ? ahead : AHEAD);
}

void rift_make_wave(ArenaWave *wave)
{
    enum { HARDER = 4, SECOND_KIND = 60 };
    static const u8 roomier[1 + PARTY] = { 100, 100, 135, 145 };       /* so many more hit points together */
    unsigned members = rift_members(), level = arena_wave_level() + (rift.node == NODE_ELITE ? HARDER : 0u);
    u32 chance = chance_of((power_now() + 500) * 8 + rift.column);
    unsigned points = 0;
    u8 kinds[2];

    if (rift.node == NODE_BOSS) {
        const Boss *boss = boss_here();

        wave->boss = true;
        wave->kinds[0] = boss->kinds[0];
        wave->kinds[1] = boss->kinds[1];
        wave->count = boss->kinds[1] != 0 ? 2 : 1;
        return;
    }
    kinds[0] = members < PARTY ? arena_draw_light_kind(&chance, level) : arena_draw_kind(&chance, level);
    kinds[1] = arena_heavy(kinds[0]) || arena_chance(&chance, 100) < SECOND_KIND ? arena_draw_light_kind(&chance, level)
                                                                                 : kinds[0];
    /* A party of several is outnumbered. The first battle of an age is a small one for who is alone. */
    wave->count = (u8)(members == 1 ? 1 + (rift.run.rows_done == 0 ? 0 : arena_chance(&chance, 2))
                                    : members + (rift.node == NODE_BATTLE) + arena_chance(&chance, 2));
    for (unsigned n = 0; n < wave->count; n++) {
        points += enemy_records[arena_kind_at(kinds, n)].hp;
        if (n > 0 && points > arena_points_meant(level) * (members + 1) / 3 * (rift.node == NODE_BATTLE ? roomier[members] : 100u) / 100) {
            wave->count = (u8)n;
            break;
        }
        wave->kinds[n] = arena_kind_at(kinds, n);
    }
}

void rift_peek(unsigned column, ArenaWave *wave)
{
    u8 node = rift.node, before = rift.column;

    memset(wave, 0, sizeof *wave);
    rift.node = rift.map.kinds[rift.run.rows_done][column];
    rift.column = (u8)column;
    rift_make_wave(wave);
    rift.node = node;
    rift.column = before;
}

unsigned rift_life_percent(void)
{
    static const u8 by_members[1 + PARTY] = { 100, 80, 125, 178 };     /* enough to live until their second turn */
    static const u8 elites_by[1 + PARTY] = { 135, 88, 126, 146 };
    static const u8 bosses_by[1 + PARTY] = { 100, 40, 85, 108 };       /* the long fights: nearer to what so few can do */
    unsigned members = rift_members(), percent = by_members[members];

    if (rift.node == NODE_BOSS) {
        return bosses_by[members] * boss_here()->life / 100u;
    }
    return rift.node == NODE_ELITE ? elites_by[members] : percent;
}

/* In a usual battle they act sooner and more often than in the story: they would be beaten before they do anything. */
unsigned rift_quicker(void)
{
    enum { SPEED = 2, FOR_ONE = 1 };

    return !rift_on() || rift.node != NODE_BATTLE ? 0 : rift_members() == 1 ? FOR_ONE : SPEED;
}

unsigned rift_damage_percent(bool by_member)
{
    bool strong = rift.node == NODE_ELITE || rift.node == NODE_BOSS;
    bool two_bosses = rift.node == NODE_BOSS && boss_here()->kinds[1] != 0 && boss_here()->place == 0;
    static const u8 for_few[3][1 + PARTY] = { { 100, 100, 100, 100 }, { 100, 80, 100, 100 }, { 100, 65, 90, 100 } };
        /* a battle; a boss; two bosses, who are worse for a few */
    enum { LAST_AGE = RIFT_ACTS - 1 };
    unsigned ages_left = rift.run.act < LAST_AGE ? LAST_AGE - rift.run.act : 0;
    static const u8 more_blows[1 + PARTY] = { 0, 0, 25, 110 };          /* in a usual battle of the first age; ever less later on */
    unsigned percent = 100;

    if (by_member) {
        return percent + (rift_has(POWER_EDGE) ? 15 : 0) + (strong && rift_has(POWER_GIANTS) ? 25 : 0);
    }
    percent = for_few[two_bosses ? 2 : rift.node == NODE_BOSS][rift_members()];
    percent = rift.node == NODE_BOSS ? percent * boss_here()->blows / 100
            : rift.node == NODE_BATTLE ? percent * (100 + more_blows[rift_members()] * ages_left / LAST_AGE) / 100 : percent;
    return percent * (rift_has(POWER_SKIN) ? 88 : 100) / 100;
}

/* Techniques are found, not learned. */
void rift_rewards(u32 *experience, u32 *money, u32 *technique_points)
{
    *experience = rift_experience();
    *money = rift_money(*money);
    *technique_points = 0;
}

u32 rift_price(u32 price)
{
    return rift_has(POWER_FRIEND) ? (price * 3 + 3) / 4 : price;
}

u8 rift_skill(u8 character, unsigned place)
{
    return character < CHARACTERS && place < OWN_SKILLS ? rift.run.skills[character][place] : 0;
}

void rift_member_begins(Fighter *fighter)
{
    enum { SHARPER = 20 };

    rift_trait_begins(fighter);
    if (rift_has(POWER_EYE)) {
        fighter->gear.critical_chance += SHARPER;
    }
    if (rift_has(POWER_WARD)) {
        fighter->gear_states[ROW_BARRIERS - ROW_HELP] |= STATE_SHIELD | STATE_BARRIER;
    }
}

/* ---- pages ---- */

static void show(RiftPage page)
{
    rift.page = page;
    rift.chosen = rift.top = 0;
    rift.turns = 0;
    rift.says = NULL;
    rift.sure = false;
}

/* The shop's wares and prices, and how strong enemies are, go by the arena's wave. */
static void tell_arena(void)
{
    arena.wave = (u16)power_now();
    arena.picked = PARTY;
    for (unsigned place = 0; place < PARTY; place++) {
        arena.team[place] = rift.team[place < rift.picked ? place : 0];
    }
}

/* The page comes after the picture has gone dark, in the place of the next node. */
static void show_elsewhere(RiftPage page)
{
    show(page);
    tell_arena();
    arena_show_page(page == PAGE_FIGHT ? ARENA_FIGHT : page == PAGE_LOBBY ? ARENA_LOBBY : ARENA_HUB);
}

static u8 first_way(void)
{
    u8 column = 0;

    while (column < RIFT_COLUMNS && !rift_line_there(column)) {
        column++;
    }
    return column;
}

static void hand_on_map(void)
{
    rift.node = NODE_NONE;
    rift.chosen = first_way();
    rift.ahead = 0;
}

static void show_map(void)
{
    show(PAGE_MAP);
    hand_on_map();
}

static Arrival enter_lobby(void)
{
    const RiftStays *stays = rift_stays();

    memset(&rift, 0, sizeof rift);
    rift.on = true;
    memset(game.march, NOBODY, sizeof game.march);
    game.march[0] = CRONO;
    for (unsigned place = 0; place < stays->picked; place++) {
        game.march[place] = stays->team[place];
    }
    show(PAGE_LOBBY);
    rift.chosen = rift_run_there() ? RIFT_GO_ON : RIFT_NEW;
    arena.wave = 0;
    arena.enemies.count = 0;
    return arena_go_to(ARENA_LOBBY);
}

void rift_enter(void)
{
    arena_leave();
    arena.on = true;
    game.arrival = enter_lobby();
}

/* ---- the lines of a page ---- */

unsigned rift_line_redraw(void)
{
    return rift.card_count;
}

unsigned rift_line_nothing(void)
{
    return rift.card_count + 1u;
}

bool rift_picked(u8 character)
{
    return rift.picked != 0 && memchr(rift.team, character, rift.picked) != NULL;
}

bool rift_choice_can(unsigned choice)
{
    const Outcome *good = &rift_events[rift.event].choices[choice].good, *bad = &rift_events[rift.event].choices[choice].bad;
    u32 money = 0;

    if (good->deed == DOES_MONEY && good->amount < 0) {
        money = rift_event_money(good->amount);
    } else if (rift.event == 3 && choice == 0) {        /* a bet can be lost */
        money = rift_event_money(bad->amount);
    }
    return game.money >= money;
}

static unsigned powers_held(void)
{
    unsigned held = 0;

    for (unsigned power = 0; power < POWERS; power++) {
        held += rift_has((Power)power);
    }
    return held;
}

unsigned rift_lines(void)
{
    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY: return RIFT_LOBBY_LINES;
    case PAGE_UNLOCKS: return UNLOCKS;
    case PAGE_TEAM: return TEAM_GO + 1;
    case PAGE_MAP: return MAP_LINES;
    case PAGE_WEAR: {
        unsigned wearers = 0;

        while (rift_wearer(wearers) != PARTY) {
            wearers++;
        }
        return wearers + 1;
    }
    case PAGE_MORE: return MORE_LINES;
    case PAGE_MEMBERS: return rift.member < rift_members() ? TRAIT_LINE + 1u : powers_held();
    case PAGE_CARDS: return rift.card_count + 2u;
    case PAGE_EVENT: return EVENT_CHOICES;
    case PAGE_CAMP: return CAMP_LINES;
    case PAGE_SHOP: return SHOP_LINES;
    default: return 0;
    }
}

bool rift_line_there(unsigned line)
{
    if (line >= rift_lines()) {
        return false;
    }
    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY:
        return line != RIFT_GO_ON || rift_run_there();
    case PAGE_MAP:
        return line >= RIFT_COLUMNS ? true : rift.run.rows_done == 0 ? rift.map.kinds[0][line] != NODE_NONE
             : rift_can_reach(&rift.map, rift.run.rows_done - 1u, rift.run.path[rift.run.rows_done - 1], line);
    case PAGE_MEMBERS:
        return rift.member >= rift_members() || line == 0 || line == TRAIT_LINE || rift.run.skills[member_of(rift.member)->number][line] != 0;
    case PAGE_CARDS:
        return line != rift_line_redraw() || rift.run.redraws != 0;
    case PAGE_EVENT:
        return rift_choice_can(line);
    default:
        return true;
    }
}

/* The step that they came from is the first in view, or a later one while they look ahead. */
unsigned rift_first_seen(void)
{
    unsigned first = (rift.run.rows_done > 0 ? rift.run.rows_done - 1u : 0u) + rift.ahead;

    return first < RIFT_ROWS - MAP_SEEN ? first : RIFT_ROWS - MAP_SEEN;
}

static void look_ahead(bool back)
{
    if (!back && rift_first_seen() < RIFT_ROWS - MAP_SEEN) {
        rift.ahead++;
        arena_sound();
    } else if (back && rift.ahead > 0) {
        rift.ahead--;
        arena_sound();
    }
}

/* A long list by as much as is seen of it. */
static void turn_list(void)
{
    unsigned last = rift_lines() - 1, chosen = rift.chosen;

    if (buttons.pressed & BUTTON_R) {
        chosen = chosen > UNLOCKS_SEEN ? chosen - UNLOCKS_SEEN : 0;
        rift.top = (u8)(rift.top > UNLOCKS_SEEN ? rift.top - UNLOCKS_SEEN : 0);
    } else if (buttons.pressed & BUTTON_L) {
        chosen = chosen + UNLOCKS_SEEN < last ? chosen + UNLOCKS_SEEN : last;
        rift.top = (u8)(rift.top + 2u * UNLOCKS_SEEN <= last ? rift.top + (unsigned)UNLOCKS_SEEN : last + 1 - UNLOCKS_SEEN);
    }
    if (chosen != rift.chosen) {
        rift.chosen = (u8)chosen;
        rift.says = NULL;
        arena_sound();
    }
}

/* The cards lie side by side; what else there is stands below them. */
static void move_on_cards(void)
{
    u8 redraw = (u8)rift_line_redraw(), nothing = (u8)rift_line_nothing(), was = rift.chosen;
    bool on_card = was < rift.card_count;

    if (on_card && (buttons.pressed & (BUTTON_LEFT | BUTTON_RIGHT))) {
        rift.chosen = (u8)((was + (buttons.pressed & BUTTON_LEFT ? rift.card_count - 1u : 1u)) % rift.card_count);
    } else if (buttons.pressed & BUTTON_DOWN) {
        rift.chosen = on_card && rift_line_there(redraw) ? redraw : was == nothing ? rift.top : nothing;
    } else if (buttons.pressed & BUTTON_UP) {
        rift.chosen = on_card ? nothing : was == nothing && rift_line_there(redraw) ? redraw : rift.top;
    }
    if (rift.chosen < rift.card_count) {
        rift.top = rift.chosen;         /* there the hand comes back to */
    }
    if (rift.chosen != was) {
        arena_sound();
    }
}

static void move_hand(void)
{
    /* those that stand side by side: what is below the map, and who can go */
    bool both = (rift.page == PAGE_MAP && rift.chosen >= RIFT_COLUMNS) || rift.page == PAGE_TEAM;
    u16 back = both ? BUTTON_UP | BUTTON_LEFT : BUTTON_UP, on = both ? BUTTON_DOWN | BUTTON_RIGHT : BUTTON_DOWN;
    unsigned lines = rift_lines(), step;

    if (rift.page == PAGE_CARDS) {
        move_on_cards();
        return;
    }
    if (rift.page == PAGE_MAP && !both && (buttons.pressed & (BUTTON_LEFT | BUTTON_RIGHT))) {
        look_ahead((buttons.pressed & BUTTON_LEFT) != 0);
    }
    if (rift.page == PAGE_UNLOCKS) {
        turn_list();
    }
    if ((buttons.pressed & (back | on)) == 0 || lines == 0) {
        return;
    }
    rift.ahead = 0;
    step = buttons.pressed & back ? lines - 1 : 1;
    do {
        rift.chosen = (u8)((rift.chosen + step) % lines);
    } while (!rift_line_there(rift.chosen));
    rift.says = NULL;
    rift.sure = false;
    arena_sound();
}

/* ---- the run begins, goes on, ends ---- */

static void begin_age(void)
{
    rift.run.rows_done = 0;
    memset(rift.run.path, NO_COLUMN, sizeof rift.run.path);
    rift_make_map(&rift.map, chance_of(1000u + rift.run.act));
}

static void start_cards(void)
{
    if (rift.deals_left != 0) {
        rift.deals_left--;
        show(PAGE_CARDS);
        rift_deal(CARDS_ANY);
        return;
    }
    show_map();
    rift_run_keep();
}

static void begin_run(void)
{
    RiftStays *stays = rift_stays();
    u32 seed = rift.chance * 1664525u + game.number_begun * 1013904223u + stays->runs * 69069u + 1;

    memset(&rift.run, 0, sizeof rift.run);
    rift.run.seed = stirred_by(seed, 0);
    rift.run.redraws = (u8)rift_gift(GIFT_REDRAW);
    rift.run.returns = (u8)rift_gift(GIFT_PHOENIX);
    rift_make_team();
    begin_age();
    rift.chance = chance_of(2000);
    rift.deals_left = (u8)rift_gift(GIFT_START);
    stays->runs += stays->runs < 0xFFFF;
    memcpy(stays->team, rift.team, sizeof stays->team);
    stays->picked = rift.picked;
    rift_run_keep();
    show_elsewhere(PAGE_MAP);
    hand_on_map();
    if (rift.deals_left != 0) {
        start_cards();
    }
}

static void go_on_with_run(void)
{
    if (rift_run_take()) {
        rift_drop_twins();
        rift_make_map(&rift.map, chance_of(1000u + rift.run.act));
        rift_fit_path(&rift.map, rift.run.path, rift.run.rows_done);
        SoundRequest(SOUND_MONO, game.settings.mono, 0, 0);
        show_elsewhere(PAGE_MAP);
        hand_on_map();
    }
}

static void end_run(bool won)
{
    RiftStays *stays = rift_stays();

    rift.won = won;
    rift.paid = rift_crystals_earned();
    stays->crystals += rift.paid;
    stays->wins += won && stays->wins < 0xFFFF;
    stays->best = rift.run.nodes > stays->best ? (u8)rift.run.nodes : stays->best;
    rift_run_ends();
    show(PAGE_END);
}

static void end_seen(void)
{
    MenuNewGameMemory();
    exit_taken = enter_lobby();
    field_requests.leave = true;
}

/* The node is behind them. */
static void node_done(void)
{
    bool boss = rift.node == NODE_BOSS;

    rift.run.nodes++;
    rift.run.rows_done++;
    if (boss && rift.run.act + 1 == RIFT_ACTS) {
        end_run(true);
        return;
    }
    if (boss) {
        rift.run.act++;
        begin_age();
        rift_heal(100);
        show_elsewhere(PAGE_MAP);
        hand_on_map();
    } else {
        tell_arena();
        show_map();
    }
    rift_run_keep();
}

/* ---- a node ---- */

static void enter_node(unsigned column)
{
    unsigned row = rift.run.rows_done;

    rift.run.path[row] = rift.column = (u8)column;
    rift.node = rift.map.kinds[row][column];
    rift.chance = chance_of(power_now() * 8 + column);
    rift.cards_bought = false;
    switch ((NodeKind)rift.node) {
    case NODE_SHOP:
        show(PAGE_SHOP);
        break;
    case NODE_CAMP:
        show(PAGE_CAMP);
        break;
    case NODE_SHRINE:
        show(PAGE_CARDS);
        rift_deal(CARDS_ANY);
        break;
    case NODE_CHEST:
        show(PAGE_CARDS);
        rift_deal(CARDS_ITEMS);
        break;
    case NODE_EVENT:
        show(PAGE_EVENT);
        rift.event = (u8)rift_event_drawn();
        rift.chosen = rift_line_there(0) ? 0 : 1;
        break;
    default:
        show_elsewhere(PAGE_FIGHT);
        break;
    }
}

static void battle_won(void)
{
    enum { BREATH = 12, SPRING = 15 };

    rift.run.battles++;
    rift.run.elites += rift.node == NODE_ELITE;
    rift.run.bosses += rift.node == NODE_BOSS;
    rift_heal(0);
    for (unsigned place = 0; place < rift_members(); place++) {
        Character *who = member_of(place);
        unsigned hp = who->hp + who->hp_most_with_gear * BREATH / 100u, mp = who->mp + who->mp_most * SPRING / 100u;

        if (rift_has(POWER_BREATH)) {
            who->hp = (u16)(hp < who->hp_most_with_gear ? hp : who->hp_most_with_gear);
        }
        if (rift_has(POWER_SPRING)) {
            who->mp = (u16)(mp < who->mp_most ? mp : who->mp_most);
        }
    }
    if (rift.node == NODE_BATTLE || (rift.node == NODE_BOSS && rift.run.act + 1 == RIFT_ACTS)) {
        bool last = rift.node == NODE_BOSS;

        node_done();
        if (!last) {
            show_elsewhere(PAGE_MAP);
            hand_on_map();
        }
        return;
    }
    show_elsewhere(PAGE_CARDS);
    rift_deal(CARDS_FINE);
}

static void battle_lost(void)
{
    enum { COMES_BACK_WITH = 60 };

    if (rift.run.returns == 0) {
        end_run(false);
        return;
    }
    rift.run.returns--;
    rift_heal(COMES_BACK_WITH);
    rift.run.path[rift.run.rows_done] = NO_COLUMN;
    rift_run_keep();
    show_elsewhere(PAGE_RETURN);
}

/* ---- what was chosen ---- */

static void show_help(void)
{
    u8 from = rift.page;

    show(PAGE_HELP);
    rift.help_from = from;
    help_open(HELP_RIFT);
}

static void help_read(void)
{
    show((RiftPage)rift.help_from);
    rift.chosen = rift.page == PAGE_LOBBY ? (u8)RIFT_HELP : (u8)MORE_HELP;
}

static void choose_in_lobby(void)
{
    switch ((LobbyChoice)rift.chosen) {
    case RIFT_GO_ON:
        go_on_with_run();
        break;
    case RIFT_NEW:
        if (rift_run_there() && !rift.sure) {
            rift.sure = true;
            rift.says = "Ends your saved run! Sure?";
            break;
        }
        rift.team[0] = CRONO;
        rift.picked = 1;
        show(PAGE_TEAM);
        rift.chosen = TEAM_GO;
        break;
    case RIFT_CRYSTALS:
        show(PAGE_UNLOCKS);
        break;
    case RIFT_HELP:
        show_help();
        break;
    default:
        arena.shows = false;
        system_restart();
        break;
    }
}

static void choose_unlock(void)
{
    unsigned line = rift_unlock_line(rift.chosen);

    if (rift_unlock_price(line) == 0) {
        rift.says = "You have all of this";
    } else if (!rift_unlock_open(line)) {
        rift.says = "Buy a party place first";
    } else {
        rift.says = rift_unlock(line) ? "It is yours for every run" : "Not enough crystals";
    }
}

static void choose_in_team(void)
{
    u8 character = rift.chosen;
    unsigned n = 0;

    rift.says = NULL;
    if (character == TEAM_GO) {
        if (rift.picked == 0) {
            rift.says = "Choose somebody first";
        } else {
            begin_run();
        }
    } else if (!rift_owned(character)) {
        rift.says = rift_still_locked();
    } else if (!rift_picked(character)) {
        if (rift.picked < rift_party_places()) {
            rift.team[rift.picked++] = character;
        } else {
            rift.says = rift_no_room();
        }
    } else {
        while (rift.team[n] != character) {
            n++;
        }
        rift.picked--;
        memmove(&rift.team[n], &rift.team[n + 1], rift.picked - n);
    }
}

/* The game's own menu: equipment, items, techniques and figures. The page is there again behind it. */
static void open_menu(void)
{
    arena.shows = false;
    arena.asks_for_menu = true;
}

static void choose_on_map(void)
{
    switch (rift.chosen) {
    case MAP_PARTY:
        open_menu();
        break;
    case MAP_SKILLS:
        show(PAGE_MEMBERS);
        rift.member = 0;
        break;
    case MAP_MORE:
        show(PAGE_MORE);
        break;
    default:
        enter_node(rift.chosen);
        break;
    }
}

static void choose_more(void)
{
    switch ((MoreChoice)rift.chosen) {
    case MORE_BACK:
        show_map();
        break;
    case MORE_HELP:
        show_help();
        break;
    case MORE_SAVE:
        rift_run_keep();
        arena.shows = false;
        system_restart();
        break;
    default:
        if (!rift.sure) {
            rift.sure = true;
            rift.says = "Sure? Choose again to end it";
        } else {
            end_run(false);
        }
        break;
    }
}

static void cards_done(void)
{
    if (rift.node == NODE_NONE) {
        start_cards();
    } else if (rift.node == NODE_SHOP) {
        show(PAGE_SHOP);
        rift.chosen = SHOP_LEAVE;
    } else {
        node_done();
    }
}

static void choose_card(void)
{
    if (rift.chosen < rift.card_count) {
        const RiftCard card = rift.cards[rift.chosen];

        rift_take(&card);
        rift.found = card.kind == CARD_ITEM ? card.value : 0;
        if (rift.found != 0 && rift_wearer(0) != PARTY) {
            show(PAGE_WEAR);
        } else {
            cards_done();
        }
    } else if (rift.chosen == rift_line_redraw()) {
        rift.run.redraws--;
        rift_deal(rift.sort);
        rift.chosen = 0;
    } else {
        cards_done();
    }
}

static void choose_wearer(void)
{
    u8 place = rift_wearer(rift.chosen);

    if (place != PARTY) {
        rift_put_on(member_of(place), rift.found);
    }
    cards_done();
}

static void told_seen(void)
{
    if (rift.follows == NODE_ELITE) {
        rift.node = NODE_ELITE;
        show_elsewhere(PAGE_FIGHT);
    } else if (rift.follows == NODE_SHRINE) {
        show(PAGE_CARDS);
        rift_deal(rift.sort);
    } else {
        node_done();
    }
}

static void choose_in_camp(void)
{
    enum { A_REST = 60 };

    rift.event_says = NULL;
    rift.told_lines = 0;
    rift.follows = NODE_NONE;
    switch ((CampChoice)rift.chosen) {
    case CAMP_REST:
        rift_heal(A_REST);
        rift.event_says = "You sleep under the stars, and wake up rested.";
        rift.told_deed[0] = DOES_HEAL;
        break;
    case CAMP_TRAIN:
        rift_level_up();
        rift.event_says = "You practise until the fire burns low.";
        rift.told_deed[0] = DOES_LEVEL;
        break;
    case CAMP_PARTY:
        open_menu();
        return;
    default:
        show(PAGE_CARDS);
        rift_deal(CARDS_SKILLS);
        return;
    }
    rift.told_good[0] = true;
    snprintf(rift.told[0], sizeof rift.told[0],
             rift.chosen == CAMP_REST ? "Everyone recovers %u%% HP and MP" : "Everyone gains a level", (unsigned)A_REST);
    rift.told_lines = 1;
    show(PAGE_TOLD);
}

u32 rift_heal_price(void)
{
    return rift_price(40 + 15u * arena.wave + arena.wave * arena.wave);
}

u32 rift_cards_price(void)
{
    return rift_price(250 + 90u * arena.wave + 6u * arena.wave * arena.wave);
}

static bool pay(u32 price)
{
    if (game.money < price) {
        rift.says = "Not enough money";
        return false;
    }
    game.money -= price;
    return true;
}

static void choose_in_shop(void)
{
    enum { CARE = 50 };

    rift.says = NULL;
    switch ((ShopChoice)rift.chosen) {
    case SHOP_GOODS:
        arena_open_shop();
        break;
    case SHOP_CARDS:
        if (rift.cards_bought) {
            rift.says = "Only one in each shop";
        } else if (pay(rift_cards_price())) {
            rift.cards_bought = true;
            show(PAGE_CARDS);
            rift_deal(CARDS_ANY);
        }
        break;
    case SHOP_HEAL:
        if (pay(rift_heal_price())) {
            rift_heal(CARE);
            rift.says = "That feels better";
        }
        break;
    case SHOP_PARTY:
        open_menu();
        break;
    default:
        node_done();
        break;
    }
}

static void confirmed(void)
{
    if (rift_lines() != 0 && !rift_line_there(rift.chosen)) {
        return;
    }
    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY:
        choose_in_lobby();
        break;
    case PAGE_UNLOCKS:
        choose_unlock();
        break;
    case PAGE_TEAM:
        choose_in_team();
        break;
    case PAGE_MAP:
        choose_on_map();
        break;
    case PAGE_MEMBERS:
        open_menu();
        break;
    case PAGE_WEAR:
        choose_wearer();
        break;
    case PAGE_MORE:
        choose_more();
        break;
    case PAGE_CARDS:
        choose_card();
        break;
    case PAGE_EVENT:
        rift_event_choose(rift.chosen);
        show(PAGE_TOLD);
        break;
    case PAGE_TOLD:
        told_seen();
        break;
    case PAGE_CAMP:
        choose_in_camp();
        break;
    case PAGE_SHOP:
        choose_in_shop();
        break;
    case PAGE_RETURN:
        show_map();
        break;
    case PAGE_END:
        end_seen();
        break;
    default:
        break;
    }
}

static void cancelled(void)
{
    switch ((RiftPage)rift.page) {
    case PAGE_UNLOCKS:
        show(PAGE_LOBBY);
        rift.chosen = RIFT_CRYSTALS;
        break;
    case PAGE_TEAM:
        show(PAGE_LOBBY);
        rift.chosen = RIFT_NEW;
        break;
    case PAGE_MORE:
        show_map();
        rift.chosen = MAP_MORE;
        break;
    case PAGE_MEMBERS:
        show_map();
        rift.chosen = MAP_SKILLS;
        break;
    case PAGE_MAP:
        show(PAGE_MORE);
        break;
    default:
        return;
    }
    arena_sound();
}

/* From one member's page to the next; the last one is that of the powers. */
static void turn_member_page(bool back)
{
    unsigned pages = rift_members() + 1;

    rift.member = (u8)((rift.member + (back ? pages - 1 : 1)) % pages);
    rift.chosen = 0;
    arena_sound();
}

/* A finger moves the hand to the line that it is on. True when it has been lifted there and that one is chosen. */
static bool touch_chooses(void)
{
    PageTouch touch = { .count = 0 };
    TouchGame say = { 0 };
    Touched touched;
    bool lifted;
    u8 line;

    rift_page_touch(&touch, &say);
    touched = page_touched(&touch, rift.chosen, &line);
    lifted = touched == TOUCHED_ONCE || touched == TOUCHED_AGAIN;
    if (touched == TOUCHED_NOTHING) {
        return false;
    }
    if (line == TOUCH_BEFORE || line == TOUCH_AFTER) {
        if (lifted && rift.page == PAGE_MAP) {
            look_ahead(line == TOUCH_BEFORE);
        } else if (lifted) {
            turn_member_page(line == TOUCH_BEFORE);
        }
        return false;
    }
    if (line != rift.chosen) {
        rift.chosen = line;
        rift.says = NULL;
        rift.sure = false;
        if (rift.page == PAGE_CARDS && line < rift.card_count) {
            rift.top = line;
        }
        arena_sound();
    }
    if (rift.page == PAGE_MEMBERS) {
        return false;                   /* there it is only read */
    }
    return touched == TOUCHED_AGAIN || (touched == TOUCHED_ONCE && !rift_shows_first());
}

/* ---- each turn ---- */

static void run_fought(void)
{
    switch (arena_battle_result()) {
    case ARENA_WON:
        battle_won();
        break;
    case ARENA_LOST:
        battle_lost();
        break;
    default:
        break;
    }
}

void rift_turn(void)
{
    enum { NOT_AT_ONCE = 12 };

    if (rift.page == PAGE_FIGHT) {
        arena_run_fight();
        if (arena.page == ARENA_FOUGHT) {
            rift.page = PAGE_FOUGHT;
        }
        return;
    }
    if (rift.page == PAGE_FOUGHT) {
        run_fought();
        return;
    }
    arena.shows = true;
    rift.chance += rift.page == PAGE_LOBBY || rift.page == PAGE_TEAM;
    if (rift.turns < NOT_AT_ONCE) {
        rift.turns++;
        return;
    }
    if (rift.page == PAGE_HELP) {
        if (!help_turn()) {
            help_read();
        }
        return;
    }
    move_hand();
    if (rift.page == PAGE_MEMBERS && (buttons.pressed & (BUTTON_LEFT | BUTTON_RIGHT))) {
        turn_member_page((buttons.pressed & BUTTON_LEFT) != 0);
    }
    if (touch_chooses() || (buttons.pressed & WORK_CONFIRM)) {
        arena_sound();
        confirmed();
    } else if (buttons.pressed & WORK_CANCEL) {
        cancelled();
    } else if ((buttons.pressed & WORK_MENU) && rift.page == PAGE_MAP) {
        arena_sound();
        open_menu();
    }
}
