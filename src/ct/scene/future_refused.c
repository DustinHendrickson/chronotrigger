/* The scene in which the future refused to change: its set-up, the lights that glimmer in it, the slow change
   of its colours, and how a button leaves it. */
#include "ct.h"

enum {
    LIGHTS = 0x0C00,            /* 24 lights of 8 bytes: column, line, wait, stage, frames left of it */
    LIGHTS_END = 0x0CC0,
    LIGHT_BYTES = 8,
    COLUMN = 0,
    LINE = 1,
    WAIT = 2,
    STAGE = 3,
    STAGE_FRAMES = 4,
    STAGES = 10,
    FRAMES_A_STAGE = 4,
    TASK_FADE_OUT = 0x3495,
    TASK_START_GAME_OVER = VER(0x63F5, 0x6385)
};

/*
 * @routine 7E:6248 SceneFutureSetUp
 * WHAT IT DOES: Sets up the scene of the lost future: pictures, maps, several sets of colours, the object's
 * script, the lights and the screen's layers.
 * HOW: One scene number has a script of its own, the other numbers share one. The packed pieces are the same
 * in both versions but stand elsewhere in the list of them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFutureSetUp(void)
{
    enum {
        SMALL_TILES = 0x0080,
        OTHER = 8,
        SCRIPT_USUAL = VER(0x633D, 0x62CD),
        SCRIPT_OTHER = VER(0x63A6, 0x6336)
    };
    struct r_a16_y16 copied;
    struct r_a8_y16_c ran;

    wr8(VMAIN, 0x80);
    SceneUnpackToHighRam();
    wr16(VMADDL, 0x4000);
    SceneUnpack(VER(0x63, 0x66));
    SceneSendWidenedTiles(SMALL_TILES);
    wr16(VMADDL, 0x4800);
    SceneUnpack(VER(0x5D, 0x60));
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    SceneSendUnpacked();
    SceneUnpack(0xCF);
    wr16(VMADDL, 0x5000);
    SceneSendUnpacked();
    wr16(VMADDL, 0x7000);
    SceneUnpack(VER(0xB1, 0x54));
    SceneSendUnpacked();

    wr8(unpack_target_high + 1, 0);
    wr8(scene_scratch + 1, 0);
    wr16(unpack_target, 0x2020);
    SceneUnpack(VER(0x54, 0x57));
    wr16(unpack_target, VER(0xB574, 0xB48C));
    SceneUnpack(VER(0x57, 0x5A));
    wr16(unpack_target, VER(0xB774, 0xB68C));
    SceneUnpack(VER(0x5A, 0x5D));
    SceneSetLetterColors();
    wr16(unpack_target, 0x21C0);
    SceneUnpack(VER(0x60, 0x63));

    wr16(object_a_script, (rd16(scene_number) & 0x000F) == OTHER ? SCRIPT_OTHER : SCRIPT_USUAL);
    copied = SceneCopyColours();
    ran = SceneObjectA(copied.y);
    SceneLightsStart(ran.c);
    FieldClearPaletteSlotsEntry();
    wr8(BGMODE, 0x03);
    wr8(BG1SC, 0x70);
    wr8(BG12NBA, 0x05);
    wr8(BG1HOFS, 0xB8);
    wr8(BG1HOFS, 0xFF);
    wr8(BG1VOFS, 0xCC);
    wr8(BG1VOFS, 0xFF);
    wr16(CGWSEL, 0x0102);
    wr16(TM, 0x1001);
    wr16(TMW, 0x1F1F);
    wr16(frames_until_restart, 0x0080);
}

/*
 * @routine 7E:63D5 SceneFutureWaitForButton
 * WHAT IT DOES: A frame task: any button ends the scene of the lost future.
 * HOW: The music is told to fade, the picture's fade starts as a task of its own, and this task becomes the
 * one that counts down to the game's restart.
 * WAITS: only for the sound program to take the order.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
 */
struct r_y16_drop SceneFutureWaitForButton(u16 y, u16 s1)
{
    enum { FADE_MUSIC = 0x0081, FADE_TIME = 0x0040 };

