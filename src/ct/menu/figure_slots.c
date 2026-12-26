/*
 * The little figures that stand and walk in the menus: party members and shop people. Nine slots of 64 bytes
 * at $7E:1800, each with the figure shown, its movement, and where its graphics lie. A slot's address is the
 * direct page of the routines that work on it.
 */
#include "ct.h"

enum {
    SLOTS = 0x1800,
    SLOT_BYTES = 0x40,
    NO_FIGURE = 0xFF,
    FIGURE_BANK = 0xE4,         /* the bank with every figure's data */
    WORK_BANK = 0x7E,
    COLOUR_BYTES = 0x18,        /* twelve colours a figure */
    TILE_BYTES = 0x20
};

/* A slot's bytes. */
enum {
    FIGURE = 0x00,              /* the figure's number, $FF for none */
    SET = 0x01,                 /* which list of figures: 0 the characters */
    WIDTH = 0x02,               /* four sprites for each one of these */
    FRAME_SHOWN = 0x03,         /* the picture whose tiles are in video memory */
    TILES = 0x04,               /* 24 bits: the figure's tiles */
    LAYOUTS = 0x07,             /* 24 bits: how a picture is put together of them */
    MOVEMENTS = 0x0A,           /* the pictures of its movements */
    DURATIONS = 0x0C,           /* the frames each lasts */
    DOWN = 0x0E,
    ACROSS = 0x0F,              /* 16 bits */
    MOVEMENT = 0x11,            /* what it does; bit 7: only once, then on from a set step */
    MOVEMENT_SHOWN = 0x12,
    FRAMES_LEFT = 0x13,
    TURN_BYTES = 0x14,          /* the bytes of the movements for one direction */
    STEP = 0x16,
    DIRECTION = 0x17,
    HIDDEN = 0x18,              /* bit 7: stands still too */
    TILE_WORD = 0x19,           /* its first tile in video memory, with palette and priority */
    STEPS = 0x1B,               /* 24 bits: the pictures of the present movement */
    STEP_TIMES = 0x1E,          /* 24 bits: their durations */
    STEP_AFTER = 0x21,
    SPRITE_BYTES = 0x22         /* a length, for a moment; the pairs of sprite places begin here */
};

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/* A byte of a slot. */
static u32 slot(u16 page, u16 byte)
{
    return AT(0x00, page + byte);
}

/*
 * @routine C2:F3CA MenuFiguresStart
 * WHAT IT DOES: Sets up the figures of the seven characters, and empties the two slots after them.
 * HOW: Each of the first seven slots gets the character of its number, standing, turned the way of direction
 * 1, and tiles of its own in video memory from a table.
 * WAITS: no.
 * Entry: nothing. Exit: the slots are ready and the characters' first pictures are on their way.
 */
void MenuFiguresStart(void)
{
    enum { CHARACTERS_END = SLOTS + 7 * SLOT_BYTES };
    u16 page = SLOTS;

    wr8(menu_work_22, 0);
    do {
        u8 character = rd8(menu_work_22);
        u8 entry = (u8)(character * 2);

        wr8(slot(page, FIGURE), character);
        wr8(slot(page, TILE_WORD), rd8(figure_tile_words + entry));
        wr8(slot(page, TILE_WORD + 1), rd8(figure_tile_words + 1 + entry));
        wr8(slot(page, MOVEMENT), 0);
        wr8(slot(page, DIRECTION), 1);
        MenuFigureLoad(page);
        MenuFigureMovement(page);
        inc8(menu_work_22);
        page += SLOT_BYTES;
    } while (page < CHARACTERS_END);

    wr16(slot(page, TILE_WORD), rd16(figure_tile_words + 14));
    wr8(slot(page, FIGURE), NO_FIGURE);
    wr8(slot(page, MOVEMENT), 0);
    wr8(slot(page, DIRECTION), 1);
    page += SLOT_BYTES;
    wr8(slot(page, FIGURE), NO_FIGURE);
    wr8(slot(page, MOVEMENT), 0);
    wr8(slot(page, DIRECTION), 1);
}

