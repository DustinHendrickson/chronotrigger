/*
 * The animation scripts' commands that put figures somewhere at once, keep a place for later, and tie
 * the screen effects' points and the sprites to somebody.
 */
#include "ct.h"

enum {
    TARGETS_PART = 4,
    FIRST_SPRITE = 8,
    FIRST_POINT_SPRITE = 9      /* operand from which on a sprite is named and not a fighter */
};

static u16 advance(u16 high, u8 length)
{
    return BattleGfxScriptAdvance(W(HI(high), length));
}

/* The next command is run in the same frame. */
static u16 advance_at_once(u16 high, u8 length)
{
    inc8(script_run_on);
    return advance(high, length);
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

/*
 * @routine C1:5611 BattleGfxScriptPutAt
 * WHAT IT DOES: The script's command that puts a figure at a given place at once.
 * HOW: The place is the two operands. Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptPutAt(u16 a, u16 y)
{
    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    wr8(gfx_work_1 + 1, script_byte((u16)(y + 2)));
    wr8(gfx_work_11, 3);
    return BattleGfxScriptPut(a);
}

static void put_fighter(u16 fighter)
{
    wr8(fighter_x + fighter, rd8(gfx_work_1));
    wr8(fighter_y + fighter, rd8(gfx_work_1 + 1));
}

/*
 * @routine C1:561F BattleGfxScriptPut
 * WHAT IT DOES: The common part of the commands that put a figure somewhere at once: a fighter, all
 * targets, or a sprite.
 * HOW: Writes the place. A sprite's is a word each way; the high bytes become 0.
 * WAITS: no.
 * Entry: A's high byte; place and length of the command in the working places. Exit: A's high byte.
 */
u16 BattleGfxScriptPut(u16 a)
{
    u16 high = a;
    u8 part = rd8(anim_script_slot);

    if (part >= FIRST_SPRITE) {
        u16 at = W(HI(high), rd8(script_sprite) << 1);

        wr8(sprite_x + at, rd8(gfx_work_1));
        wr8(sprite_x + 1 + at, 0);
        wr8(sprite_y + at, rd8(gfx_work_1 + 1));
        wr8(sprite_y + 1 + at, 0);
    } else if (part == TARGETS_PART) {
        high = 0;
        for (u16 i = 0;; i++) {
            u8 fighter = rd8(action_targets + i);

            if (fighter & 0x80) {
                break;
            }
            put_fighter(fighter);
        }
    } else {
        put_fighter(fighter_of(high, part));
    }
    return advance(high, rd8(gfx_work_11));
}

/*
 * @routine C1:566C BattleGfxScriptPutAtMark
 * WHAT IT DOES: The same, to the place the script has set aside.
 * HOW: The command has no operands.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptPutAtMark(u16 a)
{
    wr8(gfx_work_11, 1);
    wr8(gfx_work_1, rd8(script_memory_x));
    wr8(gfx_work_1 + 1, rd8(script_memory_y));
    return BattleGfxScriptPut(a);
}

/*
 * @routine C1:567D BattleGfxScriptPutAtPoint
 * WHAT IT DOES: The same, to a place named by its number, such as another fighter's.
 * HOW: The operand picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptPutAtPoint(u16 a, u16 y)
{
    u16 high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 1))));

    wr8(gfx_work_1, rd8(script_point_x));
    wr8(gfx_work_1 + 1, rd8(script_point_y));
    wr8(gfx_work_11, 2);
    return BattleGfxScriptPut(high);
}

/*
 * @routine C1:5694 BattleGfxScriptFollow
 * WHAT IT DOES: The script's command that lets a sprite stay with a figure and go where it goes.
 * HOW: The operand names one of the action's fighters, or from 9 on another sprite; that is kept, and
 * the frame's work copies the place. In a part for fighters the command does nothing.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptFollow(u16 a, u16 y)
{
    u8 leader;

    if (rd8(anim_script_slot) >= FIRST_SPRITE) {
        leader = script_byte((u16)(y + 1));
        if (leader < FIRST_POINT_SPRITE) {
            leader = rd8(action_fighters + W(HI(a), leader));
        } else {
            leader = (u8)(leader - FIRST_POINT_SPRITE) | 0x40;
        }
        wr8(sprite_leader + rd16(script_sprite), leader);
    }
    return advance_at_once(a, 2);
}

/*
 * @routine C1:56BB BattleGfxScriptFollowNobody
 * WHAT IT DOES: The script's command that ends a sprite's following.
 * HOW: The operand is the sprite's number.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptFollowNobody(u16 a, u16 y)
{
    wr8(sprite_leader + W(HI(a), script_byte((u16)(y + 1))), 0xFF);
    return advance_at_once(a, 2);
}

/*
 * @routine C1:591A BattleGfxScriptMarkPoint
 * WHAT IT DOES: The script's command that sets a place aside for later commands.
 * HOW: The operand picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptMarkPoint(u16 a, u16 y)
{
    u16 high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 1))));

    wr8(script_memory_x, rd8(script_point_x));
    wr8(script_memory_y, rd8(script_point_y));
    return advance(high, 2);
}

/*
 * @routine C1:59B9 BattleGfxScriptEffectPoint
 * WHAT IT DOES: The six commands of the script that set one of the points the screen effects aim at.
 * HOW: The first four commands and the last two lie apart; both ranges are brought together to 0 to 5.
 * The operand picks one of the ways to find a place.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptEffectPoint(u16 a, u16 y)
{
    u16 high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 1))));
    u8 point = rd8(anim_script_command);
    u16 at;

    point = (u8)(point - (point < 0x45 ? 0x3D : 0x41));
    at = W(HI(high), point << 1);
    wr8(action_points + at, rd8(script_point_x));
    wr8(action_points + 1 + at, rd8(script_point_y));
    return advance_at_once(high, 2);
}

/*
 * @routine C1:5A0C BattleGfxScriptMarkBeside
 * WHAT IT DOES: The script's command that sets aside a place some way from another.
 * HOW: The first operand picks the place, the other two are added to it across and down.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptMarkBeside(u16 a, u16 y)
{
    u16 high;
    u8 place;

    wr8(gfx_work_1, script_byte((u16)(y + 1)));
    wr8(script_memory_x, script_byte((u16)(y + 2)));
    wr8(script_memory_y, script_byte((u16)(y + 3)));
    high = BattleGfxScriptPoint(W(HI(a), rd8(gfx_work_1)));
    place = rd8(script_point_x);
    wr8(script_memory_x, place + rd8(script_memory_x));
    place = rd8(script_point_y);
    wr8(script_memory_y, place + rd8(script_memory_y));
    return advance_at_once(high, 4);
}

/*
 * @routine C1:5A3E BattleGfxScriptMarkHere
 * WHAT IT DOES: The script's command that sets aside the place where the figure is.
 * HOW: A fighter's or a sprite's. In the part for all targets it takes the first one of them.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptMarkHere(u16 a)
{
    u8 part = rd8(anim_script_slot);

    if (part < FIRST_SPRITE) {
        u16 fighter = fighter_of(a, part);

        wr16(gfx_work_2, fighter);
        wr8(script_memory_x, rd8(fighter_x + fighter));
        wr8(script_memory_y, rd8(fighter_y + fighter));
    } else {
        u16 at = W(HI(a), rd8(script_sprite) << 1);

        wr8(script_memory_x, rd8(sprite_x + at));
        wr8(script_memory_y, rd8(sprite_y + at));
    }
    return advance(a, 1);
}

/*
 * @routine C1:623C BattleGfxScriptTieEffectPoint
 * WHAT IT DOES: The six commands of the script that tie one of the screen effects' points to a figure,
 * so that the effect goes with it.
 * HOW: The commands lie in two ranges. Kept is one more than the operand, since 0 means not tied. The
 * four commands of the later range tie points 0 to 3, the two of the earlier points 4 and 5.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptTieEffectPoint(u16 a, u16 y)
{
    u8 point = rd8(anim_script_command);

    point = (u8)(point - (point >= 0x81 ? 0x81 : 0x43));
    wr8(effect_point_ties + W(HI(a), point), script_byte((u16)(y + 1)) + 1);
    return advance(a, 2);
}
