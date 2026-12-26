/* The world map's main loop and its states: waiting, going into a place, the menu, the era's map,
   time travel. */
#include "ct.h"

/* What the main loop is to do next, at $027C. */
enum { MAIN_WALK = 1, MAIN_MENU = 5 };

/* The vertical blank interrupt, with the pads read by the hardware. */
enum { INTERRUPTS_ON = 0x81 };

/* What the picture flags at $4C mean: a frame is ready, and the colours have to go out. */
enum { PICTURE_READY_AND_COLOURS = 0x03 };

/* Short scripts in this bank that the main loop starts. */
enum {
    ENGINE_BANK = 0xC2,
    SCRIPT_FADE_OUT = 0x2EC1,
    SCRIPT_FADE_IN = 0x2EC4,
    SCRIPT_BLOCKS_OUT = 0x2EC7,         /* into blocks and dark */
    SCRIPT_BLOCKS_IN = 0x2ED0           /* light and out of blocks */
};

/* The world's own scripts lie here; an exit with this map number starts one of them. */
enum { WORLD_BANK = 0x7F, NO_MAP = 0x1FF };

/* Orders to the sound program: how loud it is to be. */
enum { SOUND_LOUDNESS_2 = 0x82, SOUND_LOUDNESS_3 = 0x83, LOUD = 0xFF };

/* What is kept in bank 7F while the era's map is shown: the engine's variables and its objects. */
enum {
    VARIABLES = 0x0000, VARIABLES_KEPT = 0x3F00, VARIABLES_SIZE = 0x00F0,
    OBJECTS = 0x0B30, OBJECTS_KEPT = 0x2800, OBJECTS_SIZE = 0x1000
};

