/* Music and sounds of the world map: script commands, the one waiting sound order, and the song
   that goes with a region. */
#include "ct.h"

/* Orders to the sound program. */
enum {
    SOUND_SONG = 0x10,                  /* start a song */
    SOUND_EFFECT = 0x18, SOUND_EFFECT_2 = 0x19,
    SOUND_FADE = 0x81                   /* how fast, and the loudness to go to */
};

/* An object's fields: its slot's address in low work RAM is added. */
enum { OBJECT_STATE = world_object_state, OBJECT_FRAMES = world_object_frames };

/* The bytes that follow a script's command. */
static u8 script_byte(u16 at)
{
    return rd8(rd24(world_script) + at);
}

/*
 * @routine C2:18C7 WorldScriptSound
 * WHAT IT DOES: World script command 59: plays a sound effect.
 * HOW: Order $18, with the command's two bytes, goes on into the shared end.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; carry set if the order was not taken.
 */
struct r_a16_c_z WorldScriptSound(void)
{
    wr8(world_sound_order, SOUND_EFFECT);
    return WorldScriptSoundOrder();
}

/*
 * @routine C2:18D0 WorldScriptSoundOther
 * WHAT IT DOES: World script command 60: plays a sound effect by the sound program's other order.
 * HOW: Order $19, with the command's two bytes, goes on into the shared end.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 3 bytes on; carry set if the order was not taken.
 */
struct r_a16_c_z WorldScriptSoundOther(void)
{
    wr8(world_sound_order, SOUND_EFFECT_2);
    return WorldScriptSoundOrder();
}

/*
 * @routine C2:18D7 WorldScriptSoundOrder
 * WHAT IT DOES: The shared end of the two sound effect commands.
 * HOW: The command's two bytes become the order's; its rank is 0, the most important.
 * WAITS: no.
 * Entry: the order at $1BE8, the script at $58. Exit: a, 3 bytes on; carry set if the order
 * was not taken; zero clear.
 */
struct r_a16_c_z WorldScriptSoundOrder(void)
{
    bool refused;

    wr8(world_sound_order_song, script_byte(1));
    wr8(world_sound_order_volume, script_byte(2));
    wr8(world_sound_order_rank, 0);
    refused = WorldOrderSound();
    return (struct r_a16_c_z){ 3, refused, false };
}

/*
 * @routine C2:18F1 WorldScriptSongIfFree
 * WHAT IT DOES: World script command 61: starts a song, unless the game keeps one playing.
 * HOW: The flag for that comes with the save data; if it is set the command is stepped over.
 * WAITS: no.
 * Entry: the script at $58; c, handed on if nothing is played. Exit: a, 2 bytes on; carry
 * set if the order was not taken; zero clear.
 */
struct r_a16_c_z WorldScriptSongIfFree(bool c)
{
    if (rd8(battle_song_off) != 0) {
        struct r_a16_z next = WorldScriptSongDone();

        return (struct r_a16_c_z){ next.a, c, next.z };
    }
    return WorldScriptSong();
}

/*
 * @routine C2:18F9 WorldScriptSong
 * WHAT IT DOES: World script command 74: starts a song.
 * HOW: The song's number is also kept as the one that plays, even if the order is not taken.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 2 bytes on; carry set if the order was not taken; zero
 * clear.
 */
struct r_a16_c_z WorldScriptSong(void)
{
    u8 song;
    bool refused;
    struct r_a16_z next;

    wr8(world_sound_order, SOUND_SONG);
    song = script_byte(1);
    wr8(world_sound_order_song, song);
    wr8(world_song, song);
    wr8(world_sound_order_volume, 0xFF);
    wr8(world_sound_order_balance, 0xFF);
    wr8(world_sound_order_rank, 0);
    refused = WorldOrderSound();
    next = WorldScriptSongDone();
    return (struct r_a16_c_z){ next.a, refused, next.z };
}

/*
 * @routine C2:1919 WorldScriptSongDone
 * WHAT IT DOES: The end of the two song commands: the script goes on behind them.
 * HOW: Hands back their length.
 * WAITS: no.
 * Entry: nothing. Exit: a, 2 bytes on; zero clear.
 */
struct r_a16_z WorldScriptSongDone(void)
{
    return (struct r_a16_z){ 2, false };
}

/*
 * @routine C2:191F WorldScriptSoundAny
 * WHAT IT DOES: World script command 75: gives the sound program any order.
 * HOW: The command holds the order's four bytes.
 * WAITS: no.
 * Entry: the script at $58. Exit: a, 5 bytes on; carry set if the order was not taken; zero
 * clear.
 */