    if (rd16(pad_buttons) == 0) {
        SceneFutureNothing();
        return (struct r_y16_drop){ y, false };
    }
    wr16(sound_command, FADE_MUSIC);
    wr16(sound_value_1, FADE_TIME);
    SceneSoundDirect();
    SceneAddFrameTask(TASK_FADE_OUT);
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_START_GAME_OVER, y, s1), true };
}

/*
 * @routine 7E:63F4 SceneFutureNothing
 * WHAT IT DOES: Nothing: the way out for two tasks that have nothing to do in this frame.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFutureNothing(void)
{
}

/*
 * @routine 7E:63F5 SceneFutureRestart
 * WHAT IT DOES: A frame task: counts down while the scene of the lost future fades, and then starts the game
 * over.
 * HOW: After 128 frames it jumps to the program's start and does not come back.
 * WAITS: no.
 * Entry: y is handed to the program's start. Exit: nothing.
 */
void SceneFutureRestart(u8 y)
{
    if (dec16(frames_until_restart) != 0) {
        SceneFutureNothing();
        return;
    }
    SystemReset(y);
}

/*
 * @routine 7E:63FE SceneFutureColoursOne
 * WHAT IT DOES: Called by the object's script: starts the slow change to the second set of the scene's
 * colours.
 * HOW: Hands their place on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFutureColoursOne(void)
{
    SceneFutureColoursStart(VER(0xB7B4, 0xB6CC));
}

/*
 * @routine 7E:6403 SceneFutureColoursTwo
 * WHAT IT DOES: Called by the object's script: starts the slow change to the first set of the scene's
 * colours.
 * HOW: Hands their place on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFutureColoursTwo(void)
{
    SceneFutureColoursStart(VER(0xB5B4, 0xB4CC));
}

/*
 * @routine 7E:6406 SceneFutureColoursStart
 * WHAT IT DOES: Starts a slow change of 192 colours toward a set of new ones, and sets how fast fades go.
 * HOW: 32 steps, which is every shade a colour has.
 * WAITS: no.
 * Entry: goal where the new colours lie. Exit: nothing.
 */
void SceneFutureColoursStart(u16 goal)
{
    wr16(colours_goal, goal);
    wr16(scene_fade_frames, 0x0808);
    wr16(colours_changing, 0x2240);
    wr16(colours_steps_left, 32);
    wr16(colours_changing_count, 192);
}

/*
 * @routine 7E:6422 SceneFutureColoursSlowly
 * WHAT IT DOES: Called by the object's script: changes to the first set of the scene's colours at half the
 * speed.
 * HOW: The step comes every 32 frames instead of 16, by a change of the number in the task's test.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFutureColoursSlowly(void)
{
    wr16(colours_goal, VER(0xB5B4, 0xB4CC));
    wr16(colours_steps_left, 32);
    wr8(colours_step_mask, 0x1F);
}

/* One of a colour's three parts comes a step nearer to its goal. */
static u16 part_step(u16 goal, u16 shown, u16 part, u16 step)
{
    u16 want, have;

    want = rd16(AT(0x7E, goal)) & part;
    wr16(colour_part_goal, want);
    have = rd16(AT(0x7E, shown)) & part;
    want = rd16(colour_part_goal);
    if (have < want) {
        have = (u16)(have + step);
    } else if (have > want) {
        have = (u16)(have - step);
    }
    return have;
}

/*
 * @routine 7E:6439 SceneColoursApproach
 * WHAT IT DOES: A frame task: brings a stretch of colours one shade nearer to a set of others, until all
 * steps are done.
 * HOW: Every 16th frame, or every 32nd when the test was written over. Red, green and blue each go up or down
 * by one if they differ.
 * WAITS: no.
 * Entry: y is handed on. Exit: y, or the place after the last colour changed.
 */
