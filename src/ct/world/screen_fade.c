/* Fading the world map's picture in and out, and dissolving it into blocks: small objects started
   by scripts. */
#include "ct.h"

/* An object's fields: its slot's address in low work RAM is added. */
enum {
    OBJECT_STATE = world_object_state, OBJECT_FRAMES = world_object_frames,
    OBJECT_SCRIPT = world_object_script, OBJECT_SCRIPT_BANK = world_object_script_bank,
    /* frames for each step, from the script's command */
    OBJECT_STEP_FRAMES = world_look_y_or_script_wait
};

/* The brightness that the vertical blank sets: a number up to 15, and the switch at $1C. */
enum { FULL_BRIGHTNESS = 0x0F, SCREEN_OFF = 0x80 };

/* Which fades are at work. */
enum { FADING_IN = 0x01, FADING_OUT = 0x02 };

/* The size of the blocks is the high half of the mosaic register, the layers the low one. */
enum { BLOCKS = 0xF0, BLOCK_STEP = 0x10, BLOCK_LAYERS = 0x0F };

static struct r_a16_x16_c_z started(u16 bytes, struct r_x16_c object)
{
    return (struct r_a16_x16_c_z){ bytes, object.x, object.c, false };
}

/*
 * @routine C2:158B WorldScriptFadeOut
 * WHAT IT DOES: World script command 40: starts fading the picture out.
 * HOW: Starts an object that takes the frames for each step from this command.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 2 bytes on; x and carry as starting an object leaves
 * them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptFadeOut(void)
{
    return started(2, WorldStartObject(at_WorldFadeOutRun));
}

/*
 * @routine C2:1599 WorldScriptFadeIn
 * WHAT IT DOES: World script command 41: starts fading the picture in.
 * HOW: Starts an object that takes the frames for each step from this command.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 2 bytes on; x and carry as starting an object leaves
 * them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptFadeIn(void)
{
    return started(2, WorldStartObject(at_WorldFadeInRun));
}

/*
 * @routine C2:15A7 WorldScriptIntoBlocks
 * WHAT IT DOES: World script command 42: starts dissolving the picture into blocks.
 * HOW: Starts an object that takes the layers and the frames for each step from this command.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves
 * them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptIntoBlocks(void)
{
    return started(3, WorldStartObject(at_WorldIntoBlocksRun));
}

/*
 * @routine C2:15B5 WorldScriptFromBlocks
 * WHAT IT DOES: World script command 43: starts making the picture clear again out of blocks.
 * HOW: Starts an object that takes the layers and the frames for each step from this command.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves
 * them; zero clear.
 */
struct r_a16_x16_c_z WorldScriptFromBlocks(void)
{
    return started(3, WorldStartObject(at_WorldFromBlocksRun));
}

/*
 * @routine C2:20A2 WorldFadeOutRun
 * WHAT IT DOES: The routine of the object that fades the picture out.
 * HOW: Its state picks one of two routines.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when it is over.
 */
bool WorldFadeOutRun(u16 x)
{
    return WorldScreenFadeOutState((u8)(rd8(OBJECT_STATE + x) << 1));
}

/*
 * @routine C2:20AF WorldFadeOutStart
 * WHAT IT DOES: Starts fading out, or makes the picture dark at once.
 * HOW: If the picture is fading out already this object is over. The frames for each step come
 * from the script's command, at which the slot's script pointer still stands. With 0 the
 * screen goes off right away; the flag for fading out then stays set, an original slip, so
 * later fades do nothing until something else clears it.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFadeOutStart(void)
{
    u16 object;
    u8 frames;

    if (rd8(world_screen_fades) & FADING_OUT) {
        return true;
    }
    set8(world_screen_fades, FADING_OUT);
    object = rd16(world_current_object);
    inc8(OBJECT_STATE + object);
    wr16(world_object_tiles, rd16(OBJECT_SCRIPT + object));
    wr8(world_object_x_fraction, rd8(OBJECT_SCRIPT_BANK + object));
    frames = rd8(rd24(world_object_tiles) + 1);
    if (frames == 0) {
        wr8(world_object_x_speed, SCREEN_OFF);
        wr8(world_screen_blank, 0);
        return true;
    }
    wr8(OBJECT_STEP_FRAMES + object, frames);
    wr8(OBJECT_FRAMES + object, 0);
    return WorldFadeOutStep();
}

/*
 * @routine C2:20DF WorldFadeOutStep
 * WHAT IT DOES: One frame of fading out: after the frames for a step the picture gets darker.
 * HOW: At brightness 0 the screen is switched off and the flag for fading out cleared.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is dark.
 */
