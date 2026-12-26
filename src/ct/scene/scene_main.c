/* The scene program's start and main loop. */
#include "ct.h"

enum {
    SCENE_MASK = 0x1F,          /* the scene's number, bits 0 to 4 */
    NO_MUSIC = 0x20,            /* bit 5: the scene leaves the music alone */
    KEEP_PICTURE = 0x80,        /* bit 7: the picture stays until the scene is ready */
    LIGHT_OFF = 0x80,
    IN_VBLANK = 0x80,
    PRODUCT_TO_RAM = 0x3480,    /* a transfer from the matrix product's register to work RAM */
    START_TRANSFER = 0x80,
    HIGH_TABLE = 0x0900,
    SOUND_FADE = 0x81
};

/* Both bytes of a register that takes them one after the other. */
static void write_twice(u32 reg, u8 value)
{
    wr8(reg, value);
    wr8(reg, value);
}

/* Fills work RAM with the matrix product's low byte, the quickest way to clear it. */
static void fill_ram(u16 from, u16 count)
{
    wr16(A1T7L, from);
    wr16(DAS7L, count);
    wr8(MDMAEN, START_TRANSFER);
}

/*
 * @routine 7E:3000 SceneRun
 * WHAT IT DOES: Runs a scene from its first frame to its last and then goes back to the game.
 * HOW: Clears what the scenes use, sets the scene up through a table of sixteen, waits for the vertical
 * blank, does a first frame's work and lets the frame interrupt go. All the rest is done by the interrupt's
 * tasks, while the loop here only calls the scene's own steady work, whose address the scene has written into
 * the loop, until the end mark is set. Then the light goes off, the music is stopped and the field starts
 * anew.
 * WAITS: for the vertical blank at the start, and until the scene's tasks set the end mark.
 * Entry: the scene's number and flags in work RAM. Exit: none.
 */
void SceneRun(void)
{
    u16 high, index;
    bool carry;

    high = SceneClearAll();
    index = W(HI(high), (rd8(scene_number) & SCENE_MASK) << 1);
    SceneSetUp(index, false);
    SceneSendColours();
    SceneWaitForBlank();
    carry = SceneFrameWork();
    wr8(NMITIMEN, 0xA1);
    wr16(scene_over_or_bank_start, 0);
    wr16(scene_paused, 0);
    do {
        carry = SceneSteadyWork(rd16(main_loop_routine), carry);
    } while (rd16(scene_over_or_bank_start) == 0);
    wr8(NMITIMEN, 0);
    wr8(HDMAEN, 0);
    wr8(INIDISP, LIGHT_OFF);
    (void)SceneStopSound(carry);
    FieldEnter();
}

/*
 * @routine 7E:3063 SceneClearAll
 * WHAT IT DOES: Puts work RAM and the picture registers in order before a scene is set up.
 * HOW: Clears the scenes' marks one by one and the rest of low work RAM by transfers from the matrix product,
 * which is made 0 for it. A scene that keeps the old picture standing stops there and leaves the list of
 * sprites' high bits alone too. For the others the music is stopped, unless it is to stay, all sprites are
 * moved off the screen, the light goes off and every register of the picture unit is set to 0.
 * WAITS: for the sound program, by the routine that stops the music.
 * Entry: the scene's number and flags in work RAM. Exit: 0.
 */
u16 SceneClearAll(void)
{
    static const u32 marks[] = {
        scene_result, scene_result_marks, scene_can_pause, scene_paused, pause_button_down,
            scene_can_pause + 1, scene_paused + 1,
        pause_button_down + 1, reset_by_buttons_off, scene_without_sound, screen_brightness,
            line_table_channels, colours_steps_left
    };

    wr8(scene_fade_frames, 4);
    wr8(scene_fade_frames + 1, 4);
    for (int i = 0; i < 13; i++) {
        wr8(marks[i], 0);
    }
    write_twice(M7A, 4);
    write_twice(M7B, 0);
    wr16(DMAP7, PRODUCT_TO_RAM);
    wr16(A1T7L, 0);
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0100);
    wr8(MDMAEN, START_TRANSFER);
    if (rd8(scene_number) & KEEP_PICTURE) {
        fill_ram(0x0920, 0x14E0);
        return 0;
    }
    fill_ram(HIGH_TABLE, 0x1500);
    if ((rd8(scene_number) & NO_MUSIC) == 0) {
        wr8(scene_music, 0);
        (void)SceneStopSound(false);
    }
    SceneHideSprites();
    wr16(sprite_bits_next, HIGH_TABLE);
    wr8(INIDISP, LIGHT_OFF);
    wr8(OBSEL, 0x02);
    wr8(COLDATA, 0xE0);
    wr16(OAMADDL, 0);
    wr8(BGMODE, 0);
    wr8(MOSAIC, 0);
    wr16(BG1SC, 0);
    wr16(BG3SC, 0);
    wr16(BG12NBA, 0);
    write_twice(BG1HOFS, 0);
    write_twice(BG1VOFS, 0);
    write_twice(BG2HOFS, 0);
    write_twice(BG2VOFS, 0);
    write_twice(BG3HOFS, 0);
    write_twice(BG3VOFS, 0);
    write_twice(BG4HOFS, 0);
    write_twice(BG4VOFS, 0);
    wr8(VMAIN, 0);
    wr8(M7SEL, 0);
    write_twice(M7A, 0);
    write_twice(M7B, 0);
    write_twice(M7C, 0);
    write_twice(M7D, 0);
    write_twice(M7X, 0);
    wr8(M7Y, 0);
    wr16(M7Y, 0);
    wr16(W12SEL, 0);
    wr8(WOBJSEL, 0);
    wr16(WH0, 0);
    wr16(WH2, 0);
    wr16(WBGLOG, 0);
    wr16(TM, 0);
    wr16(TMW, 0);
    wr16(CGWSEL, 0);
    wr16(COLDATA, 0);
    SceneDoNothing();
    return 0;
}

/*
 * @routine 7E:3176 SceneDoNothing
 * WHAT IT DOES: Stands where a scene has no steady work of its own.
 * HOW: It only returns. The main loop calls it until a scene writes another address there.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneDoNothing(void)
{
}

/*
 * @routine 7E:3177 SceneStopSound
 * WHAT IT DOES: Silences music and sounds, unless the scene is to leave them alone.
 * HOW: Five commands to the sound program, one after the other; the last sets the volume's fade back.
 * WAITS: for the sound program to take each of them.
 * Entry: carry handed through if nothing is done. Exit: the last carry.
 */
bool SceneStopSound(bool carry)
{
    if (rd8(scene_number) & NO_MUSIC) {
        SceneDoNothing();
        return carry;
    }
    wr8(sound_value_2, 0);
    wr16(sound_command, 0x0085);
    (void)SceneSoundDirect();
    wr8(sound_command, 0x89);
    (void)SceneSoundDirect();
    wr8(sound_command, 0xF2);
    (void)SceneSoundDirect();
    wr8(sound_value_1, 0x01);
    (void)SceneSoundDirect();
    wr16(sound_value_1, 0xFF00);
    wr8(sound_command, SOUND_FADE);
    return SceneSoundDirect().c;
}

/*
 * @routine 7E:31B0 SceneWaitForBlank
 * WHAT IT DOES: Waits for the start of a vertical blank.
 * HOW: Lets one that is going on end first.
 * WAITS: the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneWaitForBlank(void)
{
    while (rd8(HVBJOY) & IN_VBLANK) {
    }
    while ((rd8(HVBJOY) & IN_VBLANK) == 0) {
    }
}