struct r_a16_c_z WorldScriptSoundAny(void)
{
    bool refused;

    wr8(world_sound_order, script_byte(1));
    wr8(world_sound_order_song, script_byte(2));
    wr8(world_sound_order_volume, script_byte(3));
    wr8(world_sound_order_balance, script_byte(4));
    wr8(world_sound_order_rank, 0);
    refused = WorldOrderSound();
    return (struct r_a16_c_z){ 5, refused, false };
}

/*
 * @routine C2:2ED9 WorldOrderSound
 * WHAT IT DOES: Leaves an order for the sound program, which the main loop hands over after
 * the vertical blank.
 * HOW: There is room for one. While it is being handed over nothing is taken; one that still
 * waits is replaced unless its rank is the lower number, the more important one.
 * WAITS: no.
 * Entry: the order's four bytes at $1BE8, its rank at $1BED. Exit: carry set if not taken.
 */
bool WorldOrderSound(void)
{
    u8 waiting = rd8(world_sound_waiting);

    if (waiting != 0) {
        u8 rank;

        if (waiting & 0x80) {
            return true;
        }
        rank = rd8(world_sound_waiting_rank);
        if (rank < rd8(world_sound_order_rank)) {
            return true;
        }
    }
    wr8(sound_command, rd8(world_sound_order));
    wr8(sound_value_1, rd8(world_sound_order_song));
    wr8(sound_value_2, rd8(world_sound_order_volume));
    wr8(sound_value_3, rd8(world_sound_order_balance));
    wr8(world_sound_waiting_rank, rd8(world_sound_order_rank));
    wr8(world_sound_waiting, 1);
    return false;
}

/*
 * @routine C2:2F0F WorldStartRegionSong
 * WHAT IT DOES: Starts the song of the place where the party arrives, at once. World scripts
 * run it as a routine.
 * HOW: The region under the place of arrival picks one of the world's songs, unless the game
 * keeps a song playing.
 * WAITS: for the sound program to take the order.
 * Entry: x and c, handed on if the kept song is played. Exit: x, the region, and the carry of
 * looking it up, otherwise what came in.
 */
struct r_x16_c WorldStartRegionSong(u16 x, bool c)
{
    u8 song;

    if (rd8(battle_song_off) == 0) {
        struct r_a16_c region;

        wr8(world_argument_1, rd8(party_tile_x) >> 1);
        wr8(world_argument_2, rd8(party_tile_y) >> 1);
        region = WorldReadArea();
        x = region.a;
        c = region.c;
        song = rd8(world_region_songs + x);
    } else {
        song = rd8(song_playing);
    }
    wr8(sound_value_1, song);
    wr8(world_song, song);
    wr8(sound_command, SOUND_SONG);
    wr8(sound_value_2, 0xFF);
    wr8(sound_value_3, 0x80);
    SoundDoorRequest();
    return (struct r_x16_c){ x, c };
}

/*
 * @routine C2:2F4E WorldOrderPictureSong
 * WHAT IT DOES: Orders the song of the region in the middle of the picture.
 * HOW: The middle is 8 big tiles to the right of the picture's edge and 7 below it. The song
 * counts as playing only if the order is taken. The order's rank is whatever the last one had.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldOrderPictureSong(void)
{
    if (rd8(battle_song_off) == 0) {
        u16 region;

        wr8(world_argument_1, (u8)((rd8(world_layer_columns) >> 1) + 8));
        wr8(world_argument_2, ((rd8(world_layer_rows) >> 1) + 7) & 0x3F);
        region = WorldReadArea().a;
        wr8(world_sound_order_song, rd8(world_region_songs + region));
    } else {
        wr8(world_sound_order_song, rd8(song_playing));
    }
    wr8(world_sound_order, SOUND_SONG);
    wr8(world_sound_order_volume, 0xFF);
    wr8(world_sound_order_balance, 0x80);
    if (!WorldOrderSound()) {
        wr8(world_song, rd8(world_sound_order_song));
    }
}

/*
 * @routine C2:2F94 WorldMusicRun
 * WHAT IT DOES: The routine of the object that keeps the music right for the region the
 * party walks in.
 * HOW: Its state picks one of four routines: start, watch, fade out, fade in.
 * WAITS: no.
 * Entry: x, the object's slot. Exit: carry clear: the object stays.
 */
bool WorldMusicRun(u16 x)
{
    return WorldMusicState((u8)(rd8(OBJECT_STATE + x) << 1));
}

/*
 * @routine C2:2FA5 WorldMusicStart
 * WHAT IT DOES: The music object's first frame: no region is known yet.
 * HOW: Goes on into watching.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry clear: the object stays.
 */
