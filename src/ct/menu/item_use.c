/* Using an item in the menu, and the facts about a thing to wear: on whom it works, how much, and
   what is left. */
#include "ct.h"

enum {
    WORK_RAM = 0x7E, MENU_DATA = 0xFF,
    CONFIRM = 0x80, CANCEL = 0x40, PAD_UP = 0x08,
    /* what an item does, as it is laid out for the healing */
    HEALS_HIT_POINTS = 0x80, FOR_ALL = 0x08, FILL_UP = 0x40,
    MEMBER_ROWS = VER(12, 23),              /* cursor places of the three characters begin here */
    ONE_PICTURE = 1, TWO_PICTURES = 2,      /* how many figures may send a new picture in a frame */
    HAND_TASK_BIT = 0x40,
    SEND_WINDOWS = VER(0xFBEA, 0xFCC9), SEND_LAYER_1 = VER(0xFBE3, 0xFCC2),
    SEND_LAYER_2 = VER(0xFBFF, 0xFCDE), SEND_LAYER_3_LINE = VER(0xFC37, 0xFD16),
    FIGURES = 7, FIGURE_BYTES = 0x40        /* the places the figures have in work RAM */
};

/*
 * @routine C2:AE91 MenuItemFacts
 * WHAT IT DOES: Shows the facts about a thing to wear: its class and strength, and who can wear it.
 * HOW: Names and numbers are laid out for the window's texts, then the window is drawn and switched on.
 * WAITS: no.
 * Entry: the item at $04C9. Exit: the last sending's answer; nobody looks at it.
 */
struct r_a16_x8_y8 MenuItemFacts(void)
{
    enum { WINDOWS_FACTS = VER(0xC0D5, 0xBEF9) };

    MenuItemWindowPlace();
    MenuItemWearers();
    MenuItemStrength();
    (void)MenuCommandsRun(WINDOWS_FACTS);
    set8(line_table_marks, 0x04);
    (void)MenuQueueTransfer(SEND_WINDOWS);
    return MenuQueueTransfer(SEND_LAYER_3_LINE);
}

/*
 * @routine C2:AEB6 MenuItemWearers
 * WHAT IT DOES: Lists the names of those who can wear the item.
 * HOW: Of the item's bits for the characters only those of the ones who have joined count. The names are
 * copied one behind the other to $9890.
 * WAITS: no.
 * Entry: the item at $04C9. Exit: nothing.
 */
void MenuItemWearers(void)
{
    enum { NAME_BYTES = 6 };
    u16 to = PTR(menu_work_block);
    u8 item, who;

    wr16(menu_work_block, 0);
    move_up(menu_work_block + 2, menu_work_block, 0x0028);
    item = rd8(item_chosen);
    who = rd8(item_wearers + item);
    wr8(menu_work, who & rd8(members_joined));
    wr8(WRMPYA, NAME_BYTES);
    wr8(menu_work + 1, 0xFF);
    for (;;) {
        inc8(menu_work + 1);
        who = rd8(menu_work);
        wr8(menu_work, (u8)(who << 1));
        if (who & 0x80) {
            u16 name;

            wr8(WRMPYB, rd8(menu_work + 1));
            name = (u16)(PTR(member_names) + rd16(RDMPYL));
            move_up(AT(WORK_RAM, to), AT(WORK_RAM, name), NAME_BYTES);
            to += NAME_BYTES;
        } else if (rd8(menu_work) == 0) {
            return;
        }
    }
}

/*
 * @routine C2:AF0B MenuItemStrength
 * WHAT IT DOES: Lays out a thing's strength and the word for what the strength is.
 * HOW: The word comes from a table by the item's class; 0 and $FF behind it end the text.
 * WAITS: no.
 * Entry: the item at $04C9. Exit: nothing.
 */
void MenuItemStrength(void)
{
    enum { WORD_BYTES = VER(11, 8) };
    u8 item = rd8(item_chosen);
    u16 class, word;

    wr8(text_values, rd8(item_strengths + item));
    (void)MenuItemClass(LO(rd16(item_chosen)));
    class = rd16(item_class);
    word = rd16(strength_words + (u16)(class << 1));
    move_up(sorted_counts, AT(MENU_DATA, word), WORD_BYTES);
    wr16(sorted_counts + VER(11, 8), 0x00FF);
}