/* An address in a table of 24-bit ones, whose place the head of the bank gives, copied to a slot. */
static void take_address(u32 to, u16 number, u32 table)
{
    u16 entry = (u16)(number * 3 + rd16(table));

    wr16(to + 1, rd16(pose_data + 1 + entry));
    wr16(to, rd16(pose_data + entry));
}

/*
 * @routine C2:F422 MenuFigureLoad
 * WHAT IT DOES: Finds everything about a slot's figure: tiles, layouts, movements, colours.
 * HOW: The figure's record is in one of three lists, five bytes each in the first two, ten in the third. It
 * has the numbers of tiles, layouts, colours and movements, which tables in the same bank turn into
 * addresses, and in the fifth byte the width and, in bit 4, another set of colours. The colours go to the
 * palette of the slot's tiles. Tiles of figures outside the first list are packed: they are unpacked to work
 * RAM, 2 KB for each slot, and used from there. A record that begins with $FF, or without movements, leaves
 * the rest as it was.
 * WAITS: no.
 * Entry: the slot's address; figure and list are set. Exit: the picture is marked as not yet shown and the
 * palettes as changed.
 */
void MenuFigureLoad(u16 page)
{
    enum { FIRST_LONG_SET = 2, SHORT_RECORD = 5, LONG_RECORD = 10, OTHER_COLOURS = 0x10, UNPACKED = 0xB000 };
    u8 set;
    u16 record;
    u16 number;
    u16 length;
    u16 offset;
    u16 colours;
    bool carry;

    wr8(slot(page, HIDDEN), 0);
    wr8(slot(page, MOVEMENT_SHOWN), 0xFF);
    wr8(slot(page, FRAME_SHOWN), 0xFF);
    wr8(slot(page, STEPS + 2), FIGURE_BANK);
    wr8(slot(page, STEP_TIMES + 2), FIGURE_BANK);
    inc8(palettes_changed);
    wr8(WRMPYA, rd8(slot(page, FIGURE)));
    set = (u8)(rd8(slot(page, SET)) * 2);
    wr8(WRMPYB, set < FIRST_LONG_SET * 2 ? SHORT_RECORD : LONG_RECORD);
    record = rd16(figure_record_lists + set);
    record = (u16)(record + rd16(RDMPYL));
    copy(menu_work_block, AT(FIGURE_BANK, record), SHORT_RECORD - 1);
    wr8(slot(page, WIDTH), rd8(figure_widths + (rd8(menu_work_block + 4) & 0x03)));
    clear8(menu_work_block + 4, (u8)~OTHER_COLOURS);
    wr8(menu_work_block + 5, 0);
    number = rd8(menu_work_block);
    if (number == NO_FIGURE) {
        return;
    }
    take_address(slot(page, TILES), number, figure_tiles_list);
    take_address(slot(page, LAYOUTS), rd16(menu_work_block + 1) & 0x00FF, figure_layouts_list);

    offset = (u16)((rd16(menu_work_block + 3) & 0x00FF) * 2);
    wr16(menu_work, offset);
    offset = (u16)(offset + rd16(figure_movements_list));
    wr16(slot(page, MOVEMENTS), rd16(pose_data + offset));
    length = rd16(pose_data + 2 + offset);
    length = (u16)(length - rd16(slot(page, MOVEMENTS)));
    if (length == 0) {
        return;
    }
    carry = length >> 1 & 1;
    wr16(slot(page, TURN_BYTES), length >> 2);
    offset = rd16(menu_work);
    offset = add16(offset, rd16(figure_durations_list), &carry);
    wr16(slot(page, DURATIONS), rd16(pose_data + offset));

    offset = (u16)((rd16(menu_work_block + 2) & 0x00FF) * 2);
    offset = (u16)(offset + rd16(figure_colours_list));
    colours = rd16(pose_data + offset);
    if (rd16(menu_work_block + 4) != 0) {
        colours = (u16)(colours + 0x0200);
    }
    offset = (u16)(((rd16(slot(page, TILE_WORD)) & 0x0E00) >> 4) + 0x9582);
    copy(AT(WORK_BANK, offset), AT(FIGURE_BANK, colours), COLOUR_BYTES - 1);

    if (rd8(slot(page, SET)) != 0) {
        u16 room;

        wr8(unpack_source_bank, rd8(slot(page, TILES + 2)));
        wr8(unpack_target_bank, WORK_BANK);
        wr8(slot(page, TILES + 2), WORK_BANK);
        wr16(unpack_source, rd16(slot(page, TILES)));
        room = (u16)(((page & 0x03C0) >> 3 << 8) + UNPACKED);
        wr16(unpack_target, room);
        wr16(slot(page, TILES), room);
        SystemUnpackDataEntry();
    }
}

