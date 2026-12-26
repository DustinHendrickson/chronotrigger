/* What is shown of the saved games: reading the numbers out of the cartridge's three slots and drawing
   the slots, their chapters and their parties. */
#include "ct.h"

/* The records of what goes to video memory (bank C2) and the window lists (bank FF). */
enum {
    SEND_SLOT_LETTERS = 0xD198,             /* the US version alone */
    SEND_ERA = VER(0xD45F, 0xD508),
    WINDOWS_NUMBERS = VER(0xC15E, 0xBF9D),
    WINDOWS_MEMBER = VER(0xC168, 0xBFA7)
};
/* Texts in bank FF: of the settings and slots, the chapters, the eras. */
enum { SLOT_TEXTS = VER(0xD3FE, 0xD0CD), CHAPTER_TEXTS = VER(0xD03E, 0xCE34) };
enum { ERA_TEXTS = VER(0xD396, 0xD090) };
enum { FIRST_SLOT_TEXT = 0x0E, TEXT_NO_DATA = 0x1A, CHAPTERS = 0x1A };
enum { COLOURS_CHARACTERS = VER(0xCC84, 0xCB1E) };
enum { SLOTS = 3, MEMBERS_SHOWN = 3, CARTRIDGE = 0x30, SLOT_NUMBER = 0x0300 };
/* What the menu keeps of each saved game: 64 bytes from $7600 on. */
enum { KEPT_GAMES = 0x7600, KEPT_BYTES = 0x40, KEPT_MEMBER = 0x10, KEPT_LEVEL = 0x0F };
/* Places in a saved game. */
enum {
    SAVED_RECORDS = 0x0200, SAVED_PARTY = 0x0580, SAVED_COLOUR = 0x0591, SAVED_COUNT = 0x059C,
    SAVED_ROUNDS = 0x059E,
    SAVED_NAMES = 0x05B0, SAVED_MONEY = 0x05E0, SAVED_PLACE = 0x05F3, SAVED_CHAPTER = 0x0603,
    SAVED_FLAGS = 0x0793
};
enum { RECORD_BYTES = 0x50, RECORD_LEVEL = 0x12, NAME_BYTES = 6 };

/* Empties the 512 bytes that a slot's chapter is drawn in, and has the text go there. */
static void clear_chapter(void)
{
    enum { CHAPTER_LETTERS = 0x7000, CHAPTER_BYTES = 0x0200 };
    u16 place = (u16)((rd16(member_is_waiting) & SLOT_NUMBER) << 1);

    place = (u16)(place + CHAPTER_LETTERS);
    wr16(help_line, place);
    wr16(menu_work + place, 0);
    move_up(AT(0x7E, place + 2), AT(0x7E, place), CHAPTER_BYTES - 2);
}

/*
 * @routine C2:D10D MenuSlotsDraw
 * WHAT IT DOES: Draws the three slots with their numbers and chapters.
 * HOW: Each one is four lines below the last, and its chapter's letters are 32 tiles further on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSlotsDraw(void)
{
    enum { TILES_A_SLOT = 0x20 };
    u8 slot;

    wr16(tile_map_place, 0x4EC6);
    wr8(save_slot, 0);
    wr8(help_tile, TILES_A_SLOT);
    do {
        MenuSlotDraw();
        inc8(tile_map_place + 1);
        wr8(help_tile, (u8)(rd8(help_tile) + TILES_A_SLOT));
        slot = inc8(save_slot);
    } while (slot < SLOTS);
}

/*
 * @routine C2:D131 MenuSlotDraw
 * WHAT IT DOES: Draws one slot: its number, the chapter behind it, and its window.
 * HOW: The number is two tiles wide, the chapter 16 (US) or 15 (Japanese).
 * WAITS: no.
 * Entry: the slot at $79, the place in the map at $61, the chapter's first tile at $0DC7. Exit: nothing.
 */
void MenuSlotDraw(void)
{
    u16 x = rd16(tile_map_place);
    u8 tile = (u8)((rd8(save_slot) << 1) + 1);

#if !JP
    x = MenuTextTilesPlaceIn(W(0x30, tile), x, 2);
#else
    x = MenuTextTilesPlace(tile, x, 2);
#endif
    x = (u16)(x + VER(10, 8));
    (void)MenuTextTilesPlace(rd8(help_tile), x, VER(16, 15));
    MenuSlotWindow();
}