/*
 * @routine C2:AF42 MenuItemOpenMembers
 * WHAT IT DOES: Opens the window with the characters an item can be used on.
 * HOW: The windows and the figures are drawn; the figures appear a frame after the window. The American
 * version hides them for that frame by a mark in each figure's place.
 * WAITS: two frames.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemOpenMembers(void)
{
    enum { WINDOWS_MEMBERS = VER(0xC0E4, 0xBF23) };

    (void)MenuCommandsRun(WINDOWS_MEMBERS);
    wr8(casting_figure, 0xFF);
    (void)MenuCharactersHide();
    MenuItemWindowPlace();
    (void)MenuQueueTransfer(SEND_LAYER_3_LINE);
    MenuItemDrawMembers(MenuTaskPause_x16());
    wr8(figure_tiles_limit, ONE_PICTURE);
#if !JP
    MenuItemFiguresHide();
#endif
    MenuFiguresTaskStart();
    (void)MenuTaskPause_x16();
    wr8(figure_tiles_limit, TWO_PICTURES);
#if !JP
    MenuItemFiguresShow();
#endif
    wr8(target_row, 0);
    wr8(target_can_use, 0);
    set8(line_table_marks, 0x04);
}

#if !JP
/*
 * @routine C2:AF85 MenuItemFiguresHide
 * WHAT IT DOES: Marks all figures as not to be drawn, while their pictures are made ready. Only the American
 * version has it.
 * HOW: Sets bit 0 of the same byte in each of the seven places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemFiguresHide(void)
{
    u16 figure;

    for (figure = 0; figure < FIGURES * FIGURE_BYTES; figure += FIGURE_BYTES) {
        set8(figure_hidden + figure, 0x01);
    }
}

/*
 * @routine C2:AF9D MenuItemFiguresShow
 * WHAT IT DOES: Takes the mark off again. Only the American version has it.
 * HOW: Clears bit 0 in each of the seven places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemFiguresShow(void)
{
    u16 figure;

    for (figure = 0; figure < FIGURES * FIGURE_BYTES; figure += FIGURE_BYTES) {
        clear8(figure_hidden + figure, 0x01);
    }
}
#endif

/* Fill the thirteen words behind the first with the same. */
static void shift_columns(u32 first, u16 shift)
{
    wr16(first, shift);
    move_up(first + 2, first, 0x1A);
}

/*
 * @routine C2:AFB5 MenuItemWindowPlace
 * WHAT IT DOES: Shifts the columns so that the small window stands where it does not hide the item.
 * HOW: 32 columns have a word for each of two layers. In the American version it is always the right half of
 * the screen; in the Japanese the half where the item under the cursor is not, and the cursor's column goes
 * along.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemWindowPlace(void)
{
#if JP
    u8 column = rd8(bag_cursor) & 1 ? 0x08 : 0x78;

    wr8(target_column_1, column);
    wr8(target_column_2, column);
    wr8(target_column_3, column);
#endif
    wr16(text_lines_map, 0);
    move_up(text_lines_map + 2, text_lines_map, 0x007E);
#if JP
    if (rd16(bag_cursor) & 1) {
        shift_columns(text_lines_map + VER(30, 66), 0x60AF);
        return;
    }
    shift_columns(item_window_shift_left, 0x6090);
#else
    shift_columns(text_lines_map + VER(30, 66), 0x6090);
#endif
    shift_columns(text_lines_map + 94, 0x60AF);
}

/*
 * @routine C2:AFED MenuItemDrawMembers
 * WHAT IT DOES: Draws the characters of the active party in the small window, each with his figure.
 * HOW: One after the other until a row is empty. The figure's place on the screen comes from a table, and who
 * has few hit points left stands in another pose. In the Japanese version the figures stand further right if
 * the window does.
 * WAITS: no.
 * Entry: only the high byte of A counts, and it only goes on to the copying of the record. Exit: nothing.
 */