/*
 * @routine C2:F566 MenuCharactersHide
 * WHAT IT DOES: Makes the seven characters stand and hides them.
 * HOW: From the last slot down; each gets its own character again.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte is that of the address below the slots, $17.
 */
u16 MenuCharactersHide(void)
{
    enum { ONLY_HIDDEN = 0x40 };
    u16 page = SLOTS + 6 * SLOT_BYTES;
    int character;

    for (character = 6; character >= 0; character--) {
        wr8(slot(page, FIGURE), (u8)character);
        wr8(slot(page, MOVEMENT), 0);
        wr8(slot(page, HIDDEN), ONLY_HIDDEN);
        page -= SLOT_BYTES;
    }
    return page;
}

/*
 * @routine C2:F588 MenuFiguresClear
 * WHAT IT DOES: Empties the first eight slots.
 * HOW: From the last one down.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte is 0.
 */
u16 MenuFiguresClear(void)
{
    u16 page = SLOTS + 7 * SLOT_BYTES;

    do {
        wr8(slot(page, FIGURE), NO_FIGURE);
        wr8(slot(page, MOVEMENT), 0);
        wr8(slot(page, HIDDEN), 0);
        page -= SLOT_BYTES;
    } while (page >= SLOTS);
    return 0;
}

/*
 * @routine C2:F5A7 MenuFigureColours
 * WHAT IT DOES: Loads the seven characters' colours, and into the end of each palette those of the weapon in
 * hand.
 * HOW: Twelve colours a character from the figures' data, three for the weapon by its kind.
 * WAITS: no.
 * Entry: the characters' records. Exit: nothing.
 */
void MenuFigureColours(void)
{
    enum { PALETTES = 0x95A2, PALETTES_END = 0x9680, WEAPON_COLOURS = 0x95BA };
    enum { CHARACTERS = 7, WEAPON_BANK = 0xD1 };
    u16 from = 0;
    u16 to = PALETTES;

    wr16(menu_work, rd16(figure_colours_list));
    do {
        from = rd16(pose_data + rd16(menu_work));
        copy(AT(WORK_BANK, to), AT(FIGURE_BANK, from), COLOUR_BYTES - 1);
        from += COLOUR_BYTES;
        inc16(menu_work);
        inc16(menu_work);
        to += TILE_BYTES;
    } while (to < PALETTES_END);

    to = WEAPON_COLOURS;
    wr16(menu_work, 0);
    do {
        struct r_a16_x16 weapon = MenuWeaponColours(LO(rd16(menu_work)), from);

        copy(AT(WORK_BANK, to), AT(WEAPON_BANK, weapon.x), weapon.a);
        from = (u16)(weapon.x + weapon.a + 1);
        to += TILE_BYTES;
        inc16(menu_work);
    } while (rd16(menu_work) < CHARACTERS);
}

/*
 * @routine C2:F5ED MenuWeaponColours
 * WHAT IT DOES: Finds the three colours of a character's weapon.
 * HOW: The weapon in the character's record gives a number by a table, and that the place of six bytes.
 * WAITS: no.
 * Entry: the character, from $80 up for nobody; x is handed back for nobody. Exit: the length of the
 * colours less one; their offset in bank $D1.
 */
struct r_a16_x16 MenuWeaponColours(u8 character, u16 x)
{
    enum { RECORD_BYTES = 0x50, COLOURS = 0x4B00, COLOURS_BYTES = 6 };
    u16 weapon;

    wr8(WRMPYA, RECORD_BYTES);
    wr8(WRMPYB, character);
    if ((character & 0x80) == 0) {
        x = rd16(RDMPYL);
        weapon = rd16(member_records + 41 + x) & 0x00FF;
        wr16(weapon_looked_up, weapon);
        x = (u16)((rd16(weapon_colour_sets + weapon) & 0x00FF) * COLOURS_BYTES + COLOURS);
    }
    return (struct r_a16_x16){ COLOURS_BYTES - 1, x };
}

