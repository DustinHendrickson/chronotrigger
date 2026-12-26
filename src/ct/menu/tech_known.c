/* The list of a member's techs: finding which are known, writing their names, what they cost, and the
   lines at the bottom that explain them. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and a window list (bank FF). */
enum {
    SEND_TEXT = VER(0xFBE3, 0xFCC2),
    WINDOWS_MARKED_TECH = VER(0xC026, 0xBE4A)
};
/* The kinds of tech. */
enum { SINGLE_TECHS = 0 };
/* What the table of techs says of each: it can be used in the menu, and on whom. */
enum { TECH_IN_MENU = 0x80, TECH_MARKED = 0x40 };
enum { NAME_BYTES = VER(11, 8), NO_TECH = 0xFF, LIST_ROWS = 8, ROW_LINES = 0x80 };
/* The accessories that make techs cheaper. */
enum { HALVES_COST = 0xA2, QUARTERS_COST = 0xA3 };

/*
 * The number of the tech under the cursor as the table of costs knows it. The groups of dual and triple techs
 * have a list of their members' own techs for each character, 64 bytes apart.
 */
static u16 cost_entry(void)
{
    u16 list, entry;

    list = (u16)((rd16(figure_transfer + 7) & 0x0F00) >> 2);
    entry = (u16)((rd16(tech_chosen) & 0x00FF) + list);
    return rd16(member_part_techs + entry) & 0x00FF;
}

/* Writes the cost to $9890 and hands back its low byte; the tech's number goes to *tech. */
static u8 find_cost(u16 *tech)
{
    if (rd8(tech_kind) == SINGLE_TECHS) {
        u8 cost;

        *tech = rd8(tech_chosen);
        cost = MenuTechCheaper(rd8(tech_costs + *tech));
        wr8(menu_work_block, cost);
        return cost;
    } else {
        u16 costs;
        u8 cost;

        *tech = cost_entry();
        costs = rd16(tech_costs + *tech);
        cost = MenuTechCheaper(LO(costs));
        wr16(menu_work_block, W(HI(costs), cost));
        return cost;
    }
}

/*
 * @routine C2:BC22 MenuTechCost
 * WHAT IT DOES: Finds what the tech under the cursor costs the member who is looked at.
 * HOW: A single tech is looked up directly. Of a dual or triple one each member pays for the own part in
 * it: its number stands in a list for each character. In that case the registers are still 16 bits wide, so
 * the cost and the byte of the table after it are read and written together. The accessories that save
 * magic points count. The other two widths differ in what they hand back.
 * WAITS: no.
 * Entry: the kind of tech at $0418, the tech at $0F4C, the member's record in the work copy. Exit: the cost
 * at $9890; A the cost, X the number of the member's own tech (with 8-bit A and 16-bit X that number alone,
 * with 16-bit ones nothing).
 */
struct r_a8_x8 MenuTechCost(void)
{
    u16 tech;
    u8 cost = find_cost(&tech);

    return (struct r_a8_x8){ cost, LO(tech) };
}

void MenuTechCost_a16x16(void)
{
    u16 tech;

    (void)find_cost(&tech);
}

u8 MenuTechCost_x16(void)
{
    u16 tech;

    (void)find_cost(&tech);
    return LO(tech);
}

/*
 * @routine C2:BC59 MenuTechCheaper
 * WHAT IT DOES: Lowers a tech's cost for a member who wears one of the two accessories that save magic
 * points.
 * HOW: One halves the cost, the other quarters it, each half rounded up.
 * WAITS: no.
 * Entry: A is the cost; the accessory in the work copy of the member's record. Exit: A is what is to be
 * paid.
 */
u8 MenuTechCheaper(u8 a)
{
    u8 accessory = rd8(member_copy + 42);

    if (accessory == HALVES_COST) {
        return (u8)((a >> 1) + (a & 1));
    }
    if (accessory == QUARTERS_COST) {
        a = (u8)((a >> 1) + (a & 1));
        return (u8)((a >> 1) + (a & 1));
    }
    return a;
}

/*
 * @routine C2:BC6F MenuTechListChoose
 * WHAT IT DOES: Makes and writes the list of techs for the member and the kind of tech that are chosen.
 * HOW: Does nothing while both are the same as last time. The cursor and the list go back to the top.
 * WAITS: no.
 * Entry: the member at $0419 and $041A, the kind at $0418. Exit: nothing.
 */