/*
 * @routine C2:D156 MenuSlotsRead
 * WHAT IT DOES: Looks through the three slots of the cartridge and keeps what the screens show of the games
 * in them.
 * HOW: A slot counts if its sum is right. For the others "no data" stands in place of the chapter. The
 * slot's number is drawn as letters too.
 * WAITS: no.
 * Entry: nothing. Exit: at $0D49 a byte for each slot, 1 for a good game; the window colours at $0D79.
 */
void MenuSlotsRead(void)
{
    u16 first = rd16(menu_zero);
    u8 next;

    wr16(save_slot_colours, first);
    wr8(save_slot_colours + 2, 0);
    wr16(save_slot, first);
    wr8(new_game_allowed, 0xFF);
    do {
        u16 slot = rd16(save_slot);

        wr8(save_slots_used + slot, 0);
        MenuSaveCheck_x16(0);
        if (rd8(menu_work) != 0) {
#if !JP
            wr8(text_number, TEXT_NO_DATA);
            MenuSlotChapterDraw();
#else
            MenuSlotNumber();
#endif
        } else {
            inc8(save_slots_used + slot);
            MenuSlotKeep();
        }
#if !JP
        MenuSlotNumber();
#else
        MenuSlotNumberDraw();
#endif
        next = inc8(save_slot);
    } while (next < SLOTS);
#if !JP
    (void)MenuQueueTransfer(SEND_SLOT_LETTERS);
#endif
}

/* A place in the saved game that begins at `slot` in the cartridge's memory. */
static u32 saved_place(u16 slot, u16 place)
{
    return AT(CARTRIDGE, place) + slot;
}

/*
 * @routine C2:D19F MenuSlotKeep
 * WHAT IT DOES: Copies what is shown of a saved game out of its slot into work RAM.
 * HOW: For each of three members who is there: nine bytes of the record with the points, the name, the
 * level. Then how often the game was saved (999 at most), the place, money and time, and the finished
 * rounds. If a flag of the game is set the money is shown as 0. The chapter is drawn at the end.
 * WAITS: no.
 * Entry: the slot at $79, its address in the cartridge at $7B. Exit: the numbers at $7600, 64 bytes for a
 * slot.
 */
void MenuSlotKeep(void)
{
    enum { MOST_SAVES = 999, PLACE_BITS = 0x01FF, MONEY_HIDDEN = 0x0080, NUMBER_BYTES = 10, POINT_BYTES = 9 };
    u16 kept, saved, saves, to;
    u8 left;

    wr16(tile_map_place, (u16)(((rd16(member_is_waiting) & 0xFF00) >> 2) + KEPT_GAMES));
    wr16(menu_work_22, rd16(save_slot_address));
    wr8(glide_second_shift, MEMBERS_SHOWN);
    do {
        u8 character, low;

        kept = rd16(tile_map_place);
        wr8(menu_work + kept, 0xFF);
        character = rd8(saved_place(rd16(menu_work_22), SAVED_PARTY));
        wr8(WRMPYA, character);
        if (!(character & 0x80)) {
            u16 from;
            bool carry = false;

            wr8(WRMPYB, RECORD_BYTES);
            from = add16(SAVED_RECORDS, rd16(save_slot_address), &carry);
            from = add16(from, rd16(RDMPYL), &carry);
            wr16(menu_work + KEPT_LEVEL + kept, rd16(saved_place(from, RECORD_LEVEL)));
            move_up(AT(0x7E, kept), AT(CARTRIDGE, from), POINT_BYTES);
            wr8(WRMPYB, NAME_BYTES);
            carry = false;
            from = add16(SAVED_NAMES, rd16(save_slot_address), &carry);
            from = add16(from, rd16(RDMPYL), &carry);
            move_up(AT(0x7E, kept + POINT_BYTES), AT(CARTRIDGE, from), NAME_BYTES);
        }
        low = (u8)((rd8(tile_map_place) & 0xF0) + KEPT_MEMBER);
        wr8(tile_map_place, low);
        inc8(menu_work_22);
        left = dec8(glide_second_shift);
    } while (left != 0);
    kept = rd16(tile_map_place);
    saved = rd16(save_slot_address);
    saves = rd16(saved_place(saved, SAVED_COUNT));
    if (saves > MOST_SAVES) {
        saves = MOST_SAVES;
    }
    wr16(menu_work + kept, saves);
    to = (u16)(kept + 2);
    wr16(menu_work + to, rd16(saved_place(saved, SAVED_PLACE)) & PLACE_BITS);
    to = (u16)(to + 2);
    move_up(AT(0x7E, to), AT(CARTRIDGE, rd16(save_slot_address) + SAVED_MONEY), NUMBER_BYTES);
    to = (u16)(to + NUMBER_BYTES);
    saved = rd16(save_slot_address);
    wr16(menu_work + to, rd16(saved_place(saved, SAVED_ROUNDS)));
    if (rd16(saved_place(saved, SAVED_FLAGS)) & MONEY_HIDDEN) {
        u16 none;

        kept = rd16(tile_map_place);
        none = rd16(menu_zero);
        wr16(menu_work + 4 + kept, none);
        wr16(menu_work + 5 + kept, none);
    }
    MenuSlotChapter();
}

