/* The screen for changing the party that the game opens outside the menu: its two steps, the song it
   plays, and the moving pattern behind it. */
#include "ct.h"

/* The records of what goes to video memory (bank C2). */
enum { SEND_PATTERN_TILES = VER(0xCE96, 0xCF2F), SEND_TITLES = VER(0xFC14, 0xFCF3) };
enum { CONFIRM = 0x80, CANCEL = 0x40, PLACE_FIXED = 0x40 };
/* The slot of the tasks here, and the screen's own song. */
enum { TASK_SLOT = 0x10, EXCHANGE_SONG = 0x3E };
/* What the sound program is told at $1E00. */
enum { SOUND_SONG_BACK = 0x11, SOUND_SONG = 0x14, SOUND_VOLUME = 0x81 };

/* Waits until the sound program shows 0 on its second port. */
static void wait_for_sound(void)
{
    while (rd8(APUIO1) != 0) {
        (void)MenuTaskPause_x16();
    }
}

/*
 * @routine C2:C7AC MenuExchangeOpen
 * WHAT IT DOES: First step of the screen for changing the party: draws it and lights it up.
 * HOW: The song is changed first. The cursor goes to the first member who can be moved. When the task that
 * changes the song is done, the pattern behind the screen starts to move.
 * WAITS: for the task at $C0 to end.
 * Entry: at $71 whether only the active members are shown. Exit: nothing.
 */
void MenuExchangeOpen(void)
{
    wr8(active_members_only, rd8(member_row));
    wr8(active_members_only + 1, rd8(member_row));
    MenuExchangeSongStart();
    MenuOrderDraw();
    MenuOrderFindPlace(0);
    MenuOrderOpen();
    MenuExchangePatternLoad();
    while (rd8(menu_tasks + 16) != 0) {
        (void)MenuTaskPause_x16();
    }
    wr8(window_registers + 9, 0x17);
    MenuExchangePatternStart();
    MenuStartFadeIn();
}

/*
 * @routine C2:C7E0 MenuExchangeStep
 * WHAT IT DOES: Second step of the screen for changing the party: choosing the member to move.
 * HOW: Confirm takes the member, unless the member has to stay; cancel brings the song back and leaves.
 * WAITS: only in what it calls.
 * Entry: Y is only handed on. Exit: nothing.
 */
