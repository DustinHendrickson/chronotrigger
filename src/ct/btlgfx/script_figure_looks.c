/*
 * Battle animation scripts: the commands that change how fighters look while they stand or
 * move: the row of after-images, the shift up or down, the shaking, and what is done with a
 * figure when it leaves the battle.
 */
#include "ct.h"

/*
 * Script 0 to 3 are for one fighter of the action, script 4 for all the targets together, and
 * scripts 8 to 15 for the effect sprites 0 to 7, which most of these commands leave alone.
 * `high` is the accumulator's upper half, which the bytes read into the lower half leave alone
 * and which is part of the indexes.
 */
enum { SCRIPT_TARGETS = 4, SCRIPT_SPRITES = 8, MOTION_SHAKE = 6 };

/* The command's operand. */
static u8 operand(u16 y, u16 n)
{
    return rd8(rd24(anim_script_pointer) + (u16)(y + n));
}

/* Gives a fighter its after-images: all four start where it stands. */
static void set_after_images(u16 who)
{
    u8 place;

    wr8(after_image_delay + who, rd8(gfx_work_1));
    wr8(after_image_second_delay + who, rd8(gfx_work_1 + 1));
    wr8(after_image_countdown + who, 1);
    wr8(after_image_second_countdown + who, 1);
    place = rd8(fighter_x + who);
    wr8(after_image_1_x + who, place);
    wr8(after_image_2_x + who, place);
    wr8(after_image_3_x + who, place);
    wr8(after_image_4_x + who, place);
    place = rd8(fighter_y + who);
    wr8(after_image_1_y + who, place);
    wr8(after_image_2_y + who, place);
    wr8(after_image_3_y + who, place);
    wr8(after_image_4_y + who, place);
    wr8(after_image_mark + who, rd8(script_command_mode));
}

/*
 * @routine C1:691B BattleGfxScriptAfterImages
 * WHAT IT DOES: Animation command: a fighter draws after-images behind it. Operands: how many
 * frames pass between two of them, and a second number of which only the start is noted.
 * HOW: Reads the operands, sets the mark to 3 and goes on with what is shared with the command
 * that ends them.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptAfterImages(u16 a, u16 y)
{
    wr8(gfx_work_1, operand(y, 1));
    wr8(gfx_work_1 + 1, operand(y, 2));
    wr8(gfx_work_11, 3);
    wr8(script_command_mode, 3);
    return BattleGfxScriptSetAfterImages(a);
}

/*
 * @routine C1:692B BattleGfxScriptSetAfterImages
 * WHAT IT DOES: Starts or ends the after-images of one fighter or of all the targets.
 * HOW: Puts the four places where the images are drawn on the fighter's own place, sets the
 * countdowns to 1 and the mark last. Effect sprites have none.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptSetAfterImages(u16 a)
{
    u16 high = a & 0xFF00;
    u8 slot = rd8(anim_script_slot);

    if (slot < SCRIPT_TARGETS) {
        set_after_images(high | rd8(action_fighters + (high | slot)));
    } else if (slot < SCRIPT_SPRITES) {
        u8 who;
        u16 i;

        high = 0;
        for (i = 0; (who = rd8(action_targets + i)) < 0x80; i++) {
            set_after_images(who);
        }
    }
    return BattleGfxScriptAdvance(high | rd8(gfx_work_11));
}

/*
 * @routine C1:69BA BattleGfxScriptAfterImagesEnd
 * WHAT IT DOES: Animation command: the fighter's after-images end.
 * HOW: As when they start, with the mark at 0; the numbers written with it are what the scratch
 * bytes happen to hold.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptAfterImagesEnd(u16 a)
{
    wr8(gfx_work_11, 1);
    wr8(script_command_mode, 0);
    return BattleGfxScriptSetAfterImages(a);
}

/*
 * @routine C1:6F9A BattleGfxScriptShiftDown
 * WHAT IT DOES: Animation command: the fighter is drawn further and further up or down until it
 * is so many dots from its place. Operands: the shift to end at, and what is added a frame.
 * HOW: Reads the operands and goes on with what is shared with the command that ends at 0.
 * WAITS: no; the script itself stays on the command until the shift is reached.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptShiftDown(u16 a, u16 y)
{
    wr8(gfx_work_1, operand(y, 1));
    wr8(gfx_work_1 + 1, operand(y, 2));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptShiftTo(a);
}

/* One frame of the shift. Is the fighter there? */
static bool shift_step(u16 who)
{
    u8 shift = rd8(fighter_shift_y + who);

    if (shift == rd8(gfx_work_1)) {
        return true;
    }
    wr8(fighter_shift_y + who, (u8)(shift + rd8(gfx_work_1 + 1)));
    return false;
}