/* A slot's offset, by the hardware's multiplication; noted in work RAM too. */
static u16 slot_offset(u8 number)
{
    u16 offset;

    wr8(WRMPYA, number);
    wr8(WRMPYB, SLOT_BYTES);
    offset = rd16(RDMPYL);
    wr16(figure_slot_offset, offset);
    return offset;
}

/*
 * @routine C2:F626 MenuFigureSlot
 * WHAT IT DOES: Finds the slot of a figure by its number.
 * HOW: Number times 64. Entered with a 16-bit A it does the same, and hands back only the offset, since A
 * comes back whole.
 * WAITS: no.
 * Entry: the slot's number. Exit: the high byte of the offset over the number; the offset.
 */
struct r_a16_y16 MenuFigureSlot(u8 number)
{
    u16 offset = slot_offset(number);

    return (struct r_a16_y16){ W(HI(offset), number), offset };
}

u16 MenuFigureSlot_a16(u8 number)
{
    return slot_offset(number);
}

/*
 * @routine C2:F643 MenuFiguresTaskStart
 * WHAT IT DOES: Starts the task that moves and draws the figures.
 * HOW: It takes the sixth place among the menu's tasks. The offset added to all figures is 0 at first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFiguresTaskStart(void)
{
    enum { TASK = 5 * 8 };

    wr16(figures_offset_x, 0);
    wr16(figures_offset_y, 0);
    MenuTaskStart(at_MenuFiguresTask, TASK);
}

/*
 * @routine C2:F657 MenuFiguresTask
 * WHAT IT DOES: Task: moves the figures on and draws them, frame after frame.
 * HOW: All nine slots, but for the empty ones and those that hold still. The count of frames of a picture
 * runs down, and at its end, or when another movement is asked for, the next picture is chosen; movement 0
 * has only one. When as many tiles as fit in the frame are on their way already, a figure waits for the next
 * frame. Hidden figures are not drawn.
 * WAITS: one frame in every turn; it never ends by itself.
 * Entry: nothing. Exit: does not return.
 */
void MenuFiguresTask(void)
{
    enum { SLOTS_END = SLOTS + 9 * SLOT_BYTES };

    for (;;) {
        u16 page;

        wr16(figure_tiles_sent, 0);
        for (page = SLOTS; page < SLOTS_END; page += SLOT_BYTES) {
            u8 movement;
            bool go_on;

            if ((rd8(slot(page, FIGURE)) & 0x80) || (rd8(slot(page, HIDDEN)) & 0x80)) {
                continue;
            }
            movement = rd8(slot(page, MOVEMENT));
            if (movement != rd8(slot(page, MOVEMENT_SHOWN))) {
                go_on = true;
            } else if (movement == 0) {
                go_on = false;
            } else {
                go_on = (dec8(slot(page, FRAMES_LEFT)) & 0x80) != 0;
            }
            if (go_on) {
                u8 tiles_sent = rd8(figure_tiles_sent);

                if (tiles_sent < rd8(figure_tiles_limit)) {
                    MenuFigureNextStep(page);
                }
            }
            if (rd8(slot(page, HIDDEN)) == 0) {
                MenuFigureDraw(page);
            }
        }
        (void)MenuTaskPause();
    }
}

/*
 * @routine C2:F69B MenuFigureNextStep
 * WHAT IT DOES: Takes a figure to the next step of its movement.
 * HOW: Counts the step on and goes on into the choice of the picture.
 * WAITS: no.
 * Entry: the slot's address. Exit: nothing.
 */
void MenuFigureNextStep(u16 page)
{
    inc8(slot(page, STEP));
    MenuFigureMovement(page);
}

/*
 * @routine C2:F69D MenuFigureMovement
 * WHAT IT DOES: Begins another movement of a figure if one is asked for, and shows the picture of the present
 * step.
 * HOW: A new movement begins at its first step. Its pictures and durations lie by the figure's direction, a
 * quarter of all its movements each, and by the movement, four steps each.
 * WAITS: no.
 * Entry: the slot's address. Exit: nothing.
 */