void MenuItemDrawMembers(u16 a)
{
    enum { WINDOW_MEMBER = VER(0xBE0E, 0xBC32), WINDOW_BYTES = 0x0140, WEAK_POSE = 0x12 };
    u8 row;

#if JP
    u16 right = rd16(menu_zero);

    if (!(rd16(bag_cursor) & 1)) {
        right = 0x7000;
    }
    wr16(menu_work_22, right);
#endif
    wr16(tile_map_place, 0x3580);
    wr16(text_tile, 0);
    wr16(member_row, 0);
    do {
        u16 figure, place;
        u8 pose;

        a = MenuCopyChosenMember_a16x16(a);
        a |= rd16(menu_zero);
        if (a != 0) {
            break;
        }
        MenuNameAndColour();
        (void)MenuCommandsRun(WINDOW_MEMBER);
        figure = MenuFigureSlot_a16(LO(rd16(member_copy)));
        place = (u16)(rd16(member_row) << 1);
        place = rd16(item_figure_places + place);
#if JP
        place = (u16)(place + rd16(menu_work_22));
#endif
        wr16(figure_place + figure, place);
        a = (u16)(rd16(tile_map_place) + WINDOW_BYTES);
        wr16(tile_map_place, a);
        wr8(figure_hidden + figure, 0);
        pose = rd8(hit_points_palette);
        if (pose != 0) {
            pose = WEAK_POSE;
        }
        wr8(figure_pose + figure, pose);
        inc8(member_row);
        row = rd8(member_row);
        a = W(HI(a), row);
    } while (row < rd8(party_count));
    (void)MenuQueueTransfer(SEND_WINDOWS);
}

/*
 * @routine C2:B0AB MenuItemUse
 * WHAT IT DOES: Uses the item under the cursor.
 * HOW: Two tables say on whom it works, what it heals and how much; an amount of 15 stands for everything.
 * The highest bit set in the first byte of its entry picks what is done: healing for the first and the fourth
 * bit, the fourth with chance; the fifth is the item for the whole party, no bit the ones that raise an
 * ability for good.
 * WAITS: while the player chooses, and for what is shown.
 * Entry: the item at $04C9; y goes through. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemUse(u8 y)
{
    enum { EVERYTHING = 0x0F };
    struct r_a16_x8_y8 done;
    u16 number, entry, kind;
    u8 bits;

    (void)MenuItemClass(rd8(item_chosen));
    number = rd16(item_in_class);
    bits = (u8)(rd8(item_reach + number) + 1);
    wr8(effect_kind, (u8)((bits & 0x03) << 2));
    entry = MenuItemEffectData().x;
    bits = rd8(item_entry_1 + entry);
    bits |= rd8(effect_kind);
    wr8(effect_kind, bits);
    bits = rd8(item_entry_2 + entry) & 0x0F;
    wr8(effect_amount, bits);
    if (bits == EVERYTHING) {
        wr8(effect_amount, FILL_UP);
    }
    bits = rd8(battle_data_bank + entry);
    kind = MenuHighestBit(bits);
    done = MenuItemUseTable(kind, W(HI(entry), bits), LO(kind), y);
    MenuItemNoUse();
    return done;
}

/*
 * @routine C2:B0ED MenuItemNoUse
 * WHAT IT DOES: Nothing: for the kinds of items the menu does nothing with. It is also the end of using any
 * item.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemNoUse(void)
{
}

/*
 * @routine C2:B0FA MenuHighestBit
 * WHAT IT DOES: Finds the highest bit that is set among the first five.
 * HOW: Shifts the byte left until one comes out.
 * WAITS: no.
 * Entry: the byte. Exit: twice the bit's number counted from the top, 10 if none is set.
 */
u16 MenuHighestBit(u8 bits)
{
    enum { NONE = 10 };
    u16 found = rd16(menu_zero);

    do {
        if (bits & 0x80) {
            return found;
        }
        bits <<= 1;
        found += 2;
    } while (found < NONE);
    return found;
}