/* No interrupts and no DMA. */
static void everything_off(void)
{
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/* Gives the sound program an order about loudness, at once. */
static void set_loudness(u8 order)
{
    wr8(sound_command, order);
    wr8(sound_value_1, 0);
    wr8(sound_value_2, LOUD);
    SoundDoorRequest();
}

/* If the name of a place was shown, asks for it again. */
static void show_place_name_again(void)
{
    if (rd8(world_place_name) != 0) {
        inc8(world_place_name_again);
    }
}

/*
 * @routine C2:23A8 WorldOpenMap
 * WHAT IT DOES: Opens the world map: clears video memory, the sprites and the objects, loads the
 * world, starts its script, and goes into the main loop.
 * HOW: The event flags of the world are copied to where its scripts can reach them. The
 * script of the world, unpacked with it, starts everything else.
 * WAITS: the main loop it ends in waits for every vertical blank and never comes back.
 * Entry: the map and the leader's place at $0100 to $0103; the screen and interrupts off.
 * Exit: never.
 */
void WorldOpenMap(void)
{
    (void)WorldClearVideoMemory();
    WorldSeedChance();
    WorldPrepareSpriteLinks();
    WorldClearObjects();
    wr8(world_sound_waiting, 0);
    wr8(world_screen_fades, 0);
    WorldTakeEventFlags();
    WorldPlaceLeader();
    WorldPlacePicture();
    WorldLoad();
    set8(world_picture_flags, PICTURE_READY_AND_COLOURS);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldMainLoop();
}

/*
 * @routine C2:23CF WorldMainLoop
 * WHAT IT DOES: The world map's main loop: waits for the next frame and does what the state at
 * $027C says. The map itself lives in the interrupt.
 * HOW: Ten states: 0, 1 and 7 hand sound orders over; 2 opens another map; 3 goes into the
 * place the leader stands on; 4 stops everything; 5 and 9 open the menu; 6 shows the era's map;
 * 8 travels in time. Each comes back here with a jump.
 * WAITS: for the vertical blank interrupt, every time round.
 * Entry: nothing. Exit: never.
 */
void WorldMainLoop(void)
{
    WorldLoopWaitFrame();
    WorldMainState((u8)(rd8(world_main_state) << 1));
}

/*
 * @routine C2:23EF WorldMainSound
 * WHAT IT DOES: The main loop's quiet states: hands a waiting sound order to the sound program.
 * HOW: $FF at $1BEC keeps the interrupt from leaving another while this one is on its way.
 * WAITS: for the sound program to take the order, then goes on in the main loop.
 * Entry: nothing. Exit: never.
 */
void WorldMainSound(void)
{
    if (rd8(world_sound_waiting) != 0) {
        wr8(world_sound_waiting, 0xFF);
        SoundDoorRequest();
        wr8(world_sound_waiting, 0);
    }
    WorldMainLoop();
}

/*
 * @routine C2:2402 WorldMainEnterPlace
 * WHAT IT DOES: The main loop's state for going into the place the leader stands on.
 * HOW: The exit's record names the map, with the way to look above it, and the place there. If
 * the map's number is all ones the exit starts one of the world's scripts instead. Otherwise
 * the picture fades out, the map that is left and the place of the picture's middle are noted
 * twice for coming back, and the new map is opened.
 * WAITS: for 18 vertical blanks if it leaves.
 * Entry: the exit's record at $1B32, as an offset in the list. Exit: never.
 */
void WorldMainEnterPlace(void)
{
    u16 exit, value;
    u8 frames;

    wr8(NMITIMEN, 0);
    exit = rd16(world_exit_found);
    if ((rd16(world_exits + 3 + exit) & 0x1FF) == NO_MAP) {
        u16 script = (u16)((rd16(world_exits + 5 + exit) & 0xFF) * 2);

        wr16(world_event_script, rd16(world_event_scripts + script));
        (void)WorldStartScript(WORLD_BANK, rd16(world_event_script));
        wr16(world_walker_scripts, 0);
        wr16(world_walker_scripts + 2, 0);
        wr16(world_walker_scripts + 4, 0);
        wr8(world_event_over, 0);
        wr8(world_guidance, 1);
        wr8(world_main_state, MAIN_WALK);
        wr8(NMITIMEN, INTERRUPTS_ON);
        WorldMainLoop();
        return;
    }
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_FADE_OUT);
    wr8(NMITIMEN, INTERRUPTS_ON);
    for (frames = 0x12; frames != 0; frames--) {
        WorldWaitFrame();
    }
    wr8(NMITIMEN, 0);

    value = rd16(place_number);
    wr16(left_place_number, value);
    wr16(world_return_number, value);
    value = (u16)(rd16(world_layer2_column) + 0x10);
    if (value >= 0xC0) {
        value -= 0xC0;
    }
    wr16(left_x, value);
    wr16(world_return_x, value);
    value = (u16)(rd16(world_layer2_row) + 0x10) & 0x7F;
    wr8(left_y, LO(value));
    wr8(world_return_y, LO(value));

    exit = rd16(world_exit_found);
    wr16(place_number, rd16(world_exits + 3 + exit) & 0x1FF);
    wr8(party_way, rd8(world_exits + 4 + exit) >> 1);
    wr8(party_tile_x, rd8(world_exits + 5 + exit));
    wr8(party_tile_y, rd8(world_exits + 6 + exit));
    value = rd8(party_way) & 3;
    wr8(left_facing, rd8(world_way_to_look + value));
    WorldMainLeave();
}

/*
 * @routine C2:24D5 WorldMainLeave
 * WHAT IT DOES: The main loop's state for leaving the world map: the field program opens the
 * map at $0100.
 * HOW: The event flags go back to where the game keeps them, and two of the sound program's
 * three loudnesses are set to full.
 * WAITS: for the sound program to take the orders; the field program does not come back.
 * Entry: the map and place at $0100 to $0109. Exit: never.
 */
void WorldMainLeave(void)
{
    everything_off();
    WorldGiveEventFlags();
    set_loudness(SOUND_LOUDNESS_2);
    set_loudness(SOUND_LOUDNESS_3);
    FieldEnter();
}

/*
 * @routine C2:250D WorldMainStop
 * WHAT IT DOES: The main loop's state 4: stops everything for good.
 * HOW: Goes round and round with the interrupts off, writing the event flags back each time.
 * WAITS: for ever.
 * Entry: nothing. Exit: never.
 */
void WorldMainStop(void)
{
    for (;;) {
        everything_off();
        WorldGiveEventFlags();
    }
}

/*
 * @routine C2:251E WorldMainMenu
 * WHAT IT DOES: The main loop's states 5 and 9: opens the menu, or the screen for exchanging
 * members of the party, and brings the world map back afterwards.
 * HOW: The picture fades out, the engine's work RAM goes to bank 7F, and the menu runs. Then the
 * registers, the interrupts, the work RAM and the graphics are put back, and the picture
 * fades in.
 * WAITS: for 17 vertical blanks before and after, and as long as the menu is open.
 * Entry: nothing. Exit: never.
 */