void MenuFigureMovement(u16 page)
{
    u8 movement = rd8(slot(page, MOVEMENT));
    bool same = movement == rd8(slot(page, MOVEMENT_SHOWN));
    u16 offset;
    u16 steps;
    u8 direction;
    bool carry = false;

    wr8(slot(page, MOVEMENT_SHOWN), movement);
    if (!same) {
        wr8(slot(page, STEP), 0);
        direction = (u8)(rd8(slot(page, DIRECTION)) * 2);
        wr16(slot(page, STEPS), MenuFigureDirectionTable(direction, rd16(slot(page, TURN_BYTES)), page));
        offset = (u16)((rd16(slot(page, MOVEMENT)) & 0x007F) * 4);
        wr16(slot(page, STEP_TIMES), offset);
        steps = add16(offset, rd16(slot(page, STEPS)), &carry);
        steps = add16(steps, rd16(slot(page, MOVEMENTS)), &carry);
        wr16(slot(page, STEPS), steps);
        offset = rd16(slot(page, STEP_TIMES));
        wr16(slot(page, STEP_TIMES), (u16)(offset + rd16(slot(page, DURATIONS))));
    }
    MenuFigureStep(page);
}

/*
 * @routine C2:F6CE MenuFigureDirectionFirst
 * WHAT IT DOES: The movements of direction 0 are at the beginning.
 * HOW: Hands back 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MenuFigureDirectionFirst(void)
{
    MenuFigureDirectionSecond();
    return 0;
}

/*
 * @routine C2:F6D1 MenuFigureDirectionSecond
 * WHAT IT DOES: The movements of direction 1 come after one direction's.
 * HOW: Leaves the length of one direction's movements as it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFigureDirectionSecond(void)
{
}

/*
 * @routine C2:F6D2 MenuFigureDirectionThird
 * WHAT IT DOES: The movements of direction 2 come after two directions'.
 * HOW: Twice the length.
 * WAITS: no.
 * Entry: the length of one direction's movements. Exit: the offset.
 */
u16 MenuFigureDirectionThird(u16 length)
{
    return (u16)(length * 2);
}

/*
 * @routine C2:F6D4 MenuFigureDirectionFourth
 * WHAT IT DOES: The movements of direction 3 come after three directions'.
 * HOW: Twice the length and once more.
 * WAITS: no.
 * Entry: the length of one direction's movements; the slot's address. Exit: the offset.
 */
u16 MenuFigureDirectionFourth(u16 length, u16 page)
{
    bool carry = length >> 15;

    return add16((u16)(length * 2), rd16(slot(page, TURN_BYTES)), &carry);
}

/*
 * @routine C2:F6E0 MenuFigureMovementEnd
 * WHAT IT DOES: At the end of a movement: goes back to its first step, or to a set step after one that is
 * done only once.
 * HOW: A movement whose very first step is its end has no picture; its step is left at $FF, so that the next
 * turn looks at the first one again.
 * WAITS: no.
 * Entry: the slot's address. Exit: nothing.
 */
void MenuFigureMovementEnd(u16 page)
{
    enum { ONCE = 0x80 };

    if (rd8(slot(page, MOVEMENT)) & ONCE) {
        wr8(slot(page, STEP), rd8(slot(page, STEP_AFTER)));
        MenuFigureStep(page);
    } else if (rd8(slot(page, STEP)) != 0) {
        wr8(slot(page, STEP), 0);
        MenuFigureStep(page);
    } else {
        dec8(slot(page, STEP));
    }
}

/*
 * @routine C2:F6F5 MenuFigureNextStepAlone
 * WHAT IT DOES: Takes a figure to its next step without a look at the movement asked for.
 * HOW: Counts the step on and goes on into the showing of the picture. Nothing found calls it; it is written
 * here for the first slot.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFigureNextStepAlone(void)
{
    inc8(slot(SLOTS, STEP));
    MenuFigureStep(SLOTS);
}

/*
 * @routine C2:F6F7 MenuFigureStep
 * WHAT IT DOES: Shows the picture of a figure's present step.
 * HOW: The step's duration is 0 at a movement's end. A picture that is shown already stays. For another one
 * the layout is copied from the figure's data by the block move in work RAM: a word for each tile and then a
 * pair of bytes for each sprite, where it stands. The tiles are sent after that.
 * WAITS: no.
 * Entry: the slot's address. Exit: the frames left are the step's duration less one.
 */