/*
 * @routine C2:B107 MenuItemUseByChance
 * WHAT IT DOES: Uses the item whose effect is a matter of chance.
 * HOW: The effect is drawn, then it is used like any other that heals.
 * WAITS: as the healing does.
 * Entry: nothing. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemUseByChance(void)
{
    MenuDrawEffect();
    return MenuItemUseToHeal();
}

/*
 * @routine C2:B10D MenuDrawEffect
 * WHAT IT DOES: Draws one of four effects by chance.
 * HOW: A number from the table of random numbers, picked by the frame count, times 100 gives 0 to 99. Below 5
 * it is the first, below 20 the second, below 50 the third, else the fourth.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuDrawEffect(void)
{
    enum { HUNDRED = 100, LIMITS = 3 };
    u8 frame, chance, effect;

    wr8(WRMPYA, HUNDRED);
    frame = rd8(menu_frame_count);
    wr8(WRMPYB, rd8(random_numbers + frame));
    chance = rd8(RDMPYH);
    for (effect = 0; effect < LIMITS; effect++) {
        if (chance < rd8(chance_limits + effect)) {
            break;
        }
    }
    MenuDrawnEffectTable((u8)(effect << 1));
}

/* What the healing is to do. */
static void set_effect(u8 kind, u8 amount)
{
    wr8(effect_kind, kind);
    wr8(effect_amount, amount);
}

/*
 * @routine C2:B149 MenuEffectFillBoth
 * WHAT IT DOES: The first effect: fills hit points and magic points.
 * HOW: Notes it for the healing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectFillBoth(void)
{
    set_effect(0xC2, FILL_UP);
}

/*
 * @routine C2:B154 MenuEffectFillHitPoints
 * WHAT IT DOES: The second effect: fills the hit points.
 * HOW: Notes it for the healing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectFillHitPoints(void)
{
    set_effect(0x82, FILL_UP);
}

/*
 * @routine C2:B15F MenuEffectSomeMagicPoints
 * WHAT IT DOES: The third effect: gives thirty magic points back.
 * HOW: Three times the strength of ten, always the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectSomeMagicPoints(void)
{
    set_effect(0x41, 3);
    wr8(effect_strength, 0x8A);
}

/*
 * @routine C2:B16F MenuEffectSomeHitPoints
 * WHAT IT DOES: The fourth effect: gives fifty hit points back.
 * HOW: Once the strength of fifty, always the same.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuEffectSomeHitPoints(void)
{
    set_effect(0x80, 1);
    wr8(effect_strength, 0xB2);
}

/*
 * @routine C2:B17F MenuItemUseToHeal
 * WHAT IT DOES: Uses an item that heals.
 * HOW: The strength is fifty for hit points and ten for magic points, always the same; the item's amount says
 * how many times.
 * WAITS: while the player chooses, and for what is shown.
 * Entry: nothing. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemUseToHeal(void)
{
    enum { FIFTY = 0xB2, TEN = 0x8A };

    wr8(effect_strength, rd8(effect_kind) & HEALS_HIT_POINTS ? FIFTY : TEN);
#if JP
    return MenuItemHealMembersJp();
#else
    return MenuItemHealMembers();
#endif
}

/* The cursor goes to the first character, and the window with the characters opens. */
static void open_members(void)
{
    wr8(menu_cursor, MEMBER_ROWS);
    wr8(second_hand_row, MEMBER_ROWS);
    wr8(target_first_row, MEMBER_ROWS);
    wr8(scroll_bar_off, MEMBER_ROWS);
    MenuItemOpenMembers();
}

/* Choose a character and heal him, again and again, until the player cancels or there is nothing
   left to use. */
static struct r_a16_x8_y8 heal_members(void)
{
    open_members();
    if (rd8(effect_kind) & FOR_ALL) {
        MenuStartAllHands();
    }
    for (;;) {
        u16 a = MenuTaskPause_x16();
        u8 buttons;

        a = MenuReadButtons(a, 0).a;
        (void)MenuTargetMove(a);
        buttons = rd8(menu_buttons);
        if (buttons & CANCEL) {
            return MenuItemCloseMembers(true);
        }
        if (!(buttons & CONFIRM)) {
            continue;
        }
        if (rd8(target_can_use) == 0) {
            MenuSoundOne();
            continue;
        }
        (void)MenuHealAndShow();
        (void)MenuItemUsed();
    }
}