bool WorldFadeOutStep(void)
{
    u16 object = rd16(world_current_object);
    u8 frames = rd8(OBJECT_FRAMES + object);

    if (frames < rd8(OBJECT_STEP_FRAMES + object)) {
        return false;
    }
    wr8(OBJECT_FRAMES + object, 0);
    if (rd8(world_screen_blank) != 0 && dec8(world_screen_blank) != 0) {
        return false;
    }
    wr8(world_object_x_speed, SCREEN_OFF);
    clear8(world_screen_fades, FADING_OUT);
    return true;
}

/*
 * @routine C2:2105 WorldFadeInRun
 * WHAT IT DOES: The routine of the object that fades the picture in.
 * HOW: Its state picks one of four routines.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when it is over.
 */
bool WorldFadeInRun(u16 x)
{
    return WorldScreenFadeInState((u8)(rd8(OBJECT_STATE + x) << 1));
}

/*
 * @routine C2:2116 WorldFadeInStart
 * WHAT IT DOES: Starts fading in, or makes the picture fully bright at once.
 * HOW: If any fade is at work this object is over, and it clears the flag for fading in even
 * when that is another one's. The frames for each step come from the script's command. With 0
 * the brightness is full right away and the state goes to the end. A picture that is not
 * dark skips the state that switches the screen on.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFadeInStart(void)
{
    enum { STATE_END = 3 };
    u16 object;
    u8 frames;

    if (rd8(world_screen_fades) != 0) {
        return WorldFadeInEnd();
    }
    set8(world_screen_fades, FADING_IN);
    object = rd16(world_current_object);
    wr16(world_object_tiles, rd16(OBJECT_SCRIPT + object));
    wr8(world_object_x_fraction, rd8(OBJECT_SCRIPT_BANK + object));
    frames = rd8(rd24(world_object_tiles) + 1);
    if (frames == 0) {
        wr8(world_object_x_speed, 0);
        wr8(world_screen_blank, FULL_BRIGHTNESS);
        wr8(OBJECT_STATE + object, STATE_END);
        return false;
    }
    wr8(OBJECT_STEP_FRAMES + object, frames);
    inc8(OBJECT_STATE + object);
    if (rd8(world_screen_blank) != 0) {
        inc8(OBJECT_STATE + object);
    }
    wr8(OBJECT_FRAMES + object, 0);
    return false;
}

/*
 * @routine C2:2152 WorldFadeInScreenOn
 * WHAT IT DOES: The first step of fading in: after the frames for a step the screen is switched
 * on, at the lowest brightness.
 * HOW: Gives up if the picture has begun to fade out.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFadeInScreenOn(void)
{
    u16 object;
    u8 frames;

    if (rd8(world_screen_fades) & FADING_OUT) {
        return WorldFadeInEnd();
    }
    object = rd16(world_current_object);
    frames = rd8(OBJECT_FRAMES + object);
    if (frames >= rd8(OBJECT_STEP_FRAMES + object)) {
        inc8(OBJECT_STATE + object);
        wr8(OBJECT_FRAMES + object, 0);
        wr8(world_object_x_speed, 0);
        inc8(world_screen_blank);
    }
    return false;
}

/*
 * @routine C2:216F WorldFadeInStep
 * WHAT IT DOES: One frame of fading in: after the frames for a step the picture gets brighter.
 * HOW: Gives up if the picture has begun to fade out; is over at full brightness.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFadeInStep(void)
{
    u16 object;
    u8 frames;

    if (rd8(world_screen_fades) & FADING_OUT) {
        return WorldFadeInEnd();
    }
    object = rd16(world_current_object);
    frames = rd8(OBJECT_FRAMES + object);
    if (frames >= rd8(OBJECT_STEP_FRAMES + object)) {
        wr8(OBJECT_FRAMES + object, 0);
        inc8(world_screen_blank);
        if (rd8(world_screen_blank) == FULL_BRIGHTNESS) {
            return WorldFadeInEnd();
        }
    }
    return false;
}

/*
 * @routine C2:218D WorldFadeInEnd
 * WHAT IT DOES: The end of fading in.
 * HOW: Clears the flag for it.
 * WAITS: no.
 * Entry: nothing. Exit: carry set: the object is over.
 */
bool WorldFadeInEnd(void)
{
    clear8(world_screen_fades, FADING_IN);
    return true;
}

