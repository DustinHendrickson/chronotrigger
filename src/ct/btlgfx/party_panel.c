/* The panel at the bottom of the battle screen: the party's names, hit points, magic points and
   gauges, and the names of the enemies. A panel cell is two bytes, the character and its colour. */
#include "ct.h"

enum {
    ROW = 0x40,                 /* 32 cells */
    WHITE = 0x29, YELLOW = 0x2D,
    LETTER_H = 0x64, LETTER_M = 0x65, LETTER_P = 0x66,
    GAUGE_EMPTY = 0x67, GAUGE_FULL = 0x6F, GAUGE_LEFT = 0x5D, GAUGE_RIGHT = 0x5E,
    MEMBERS = 3
};

/* On to the next of three; false when all have been done. */
static bool next_of_three(void)
{
    inc8(gfx_work_1);
    return rd8(gfx_work_1) != MEMBERS;
}

/* Puts a run of characters into the panel, all in one colour; says where the run ended. */
static u16 put_run(u32 letters, u16 index, u16 at, u8 colour, u8 count)
{
    wr8(gfx_work_11, count);
    do {
        wr8(command_window_map + at, rd8(letters + index));
        wr8(command_window_map + 1 + at, colour);
        at += 2;
        index++;
    } while (dec8(gfx_work_11) != 0);
    return index;
}

/* Colours `count` cells. */
static void put_colour(u32 at, u8 colour, u16 count)
{
    u16 i;

    for (i = 0; i < count; i++) {
        wr8(command_window_map + 1 + at + i * 2, colour);
    }
}

/* "HP" and "MP" above the columns. */
static void put_headings(u16 hp, u16 mp)
{
    wr8(command_window_map + hp, LETTER_H);
    wr8(command_window_map + hp + 2, LETTER_P);
    wr8(command_window_map + mp + 2, LETTER_P);
    wr8(command_window_map + mp, LETTER_M);
}

/* A cell of the member being drawn, which depends on how the gauges are shown. */
static u16 member_cell(u16 without_gauge, u16 first_way, u16 second_way)
{
    u16 way = rd16(gauge_style);
    u16 at = rd16(gfx_work_3);

    return (u16)(at + (way == 0 ? without_gauge : way == 1 ? first_way : second_way));
}

/* Finds the member's record, puts his hit points where numbers are printed from, and raises the
   flag for "in danger": he has none, or no more than an eighth while the blinking is lit. */
static void look_at_hit_points(void)
{
    u16 record, hit_points;

    wr8(hit_points_lit, 0);
    record = rd16(battler_record_places + (u16)(rd16(gfx_work_1) << 1));
    wr16(battle_record_offset, record);
    hit_points = rd16(fighter_hp + record);
    wr16(number_to_print, hit_points);
    if (hit_points != 0) {
        u16 full = rd16(fighter_max_hp + record);
        u16 eighth = BattleGfxOver8_a16x16(full);

        if (eighth < rd16(number_to_print)) {
            return;
        }
        if (rd16(low_life_blink) == 0) {
            return;
        }
    }
    inc16(hit_points_lit);
}

static u8 danger_colour(void)
{
    return rd8(hit_points_lit) == 0 ? WHITE : YELLOW;
}

/* Prints the number, three places wide. */
static void put_three_digits(u16 at)
{
    BattleGfxThreeDigits();
    BattleGfxBlankZeros();
    wr8(command_window_map + at, rd8(printed_digits + 1));
    wr8(command_window_map + 2 + at, rd8(printed_digits + 2));
    wr8(command_window_map + 4 + at, rd8(printed_digits + 3));
}

/* The magic points of the member whose record was found, two places wide. Without gauges they lie
   one cell further on. */
static struct r_a16_c put_magic_points(u32 at)
{
    struct r_a16_c out;

    out.a = BattleGfxTwoDigits();
    if (rd8(gauge_style) == 0) {
        at += 2;
    }
    out.c = BattleGfxBlankZeros();
    wr8(command_window_map + at, rd8(printed_digits + 2));
    wr8(command_window_map + 2 + at, rd8(printed_digits + 3));
    put_colour(at, danger_colour(), 2);
    return out;
}

static void take_magic_points(void)
{
    wr16(number_to_print, rd16(fighter_mp + rd16(battle_record_offset)));
}