void MenuFigureStep(u16 page)
{
    u16 step = rd8(slot(page, STEP));
    u8 frames = rd8(rd24(slot(page, STEP_TIMES)) + step);
    u8 picture;

    if (frames == 0) {
        MenuFigureMovementEnd(page);
        return;
    }
    wr8(slot(page, FRAMES_LEFT), frames);
    picture = rd8(rd24(slot(page, STEPS)) + step);
    if (picture != rd8(slot(page, FRAME_SHOWN))) {
        enum { MVN_TO_WORK = 0x7E54, RTL = 0x6B };
        u16 width;
        u16 from;
        struct r_a16_x16_y16 moved;

        wr8(slot(page, FRAME_SHOWN), picture);
        wr8(WRMPYA, picture);
        wr8(block_move_code + 2, rd8(slot(page, LAYOUTS + 2)));
        wr8(block_move_code + 3, RTL);
        width = rd8(slot(page, WIDTH));
        wr8(WRMPYB, rd8(figure_layout_bytes + width));
        wr16(block_move_code, MVN_TO_WORK);
        wr16(slot(page, SPRITE_BYTES), (u16)(width * 8));
        from = rd16(slot(page, LAYOUTS));
        from = (u16)(from + rd16(RDMPYL));
        moved = MenuBlockMove((u16)(width * 32 - 1), from, PTR(menu_work_block));
        moved = MenuBlockMove((u16)(rd16(slot(page, SPRITE_BYTES)) - 1), moved.x, (u16)(page + SPRITE_BYTES));
        (void)moved;
        MenuFigureTilesSend(page);
    }
    dec8(slot(page, FRAMES_LEFT));
}

/* Sends the transfer that stands ready to video memory in the coming vertical blank. */
static void queue_transfer(void)
{
    MenuQueueTransferFromRam(PTR(figure_transfer));
}

/*
 * @routine C2:F75C MenuFigureTilesSend
 * WHAT IT DOES: Puts a picture's tiles together in work RAM and has them sent to video memory.
 * HOW: Each word of the layout is a tile's number, 0 for an empty one, and bit 14 turns it from left to
 * right, which is done here with a table of turned bytes, from the last byte to the first. The tiles lie
 * behind those already on their way in this frame. A block of 16 by 16 pixels needs its lower half 16 tiles
 * further on, so a figure of odd width goes in two transfers for each eight tiles, one of even width in one.
 * WAITS: no.
 * Entry: the slot's address; the layout is in work RAM. Exit: the frame's count of tiles has gone up.
 */
void MenuFigureTilesSend(u16 page)
{
    enum { TURNED = 0x4000, TILE_NUMBER = 0x07FF, ROOM = 0x8000, VRAM_TILES = 0x4000 };
    u16 at;
    u16 entry;
    u16 room;
    bool carry;

    wr8(block_move_code + 2, rd8(slot(page, TILES + 2)));
    room = rd16(figure_tiles_word);
    carry = room >> 15;
    at = add16((u16)(room * 2) & 0xFF00, ROOM, &carry);
    wr16(figure_transfer + 2, at);
    wr16(menu_work + 2, (rd16(slot(page, WIDTH - 1)) & 0x0F00) >> 3);
    entry = 0;
    do {
        u16 tile = rd16(menu_work_block + entry);

        if (tile == 0) {
            u16 i;

            for (i = 0; i < TILE_BYTES; i += 2) {
                wr16(menu_work + at + i, 0);
            }
            at += TILE_BYTES;
        } else {
            u16 from = (u16)((tile & TILE_NUMBER) * TILE_BYTES);

            from = (u16)(from + rd16(slot(page, TILES)));
            at = MenuBlockMove(TILE_BYTES - 1, from, at).y;
            if (rd16(menu_work_block + entry) & TURNED) {
                u16 back = at;

                wr16(menu_work + 6, TILE_BYTES);
                do {
                    back--;
                    wr8(menu_work + back, rd8(mirrored_bytes + rd8(menu_work + back)));
                } while (dec8(menu_work + 6) != 0);
            }
        }
        entry += 2;
    } while (entry < rd16(menu_work + 2));

    wr16(figure_transfer, (u16)((rd16(slot(page, TILE_WORD)) & 0x01FF) * 16) | VRAM_TILES);
    wr16(figure_transfer + 5, 0);
    wr8(figure_transfer + 4, WORK_BANK);
    inc8(figure_transfer + 6);
    entry = rd8(slot(page, WIDTH));
    wr8(menu_work, LO(entry));
    wr8(figure_tiles_sent, (u8)(entry + rd8(figure_tiles_sent)));
    if ((rd8(slot(page, WIDTH)) & 1) == 0) {
        wr8(figure_transfer + 6, (u8)(rd8(slot(page, WIDTH)) * 2));
        queue_transfer();
        return;
    }
    for (;;) {
        queue_transfer();
        inc8(figure_transfer + 1);
        inc8(figure_transfer + 3);
        queue_transfer();
        if (dec8(menu_work) == 0) {
            break;
        }
        carry = false;
        wr8(figure_transfer, add8(rd8(figure_transfer), 0x80, &carry));
        wr8(figure_transfer + 1, add8(0, rd8(figure_transfer + 1), &carry) & 0xFE);
        inc8(figure_transfer + 3);
    }
}