void MenuTechListChoose(void)
{
    u8 chosen, before, position;
    u16 a;

    chosen = rd8(tech_member_cursor);
    chosen = (u8)(chosen + rd8(tech_member_scroll));
    chosen = (u8)(chosen << 4);
    chosen |= rd8(tech_kind);
    before = rd8(place_and_member_before);
    wr8(place_and_member_before, chosen);
    if (chosen == before) {
        return;
    }
    wr8(tech_list_scroll, 0);
    wr8(tech_first_cursor, 0);
    a = MenuQueueTransfer(SEND_TEXT).a;
    position = rd8(tech_member_cursor);
    position = (u8)(position + rd8(tech_member_scroll));
    wr8(member_row, position);
    (void)MenuCopyChosenMember_x16(W(HI(a), position));
    MenuTechListMake();
    wr8(menu_work, rd8(tech_list_scroll));
    MenuTechListWrite();
}

/*
 * @routine C2:BCAE MenuTechListMake
 * WHAT IT DOES: Makes the list of the techs that a member knows, of one kind.
 * HOW: Empties the list, finds the groups the member belongs to, then the techs in them.
 * WAITS: no.
 * Entry: the member's record in the work copy, the kind at $0418. Exit: the techs at $0F00, their number at
 * $0F49.
 */
void MenuTechListMake(void)
{
    wr16(screen_work, 0xFFFF);
    move_up(screen_work + 2, screen_work, 0x16);
    MenuTechFindGroups();
    MenuTechFindKnown();
}

/*
 * @routine C2:BCCD MenuTechFindGroups
 * WHAT IT DOES: Finds the groups of techs that a member takes part in.
 * HOW: Each group has a byte with a bit for each character. The groups of single, dual and triple techs lie
 * one after the other; a small table has the first one and how many there are.
 * WAITS: no.
 * Entry: the member's record in the work copy, the kind at $0418. Exit: the groups at $9890, $FF after the
 * last.
 */
void MenuTechFindGroups(void)
{
    u8 kind, group, found = 0;

    wr8(menu_work, rd8(bit_masks_high_first + rd8(member_copy)));
    kind = (u8)(rd8(tech_kind) << 1);
    wr8(menu_work + 1, rd8(tech_kind_groups + 1 + kind));
    group = rd8(tech_kind_groups + kind);
    do {
        u8 members = rd8(tech_group_members + group);

        if (members & rd8(menu_work)) {
            wr8(menu_work_block + found, group);
            found++;
        }
        group++;
    } while (dec8(menu_work + 1) != 0);
    wr8(menu_work_block + found, 0xFF);
}

/*
 * @routine C2:BD00 MenuTechFindKnown
 * WHAT IT DOES: Finds the techs that are known in the groups a member takes part in.
 * HOW: Each group has a byte, from the top bit down, that says which of its techs are known. A table has
 * each group's first tech; the next one's ends it.
 * WAITS: no.
 * Entry: the groups at $9890, $FF after the last. Exit: the techs at $0F00 with $FF after the last, their
 * groups at $0F30, their number at $0F49.
 */
void MenuTechFindKnown(void)
{
    u8 found = 0;

    wr8(menu_work, 0);
    for (;;) {
        u8 group = rd8(menu_work_block + rd8(menu_work));
        u8 tech;

        if (group & 0x80) {
            break;
        }
        wr8(menu_work + 1, rd8(techs_shown + group));
        wr8(menu_work + 2, rd8(tech_group_first + 1 + group));
        wr8(menu_work + 3, rd8(tech_group_first + group));
        do {
            u8 known = rd8(menu_work + 1);

            wr8(menu_work + 1, (u8)(known << 1));
            if (known & 0x80) {
                wr8(screen_work + found, rd8(menu_work + 3));
                wr8(tech_list_groups + found, group);
                found++;
            }
            inc8(menu_work + 3);
            tech = rd8(menu_work + 3);
        } while (tech < rd8(menu_work + 2));
        inc8(menu_work);
    }
    wr8(techs_listed, found);
    wr8(screen_work + found, NO_TECH);
}

/*
 * @routine C2:BD6B MenuTechListWrite
 * WHAT IT DOES: Writes the eight techs of the list that are shown.
 * HOW: One row after the other, two lines apart.
 * WAITS: no.
 * Entry: the first one's place in the list at $00. Exit: nothing.
 */
void MenuTechListWrite(void)
{
    wr16(tile_map_place, 0x3024);
    wr16(menu_work + 2, LIST_ROWS);
    do {
        wr8(tech_chosen, rd8(screen_work + rd8(menu_work)));
        MenuTechWriteRow(rd16(tile_map_place));
        inc16(menu_work);
        wr16(tile_map_place, (u16)(rd16(tile_map_place) + ROW_LINES));
    } while (dec16(menu_work + 2) != 0);
}