/* One member's lines: the name in two rows (marks above, letters below), and his numbers. */
static void put_member(void)
{
    enum { NAME = 5 };
    u16 at = rd16(gfx_work_3);
    u16 name = rd16(gfx_work_1);
    u16 left;
    u8 way;

    if (rd8(fighter_present + name) == 0) {
        return;
    }
    name = rd8(name_row_offsets + name);
    name = put_run(party_name_rows, name, at, YELLOW, NAME);
    at = (u16)(rd16(gfx_work_3) - ROW);
    put_run(party_name_rows, name, at, YELLOW, NAME);

    look_at_hit_points();
    at = member_cell(0x0E, (u16)-0x0E, 0x0C);
    put_three_digits(at);
    put_colour(at, danger_colour(), 4);
    if (rd8(gauge_style) == 0) {
        wr8(command_window_map + 6 + at, VER(0xE0, 0xED));                /* the stroke before the maximum */
        wr16(number_to_print, rd16(fighter_max_hp + rd16(battle_record_offset)));
        at = (u16)(rd16(gfx_work_3) + 0x16);
        put_three_digits(at);
        put_colour(at, danger_colour(), 3);
    } else {
        wr8(command_window_map + 6 + at, 0x5F);
    }

    take_magic_points();
    left = put_magic_points(member_cell(0x1E, (u16)-0x06, 0x14)).a;
    way = rd8(gauge_style);
    if (way == 0) {
        return;
    }
    at = rd16(gfx_work_3);
    at += W(HI(left), way) == 1 ? 0x0A : 0x18;
    wr8(command_window_map + at, GAUGE_LEFT);
    wr8(command_window_map + 10 + at, GAUGE_RIGHT);
    wr8(command_window_map + 1 + at, WHITE);
    wr8(command_window_map + 11 + at, WHITE);
    BattleGfxDrawGauge();
}

/* The names of up to three kinds of enemies, each in two rows. */
static void put_enemy_names(void)
{
    enum { NAME = VER(11, 8) };

    wr16(gfx_work_3, 0x42);
    wr16(gfx_work_1, 0);
    do {
        u16 at = rd16(gfx_work_1);
        u8 name;

        if (rd8(enemy_kind_counts + at) == 0) {
            continue;
        }
        name = (u8)(rd8(gfx_work_1) << 3);
#if JP
        name = (u8)(name << 1);
#else
        wr8(gfx_work_11, name);
        name = (u8)(name << 1);
        name = (u8)(name + rd8(gfx_work_11));
#endif
        at = put_run(enemy_name_rows, name, rd16(gfx_work_3), WHITE, NAME);
#if !JP
        at++;                                               /* a name is 12 bytes, 11 are shown */
#endif
        put_run(enemy_name_rows, at, (u16)(rd16(gfx_work_3) - ROW), WHITE, NAME);
        wr16(gfx_work_3, (u16)(rd16(gfx_work_3) + 2 * ROW));
    } while (next_of_three());
}

/*
 * @routine C1:0299 BattleGfxDrawPanel
 * WHAT IT DOES: Draws the whole panel of the battle: the headings, every member's name, hit
 * points, magic points and gauge, the names of the enemies, and the command windows that are open.
 * HOW: The panel is cleared to zeros in white. Where the columns stand depends on which of the
 * three ways of showing the gauges is chosen; without gauges the most hit points are shown too.
 * Numbers are yellow while a member is in danger. A name lies in two rows, the marks of its kana
 * above it. When nobody may choose a command it ends there. When a window was left to pick a target
 * only its member's name is marked, if the target has changed. Else the first open window becomes
 * the active one if the old one is closed, and all open windows are drawn.
 * WAITS: no.
 * Entry: nothing. Exit: the carry as the last thing done leaves it.
 */
bool BattleGfxDrawPanel(void)
{
    u16 i;
    u16 a = 0;
    u8 way, slot, window;

    for (i = 0; i != 0x180; i += 2) {
        wr8(command_window_map + i, 0);
        wr8(command_window_map + 1 + i, WHITE);
    }
    way = rd8(gauge_style);
    if (way == 0) {
        put_headings(0x28, 0x3A);
    } else if (way == 1) {
        put_headings(0x1A, 0x22);
    } else {
        put_headings(0x26, 0x2E);
    }

    wr16(gfx_work_3, rd8(gauge_style) == 1 ? 0x68 : 0x5A);
    wr16(gfx_work_1, 0);
    do {
        put_member();
        wr16(gfx_work_3, (u16)(rd16(gfx_work_3) + 2 * ROW));
    } while (next_of_three());
    put_enemy_names();

    if (rd8(open_window_count) == 0) {
        return true;
    }
    if (rd8(menu_to_return_to) != 0) {
        u8 target = rd8(targets_shown);

        if (target == rd8(framed_target)) {
            return true;
        }
        wr8(drawn_window, 0xFE);
        return BattleGfxWhitenName(rd8(targets_shown)).c;
    }
    if (rd8(open_window_kind) != 0) {
        return true;
    }
    wr8(open_windows_less_one, (u8)(rd8(open_window_count) - 1));
    window = rd8(active_window);
    slot = rd8(command_window_members + window);
    if (slot & 0x80) {
        i = 0;
        while ((slot = rd8(command_window_members + i)) & 0x80) {
            i++;
        }
        wr8(active_window, LO(i));
    }
    wr8(active_menu_member, slot);

    wr16(gfx_work_4, 0);
    do {
        slot = rd8(command_window_members + rd16(gfx_work_4));
        if (!(slot & 0x80)) {
            a = BattleGfxWriteCommands(W(HI(a), slot));
        }
        inc8(gfx_work_4);
    } while (rd8(gfx_work_4) != MEMBERS);
    return BattleGfxDrawCommandWindows(a);
}

