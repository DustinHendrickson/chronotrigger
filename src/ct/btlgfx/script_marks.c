/*
 * The animation scripts' commands that show and hide figures and sprites, set what is drawn in front of
 * what, and stop the scenery's colours.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,           /* the part of a script that is for all targets at once */
    FIRST_SPRITE = 8,           /* the parts from here on are for sprites */
    SPRITES = 8,
    AWAY = 0x80,                /* a fighter who is out of the picture and cannot be aimed at */
    BEFORE_FIGURE = 0x80,
    BEHIND_FIGURE = 0x40,
    FIGHTERS = 11
};

/* Goes on to the byte so far behind the command's first one. */
static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/* The fighter a part of the script is for. */
static u16 fighter_of(u16 high, u8 part)
{
    return W(HI(high), rd8(action_fighters + W(HI(high), part)));
}

/* Puts the working byte into a fighter's mark, beside the bits that are to stay. */
static void set_mark(u32 mark, u8 stay)
{
    u8 value = rd8(mark) & stay;

    wr8(mark, value | rd8(gfx_work_11));
}

/*
 * @routine C1:5806 BattleGfxScriptInFront
 * WHAT IT DOES: The script's command that draws a fighter, or all targets, in front of everybody else.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptInFront(u16 a)
{
    wr8(gfx_work_11, 1);
    return BattleGfxScriptSetInFront(a);
}

/*
 * @routine C1:580A BattleGfxScriptSetInFront
 * WHAT IT DOES: Sets or takes away the mark of a figure that is drawn in front of everybody.
 * HOW: The mark's top bit has another meaning and stays. For a sprite it does nothing.
 * WAITS: no.
 * Entry: A's high byte; the mark in the working byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSetInFront(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            set_mark(fighter_in_front + fighter, 0x80);
        }
    } else if (part < FIRST_SPRITE) {
        set_mark(fighter_in_front + fighter_of(high, part), 0x80);
    }
    return advance(high, 1);
}

/*
 * @routine C1:5840 BattleGfxScriptInRow
 * WHAT IT DOES: The script's command that draws a fighter, or all targets, by their place again: who
 * stands further down is in front.
 * HOW: Takes the mark away.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptInRow(u16 a)
{
    wr8(gfx_work_11, 0);
    return BattleGfxScriptSetInFront(a);
}

/*
 * @routine C1:5844 BattleGfxScriptHide
 * WHAT IT DOES: The script's command that makes a fighter, or all targets, vanish from the picture.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptHide(u16 a)
{
    wr8(gfx_work_11, 1);
    return BattleGfxScriptSetHidden(a);
}

/*
 * @routine C1:5848 BattleGfxScriptSetHidden
 * WHAT IT DOES: Sets or takes away the mark of a figure that is not drawn.
 * HOW: The top bit, which also keeps a fighter from being aimed at, stays for targets, but is lost for a
 * single fighter. For a sprite the command does nothing.
 * WAITS: no.
 * Entry: A's high byte; the mark in the working byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSetHidden(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            set_mark(fighter_hidden + fighter, 0x80);
        }
    } else if (part < FIRST_SPRITE) {
        u16 fighter = fighter_of(high, part);

        wr8(fighter_hidden + fighter, rd8(gfx_work_11));
    }
    return advance(high, 1);
}

/*
 * @routine C1:5879 BattleGfxScriptUnhide
 * WHAT IT DOES: The script's command that shows a fighter, or all targets, again.
 * HOW: Takes the mark away.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptUnhide(u16 a)
{
    wr8(gfx_work_11, 0);
    return BattleGfxScriptSetHidden(a);
}

/*
 * @routine C1:587D BattleGfxScriptClearShift
 * WHAT IT DOES: The script's command that draws a fighter, or all targets, exactly at their place again.
 * HOW: Clears what is added to the place across and down. For a sprite it does nothing.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptClearShift(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            wr8(fighter_shift_x + fighter, 0);
            wr8(fighter_shift_y + fighter, 0);
        }
    } else if (part < FIRST_SPRITE) {
        u16 fighter = fighter_of(high, part);

        wr8(fighter_shift_x + fighter, 0);
        wr8(fighter_shift_y + fighter, 0);
    }
    return advance(high, 1);
}

/*
 * @routine C1:58AB BattleGfxScriptAppear
 * WHAT IT DOES: The script's command that brings a fighter, or all targets, into the battle.
 * HOW: Counts the mark that he is there up, and takes the one away that he is not to take part. For a
 * sprite it does nothing. The next command is run at once.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptAppear(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            inc8(fighter_present + fighter);
            wr8(fighter_is_out + fighter, 0);
        }
    } else if (part < FIRST_SPRITE) {
        u16 fighter = fighter_of(high, part);

        inc8(fighter_present + fighter);
        wr8(fighter_is_out + fighter, 0);
    }
    inc8(script_run_on);
    return advance(high, 1);
}

/*
 * @routine C1:58DC BattleGfxScriptStopSceneryColours
 * WHAT IT DOES: The script's command that stops the scenery's own colour loops.
 * HOW: Sets a mark for the frame's work.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptStopSceneryColours(u16 a)
{
    wr8(hold_colour_cycles, 1);
    return advance(a, 1);
}

/*
 * @routine C1:58E4 BattleGfxScriptStartSceneryColours
 * WHAT IT DOES: The script's command that lets the scenery's colour loops go on.
 * HOW: Takes the mark away.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptStartSceneryColours(u16 a)
{
    wr8(hold_colour_cycles, 0);
    return advance(a, 1);
}

/*
 * @routine C1:5CF1 BattleGfxScriptComeBack
 * WHAT IT DOES: The script's command that puts a fighter back into the picture so that he can be aimed at.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptComeBack(u16 a)
{
    wr8(gfx_work_11, 0);
    return BattleGfxScriptSetAway(a);
}

/*
 * @routine C1:5CF3 BattleGfxScriptSetAway
 * WHAT IT DOES: Sets or takes away the top bit of a fighter's mark: he is out of the picture and cannot
 * be aimed at.
 * HOW: Only for a single fighter; for all targets and for sprites it does nothing.
 * WAITS: no.
 * Entry: A's high byte; the bit in the working byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSetAway(u16 a)
{
    u8 part = rd8(anim_script_slot);

    if (part < TARGETS_PART) {
        set_mark(fighter_hidden + fighter_of(a, part), 0x7F);
    }
    return advance(a, 1);
}

/*
 * @routine C1:5D12 BattleGfxScriptGoAway
 * WHAT IT DOES: The script's command that takes a fighter out of the picture so that he cannot be aimed at.
 * HOW: Sets the top bit of his mark.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptGoAway(u16 a)
{
    wr8(gfx_work_11, AWAY);
    return BattleGfxScriptSetAway(a);
}

/*
 * @routine C1:5FA5 BattleGfxScriptShowAllSprites
 * WHAT IT DOES: The script's command that shows all eight sprites of the effect.
 * HOW: Counts each one's mark up.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptShowAllSprites(u16 a)
{
    for (u16 left = SPRITES; left != 0; left--) {
        inc8(sprite_shown + left - 1);
    }
    return advance(a, 1);
}

/*
 * @routine C1:5FB3 BattleGfxScriptHideAllSprites
 * WHAT IT DOES: The script's command that hides all eight sprites of the effect.
 * HOW: Clears each one's mark.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptHideAllSprites(u16 a)
{
    for (u16 left = SPRITES; left != 0; left--) {
        wr8(sprite_shown + left - 1, 0);
    }
    return advance(a, 1);
}

/*
 * @routine C1:5FC1 BattleGfxScriptShowSprite
 * WHAT IT DOES: The script's command that shows the sprite this part of the script is for.
 * HOW: Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptShowSprite(u16 a)
{
    wr8(gfx_work_11, 0);
    return BattleGfxScriptCountSpriteShown(a);
}

/*
 * @routine C1:5FC3 BattleGfxScriptCountSpriteShown
 * WHAT IT DOES: Counts the mark up by which a sprite is shown.
 * HOW: The working byte is 0 when it is the command itself, which then moves the script on. Playing an
 * animation once calls it too and stays at its own command.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptCountSpriteShown(u16 a)
{
    u16 sprite = rd16(script_sprite);

    inc8(sprite_shown + sprite);
    if (rd8(gfx_work_11) != 0) {
        return a;
    }
    return advance(a, 1);
}

/*
 * @routine C1:5FD3 BattleGfxScriptHideSprite
 * WHAT IT DOES: The script's command that hides the sprite this part of the script is for.
 * HOW: Clears its mark.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptHideSprite(u16 a)
{
    wr8(sprite_shown + rd16(script_sprite), 0);
    return advance(a, 1);
}

/*
 * @routine C1:6059 BattleGfxScriptSpriteBefore
 * WHAT IT DOES: The script's command that draws the effect's sprite in front of a certain fighter.
 * HOW: Runs on into the common part. The operand names one of the action's fighters.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSpriteBefore(u16 a, u16 y)
{
    wr8(gfx_work_11, BEFORE_FIGURE);
    return BattleGfxScriptSpriteWith(a, y);
}

/*
 * @routine C1:605F BattleGfxScriptSpriteBehind
 * WHAT IT DOES: The script's command that draws the effect's sprite behind a certain fighter.
 * HOW: Runs on into the common part. The operand names one of the action's fighters.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSpriteBehind(u16 a, u16 y)
{
    wr8(gfx_work_11, BEHIND_FIGURE);
    return BattleGfxScriptSpriteWith(a, y);
}

/*
 * @routine C1:6063 BattleGfxScriptSpriteWith
 * WHAT IT DOES: Ties a sprite of the effect to a fighter for the order in which things are drawn.
 * HOW: There is a table with a row of eleven fighters for each of the eight sprites. The sprite's number
 * goes to the fighter's place in it, with a bit for before or behind. An older entry of the
 * sprite is not taken out.
 * WAITS: no.
 * Entry: A's high byte, the command's offset; the bit in the working byte. Exit: A's high byte.
 */
u16 BattleGfxScriptSpriteWith(u16 a, u16 y)
{
    u16 high = a;
    u16 who = W(HI(high), script_byte((u16)(y + 1)));
    u8 sprite, place;

    wr8(gfx_work_1, rd8(action_fighters + who));
    sprite = rd8(script_sprite);
    wr8(byte_factor_1, sprite);
    wr8(sprite_order_fighter + W(HI(high), sprite), rd8(gfx_work_1));
    wr8(byte_factor_2, FIGHTERS);
    high = BattleGfxMultiply();
    place = rd8(byte_product);
    place = (u8)(place + rd8(gfx_work_1));
    sprite = rd8(script_sprite) & 0x3F;
    wr8(sprite_order_marks + W(HI(high), place), sprite | rd8(gfx_work_11));
    return advance(high, 2);
}