/*
 * @routine C2:BD99 MenuTechWriteRow
 * WHAT IT DOES: Writes one row of the tech list: the name, or blanks. The Japanese version writes what it
 * costs behind it.
 * HOW: Blanks come from a text of eleven of them.
 * WAITS: no.
 * Entry: X is the place in the map, also at $61; the tech at $0F4C. Exit: nothing.
 */
void MenuTechWriteRow(u16 x)
{
    u8 tech = rd8(tech_chosen);

    if (tech & 0x80) {
        (void)MenuTextWrite(0x7E0B, x, 0x9B76);
        return;
    }
    x = MenuTechWriteName(tech);
#if JP
    x = (u16)(x + 2);
    wr8(letter_attributes, rd8(menu_work + 4));
    (void)MenuTechCost_x16();
    (void)MenuNumberWrite(0x7E11, x, PTR(menu_work_block));
    clear8(letter_attributes, 0xFC);
#endif
}

/*
 * @routine C2:BDB2 MenuTechWriteName
 * WHAT IT DOES: Writes a tech's name in the colours that say whether it can be used here.
 * HOW: One set of colours for the techs that are marked in the table of techs, one for those that can be
 * used in the menu, unless the member is not one of the active ones, and plain for the rest. The names have
 * a fixed length.
 * WAITS: no.
 * Entry: A is the tech; the place in the map at $61. Exit: X is the place behind the name.
 */
u16 MenuTechWriteName(u8 a)
{
    u8 colours, about;
    u16 name;

    wr8(WRMPYA, a);
    wr8(WRMPYB, NAME_BYTES);
    colours = 0x0C;
    about = rd8(item_or_tech_flags + a);
    if (!(about & TECH_MARKED)) {
        colours = 0x00;
        if ((about & TECH_IN_MENU) && !(rd8(member_is_waiting) & 0x80)) {
            colours = 0x08;
        }
    }
    wr8(letter_attributes, colours);
#if JP
    wr8(menu_work + 4, colours);
#endif
    name = (u16)(VER(0x15C4, 0x13E0) + rd16(RDMPYL));
    return MenuTextWrite(VER(0xCC0B, 0xCC08), rd16(tile_map_place), name).x;
}

/*
 * @routine C2:BDEB MenuTechShowMark
 * WHAT IT DOES: Draws one more small window when the single tech under the cursor is marked in the table of
 * techs.
 * HOW: The mark is bit 6 of the tech's byte.
 * WAITS: no.
 * Entry: the kind at $0418, the tech at $0F4C. Exit: nothing.
 */
void MenuTechShowMark(void)
{
    if (rd8(tech_kind) != SINGLE_TECHS) {
        return;
    }
    if (rd8(item_or_tech_flags + rd8(tech_chosen)) & TECH_MARKED) {
        (void)MenuCommandsRun(WINDOWS_MARKED_TECH);
    }
}

/*
 * @routine C2:BE01 MenuTechExplain
 * WHAT IT DOES: Shows what the tech under the cursor does, when the cursor has come to another one. The
 * Japanese version also names the techs a dual or triple one is made of.
 * HOW: The text is written by a task. The Japanese version goes through a table by the kind of tech.
 * WAITS: no.
 * Entry: the tech at $0F4C, the kind at $0418. Exit: nothing.
 */
void MenuTechExplain(void)
{
    u8 tech;

#if JP
    wr16(menu_work_block, 0xFFFF);
    move_up(menu_work_block + 2, menu_work_block, 0x18);
#endif
    tech = rd8(tech_chosen);
    if (!(rd8(help_text_part) & 0x80) && tech == rd8(help_text_shown)) {
        return;
    }
    MenuTechNameEffect();
#if JP
    wr8(letter_attributes, 0x20);
    wr8(menu_work + 1, 0);
    MenuTechPartLineTable((u8)(rd8(tech_kind) << 1), PTR(menu_work_block));
#endif
}

#if JP
/*
 * @routine_jp C2:BE6B MenuTechPartsNone
 * WHAT IT DOES: Nothing: a single tech is not made of others.
 * HOW: The first entry of the table by the kind of tech.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechPartsNone(void)
{
}

/*
 * @routine_jp C2:BE6C MenuTechPartsOfTwo
 * WHAT IT DOES: Writes the names of the two techs a dual tech is made of, with a sign between them.
 * HOW: The line is put together at $9890, then drawn.
 * WAITS: no.
 * Entry: Y is where the line is put together; the members' own techs at $0F6F. Exit: nothing.
 */
void MenuTechPartsOfTwo(u16 y)
{
    MenuTechPartName(rd16(menu_zero), y);
    wr8(menu_work_block + 8, 0xFF);
    wr8(menu_work_block + 10, 0xFF);
    wr8(menu_work_block + 9, 0x33);
    MenuTechPartName(1, 0x989B);
    wr8(menu_work_block + 19, 0);
    (void)MenuTextWrite(0x7E00, 0x540C, PTR(menu_work_block));
}