/*
 * @routine C1:05A7 BattleGfxRefreshPanel
 * WHAT IT DOES: Brings the numbers of one member and all the gauges in the panel up to date.
 * HOW: Each call takes the next of the three members. His hit and magic points are printed over
 * the old ones, in yellow while he is in danger. Then, when gauges are shown, the gauge of every
 * member present is drawn. When the third window is open, nothing is pending and the first way of
 * showing gauges is chosen, only the gauges are drawn: the window lies over the numbers.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
 */
struct r_a16_c BattleGfxRefreshPanel(u16 a, bool c)
{
    bool covered = false;

    if (!(rd8(command_window_members + 2) & 0x80) && rd8(panel_held) == 0) {
        covered = rd8(gauge_style) == 1;
    }
    if (!covered) {
        struct r_a16_c last;
        u16 member, at, way;
        u8 colour;

        inc8(panel_member_turn);
        c = rd8(panel_member_turn) >= MEMBERS;
        if (c) {
            wr8(panel_member_turn, 0);
        }
        member = W(HI(a), rd8(panel_member_turn));
        wr16(gfx_work_1, member);
        if (rd8(fighter_present + member) == 0) {
            return (struct r_a16_c){ a, c };
        }
        member = (u16)(rd16(gfx_work_1) << 1);
        way = rd16(gauge_style);
        at = rd16((way == 0 ? hit_point_cells : way == 1 ? hit_point_cells_with_gauge
            : hit_point_cells_with_frame) + member);
        wr16(gfx_work_4, at);

        look_at_hit_points();
        put_three_digits(at);
        colour = danger_colour();
        put_colour(at, colour, 4);
        if (rd8(gauge_style) == 0) {
            put_colour((u32)at + 8, colour, 3);       /* the maximum's three cells as well */
        }
        take_magic_points();
        way = rd16(gauge_style);
        at = (u16)(rd16(gfx_work_4) + (way == 0 ? 0x10 : 0x08));
        last = put_magic_points(at);
        a = last.a;
        c = last.c;
    }
    if (rd8(gauge_style) == 0) {
        return (struct r_a16_c){ a, c };
    }
    a = 0;
    wr16(gfx_work_1, 0);
    do {
        if (rd8(fighter_present + rd16(gfx_work_1)) != 0) {
            a = BattleGfxDrawGauge();
        }
    } while (next_of_three());
    return (struct r_a16_c){ a, true };
}

/*
 * @routine C1:06F0 BattleGfxDrawGauge
 * WHAT IT DOES: Draws one member's gauge: four cells that fill as his turn comes nearer.
 * HOW: What he has still to wait, over the whole wait, gives the part that is empty, in 32 steps;
 * a full cell is eight of them and one cell shows what is left over. The gauge is yellow while he
 * waits and white when it is full. All four cells are drawn empty first.
 * WAITS: no.
 * Entry: the member has a place of its own. Exit: 0.
 */
u16 BattleGfxDrawGauge(void)
{
    enum { STEPS = 0x20, CELL_STEPS = 8 };
    bool carry;
    u16 member = rd16(gfx_work_1);
    u16 at, waited;
    u8 steps, cells, whole, colour, i;

    carry = (member & 0x8000) != 0;
    at = add16(rd16(hit_point_cells_with_gauge + (u16)(member << 1)), 0x1A, &carry);

    member = rd16(gfx_work_1);
    wr8(byte_factor_1, rd8(gauge_wait_shown + member));
    wr8(byte_factor_2, 0);
    wr8(division_divisor, rd8(gauge_length_shown + member));
    wr8(division_divisor + 1, 0);
    wr16(dividend, BattleGfxTimes256(rd16(byte_factor_1)));
    BattleGfxDivide();
    waited = rd16(division_quotient);
    wr16(division_quotient, BattleGfxOver8_a16x16(waited));

    steps = (u8)(STEPS - rd8(division_quotient));
    wr8(gfx_work_2, steps);
    cells = steps / CELL_STEPS;
    wr8(gfx_work_2 + 1, cells);
    whole = (u8)(cells * CELL_STEPS);
    wr8(gfx_work_4, whole);
    steps = rd8(gfx_work_2);
    whole = rd8(gfx_work_4);
    wr8(gfx_work_2, (u8)(steps - whole));

    for (i = 0; i < 4; i++) {
        wr8(command_window_map + at + i * 2, GAUGE_EMPTY);
    }
    colour = rd8(gauge_wait_shown + rd16(gfx_work_1)) != 0 ? YELLOW : WHITE;
    put_colour(at, colour, 4);
    while (rd8(gfx_work_2 + 1) != 0) {
        wr8(command_window_map + at, GAUGE_FULL);
        at += 2;
        dec8(gfx_work_2 + 1);
    }
    steps = rd8(gfx_work_2);
    if (steps != 0) {
        wr8(command_window_map + at, (u8)(GAUGE_EMPTY + steps));
    }
    return 0;
}
