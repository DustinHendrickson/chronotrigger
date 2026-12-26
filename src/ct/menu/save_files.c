/*
 * The three saved games in the cartridge's memory: writing, reading, checking, and the new game that begins
 * with an old one's things.
 */
#include "ct.h"

enum {
    CARTRIDGE = 0x30,           /* the bank of the cartridge's memory */
    WORK_BANK = 0x7E,
    DATA_BANK = 0xFF,
    IS_SAVED = 0xE41B,          /* stands beside a slot that has been written */
    RTL = 0x6B,
    MVN = 0x54
};

/* Copies last + 1 bytes upwards. */
static void copy(u32 to, u32 from, u16 last)
{
    move_up(to, from, (u32)last + 1);
}

/*
 * @routine 7E:9690 MenuBlockMove
 * WHAT IT DOES: Moves a block between any two banks: saved games in and out, and the figures' data to work
 * RAM.
 * HOW: The processor's block move has both banks in the instruction itself. So the menu writes the
 * instruction, with a return behind it, into work RAM, with the banks it needs just now, and calls it there.
 * WAITS: no.
 * Entry: last is the length less one, x where from, y where to; the banks are in the code. Exit: A is $FFFF,
 * X and Y are just behind both blocks.
 */
struct r_a16_x16_y16 MenuBlockMove(u16 last, u16 x, u16 y)
{
    u8 to_bank = rd8(block_move_code + 1);
    u8 from_bank = rd8(block_move_code + 2);

    copy(AT(to_bank, y), AT(from_bank, x), last);
    return (struct r_a16_x16_y16){ 0xFFFF, (u16)(x + last + 1), (u16)(y + last + 1) };
}

/* Whether a slot holds a game that can be trusted. */
static u8 check_slot(u16 page)
{
    enum { NEVER_SAVED = 0x8080, SPOILED = 0x4040, GOOD = 0 };
    u16 result;
    u16 slot;

    (void)MenuSaveSlotFind(page);
    slot = (u16)((rd16(AT(0x00, page + 0x79)) & 0x0003) * 2);
    if (rd16(saved_marks + slot) != IS_SAVED) {
        result = NEVER_SAVED;
    } else {
        u16 sum = MenuSaveSum(page);

        result = sum == rd16(saved_sums + slot) ? GOOD : SPOILED;
    }
    wr16(AT(0x00, page), result);
    return LO(result);
}

/*
 * @routine FF:F9C4 MenuSaveCheck
 * WHAT IT DOES: Tests a slot for a saved game.
 * HOW: Looks for the mark beside the slot, then adds the slot up and compares with the sum kept there.
 * Entered with 16-bit index registers it does the same and its answer is taken from work RAM only.
 * WAITS: no.
 * Entry: the caller's direct page; the slot's number is in it. Exit: 0 for a good game, $40 for a spoiled
 * one, $80 for none; also in both of the page's first two bytes.
 */
u8 MenuSaveCheck(u16 page)
{
    return check_slot(page);
}

void MenuSaveCheck_x16(u16 page)
{
    (void)check_slot(page);
}

/*
 * @routine FF:F9FB MenuSaveWrite
 * WHAT IT DOES: Saves the game in the chosen slot.
 * HOW: Counts the saves up to 65535. Eight pieces of work RAM, listed with address, bank and length, go one
 * behind the other into the slot by the block move in work RAM. The sum and the mark are written last, then
 * the slot is noted as the last one used. When the game has been finished as often as the cartridge's own
 * count says, that count goes up by 1.
 * WAITS: no.
 * Entry: the slot's number. Exit: nothing.
 */