#if JP
/*
 * @routine_jp C2:B18E MenuItemHealMembersJp
 * WHAT IT DOES: Lets the player choose whom to heal, and heals, until he cancels.
 * HOW: The same as in the American version; only the cursor's places have other numbers.
 * WAITS: a frame each time round, and for the numbers shown.
 * Entry: what the item does at $0DBD to $0DC0. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemHealMembersJp(void)
{
    return heal_members();
}
#else
/*
 * @routine C2:B18B MenuItemHealMembers
 * WHAT IT DOES: Lets the player choose whom to heal, and heals, until he cancels.
 * HOW: With an item for the whole party every character gets a hand. Confirming where nothing can be healed
 * makes the sound of refusal; else the healing is shown, one item is taken out of the bag, and the choice
 * goes on.
 * WAITS: a frame each time round, and for the numbers shown.
 * Entry: what the item does at $0DBD to $0DC0. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemHealMembers(void)
{
    return heal_members();
}
#endif

/*
 * @routine C2:B1C7 MenuItemCloseMembers
 * WHAT IT DOES: Closes the window with the characters.
 * HOW: The cursor goes back to the bag, the figures and the second hands go away, and the window's part of
 * the tile map is cleared.
 * WAITS: no.
 * Entry: whether the player cancelled, which makes the sound. Exit: the last sending's answer; nobody looks
 * at it.
 */
struct r_a16_x8_y8 MenuItemCloseMembers(bool cancelled)
{
    if (cancelled) {
        (void)MenuCursorSound(0);
    }
    wr8(menu_cursor, rd8(bag_cursor));
    clear8(line_table_marks, 0x04);
    wr8(scroll_bar_off, 0);
    (void)MenuCharactersHide();
    (void)MenuTasksStop(HAND_TASK_BIT, 0);
    wr16(text_lines_map + 640, 0);
    move_up(text_lines_map + 640 + 2, text_lines_map + 640, 0x03FE);
    return MenuQueueTransfer(SEND_LAYER_2);
}

/*
 * @routine C2:B1F8 MenuItemUseShelter
 * WHAT IT DOES: Uses the item that heals the whole party, hit points and magic points.
 * HOW: The kind is noted, and it goes on as for any other that heals. The amount is what the item's entry
 * says.
 * WAITS: while the player chooses, and for what is shown.
 * Entry: nothing. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemUseShelter(void)
{
    wr8(effect_kind, 0xCA);
#if JP
    return MenuItemHealMembersJp();
#else
    return MenuItemHealMembers();
#endif
}

/*
 * @routine C2:B200 MenuItemRaiseAbility
 * WHAT IT DOES: Uses one of the three items that raise an ability of a character for good.
 * HOW: The item says which: $CD the power, $CE the magic, the other the speed. Then the player chooses as for
 * healing.
 * WAITS: a frame each time round, and for the numbers shown.
 * Entry: the item at $04C9. Exit: the registers as they are left; nobody looks at them.
 */
struct r_a16_x8_y8 MenuItemRaiseAbility(void)
{
    enum { POWER_ITEM = 0xCD, MAGIC_ITEM = 0xCE, POWER = 1, SPEED = 2, MAGIC = 6 };
    u8 item = rd8(item_chosen);

    wr8(effect_kind, item == POWER_ITEM ? POWER : item == MAGIC_ITEM ? MAGIC : SPEED);
    open_members();
    for (;;) {
        u16 a = MenuTaskPause_x16();
        u8 buttons;

        (void)MenuReadButtons(a, 0);
        (void)MenuItemMoveMember();
        buttons = rd8(menu_buttons);
        if (buttons & CANCEL) {
            return MenuItemCloseMembers(true);
        }
        if (!(buttons & CONFIRM)) {
            continue;
        }
        if (rd8(target_can_use) == 0) {
            MenuSoundOne();
            continue;
        }
        MenuItemAbilityRise();
        (void)MenuItemUsed();
    }
}

/*
 * @routine C2:B24A MenuItemMoveMember
 * WHAT IT DOES: Keeps the cursor among the characters while one is chosen whose ability is to be raised.
 * HOW: Beyond the last it goes to the first and the other way round. Then it is found out whether the item
 * would do anything for the one it is at.
 * WAITS: no.
 * Entry: nothing. Exit: 2, which nobody looks at.
 */
u8 MenuItemMoveMember(void)
{
    u8 row = rd8(menu_cursor);

    row = (u8)(row - rd8(target_first_row));
    if (row >= rd8(party_count)) {
        if (rd8(pressed_directions) & PAD_UP) {
            row = (u8)(rd8(party_count) - 1);
            row = (u8)(row + rd8(target_first_row));
        } else {
            row = rd8(target_first_row);
        }
        wr8(menu_cursor, row);
    }
    MenuItemAbilityCanRise();
    wr8(figure_tiles_limit, TWO_PICTURES);
    return TWO_PICTURES;
}