/*
 * @routine C1:6FA8 BattleGfxScriptShiftTo
 * WHAT IT DOES: Moves the shift up or down of one fighter, or of all the targets, one frame
 * further, and lets the script go on when it is reached.
 * HOW: Compared for being equal only, so the sum must meet the end exactly. The targets are
 * gone through until one is there: then the script goes on, whether or not the others are.
 * WAITS: no; the script itself stays on the command until the shift is reached.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptShiftTo(u16 a)
{
    u16 high = a & 0xFF00;
    u16 slot = rd16(anim_script_slot);
    bool there = true;

    if (slot < SCRIPT_SPRITES) {
        if (slot != SCRIPT_TARGETS) {
            there = shift_step(high | rd8(action_fighters + slot));
        } else {
            u8 who;
            u16 i;

            high = 0;
            there = false;
            for (i = 0; !there && (who = rd8(action_targets + i)) < 0x80; i++) {
                there = shift_step(who);
            }
        }
    }
    if (!there) {
        return BattleGfxScriptAdvance(0);
    }
    return BattleGfxScriptAdvance(high | rd8(gfx_work_11));
}

/*
 * @routine C1:6FEF BattleGfxScriptShiftBack
 * WHAT IT DOES: Animation command: the fighter's shift up or down goes back to nothing.
 * Operand: what is added a frame.
 * HOW: The same as the command that shifts, with 0 as the end.
 * WAITS: no; the script itself stays on the command until the shift is gone.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptShiftBack(u16 a, u16 y)
{
    wr8(gfx_work_1 + 1, operand(y, 1));
    wr8(gfx_work_1, 0);
    wr8(gfx_work_11, 2);
    return BattleGfxScriptShiftTo(a);
}

/*
 * @routine C1:6FFC BattleGfxScriptFigureMarkAdd
 * WHAT IT DOES: Animation command: adds 1 to a mark of the fighter. Nothing in the game reads
 * the mark, so the command does nothing that can be seen.
 * HOW: For the targets together it goes through the fighters of the action from the second on,
 * not through the list of targets as the other commands do.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptFigureMarkAdd(u16 a)
{
    u16 high = a & 0xFF00;
    u16 slot = rd16(anim_script_slot);

    if (slot < SCRIPT_SPRITES) {
        if (slot != SCRIPT_TARGETS) {
            inc8(fighter_unread_mark + (high | rd8(action_fighters + slot)));
        } else {
            u8 who;
            u16 i;

            high = 0;
            for (i = 0; (who = rd8(action_fighters + 1 + i)) < 0x80; i++) {
                inc8(fighter_unread_mark + who);
            }
        }
    }
    return BattleGfxScriptAdvance(high | 1);
}

/*
 * @routine C1:702B BattleGfxScriptFigureMarkClear
 * WHAT IT DOES: Animation command: sets the same mark of the fighter back to 0.
 * HOW: Goes through the same fighters as the command that adds to it.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes. Exit: a, its high byte 0.
 */
u16 BattleGfxScriptFigureMarkClear(u16 a)
{
    u16 high = a & 0xFF00;
    u16 slot = rd16(anim_script_slot);

    if (slot < SCRIPT_SPRITES) {
        if (slot != SCRIPT_TARGETS) {
            wr8(fighter_unread_mark + (high | rd8(action_fighters + slot)), 0);
        } else {
            u8 who;
            u16 i;

            high = 0;
            for (i = 0; (who = rd8(action_fighters + 1 + i)) < 0x80; i++) {
                wr8(fighter_unread_mark + who, 0);
            }
        }
    }
    return BattleGfxScriptAdvance(high | 1);
}