void MenuExchangeStep(u8 y)
{
    struct r_a16_x16_y16 pad = MenuReadButtons(0, y);
    u8 buttons = rd8(menu_buttons), before;

    if (buttons & CONFIRM) {
        if (!(rd8(gauge_chosen_or_order_place) & PLACE_FIXED)) {
            MenuOrderTake();
        }
        return;
    }
    if (buttons & CANCEL) {
        MenuExchangeSongBack(pad.x, pad.y);
        MenuLeave();
        return;
    }
    MenuOrderMove();
    before = rd8(cursor_before);
    if (before != rd8(menu_cursor)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:CB8B MenuExchangeSongStart
 * WHAT IT DOES: Turns the song that is playing down and has the screen's own song played after it.
 * HOW: Nothing if the game forbids it by a flag or the song is on already. A task waits for the volume to
 * be down.
 * WAITS: no.
 * Entry: nothing. Exit: the song that played at $0F0E; $0F0F is 1 if it was changed.
 */
void MenuExchangeSongStart(void)
{
    u8 song;

    wr8(colour_chosen_or_song_changed, 0);
    if (rd8(story_song_flags) & 0x40) {
        return;
    }
    song = rd8(world_song);
    if (rd16(not_on_world_map) != 0) {
        song = rd8(song_playing);
    }
    wr8(speed_chosen_or_song_before, song);
    if (song == EXCHANGE_SONG) {
        return;
    }
    inc8(colour_chosen_or_song_changed);
    wr16(menu_work + 2, 0x0108);
    MenuSongVolume();
    MenuTaskStart(at_MenuExchangeSongTask, TASK_SLOT);
}

/*
 * @routine C2:CBBF MenuExchangeSongTask
 * WHAT IT DOES: Task: plays the screen's own song as soon as the old one has faded.
 * HOW: Asks the sound program each frame. After the order it waits for the song to run, then the task ends.
 * WAITS: for the sound program, first a frame at a time, then without letting go.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuExchangeSongTask(void)
{
    wait_for_sound();
    wr8(sound_command, SOUND_SONG);
    wr8(sound_value_1, EXCHANGE_SONG);
    wr16(menu_work + 2, 0xFF01);
    MenuSongPlay();
    while ((rd8(APUIO3) & 0x0F) == 0) {
    }
    MenuTaskEnd();
}

/*
 * @routine C2:CBEB MenuSongPlay
 * WHAT IT DOES: Sends an order for a song to the sound program, then the volume it goes to.
 * HOW: Both sides get the same; goes on into the routine for the volume.
 * WAITS: no.
 * Entry: the order at $1E00 and $1E01, the time at $02, the volume at $03. Exit: nothing.
 */
void MenuSongPlay(void)
{
    wr8(sound_value_2, 0x80);
    wr8(sound_value_3, 0x80);
    SoundDoorRequest();
    MenuSongVolume();
}

/*
 * @routine C2:CBF7 MenuSongVolume
 * WHAT IT DOES: Has the song go to another volume.
 * HOW: The order with the time it takes and the volume, the same twice.
 * WAITS: no.
 * Entry: the time at $02, the volume at $03. Exit: nothing.
 */
void MenuSongVolume(void)
{
    u8 volume;

    wr8(sound_command, SOUND_VOLUME);
    wr8(sound_value_1, rd8(menu_work + 2));
    volume = rd8(menu_work + 3);
    wr8(sound_value_2, volume);
    wr8(sound_value_3, volume);
    SoundDoorRequest();
}

/*
 * @routine C2:CC0E MenuExchangeSongBack
 * WHAT IT DOES: Fades the screen out and gives the game its song back.
 * HOW: Only if the song was changed: it is turned down while the screen gets dark, then the old one is
 * played and brought to the volume it had.
 * WAITS: for the fading of screen and song.
 * Entry: X and Y are only handed on; the old song at $0F0E, whether it was changed at $0F0F. Exit: nothing.
 */
void MenuExchangeSongBack(u16 x, u16 y)
{
    u8 volume;

    if (rd8(colour_chosen_or_song_changed) != 0) {
        wr8(menu_work + 2, 0x08);
        wr8(menu_work + 3, 0x01);
        MenuSongVolume();
    }
    MenuFadeOut(x, y);
    if (rd8(colour_chosen_or_song_changed) == 0) {
        return;
    }
    wait_for_sound();
    wr8(sound_value_1, rd8(speed_chosen_or_song_before));
    wr8(sound_command, SOUND_SONG_BACK);
    wr8(menu_work + 2, 0x10);
    volume = rd8(song_volume);
    if (volume == 0) {
        volume = 0xFF;
    }
    wr8(menu_work + 3, volume);
    MenuSongPlay();
}

/*
 * @routine C2:CE86 MenuExchangePatternLoad
 * WHAT IT DOES: Loads the pattern that moves behind the screen.
 * HOW: Another routine makes the tiles and their map; both are sent to video memory.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExchangePatternLoad(void)
{
    MenuExchangeBackground();
    (void)MenuQueueTransfer(SEND_PATTERN_TILES);
    (void)MenuQueueTransfer(SEND_TITLES);
}

/*
 * @routine C2:CE9D MenuExchangePatternStart
 * WHAT IT DOES: Shows the pattern behind the screen and starts the task that moves it.
 * HOW: Points the third layer at the pattern's map and copies the line table for the movement, 12 bytes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuExchangePatternStart(void)
{
    enum { LINE_TABLE = VER(0xD57A, 0xD22E) };

    wr8(BG3SC, 0x68);
    wr16(save_wave_place, 0);
    MenuTaskStart(at_MenuExchangePatternTask, TASK_SLOT);
    move_up(setting_shown_or_line_table, AT(0xFF, LINE_TABLE), 12);
}

/*
 * @routine C2:CEC2 MenuExchangePatternWait
 * WHAT IT DOES: The part of the task below that waits between two movements of the pattern.
 * HOW: Switches the line table on and lets two frames go by, then goes on with the next movement.
 * WAITS: two frames.
 * Entry: X is only kept while it waits. Exit: it does not come back.
 */
void MenuExchangePatternWait(u16 x)
{
    set8(line_table_marks, 0x10);
    MenuTaskPauseFrames(2, x);
    MenuExchangePatternTask();
}

/*
 * @routine C2:CECE MenuExchangePatternTask
 * WHAT IT DOES: Task: moves the pattern behind the screen for as long as the screen is open.
 * HOW: Another routine works out the lines' places; then the wait above, which comes back here.
 * WAITS: two frames each time.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuExchangePatternTask(void)
{
    MenuExchangePatternWait(MenuExchangeWaves());
}