void WorldMainMenu(void)
{
    enum { MENU_MAIN = 1, MENU_EXCHANGE = 5 };
    u16 x;
    u8 menu;

    wr8(NMITIMEN, 0);
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_FADE_OUT);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldWaitFrames(0x11);
    everything_off();
    wr8(world_line_channels, 0);
    x = WorldKeepWorkRam();
    menu = rd8(world_main_state) == MAIN_MENU ? MENU_MAIN : MENU_EXCHANGE;
    if (MenuOpenEntry(menu, x)) {
        return;
    }
    WorldSetRegisters();
    WorldSetInterrupts();
    WorldBringBackWorkRam();
    WorldClearTransfers();
    WorldLoadAgain();
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_FADE_IN);
    show_place_name_again();
    set8(world_picture_flags, PICTURE_READY_AND_COLOURS);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldWaitFrames(0x11);
    wr8(world_main_state, MAIN_WALK);
    WorldMainLoop();
}

/*
 * @routine C2:258D WorldMainEraMap
 * WHAT IT DOES: The main loop's state 6: shows the map of the whole era and brings the world map
 * back afterwards.
 * HOW: The picture dissolves into blocks and fades out. Only the engine's variables and
 * its objects are kept in bank 7F meanwhile; the graphics are loaded again.
 * WAITS: for 34 vertical blanks before, 41 after, and as long as the era's map is shown.
 * Entry: nothing. Exit: never.
 */
void WorldMainEraMap(void)
{
    wr8(NMITIMEN, 0);
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_BLOCKS_OUT);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldWaitFrames(0x22);
    everything_off();
    wr8(world_line_channels, 0);
    move_up(AT(0x7F, VARIABLES_KEPT), AT(0x00, VARIABLES), VARIABLES_SIZE);
    move_up(AT(0x7F, OBJECTS_KEPT), AT(0x00, OBJECTS), OBJECTS_SIZE);
    WorldShowEraMap();
    move_up(AT(0x00, VARIABLES), AT(0x7F, VARIABLES_KEPT), VARIABLES_SIZE);
    move_up(AT(0x00, OBJECTS), AT(0x7F, OBJECTS_KEPT), OBJECTS_SIZE);
    WorldClearTransfers();
    WorldLoadAgain();
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_BLOCKS_IN);
    show_place_name_again();
    set8(world_picture_flags, PICTURE_READY_AND_COLOURS);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldWaitFrames(0x29);
    wr8(world_main_state, MAIN_WALK);
    WorldMainLoop();
}

/* Three event flags that keep the world map from coming back after the time travel screen. */
static bool map_stays_closed(void)
{
    if (rd8(world_stays_closed_flags) & 0x0A) {
        return true;
    }
    return (rd8(story_flags_world_song) & 0x02) != 0;
}

/*
 * @routine C2:261D WorldMainTimeTravel
 * WHAT IT DOES: The main loop's state 8: shows the Epoch's screen for travelling in time, and
 * brings the world map back.
 * HOW: As for the menu. If one of three event flags is set afterwards, the graphics are not
 * loaded, the picture does not fade in, and the main loop goes on in the state it is in.
 * WAITS: for 18 vertical blanks before, 17 after if the map comes back, and as long as the
 * screen is shown.
 * Entry: nothing. Exit: never.
 */
void WorldMainTimeTravel(void)
{
    wr8(NMITIMEN, 0);
    (void)WorldStartScript(ENGINE_BANK, SCRIPT_FADE_OUT);
    wr8(NMITIMEN, INTERRUPTS_ON);
    WorldWaitFrames(0x12);
    everything_off();
    wr8(world_line_channels, 0);
    set_loudness(SOUND_LOUDNESS_2);
    (void)WorldKeepWorkRam();
    WorldShowEpochDial();
    WorldBringBackWorkRam();
    WorldClearTransfers();
    if (!map_stays_closed()) {
        WorldLoadAgain();
        (void)WorldStartScript(ENGINE_BANK, SCRIPT_FADE_IN);
        show_place_name_again();
    }
    set8(world_picture_flags, PICTURE_READY_AND_COLOURS);
    wr8(NMITIMEN, INTERRUPTS_ON);
    if (!map_stays_closed()) {
        WorldWaitFrames(0x11);
        wr8(world_main_state, MAIN_WALK);
    }
    WorldMainLoop();
}
