/* The animation scripts' commands that play sounds, and the one that shakes the screen. */
#include "ct.h"

enum {
    ORDER_SOUND = 0x18,         /* the sound program's orders to play an effect are this one and the next */
    MIDDLE = 0x80,              /* between left and right */
    FIRST_PLAIN = 0x78,         /* the first of the commands that play a sound */
    FIRST_PLACED = 0x7A         /* the first of those that place it left or right */
};

/* The next command is run in the same frame. */
static u16 advance_at_once(u16 high, u8 length)
{
    inc8(script_run_on);
    return BattleGfxScriptAdvance(W(HI(high), length));
}

static u8 script_byte(u16 offset)
{
    return rd8(rd24(anim_script_pointer) + offset);
}

/*
 * @routine C1:619E BattleGfxScriptSound
 * WHAT IT DOES: The two commands of the script that play a sound in the middle.
 * HOW: The operand is the sound. The two commands give the sound program two different orders.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSound(u16 a, u16 y)
{
    wr8(sound_value_1, script_byte((u16)(y + 1)));
    wr8(sound_command, rd8(anim_script_command) - FIRST_PLAIN + ORDER_SOUND);
    wr8(sound_value_2, MIDDLE);
    SoundDoorRequest();
    return advance_at_once(a, 2);
}

/*
 * @routine C1:61C1 BattleGfxScriptSoundAtPoint
 * WHAT IT DOES: The two commands of the script that play a sound where something is.
 * HOW: The first operand is the sound, the second picks one of the ways to find a place; how far across
 * it is goes to the sound program as the place between left and right.
 * WAITS: no.
 * Entry: A's high byte, the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptSoundAtPoint(u16 a, u16 y)
{
    u16 high;

    wr8(sound_value_1, script_byte((u16)(y + 1)));
    high = BattleGfxScriptPoint(W(HI(a), script_byte((u16)(y + 2))));
    wr8(sound_value_2, rd8(script_point_x));
    wr8(sound_command, rd8(anim_script_command) - FIRST_PLACED + ORDER_SOUND);
    SoundDoorRequest();
    return advance_at_once(high, 3);
}

/*
 * @routine C1:61EB BattleGfxScriptWeaponSound
 * WHAT IT DOES: The script's command that plays the first sound of the attacker's weapon.
 * HOW: The weapon's number picks it from a table.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptWeaponSound(u16 a)
{
    u16 weapon = W(HI(a), rd8(attack_weapon));

    return BattleGfxScriptSoundOfActor(W(HI(a), rd8(weapon_first_sounds + weapon)));
}

/*
 * @routine C1:61F5 BattleGfxScriptWeaponSecondSound
 * WHAT IT DOES: The script's command that plays the second sound of the attacker's weapon.
 * HOW: As the first, with another table. Runs on into the common part.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte.
 */
u16 BattleGfxScriptWeaponSecondSound(u16 a)
{
    u16 weapon = W(HI(a), rd8(attack_weapon));

    return BattleGfxScriptSoundOfActor(W(HI(a), rd8(weapon_second_sounds + weapon)));
}

/*
 * @routine C1:61FD BattleGfxScriptSoundOfActor
 * WHAT IT DOES: Plays a sound where the fighter who acts is.
 * HOW: How far across he is goes to the sound program as the place between left and right.
 * WAITS: no.
 * Entry: the sound. Exit: A's high byte.
 */
u16 BattleGfxScriptSoundOfActor(u16 a)
{
    u16 actor;

    wr8(sound_value_1, LO(a));
    wr8(sound_command, ORDER_SOUND);
    actor = W(HI(a), rd8(action_fighters));
    wr8(sound_value_2, rd8(fighter_x + actor));
    SoundDoorRequest();
    return advance_at_once(a, 1);
}

/*
 * @routine C1:621B BattleGfxScriptShakeScreen
 * WHAT IT DOES: The script's command that shakes the screen.
 * HOW: The first operand's lower half says how many bytes the setting has, itself among them; they are
 * copied to the shaking's working places, and that is set up.
 * WAITS: no.
 * Entry: the command's offset. Exit: A's high byte.
 */
u16 BattleGfxScriptShakeScreen(u16 y)
{
    u16 from = (u16)(y + 1);
    u16 high;
    u8 count = script_byte(from) & 0x0F;
    u8 setting;

    wr8(gfx_work_1, count);
    wr8(gfx_work_1 + 1, count);
    for (u16 i = 0;; i++) {
        setting = script_byte(from);
        wr8(DP(shake_setting, i), setting);
        from++;
        dec8(gfx_work_1);
        if (rd8(gfx_work_1) == 0) {
            break;
        }
    }
    high = BattleGfxScreenShakeEntry(setting);
    return BattleGfxScriptAdvance(W(HI(high), rd8(gfx_work_1 + 1) + 1));
}
