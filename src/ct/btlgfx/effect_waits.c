/*
 * Waiting for frames in the battle's graphics, and what is spread over them: sounds the effects ask
 * for, the pause, and large transfers to video memory in parts. The frame's work in the vertical
 * blank clears a mark; the program outside of it sets the mark and waits.
 */
#include "ct.h"

enum {
    SOUND_EFFECT = 0x18, PAUSE_MUSIC = 0xF5,    /* orders to the sound program */
    IN_BLANK = 0x80, IN_LINE_BLANK = 0x40,
    LARGE_PART = 0x1000, SMALL_PART = 0x400
};

/*
 * @routine CD:3B5F BattleGfxPlayAskedSound
 * WHAT IT DOES: Plays the sound an effect has asked for, if there is one.
 * HOW: The request is a mark, the sound and its place between the speakers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxPlayAskedSound(void)
{
    if (rd8(effect_sound_wait) != 0) {
        u8 sound;

        wr8(effect_sound_wait, 0);
        sound = rd8(effect_sound);
        BattleGfxPlaySound(sound, LO(rd16(effect_sound_place)));
    }
}

/*
 * @routine CD:3B71 BattleGfxPlaySound
 * WHAT IT DOES: Plays a sound.
 * HOW: Gives the order to the sound program.
 * WAITS: only as far as the sound program does.
 * Entry: the sound, its place between the speakers ($80 is the middle). Exit: nothing.
 */
void BattleGfxPlaySound(u8 sound, u8 place)
{
    wr8(sound_value_1, sound);
    wr8(sound_command, SOUND_EFFECT);
    wr8(sound_value_2, place);
    SoundDoorRequest();
}

/*
 * @routine CD:3B82 BattleGfxWaitRasterLine
 * WHAT IT DOES: Waits until the picture is drawn down to a line, and to the end of the line's drawing.
 * HOW: Waits for the vertical blank to be over and then, line by line, for the end of each horizontal
 * blank, and looks at the line counter. Only the counter's lower byte is looked at.
 * WAITS: for the raster line.
 * Entry: the line. Exit: nothing.
 */
void BattleGfxWaitRasterLine(u8 line)
{
    u8 now;

    wr8(screen_scratch, line);
    while (rd8(HVBJOY) & IN_BLANK) {
    }
    while (!(rd8(HVBJOY) & IN_LINE_BLANK)) {
    }
    do {
        while (rd8(HVBJOY) & IN_LINE_BLANK) {
        }
        (void)rd8(SLHV);
        (void)rd8(STAT78);
        now = rd8(OPVCT);
    } while (now < rd8(screen_scratch));
}

/*
 * @routine CD:3E3B BattleGfxWaitFrames
 * WHAT IT DOES: Waits a number of frames while the battle menus go on.
 * HOW: Waits for one frame at a time; 0 counts as 256.
 * WAITS: that many frames.
 * Entry: the frames in the low byte; the high byte and the carry only pass through. Exit: the high byte
 * and the carry as the menus leave them.
 */
struct r_a16_c BattleGfxWaitFrames(u16 frames, bool carry)
{
    struct r_a16_c state = { frames, carry };
    u8 left = LO(frames);

    do {
        state = BattleGfxWaitFrameWithMenus(W(HI(state.a), left), state.c);
        left--;
    } while (left != 0);
    state.a = W(HI(state.a), 0);
    return state;
}

/*
 * @routine CD:3E44 BattleGfxHoldWhilePaused
 * WHAT IT DOES: Holds the battle while the game is paused.
 * HOW: Stops the music, waits frame by frame until the pause is over, and lets the music go on. The
 * frame's work reads the button that sets and ends the pause.
 * WAITS: until the pause is over; not at all without one.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxHoldWhilePaused(void)
{
    if (rd8(battle_paused) == 0) {
        return;
    }
    wr8(sound_command, PAUSE_MUSIC);
    wr8(sound_value_1, PAUSE_MUSIC);
    wr8(play_time_stopped, PAUSE_MUSIC);
    SoundDoorRequest();
    do {
        inc8(frame_wait_mark);
        while (rd8(frame_wait_mark) != 0) {
        }
    } while (rd8(battle_paused) != 0);
    wr8(play_time_stopped, 0);
    wr8(sound_command, PAUSE_MUSIC);
    wr8(sound_value_1, 0);
    SoundDoorRequest();
}

/*
 * @routine CD:3E75 BattleGfxWaitFrameWithMenus
 * WHAT IT DOES: Waits a frame and then lets the battle menus do a step.
 * HOW: Two calls.
 * WAITS: one frame, longer in a pause.
 * Entry: only the high byte of the accumulator, and the carry. Exit: the same two as the menus leave
 * them.
 */
struct r_a16_c BattleGfxWaitFrameWithMenus(u16 kept, bool carry)
{
    struct r_a16_c state = BattleGfxEffectWaitFrame(kept, carry);

    return BattleGfxMenuStepEntry(state.a, state.c);
}