void MenuSaveWrite(void)
{
    enum { LIST_BYTES = 0x28, ENTRY = 5 };
    struct r_a16_x16 slot;
    u16 saves;
    u16 to;
    u16 entry;
    u16 sum;
    u8 rounds;

    wr8(last_save_slot, rd8(save_slot));
    saves = (u16)(rd16(times_saved) + 1);
    if (saves != 0) {
        wr16(times_saved, saves);
    }
    wr16(block_move_code, W(CARTRIDGE, MVN));
    wr16(block_move_code + 2, W(RTL, WORK_BANK));
    copy(menu_work_block, AT(DATA_BANK, VER(0xFA7B, 0xF2AF)), LIST_BYTES - 1);
    slot = MenuSaveSlotFind(0);
    to = slot.a;
    entry = rd16(menu_zero);
    do {
        u16 last;

        wr8(block_move_code + 2, rd8(menu_work_block + 2 + entry));
        wr16(menu_work, rd16(menu_work_block + entry));
        last = (u16)(rd16(menu_work_block + 3 + entry) - 1);
        to = MenuBlockMove(last, rd16(menu_work), to).y;
        entry += ENTRY;
    } while (entry < LIST_BYTES);
    sum = MenuSaveSum(0);
    wr16(saved_sums + slot.x, sum);
    wr16(saved_marks + slot.x, IS_SAVED);
    wr8(saved_last_slot, rd8(save_slot));
    rounds = rd8(saved_rounds);
    if (rounds == rd8(rounds_finished)) {
        wr8(saved_rounds, (u8)(rounds + 1));
    }
}

/*
 * @routine FF:FAA3 MenuSaveRead
 * WHAT IT DOES: Loads the saved game of a slot.
 * HOW: The same list of eight pieces as for saving, the other way round.
 * WAITS: no.
 * Entry: the slot's number. Exit: nothing.
 */
void MenuSaveRead(void)
{
    enum { LIST_BYTES = 0x28, ENTRY = 5 };
    u16 from;
    u16 entry;

    wr16(block_move_code, W(CARTRIDGE, MVN));
    wr16(block_move_code + 2, W(RTL, CARTRIDGE));
    copy(menu_work_block, AT(DATA_BANK, VER(0xFA7B, 0xF2AF)), LIST_BYTES - 1);
    from = MenuSaveSlotFind(0).a;
    entry = rd16(menu_zero);
    do {
        u16 last;

        wr8(block_move_code + 1, rd8(menu_work_block + 2 + entry));
        wr16(menu_work, rd16(menu_work_block + entry));
        last = (u16)(rd16(menu_work_block + 3 + entry) - 1);
        from = MenuBlockMove(last, from, rd16(menu_work)).x;
        entry += ENTRY;
    } while (entry < LIST_BYTES);
}

/* Has one of the field's small jobs done; what it hands back goes into the next one. */
static struct r_a16_x8_y8 next_job(struct r_a16_x8_y8 before, u8 job)
{
    return MenuFieldHelperEntry(W(HI(before.a), job), before.x, before.y);
}

/* Gives every character the gear he wears at the start of the game. */
static struct r_a16_x8_y8 put_on_first_gear(void)
{
    enum { PUT_ON = 10, PIECES = 4, RECORD_BYTES = 0x50, RECORDS_BANK = 0xCC };
    enum { WEAPONLESS_RECORD = 5 * RECORD_BYTES };
    struct r_a16_x8_y8 done;

    wr8(menu_work, 6);
    do {
        u16 record;

        wr8(WRMPYA, rd8(menu_work));
        wr8(WRMPYB, RECORD_BYTES);
        wr8(screen_steps_bank, RECORDS_BANK);
        wr16(menu_work + 4, PIECES - 1);
        record = rd16(RDMPYL);
        wr16(menu_work_pointer, record);
        if (record == WEAPONLESS_RECORD) {
            dec16(menu_work + 4);
        }
        done.a = record;
        do {
            u8 piece = rd8(gear_places + rd8(menu_work + 4));
            u8 item = rd8(rd24(menu_work_pointer) + piece);

            done = MenuFieldHelperEntry(W(HI(done.a), PUT_ON), item, rd8(menu_work));
        } while ((dec8(menu_work + 4) & 0x80) == 0);
    } while ((dec8(menu_work) & 0x80) == 0);
    return done;
}