/* What both kinds of block objects do first: the layers are added to the mosaic's, and the
   frames for a step come from the script's command. */
static u8 start_blocks(u16 object)
{
    u8 mosaic;

    wr16(world_object_tiles, rd16(OBJECT_SCRIPT + object));
    wr8(world_object_x_fraction, rd8(OBJECT_SCRIPT_BANK + object));
    inc8(OBJECT_STATE + object);
    mosaic = rd8(world_mosaic);
    mosaic |= rd8(rd24(world_object_tiles) + 1);
    wr8(world_mosaic, mosaic);
    return rd8(rd24(world_object_tiles) + 2);
}

/*
 * @routine C2:2194 WorldFromBlocksRun
 * WHAT IT DOES: The routine of the object that makes the picture clear again out of blocks.
 * HOW: Its state picks one of two routines.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFromBlocksRun(void)
{
    u16 object = rd16(world_current_object);

    return WorldFromBlocksState((u16)((rd16(OBJECT_STATE + object) & 0xFF) * 2));
}

/*
 * @routine C2:21A7 WorldFromBlocksStart
 * WHAT IT DOES: Starts shrinking the blocks of the picture, or takes them away at once.
 * HOW: The script's command holds the layers and the frames for each step, 0 for at once.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldFromBlocksStart(void)
{
    u16 object = rd16(world_current_object);
    u8 frames = start_blocks(object);

    if (frames == 0) {
        wr8(world_mosaic, rd8(world_mosaic) & BLOCK_LAYERS);
        return true;
    }
    wr8(OBJECT_STEP_FRAMES + object, frames);
    wr8(OBJECT_FRAMES + object, 0);
    return WorldFromBlocksStep();
}

/*
 * @routine C2:21D6 WorldFromBlocksStep
 * WHAT IT DOES: One frame of the picture getting clear: after the frames for a step the blocks
 * shrink by a pixel.
 * HOW: Takes 1 from the high half of the mosaic register's copy, until it is 0.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when the picture is clear.
 */
bool WorldFromBlocksStep(void)
{
    u16 object = rd16(world_current_object);
    u8 frames = rd8(OBJECT_FRAMES + object);

    if (frames < rd8(OBJECT_STEP_FRAMES + object)) {
        return false;
    }
    wr8(OBJECT_FRAMES + object, 0);
    if ((rd8(world_mosaic) & BLOCKS) == 0) {
        return true;
    }
    wr8(world_mosaic, (u8)(rd8(world_mosaic) - BLOCK_STEP));
    return false;
}

/*
 * @routine C2:21F8 WorldIntoBlocksRun
 * WHAT IT DOES: The routine of the object that dissolves the picture into blocks.
 * HOW: Its state picks one of two routines.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry set when it is over.
 */
bool WorldIntoBlocksRun(u16 x)
{
    return WorldIntoBlocksState((u16)((rd16(OBJECT_STATE + x) & 0xFF) * 2));
}

/*
 * @routine C2:2209 WorldIntoBlocksStart
 * WHAT IT DOES: Starts dissolving the picture into blocks, or does it at once.
 * HOW: The script's command holds the layers and the frames for each step, 0 for at once.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when it is over.
 */
bool WorldIntoBlocksStart(void)
{
    u16 object = rd16(world_current_object);
    u8 frames = start_blocks(object);

    if (frames == 0) {
        wr8(world_mosaic, rd8(world_mosaic) | BLOCKS);
        return true;
    }
    wr8(OBJECT_STEP_FRAMES + object, frames);
    wr8(OBJECT_FRAMES + object, 0);
    return WorldIntoBlocksStep();
}

/*
 * @routine C2:2238 WorldIntoBlocksStep
 * WHAT IT DOES: One frame of the picture dissolving: after the frames for a step the blocks
 * grow by a pixel.
 * HOW: Adds 1 to the high half of the mosaic register's copy, until it is 15.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry set when the blocks are the largest.
 */
bool WorldIntoBlocksStep(void)
{
    u16 object = rd16(world_current_object);
    u8 frames = rd8(OBJECT_FRAMES + object);
    u8 mosaic;

    if (frames < rd8(OBJECT_STEP_FRAMES + object)) {
        return false;
    }
    wr8(OBJECT_FRAMES + object, 0);
    mosaic = (u8)(rd8(world_mosaic) + BLOCK_STEP);
    wr8(world_mosaic, mosaic);
    return (mosaic & BLOCKS) == BLOCKS;
}