bool WorldMusicStart(void)
{
    u16 object = rd16(world_current_object);

    inc8(OBJECT_STATE + object);
    wr8(world_region, 0xFF);
    return WorldMusicWatch();
}

/*
 * @routine C2:2FAE WorldMusicWatch
 * WHAT IT DOES: Watches whether the party has walked into a region with another song, and
 * then fades the music out.
 * HOW: Only on foot, while the main loop is in one of its quiet states; otherwise the region
 * is unknown. The leader's feet, one big tile up, say the region. If the game keeps a song
 * playing, that song is ordered every frame instead.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry clear: the object stays.
 */
bool WorldMusicWatch(void)
{
    u8 main_state, song;
    u16 region, object;

    if (rd8(battle_song_off) != 0) {
        wr8(world_sound_order_song, rd8(song_playing));
        wr8(world_sound_order, SOUND_SONG);
        wr8(world_sound_order_volume, 0xFF);
        wr8(world_sound_order_balance, 0x80);
        wr8(world_sound_order_rank, 0);
        if (!WorldOrderSound()) {
            wr8(world_song, rd8(world_sound_order_song));
        }
        return false;
    }
    main_state = rd8(world_main_state);
    if ((main_state != 0 && main_state != 1 && main_state != 7) || rd8(world_travel_by) != 0) {
        wr8(world_region, 0xFF);
        return false;
    }
    wr16(world_argument_1, rd16(world_walker_places) >> 4);
    wr16(world_argument_2, (u16)((rd16(world_walker_places + 2) >> 4) - 1));
    region = WorldReadArea().a;
    wr8(world_region, LO(region));
    song = rd8(world_region_songs + region);
    if (song != rd8(world_song)) {
        object = rd16(world_current_object);
        inc8(OBJECT_STATE + object);
        wr8(OBJECT_FRAMES + object, 0);
        wr8(world_sprite_x_or_work_word + object, 0);
        wr8(world_sound_order, SOUND_FADE);
        wr8(world_sound_order_song, 0x0C);
        wr8(world_sound_order_volume, 0);
        wr8(world_sound_order_balance, 0xFF);
        wr8(world_sound_order_rank, 0);
        (void)WorldOrderSound();
    }
    return false;
}

/*
 * @routine C2:303C WorldMusicFadeOut
 * WHAT IT DOES: Gives the old song a second to fade, then orders the region's song.
 * HOW: Counts the frames since the fade was ordered.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry clear: the object stays.
 */
bool WorldMusicFadeOut(void)
{
    enum { ONE_SECOND = 60, STATE_FADE_IN = 3 };
    u16 object = rd16(world_current_object);

    if (rd8(OBJECT_FRAMES + object) >= ONE_SECOND) {
        wr8(OBJECT_STATE + object, STATE_FADE_IN);
        WorldOrderRegionSong();
    }
    return false;
}

/*
 * @routine C2:304F WorldMusicFadeIn
 * WHAT IT DOES: Brings the music back to full loudness for the new song and goes on watching.
 * HOW: Once no order is on its way to the sound program. If the order for the song still
 * waits, this one, of the same rank, takes its place, and the song does not start; the main loop
 * is quick enough for that not to happen.
 * WAITS: no.
 * Entry: the slot at $4E. Exit: carry clear: the object stays.
 */
bool WorldMusicFadeIn(void)
{
    enum { STATE_WATCH = 1 };
    u16 object;

    if (rd8(world_sound_waiting) & 0x80) {
        return false;
    }
    wr8(world_sound_order, SOUND_FADE);
    wr8(world_sound_order_song, 0);
    wr8(world_sound_order_volume, 0xFF);
    wr8(world_sound_order_balance, 0xFF);
    wr8(world_sound_order_rank, 0);
    (void)WorldOrderSound();
    object = rd16(world_current_object);
    wr8(OBJECT_STATE + object, STATE_WATCH);
    return false;
}

/*
 * @routine C2:3076 WorldOrderRegionSong
 * WHAT IT DOES: Orders the song of the region the party was last seen in.
 * HOW: The song counts as playing only if the order is taken.
 * WAITS: no.
 * Entry: the region at $EB. Exit: nothing.
 */
void WorldOrderRegionSong(void)
{
    u8 region = rd8(world_region);

    wr8(world_sound_order_song, rd8(world_region_songs + region));
    wr8(world_sound_order, SOUND_SONG);
    wr8(world_sound_order_volume, 0xFF);
    wr8(world_sound_order_balance, 0x80);
    wr8(world_sound_order_rank, 0);
    if (!WorldOrderSound()) {
        wr8(world_song, rd8(world_sound_order_song));
    }
}