/*
 * @routine C2:B275 MenuItemAbilityCanRise
 * WHAT IT DOES: Finds out whether the ability of the character under the cursor can still rise.
 * HOW: It is compared with the most it can be. $0DBC becomes 2 if it can, else 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemAbilityCanRise(void)
{
    u8 row, before, kind, value;

    wr8(target_can_use, 0);
    row = rd8(menu_cursor);
    row = (u8)(row - rd8(target_first_row));
    wr8(member_row, row);
    before = rd8(target_row);
    wr8(target_row, row);
    if (row != before) {
        (void)MenuCursorSound(0);
    }
    (void)MenuCopyChosenMember(row);
    kind = rd8(effect_kind);
    if (kind == 0) {
        return;
    }
    value = rd8(ability_numbers_base + kind);
    value = rd8(member_copy + 11 + value);
    if (value < rd8(ability_limits_base + kind)) {
        wr8(target_can_use, 2);
    }
}

/*
 * @routine C2:B2A7 MenuItemAbilityRise
 * WHAT IT DOES: Raises an ability of the chosen character by one, and shows a 1 over his figure.
 * HOW: The number is shown the way healed hit points are. The ability itself goes up in his record as a word,
 * and so does the count of what he has gained that way, up to 99, in a part of the record of its own. Then
 * his values are worked out again.
 * WAITS: until the number has gone.
 * Entry: nothing. Exit: nothing.
 */
void MenuItemAbilityRise(void)
{
    enum { COLOURS = VER(0xCBAC, 0xCA46), MOST_GAINED = 99 };
    u16 row, ability, gained;
    u8 kind, count;

    move_up(AT(WORK_RAM, 0x9588), AT(MENU_DATA, COLOURS), 8);
    wr16(shown_hit_points, 0xFFFF);
    move_up(shown_hit_points + 2, shown_hit_points, 10);
    row = (u16)((rd16(target_row) & 0x0003) << 1);
    wr16(shown_hit_points + row, 1);
    (void)MenuShowNumbers();
    count = rd8(target_row);
    wr8(member_row, count);
    (void)MenuCopyChosenMember(count);
    kind = rd8(effect_kind);
    gained = rd8(ability_gain_places + kind);
    wr16(menu_work, (u16)(gained + rd16(member_record_place)));
    ability = rd16(ability_numbers_base + kind) & 0x00FF;
    ability = (u16)(ability + rd16(member_record_place));
    inc16(menu_work + 11 + ability);
    gained = rd16(menu_work);
    count = rd8(record_gains + gained);
    if (count < MOST_GAINED) {
        count++;
        wr8(record_gains + gained, count);
    }
    (void)MenuCopyChosenMember_x16(count);
    MenuUpdateMemberValues();
}

/*
 * @routine C2:B31C MenuItemUsed
 * WHAT IT DOES: Takes the item that was used out of the bag and draws bag and characters again.
 * HOW: For the item whose effect is a matter of chance the next effect is drawn at once. When the last one is
 * gone $0DBD becomes 0, so that nothing more can be done.
 * WAITS: no.
 * Entry: the place in the bag at $0F00. Exit: whether the item's number is $C9 or more; nobody looks at it.
 */
bool MenuItemUsed(void)
{
    enum { BY_CHANCE = 0xC9 };
    u16 place, a;
    u8 used, item;

    wr8(pieces_chosen, 1);
    place = rd16(screen_work);
    used = rd8(bag_items + place);
    wr8(item_chosen, used);
    if (used == BY_CHANCE) {
        MenuDrawEffect();
    }
    MenuBagTake();
    a = MenuItemListRedrawRow();
    place = rd16(screen_work);
    if (rd8(bag_counts + place) == 0) {
        wr8(effect_kind, 0);
    }
    item = rd8(bag_items + place);
    MenuItemDrawMembers(MenuHelpShow(W(HI(a), item)));
    wr8(figure_tiles_limit, ONE_PICTURE);
    return used >= BY_CHANCE;
}