/*
 * @routine C2:D266 MenuSlotChapter
 * WHAT IT DOES: Finds how far a saved game has come and draws the name of that chapter.
 * HOW: The counter of the story is compared with a table of where the chapters begin, from the last one
 * down. The window colour of the game is noted as well.
 * WAITS: no.
 * Entry: the slot at $79, its address in the cartridge at $7B. Exit: the window colour at $0D79 for the
 * slot.
 */
void MenuSlotChapter(void)
{
    u16 saved, slot;
    u8 story, chapter = CHAPTERS;

#if JP
    wr16(text_list_pointer, CHAPTER_TEXTS);
    wr8(text_list_bank, 0xFF);
#endif
    saved = rd16(save_slot_address);
    slot = rd16(save_slot);
    wr8(save_slot_colours + slot, rd8(AT(CARTRIDGE, saved + SAVED_COLOUR)) & 7);
    story = rd8(AT(CARTRIDGE, saved + SAVED_CHAPTER));
    do {
        chapter--;
    } while (story < rd8(chapter_story_starts + chapter));
    wr8(text_number, chapter);
#if !JP
    MenuSlotChapterDraw();
#else
    clear_chapter();
    MenuTextDrawPlain();
#endif
}

#if !JP
/*
 * @routine C2:D28D MenuSlotNoData
 * WHAT IT DOES: Draws "no data" where a slot's chapter would stand. The US version alone has it.
 * HOW: It is the text behind the chapters; goes on into the routine that draws them.
 * WAITS: no.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSlotNoData(void)
{
    wr8(text_number, TEXT_NO_DATA);
    MenuSlotChapterDraw();
}

/*
 * @routine C2:D296 MenuSlotChapterDraw
 * WHAT IT DOES: Draws the name of a chapter for a slot. The US version alone has it as a routine of its
 * own.
 * HOW: The 512 bytes the slot has for it are emptied first.
 * WAITS: no.
 * Entry: the chapter at $020C, the slot at $79. Exit: nothing.
 */
void MenuSlotChapterDraw(void)
{
    wr8(text_list_bank, 0xFF);
    wr16(text_list_pointer, CHAPTER_TEXTS);
    clear_chapter();
    MenuTextDraw();
}
#endif

/* Has the next text be a slot's number and go to the 32 bytes of letters that the slot has for it. */
static void choose_slot_number(void)
{
    enum { NUMBER_LETTERS = 0x6E10, NUMBER_BYTES = 0x20 };
    u8 slot = rd8(save_slot);

    wr8(WRMPYA, slot);
    wr8(text_number, (u8)(slot + FIRST_SLOT_TEXT));
    wr8(WRMPYB, NUMBER_BYTES);
    wr8(text_list_bank, 0xFF);
    wr16(text_list_pointer, SLOT_TEXTS);
    wr16(help_line, (u16)(rd16(RDMPYL) + NUMBER_LETTERS));
}

/*
 * @routine C2:D2C4 MenuSlotNumber
 * WHAT IT DOES: US version: draws the number of a slot as letters. Japanese version: puts "no data" where
 * the chapter would stand.
 * HOW: US: the letters are moved to the right, two dots a turn, so that the narrow figures stand in the
 * middle; a table has the turns. Japanese: seven pairs of tiles are copied from places in a table by the
 * block move in work RAM, whose bank is written over.
 * WAITS: no.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSlotNumber(void)
{
#if !JP
    choose_slot_number();
    MenuTextDraw();
    wr8(menu_work, rd8(slot_number_shifts + rd16(save_slot)));
    do {
        MenuSlotNumberMove();
    } while (dec8(menu_work) != 0);
#else
    enum { MOVE_TO_7E = 0x7E54, MOVE_END = 0x6B7E };
    enum { FIRST_LETTER = 0x7140, ENTRY_BYTES = 3, TABLE_BYTES = 0x15 };
    u16 at, to;

    wr16(block_move_code, MOVE_TO_7E);
    wr16(block_move_code + 2, MOVE_END);
    to = (u16)(((rd16(member_is_waiting) & SLOT_NUMBER) << 1) + FIRST_LETTER);
    at = rd16(menu_zero);
    do {
        wr8(block_move_code + 2, rd8(slot_number_pieces + 2 + at));
        to = MenuBlockMove(0x000F, rd16(slot_number_pieces + at), to).y;
        at = (u16)(at + ENTRY_BYTES);
    } while (at < TABLE_BYTES);
#endif
}

#if JP
/*
 * @routine_jp C2:D385 MenuSlotNumberDraw
 * WHAT IT DOES: Draws the number of a slot as letters.
 * HOW: Goes on into the routine that moves them two dots to the right.
 * WAITS: no.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSlotNumberDraw(void)
{
    choose_slot_number();
    MenuTextDrawPlain();
    MenuSlotNumberMove();
}
#endif

/*
 * @routine C2:D306 MenuSlotNumberMove
 * WHAT IT DOES: Moves a letter two dots to the right.
 * HOW: The letter is two tiles wide and two high; in each of the lines a bit goes from the left tile into
 * the right one, twice.
 * WAITS: no.
 * Entry: the letter's place at $0DC5. Exit: nothing.
 */