/*
 * @routine_jp C2:BE99 MenuTechPartsOfThree
 * WHAT IT DOES: Writes the names of the three techs a triple tech is made of, with signs between them.
 * HOW: The line is put together at $9890, then drawn.
 * WAITS: no.
 * Entry: Y is where the line is put together; the members' own techs at $0F6F. Exit: nothing.
 */
void MenuTechPartsOfThree(u16 y)
{
    MenuTechPartName(rd16(menu_zero), y);
    MenuTechPartWithSign(1, 0x9898);
    MenuTechPartWithSign(2, 0x98A1);
    wr8(menu_work_block + 26, 0);
    (void)MenuTextWrite(0x7E00, 0x5406, PTR(menu_work_block));
}

/*
 * @routine_jp C2:BEC2 MenuTechPartWithSign
 * WHAT IT DOES: Puts the sign between two techs into the line, and the next name after it.
 * HOW: Goes on into the name.
 * WAITS: no.
 * Entry: X says which of the members' techs, Y where it goes. Exit: nothing.
 */
void MenuTechPartWithSign(u16 x, u16 y)
{
    wr8(menu_work + y, 0x33);
    MenuTechPartName(x, (u16)(y + 1));
}

/*
 * @routine_jp C2:BEC8 MenuTechPartName
 * WHAT IT DOES: Puts a tech's name into the line, in the middle of its eight places.
 * HOW: Counts the blanks at the name's end and starts half as many places further on. All eight letters are
 * copied, so a name moved this way writes past its places, and what comes next goes over that.
 * WAITS: no.
 * Entry: X says which of the members' techs, Y where it goes. Exit: nothing.
 */
void MenuTechPartName(u16 x, u16 y)
{
    enum { NAMES = 0x13E0, BLANK = 0xFF };
    u16 name, last;

    wr8(WRMPYA, rd8(tech_partner_techs + x));
    wr8(WRMPYB, NAME_BYTES);
    wr16(menu_work + 6, 0);
    name = (u16)(rd16(RDMPYL) + NAMES);
    wr16(menu_work + 2, name);
    last = name;
    while (rd8(tech_name_last_letter + last) == BLANK) {
        last--;
        inc8(menu_work + 6);
    }
    wr8(menu_work + 6, rd8(menu_work + 6) >> 1);
    y = (u16)(y + rd16(menu_work + 6));
    move_up(AT(0x7E, y), AT(0xCC, rd16(menu_work + 2)), NAME_BYTES);
    inc8(menu_work);
}
#endif

/*
 * @routine C2:BE16 MenuTechNameKind
 * WHAT IT DOES: Shows in the bottom line which kind of tech the list is for: single, dual or triple.
 * HOW: The three texts follow those that explain the techs.
 * WAITS: no.
 * Entry: the kind at $0418. Exit: nothing.
 */
void MenuTechNameKind(void)
{
    wr8(line_table_marks, 0x6D);
    wr16(help_line, 0x5356);
    wr8(help_speed, 0x0A);
    MenuTechStartText((u8)(rd8(tech_kind) + 0x76));
}

/*
 * @routine C2:BE33 MenuTechNameEffect
 * WHAT IT DOES: Shows what the tech under the cursor does.
 * HOW: The text has the tech's own number.
 * WAITS: no.
 * Entry: the tech at $0F4C. Exit: nothing.
 */
void MenuTechNameEffect(void)
{
    wr16(help_line, VER(0x5344, 0x5346));
    wr8(help_speed, 0x01);
    MenuTechStartText(rd8(tech_chosen));
}

/*
 * @routine C2:BE44 MenuTechStartText
 * WHAT IT DOES: Starts the task that writes one of the texts about techs, unless it stands there already.
 * HOW: The texts' table, the place in video memory and the size of the text are set for the task.
 * WAITS: no.
 * Entry: A is the text's number. Exit: nothing.
 */
void MenuTechStartText(u8 a)
{
    if (!(rd8(help_text_part) & 0x80) && a == rd8(help_text_shown)) {
        return;
    }
    wr8(help_text_shown, a);
    wr8(text_number, a);
    wr8(help_text_part, 0);
    wr16(help_line_target, 0x6AA0);
    wr16(tech_text_unread, 0x0F75);
    wr16(text_list_pointer, VER(0x3A09, 0x3800));
    wr8(text_list_bank, 0xCC);
    wr16(help_line_bytes, VER(0x0080, 0x0100));
    (void)MenuHelpStart();
}