u16 SceneColoursApproach(u16 y)
{
    enum { RED = 0x001F, GREEN = 0x03E0, BLUE = 0x7C00 };
    u16 goal, colour;
    u8 frame = rd8(frame_count);

    if ((frame & rd8(colours_step_mask)) != 0) {
        return y;
    }
    if (rd8(colours_steps_left) == 0) {
        return y;
    }
    dec8(colours_steps_left);
    goal = rd16(colours_goal);
    y = rd16(colours_changing);
    wr16(colours_to_do, rd16(colours_changing_count));
    do {
        wr16(colour_parts_done, part_step(goal, y, RED, 0x0001));
        colour = part_step(goal, y, GREEN, 0x0020);
        wr16(colour_parts_done, colour | rd16(colour_parts_done));
        colour = part_step(goal, y, BLUE, 0x0400);
        wr16(AT(0x7E, y), colour | rd16(colour_parts_done));
        goal += 2;
        y += 2;
    } while (dec16(colours_to_do) != 0);
    return y;
}

/*
 * @routine 7E:6598 SceneLightsStart
 * WHAT IT DOES: Gives all 24 lights of the scene a place and a time by chance.
 * HOW: Goes through their list.
 * WAITS: no.
 * Entry: c goes into the first sum. Exit: nothing.
 */
void SceneLightsStart(bool c)
{
    u16 light;

    for (light = LIGHTS; light != LIGHTS_END; light += LIGHT_BYTES) {
        SceneLightPlace(light, c);
        c = false;
    }
}

/*
 * @routine 7E:65AE SceneLightPlace
 * WHAT IT DOES: Gives one light a new place by chance, and a wait of 1 to 64 frames before it glimmers.
 * HOW: The column is 64 to 191 and the line 48 to 175. While a certain flag is set, the line is 224, below
 * the picture: no new light is seen then.
 * WAITS: no.
 * Entry: light its place in the list, c goes into the first sum. Exit: the flag.
 */
u16 SceneLightPlace(u16 light, bool c)
{
    enum { OUT_OF_SIGHT = 0xE0 };
    u16 dark;
    u8 value;

    value = add8(SceneRandomByte() & 0x7F, 0x40, &c);
    wr8(AT(0x00, light) + COLUMN, value);
    value = OUT_OF_SIGHT;
    dark = rd16(scene_work_44);
    if (dark == 0) {
        value = add8(SceneRandomByte() & 0x7F, 0x30, &c);
    }
    wr8(AT(0x00, light) + LINE, value);
    wr8(AT(0x00, light) + WAIT, (u8)((SceneRandomByte() & 0x3F) + 1));
    wr8(AT(0x00, light) + STAGE, STAGES);
    wr8(AT(0x00, light) + STAGE_FRAMES, FRAMES_A_STAGE);
    return dark;
}

/*
 * @routine 7E:65DD SceneLightsGlimmer
 * WHAT IT DOES: A frame task: lets the scene's lights glimmer and draws them.
 * HOW: A light waits, then goes through ten pictures of four frames each, and then starts at another place.
 * The picture's number is written into the one sprite description they share.
 * WAITS: no.
 * Entry: y is handed on, c goes into the first light's sum. Exit: y, or what the last light that did
 * something left.
 */
u16 SceneLightsGlimmer(u16 y, bool c)
{
    enum { LIGHT_SPRITE = VER(0x6640, 0x65D0), FIRST_PICTURE = 0x80 };
    u16 light;

    wr16(sprite_offset_x, 0);
    wr16(sprite_offset_y, 0);
    for (light = LIGHTS; light != LIGHTS_END; light += LIGHT_BYTES) {
        u32 at = AT(0x00, light);
        bool shown = false;

        if (rd8(at + WAIT) != 0) {
            dec8(at + WAIT);
        } else {
            dec8(at + STAGE_FRAMES);
            shown = true;
            if (rd8(at + STAGE_FRAMES) == 0) {
                wr8(at + STAGE_FRAMES, FRAMES_A_STAGE);
                dec8(at + STAGE);
                shown = rd8(at + STAGE) != 0;
                if (!shown) {
                    y = SceneLightPlace(light, c);
                }
            }
        }
        if (shown) {
            wr8(sprite_offset_x, rd8(at + COLUMN));
            wr8(sprite_offset_y, rd8(at + LINE));
            wr8(light_sprite, (u8)(STAGES - rd8(at + STAGE)) | FIRST_PICTURE);
            y = SceneDrawPart(LIGHT_SPRITE);
        }
        c = false;
    }
    return y;
}