/*
 * @routine CD:3E7D BattleGfxEffectWaitFrame
 * WHAT IT DOES: Waits a frame, and prints a letter of an explanation if one is being printed.
 * HOW: Sets a mark that the frame's work in the vertical blank clears.
 * WAITS: one frame, longer in a pause.
 * Entry: only the high byte of the accumulator, and the carry. Exit: the low byte as it was; the high
 * byte and the carry as the printing leaves them.
 */
struct r_a16_c BattleGfxEffectWaitFrame(u16 kept, bool carry)
{
    struct r_a16_c state;

    inc8(frame_wait_mark);
    do {
        BattleGfxHoldWhilePaused();
    } while (rd8(frame_wait_mark) != 0);
    state = BattleGfxPrintHelpLetter(W(HI(kept), 0), carry);
    state.a = W(HI(state.a), LO(kept));
    return state;
}

/*
 * @routine CD:3E8E BattleGfxSendToVideoMemory
 * WHAT IT DOES: Copies bytes to video memory.
 * HOW: With the last DMA channel.
 * WAITS: no; it has to be called in the vertical blank.
 * Entry: the source's bank and address, the word of video memory; the number of bytes in a scratch
 * word. Exit: nothing.
 */
void BattleGfxSendToVideoMemory(u8 bank, u16 source, u16 target)
{
    wr16(VMADDL, target);
    wr16(A1T7L, source);
    wr8(A1B7, bank);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr16(DAS7L, rd16(screen_scratch));
    wr8(MDMAEN, 0x80);
}

/*
 * @routine CD:3EB4 BattleGfxSendAskedPart
 * WHAT IT DOES: Sends the part of a large transfer that is waiting, if there is one.
 * HOW: Belongs to the frame's work; clears the mark the waiting program looks at.
 * WAITS: no.
 * Entry: a byte that is handed on. Exit: that byte, or the low byte of the target.
 */
u8 BattleGfxSendAskedPart(u8 kept)
{
    u16 source, target;

    if (rd8(transfer_part_waits) == 0) {
        return kept;
    }
    wr16(screen_scratch, rd16(transfer_part_size));
    source = rd16(transfer_source);
    target = rd16(transfer_target);
    BattleGfxSendToVideoMemory(rd8(transfer_source_bank), source, target);
    wr8(transfer_part_waits, 0);
    return LO(target);
}

/*
 * @routine CD:3ECE BattleGfxSendInPartsFar
 * WHAT IT DOES: The transfer in parts for callers in other banks.
 * HOW: Calls it.
 * WAITS: a frame for each part.
 * Entry: the bank in the low byte, the source, the target. Exit: 0 and the carry of the last sum.
 */
struct r_a16_c BattleGfxSendInPartsFar(u16 bank, u16 source, u16 target)
{
    return BattleGfxSendInParts(bank, source, target);
}

/*
 * @routine CD:3ED2 BattleGfxSendInParts
 * WHAT IT DOES: Sends a large block to video memory in parts, one a frame.
 * HOW: Waits for a transfer already under way, then leaves each part to the frame's work: 1 KB, or 4 KB
 * while the frame's work leaves out the sprites and tile maps for it. A mark says that the transfer is
 * under way, so that nobody else starts one.
 * WAITS: a frame for each part.
 * Entry: the bank in the low byte, the source, the word of video memory; the number of bytes in a
 * scratch word. Exit: 0, and the carry, which is set if the last part was a full one.
 */
struct r_a16_c BattleGfxSendInParts(u16 bank, u16 source, u16 target)
{
    struct r_a16_c state = { bank, false };
    u16 size;

    inc8(transfer_busy);
    size = rd16(shake_setting);
    while (rd8(transfer_part_waits) != 0) {
        state = BattleGfxWaitFrameWithMenus(state.a, state.c);
    }
    wr16(transfer_size_left, size);
    wr8(transfer_source_bank, LO(bank));
    wr16(transfer_target, target);
    wr16(transfer_source, source);
    wr8(transfer_last_part, 0);
    do {
        u16 part = rd8(long_transfer) != 0 ? LARGE_PART : SMALL_PART;
        u16 left = rd16(transfer_size_left);

        if (left > part) {
            wr16(transfer_part_size, part);
        } else {
            wr16(transfer_part_size, left);
            inc16(transfer_last_part);
        }
        inc8(transfer_part_waits);
        state.a = 0;
        state.c = left >= part;
        do {
            state = BattleGfxWaitFrameWithMenus(state.a, state.c);
        } while (rd8(transfer_part_waits) != 0);
        wr16(transfer_source, (u16)(rd16(transfer_source) + part));
        wr16(transfer_target, (u16)(rd16(transfer_target) + part / 2));
        state.c = true;
        wr16(transfer_size_left, sub16(rd16(transfer_size_left), part, &state.c));
    } while (rd8(transfer_last_part) == 0);
    wr8(transfer_busy, 0);
    state.a = 0;
    return state;
}
