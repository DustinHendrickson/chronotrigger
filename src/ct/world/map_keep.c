/* Clearing video memory, and keeping the world map's work RAM and event flags while something else runs. */
#include "ct.h"

/* The world's 16 bytes of event flags; the copy is where its scripts can reach it. */
enum { FLAGS_KEPT = 0x01F0, FLAGS_SIZE = 16 };

/* What goes to bank 7F while the menu or the Epoch's screen use the work RAM. */
static const struct {
    u8 bank;
    u16 place, kept, size;
} kept_parts[] = {
    { 0x00, 0x0000, 0x3F00, 0x00F0 },   /* the engine's variables */
    { 0x00, 0x0700, 0x2800, 0x1700 },   /* sprites, colours, objects and what follows them */
    { 0x7E, 0xB000, 0x4000, 0x0508 },   /* the lists of pictures */
    { 0x7E, 0x4000, 0x4600, 0x3000 },   /* the two stored maps */
    { 0x7E, 0x7200, 0x7600, 0x0C00 },   /* the regions of the music */
    { 0x7E, 0x7E00, 0x8200, 0x0800 }    /* the exits and places */
};
enum { KEPT_PARTS = 6 };

/*
 * @routine C2:26A8 WorldClearVideoMemory
 * WHAT IT DOES: Clears all of video memory.
 * HOW: One DMA of 64 KB from a single word of zero in the ROM.
 * WAITS: no.
 * Entry: the screen off. Exit: x is 0.
 */
u16 WorldClearVideoMemory(void)
{
    enum { ZERO_WORD = 0x26D4, ZERO_BANK = 0xC2 };

    wr16(VMADDL, 0);
    wr8(VMAIN, 0x80);
    wr8(DMAP7, 0x09);
    wr8(BBAD7, LO(VMDATAL));
    wr16(A1T7L, ZERO_WORD);
    wr8(A1B7, ZERO_BANK);
    wr16(DAS7L, 0);
    wr8(MDMAEN, 0x80);
    return 0;
}

/*
 * @routine C2:26D6 WorldTakeEventFlags
 * WHAT IT DOES: Copies the world's event flags to where the scripts can reach them, and notes how
 * far the story is.
 * HOW: Sixteen bytes, and the story's counter for itself.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTakeEventFlags(void)
{
    move_up(world_event_flags, AT(0x7F, FLAGS_KEPT), FLAGS_SIZE);
    wr8(world_story_point, rd8(story_progress));
}

/*
 * @routine C2:26F0 WorldGiveEventFlags
 * WHAT IT DOES: Writes the world's event flags back to where the game keeps them.
 * HOW: The same sixteen bytes the other way. The story's counter is not written back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldGiveEventFlags(void)
{
    move_up(AT(0x7F, FLAGS_KEPT), world_event_flags, FLAGS_SIZE);
}

/*
 * @routine C2:2E23 WorldKeepWorkRam
 * WHAT IT DOES: Keeps the engine's work RAM in bank 7F, for the time of the menu or the Epoch's
 * screen.
 * HOW: Six block moves.
 * WAITS: no.
 * Entry: the interrupts off. Exit: x, the end of the last part moved.
 */
u16 WorldKeepWorkRam(void)
{
    int i;

    for (i = 0; i < KEPT_PARTS; i++) {
        u32 place = AT(kept_parts[i].bank, kept_parts[i].place);

        move_up(AT(0x7F, kept_parts[i].kept), place, kept_parts[i].size);
    }
    return (u16)(kept_parts[KEPT_PARTS - 1].place + kept_parts[KEPT_PARTS - 1].size);
}

/*
 * @routine C2:2E72 WorldBringBackWorkRam
 * WHAT IT DOES: Brings the engine's work RAM back from bank 7F.
 * HOW: The same six block moves the other way.
 * WAITS: no.
 * Entry: the interrupts off. Exit: nothing.
 */
void WorldBringBackWorkRam(void)
{
    int i;

    for (i = 0; i < KEPT_PARTS; i++) {
        u32 place = AT(kept_parts[i].bank, kept_parts[i].place);

        move_up(place, AT(0x7F, kept_parts[i].kept), kept_parts[i].size);
    }
}