/*
 * @routine C2:F871 MenuFigureDraw
 * WHAT IT DOES: Puts a figure's sprites into the list of sprites.
 * HOW: Four sprites for each step of the width, from the slot's own first sprite on. Each stands where the
 * slot is, moved by the common offset and by its own pair of bytes. A place across that is past the screen's
 * right or left edge gets its ninth bit in the second table. The tiles go up by two, and after eight sprites
 * by another row.
 * WAITS: no.
 * Entry: the slot's address. Exit: nothing.
 */
void MenuFigureDraw(u16 page)
{
    u16 sprite = LO(page >> 2);
    u16 i = 0;
    u16 across;
    u8 high;
    bool carry;

    wr8(menu_work + 2, (u8)(sprite >> 4));
    wr8(menu_work + 3, 0);
    wr16(menu_work + 4, (u16)((rd16(slot(page, WIDTH)) & 0x000F) * 8));
    wr16(menu_work + 8, 0);
    across = rd16(slot(page, ACROSS));
    wr16(menu_work + 6, (u16)(across + rd16(figures_offset_x)));
    /* Bit 8 of the place across goes to bit 7 of the byte it is in. */
    high = rd8(menu_work + 7);
    wr8(menu_work + 7, high >> 1);
    carry = high & 1;
    high = rd8(menu_work + 7);
    wr8(menu_work + 7, (u8)(high >> 1 | carry << 7));
    wr8(menu_work, 1);
    do {
        u8 place = rd8(menu_work + 6);
        u8 bits;
        u16 word;

        carry = false;
        place = add8(place, rd8(DP(slot(page, SPRITE_BYTES), i)), &carry);
        wr8(figure_sprites + sprite, place);
        bits = (u8)(place >> 1 | carry << 7);
        bits ^= rd8(DP(slot(page, SPRITE_BYTES), i));
        bits ^= rd8(menu_work + 7);
        if (bits & 0x80) {
            u16 four = rd16(menu_work + 2);

            bits = rd8(figure_sprites_high + four);
            wr8(figure_sprites_high + four, bits | rd8(menu_work));
        }
        place = rd8(slot(page, DOWN));
        place = (u8)(place + rd8(DP(slot(page, SPRITE_BYTES + 1), i)));
        wr8(figure_sprites + 1 + sprite, (u8)(place + rd8(figures_offset_y)));
        word = rd16(menu_work + 8);
        wr16(figure_sprites + 2 + sprite, (u16)(word + rd16(slot(page, TILE_WORD))));
        sprite += 4;
        wr8(menu_work + 8, (u8)((rd8(menu_work + 8) | 0x10) + 2) & 0xEF);
        wr8(menu_work, (u8)(rd8(menu_work) * 2));
        wr8(menu_work, (u8)(rd8(menu_work) * 2));
        i += 2;
    } while (i < rd16(menu_work + 4));
}