/*
 * @routine FF:FAED MenuSaveReadNewGame
 * WHAT IT DOES: Loads a finished game's things for a new game that begins with them: the bag, the characters
 * and their names, and who has been taught magic.
 * HOW: Two pieces of the slot go to work RAM by the block move there, and one byte of the story's flags. Then
 * every character puts on the gear of the game's first beginning, all but the weapon of the one who fights
 * with bare hands, and everybody's hit points and magic points are filled. The things that belong to the
 * story are taken out of the bag; the list of items in work RAM marks them.
 * WAITS: no.
 * Entry: the slot's number. Exit: nothing.
 */
void MenuSaveReadNewGame(void)
{
    enum { LIST_BYTES = 0x0E, ENTRY = 7, MAGIC_TAUGHT = 0x07E3, FILL_HIT_POINTS = 6, FILL_MAGIC_POINTS = 7 };
    enum { BAG_END = 0xF2, OF_THE_STORY = 0x10 };
    struct r_a16_x8_y8 done;
    u16 from;
    u16 entry;
    u8 place;

    wr16(block_move_code, W(CARTRIDGE, MVN));
    wr16(block_move_code + 2, W(RTL, CARTRIDGE));
    copy(menu_work_block, AT(DATA_BANK, VER(0xFBC1, 0xF3F5)), LIST_BYTES - 1);
    (void)MenuSaveSlotFind(0);
    entry = rd16(menu_zero);
    do {
        u16 last;

        wr8(block_move_code + 1, rd8(menu_work_block + 4 + entry));
        from = rd16(menu_work_block + entry);
        from = (u16)(from + rd16(save_slot_address));
        wr16(menu_work, rd16(menu_work_block + 2 + entry));
        last = (u16)(rd16(menu_work_block + 5 + entry) - 1);
        (void)MenuBlockMove(last, from, rd16(menu_work));
        entry += ENTRY;
    } while (entry < LIST_BYTES);
    wr8(story_progress + 480, rd8(AT(CARTRIDGE, MAGIC_TAUGHT) + rd16(save_slot_address)));

    done = put_on_first_gear();
    done = next_job(done, FILL_HIT_POINTS);
    (void)next_job(done, FILL_MAGIC_POINTS);

    for (place = 0; place < BAG_END; place++) {
        u8 item = rd8(bag_items + place);

        if (item != 0 && (rd8(item_or_tech_flags + item) & OF_THE_STORY)) {
            wr8(bag_items + place, 0);
            wr8(bag_counts + place, 0);
        }
    }
    wr8(story_song_flags, 0x10);
}

/*
 * @routine FF:FBD3 MenuSaveSlotFind
 * WHAT IT DOES: Finds where a saved game's slot lies in the cartridge's memory.
 * HOW: A table of the three addresses.
 * WAITS: no.
 * Entry: the caller's direct page; the slot's number is in it. Exit: the address, noted in the page too;
 * twice the slot's number.
 */
struct r_a16_x16 MenuSaveSlotFind(u16 page)
{
    u16 slot = (u16)((rd16(AT(0x00, page + 0x79)) & 0x0003) * 2);
    u16 address = rd16(save_slot_addresses + slot);

    wr16(AT(0x00, page + 0x7B), address);
    return (struct r_a16_x16){ address, slot };
}

/*
 * @routine FF:FBE7 MenuSaveSum
 * WHAT IT DOES: Adds up a saved game, for the test of whether it is whole.
 * HOW: 1280 words from the last to the first; each carry goes into the next sum.
 * WAITS: no.
 * Entry: the caller's direct page; the slot's address is in it. Exit: the sum.
 */
u16 MenuSaveSum(u16 page)
{
    u16 sum = 0;
    int offset;
    bool carry = false;

    wr16(AT(0x00, page), rd16(AT(0x00, page + 0x7B)));
    for (offset = 0x09FE; offset >= 0; offset -= 2) {
        u16 slot = rd16(AT(0x00, page));

        sum = add16(sum, rd16(AT(CARTRIDGE, slot) + (u32)offset), &carry);
    }
    return sum;
}