void MenuSlotNumberMove(void)
{
    enum { RIGHT_TILE = 0x0010, LOWER_HALF = 0x0100, BYTES = 16 };
    u16 at = rd16(help_line), left, half;

    for (left = BYTES; left != 0; left--) {
        for (half = 0; half <= LOWER_HALF; half += LOWER_HALF) {
            u8 turn;

            for (turn = 0; turn < 2; turn++) {
                u8 first = rd8(menu_work + half + at), second;

                wr8(menu_work + half + at, first >> 1);
                second = rd8(menu_work + RIGHT_TILE + half + at);
                wr8(menu_work + RIGHT_TILE + half + at, (u8)((first & 1) << 7 | second >> 1));
            }
        }
        at = (u16)(at + 1);
    }
}

/*
 * @routine C2:D32C MenuSlotWindow
 * WHAT IT DOES: Draws the window of a slot in the colour that was saved with the game.
 * HOW: Sets the slot's colour for the time of the drawing and takes the player's own from the game after
 * it.
 * WAITS: no.
 * Entry: the slot at $79, its colour at $0D79. Exit: the window colour at $0D8C as the player has it.
 */
void MenuSlotWindow(void)
{
    enum { WINDOW_PLACE = 0x3E8C, LINE = 0xFFC0, FIRST_COLUMN = 0x0004 };

    wr8(window_design_chosen, rd8(save_slot_colours + rd8(save_slot)));
    wr16(block_place, (u16)((rd16(member_is_waiting) & SLOT_NUMBER) + WINDOW_PLACE));
    wr16(window_command + 4, 0x0418);
    MenuWindowDesignShow();
    wr16(block_place, (rd16(block_place) & LINE) | FIRST_COLUMN);
    wr16(window_command + 4, 0x0404);
    MenuFrameDraw();
    MenuInsideDraw();
    wr8(window_design_chosen, rd8(game_settings + 1) & 7);
}

#if !JP
/* Half of n, rounded up. */
static u8 half_up(u8 n)
{
    return (u8)((n >> 1) + (n & 1));
}
#endif

/* Writes the line above the party: the numbers of the game, and in which era it was saved. */
static void draw_game_line(void)
{
    enum { ERA_PLACE = VER(0x5248, 0x524C) };
    u16 place, eras, x;
    u8 era, width;

    (void)MenuCommandsRun(WINDOWS_NUMBERS);
    (void)MenuTimeWrite(0x3310, PTR(menu_work_block + 57));
    place = rd16(menu_work_block + 50);
    eras = rd16(place_eras + (place >> 1)) & 0x01FF;
    if (place & 1) {
        eras >>= 4;
    }
    era = eras & 0x0F;
#if !JP
    if (era != rd8(help_text_shown)) {
        wr8(help_text_shown, era);
        wr8(text_number, era);
        wr16(help_line, 0x5E00);
        wr16(text_list_pointer, ERA_TEXTS);
        wr8(text_list_bank, 0xFF);
        MenuTextDraw();
        wr8(menu_work_26, rd8(letter_dots_drawn));
    }
    x = ERA_PLACE;
    width = half_up(half_up(half_up(rd8(menu_work_26))));
#else
    bool carry;

    wr8(text_number, era);
    wr16(help_line, 0x6E80);
    wr16(text_list_pointer, ERA_TEXTS);
    wr8(text_list_bank, 0xFF);
    MenuTextDrawPlain();
    x = MenuTextTilesPlace((u8)((rd8(save_slot) << 1) + 1), ERA_PLACE, 2);
    width = rd8(text_letters_in_line);
    carry = (width & 1) != 0;
    width = add8(width >> 1, rd8(text_letters_in_line), &carry) & 0x7F;
#endif
    if (width != 0) {
        (void)MenuTextTilesPlace(VER(0x01, 0x08), x, width);
    }
    (void)MenuQueueTransfer(SEND_ERA);
}

