/* The player's settings between the three bytes that are saved and the bytes the screens work with. */
#include "ct.h"

/* Shift a bit in at the bottom. */
static void rotate_in_left(u32 a, bool bit)
{
    wr8(a, (u8)(rd8(a) << 1 | bit));
}

/* Shift the lowest bit of a setting in at the top of $00. */
static void rotate_in_right(u32 setting)
{
    u8 bit = rd8(setting) & 1;

    wr8(menu_work, (u8)(rd8(menu_work) >> 1 | bit << 7));
}

/*
 * @routine C2:92F4 MenuUnpackSettings
 * WHAT IT DOES: Spreads the settings out of the saved bytes, one to a byte.
 * HOW: Eleven bytes from $0D86 are cleared. The first saved byte holds five switches and a number of three
 * bits, the second two switches and two numbers of three bits, the third a number of two bits.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuUnpackSettings(void)
{
    u8 saved;

    wr16(setting_1, 0);
    move_up(setting_1 + 2, setting_1, 10);
    saved = rd8(game_settings);
    rotate_in_left(setting_10, saved & 0x80);
    rotate_in_left(setting_4, saved & 0x40);
    rotate_in_left(setting_cursors_kept, saved & 0x20);
    rotate_in_left(setting_2, saved & 0x10);
    rotate_in_left(setting_1, saved & 0x08);
    wr8(setting_6, rd8(game_settings) & 0x07);
    wr8(window_design_chosen, rd8(game_settings + 1) & 0x07);
    wr8(setting_11, rd8(game_settings + 1) >> 3 & 0x07);
    saved = rd8(game_settings + 1);
    rotate_in_left(setting_9, saved & 0x80);
    rotate_in_left(setting_8, saved & 0x40);
    wr8(setting_5, rd8(game_settings + 2) & 0x03);
}

/*
 * @routine C2:934F MenuPackSettings
 * WHAT IT DOES: Puts the settings together into the bytes that are saved.
 * HOW: The reverse of spreading them out: the switches are shifted into $00 from the top, then the numbers
 * are added.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuPackSettings(void)
{
    u8 number;

    wr8(menu_work, 0);
    rotate_in_right(setting_1);
    rotate_in_right(setting_2);
    rotate_in_right(setting_cursors_kept);
    rotate_in_right(setting_4);
    rotate_in_right(setting_10);
    number = rd8(setting_6) & 0x07;
    number |= rd8(menu_work);
    wr8(game_settings, number);

    wr8(menu_work, 0);
    rotate_in_right(setting_8);
    rotate_in_right(setting_9);
    number = (u8)((rd8(setting_11) & 0x07) << 3);
    set8(menu_work, number);
    number = rd8(window_design_chosen) & 0x07;
    number |= rd8(menu_work);
    wr8(game_settings + 1, number);
    wr8(game_settings + 2, rd8(setting_5) & 0x03);
}