/* Starts a fighter shaking. */
static void start_shake(u16 who)
{
    wr8(fighter_shake_width + who, rd8(gfx_work_1));
    wr8(fighter_shake_delay + who, rd8(gfx_work_2));
    wr8(fighter_shake_frames + who, rd8(gfx_work_3));
    wr8(fighter_shake_countdown + who, 1);
    wr8(fighter_shake_side + who, 1);
    wr8(fighter_step_delay + who, 1);
    wr8(fighter_step_countdown + who, 1);
    wr8(fighter_motion + who, MOTION_SHAKE);
    wr8(fighter_moving + who, 1);
}

/*
 * @routine C1:74B4 BattleGfxScriptShake
 * WHAT IT DOES: Animation command: the fighter shakes to and fro along the way it is heading.
 * Operands: how far, how many frames between two changes, how many frames in all. The script
 * goes on at once.
 * HOW: Notes the numbers and sets the motion; the frame work does the shaking and ends it.
 * Effect sprites do not shake.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptShake(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    u8 slot;

    wr8(gfx_work_1, operand(y, 1));
    wr8(gfx_work_2, operand(y, 2));
    wr8(gfx_work_3, (u8)(operand(y, 3) + 1));
    slot = rd8(anim_script_slot);
    if (slot < SCRIPT_SPRITES) {
        if (slot != SCRIPT_TARGETS) {
            start_shake(high | rd8(action_fighters + (high | slot)));
        } else {
            u8 who;
            u16 i;

            high = 0;
            for (i = 0; (who = rd8(action_targets + i)) < 0x80; i++) {
                start_shake(who);
            }
        }
    }
    return BattleGfxScriptAdvance(high | 4);
}

/*
 * @routine C1:753A BattleGfxScriptSetPriority
 * WHAT IT DOES: Animation command: sets the sprite priority of the figure, that is before or
 * behind which layers it is drawn. A beaten enemy whose value is 0 does not dissolve.
 * HOW: Writes the operand to the priority of the fighter, of each of the targets, or of the
 * effect sprite.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptSetPriority(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    u8 slot;

    wr8(gfx_work_1, operand(y, 1));
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);

        wr8(sprite_priorities + sprite, rd8(gfx_work_1));
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        wr8(battler_priorities + who, rd8(gfx_work_1));
    } else {
        u8 who;
        u16 i;

        high = 0;
        for (i = 0; (who = rd8(action_targets + i)) < 0x80; i++) {
            wr8(battler_priorities + who, rd8(gfx_work_1));
        }
    }
    return BattleGfxScriptAdvance(high | 2);
}

/*
 * @routine C1:7579 BattleGfxScriptResetPriority
 * WHAT IT DOES: Animation command: sets the figure's sprite priority back to what it was when
 * the battle began.
 * HOW: Copies the priority noted at the start of the battle. The byte after the command is read
 * and noted but not used; it is the next command.
 * WAITS: no.
 * Entry: a, its high byte is part of the indexes; y, the place of the command in the script.
 * Exit: a, its high byte 0.
 */
u16 BattleGfxScriptResetPriority(u16 a, u16 y)
{
    u16 high = a & 0xFF00;
    u8 slot;

    wr8(gfx_work_1, operand(y, 1));
    slot = rd8(anim_script_slot);
    if (slot >= SCRIPT_SPRITES) {
        u16 sprite = rd16(script_sprite);

        wr8(sprite_priorities + sprite, rd8(sprite_usual_priorities + sprite));
    } else if (slot != SCRIPT_TARGETS) {
        u16 who = high | rd8(action_fighters + (high | slot));

        wr8(battler_priorities + who, rd8(battler_usual_priorities + who));
    } else {
        u8 who;
        u16 i;

        high = 0;
        for (i = 0; (who = rd8(action_targets + i)) < 0x80; i++) {
            wr8(battler_priorities + who, rd8(battler_usual_priorities + who));
        }
    }
    return BattleGfxScriptAdvance(high | 1);
}