/*
 * @routine C2:D36C MenuSlotParty
 * WHAT IT DOES: Shows what a slot holds: the game's numbers and era, and the three members with name, level
 * and points.
 * HOW: The kept bytes are copied to where one game is worked with. The members go one after the other
 * through the places the panels are drawn from. While $0D84 is set the line with the numbers is left out.
 * Nothing for a slot without a game or a cursor behind the slots.
 * WAITS: no.
 * Entry: the slot at $79. Exit: nothing.
 */
void MenuSlotParty(void)
{
    enum { PARTY_PLACE = 0x3200, MEMBER_LINES = 0x00C0, POINT_BYTES = 9 };
    u8 slot;

    wr8(hit_points_palette, 0);
    slot = rd8(save_slot);
    if (slot == SLOTS || rd8(save_slots_used + slot) == 0) {
        return;
    }
    move_up(menu_work_block, AT(0x7E, ((rd16(member_is_waiting) & 0xFF00) >> 2) + KEPT_GAMES), KEPT_BYTES);
    if (rd16(finished_game_asked) == 0) {
        draw_game_line();
        wr16(tile_map_place, PARTY_PLACE);
        wr16(menu_work + 2, PTR(menu_work_block));
        wr8(glide_second_shift, 0);
        wr8(glide_second_shift + 1, 0);
    } else {
        /* the registers are still 16 bits wide on this way: $26 is cleared too */
        wr16(tile_map_place, PARTY_PLACE);
        wr16(menu_work + 2, PTR(menu_work_block));
        wr16(glide_second_shift, 0);
        wr16(glide_second_shift + 1, 0);
    }
    do {
        u16 member = rd16(menu_work + 2);
        u8 character = rd8(menu_work + member);

        wr8(menu_work, character);
        if (!(character & 0x80)) {
            move_up(member_copy, AT(0x7E, member), POINT_BYTES);
            move_up(member_copy_name, AT(0x7E, member + POINT_BYTES), NAME_BYTES);
            wr16(member_copy + 18, rd16(menu_work + KEPT_LEVEL + member));
            (void)MenuCommandsRun(WINDOWS_MEMBER);
            MenuSlotMemberFace();
            wr16(tile_map_place, (u16)(rd16(tile_map_place) + MEMBER_LINES));
        }
        wr16(menu_work + 2, (u16)(rd16(menu_work + 2) + KEPT_MEMBER));
    } while (inc16(glide_second_shift) < MEMBERS_SHOWN);
    inc16(palettes_changed);
}

/*
 * @routine C2:D466 MenuSlotMemberFace
 * WHAT IT DOES: Puts a member's small picture beside the name.
 * HOW: Four tiles by the character's number, in a palette for each of the three members that gets the
 * character's colours.
 * WAITS: no.
 * Entry: the character at $00, which member at $24, the place in the map at $61. Exit: $01 is 0.
 */
void MenuSlotMemberFace(void)
{
    enum { FIRST_PALETTE = 0x9500, PALETTE_BYTES = 0x20 };
    u16 place = rd16(tile_map_place), member, from, to;
    u8 look = (u8)(rd8(glide_second_shift) << 2) | 0x11, tile;
    bool carry;

    wr8(window_command + 4 + place, look);
    wr8(tile_map_place + place, look);
    wr8(frame_row_below + 1 + place, look);
    wr8(frame_row_below + 3 + place, look);
    wr8(menu_work + 1, 0);
    tile = rd8(character_picture_tiles + rd16(menu_work));
    wr8(window_command + 3 + place, tile);
    wr8(window_command + 5 + place, (u8)(tile + 1));
    wr8(frame_row_below + place, (u8)(tile + 2));
    wr8(frame_row_below + 2 + place, (u8)(tile + 3));
    from = (u16)(rd16(menu_work) * PALETTE_BYTES + COLOURS_CHARACTERS);
    member = rd16(glide_second_shift);
    carry = member >> 11 & 1;
    to = add16((u16)(member * PALETTE_BYTES), FIRST_PALETTE, &carry);
    move_up(AT(0x7E, to), AT(0xFF, from), PALETTE_BYTES);
}
