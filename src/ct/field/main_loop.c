/* The field program's front door, its start and its main loop: everything that happens on a place's map
   is one turn of this loop after another. */
#include "ct.h"

enum {
    FIRST_WORLD_MAP = 0x01F0, /* place numbers from here on are world maps */
    PAST_WORLD_MAPS = 0x01FF
};

/* BMI after a compare: the top bit of the difference, not the borrow. */
static bool below(u16 value, u16 limit)
{
    return ((u16)(value - limit) & 0x8000) != 0;
}

/* Fills a stretch of work RAM with 0 by DMA. */
static struct r_a8_x16 clear_ram(u8 bank, u16 start, u16 size)
{
    wr16(video_copy_size, size);
    wr16(video_copy_from, start);
    wr8(video_copy_bank, bank);
    return FieldClearMemory();
}

/*
 * @routine C0:0000 FieldEnter
 * WHAT IT DOES: Where the rest of the game comes back to the field: goes to the place whose number,
 * coordinates and facing stand in work RAM.
 * HOW: A jump to the start of a place.
 * WAITS: does not come back.
 * Entry: nothing. Exit: none.
 */
void FieldEnter(void)
{
    FieldRunPlace();
}

/*
 * @routine C0:0002 FieldEnterBattlePicture
 * WHAT IT DOES: The battle program's way to the field's routine that readies the picture for a battle.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldEnterBattlePicture(void)
{
    FieldDriftLayers();
}

/*
 * @routine C0:0005 FieldEnterLineTables
 * WHAT IT DOES: The battle program's way to the field's line tables.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: the HDMA channels to turn on.
 */
u8 FieldEnterLineTables(void)
{
    return FieldBattleLineTables();
}

/*
 * @routine C0:0008 FieldEnterBattleMusic
 * WHAT IT DOES: The battle program's way to the sound that starts a battle.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldEnterBattleMusic(void)
{
    FieldStartBattleMusic();
}

/*
 * @routine C0:000B FieldEnterMusicBack
 * WHAT IT DOES: The battle program's way to the music that follows a battle.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldEnterMusicBack(void)
{
    FieldBringMusicBack();
}

/*
 * @routine C0:000E FieldStartGame
 * WHAT IT DOES: The start of the game proper, after the machine was switched on or the party was beaten:
 * clears memory, starts the sound program, lets the player choose a file and goes to the place found
 * there.
 * HOW: Points the interrupts at the field's handlers, darkens the screen and clears three stretches of
 * work RAM; the stack and the interrupt jumps between the first two stay. The display helper number 9 is
 * called before the first place is entered.
 * WAITS: does not come back.
 * Entry: y is only handed on to the display helper, its low byte. Exit: none.
 */
void FieldStartGame(u16 y)
{
    struct r_a8_x16 cleared;

    FieldHookBlank();
    FieldHookLine();
    FieldDarkenScreen();
    clear_ram(0x7E, 0x0000, 0x0500);
    clear_ram(0x7E, 0x0700, 0xE900);
    cleared = clear_ram(0x7F, 0x5080, 0x5080);
    SoundDoorStart();
    MenuFieldHelperEntry(W(0x01, 9), LO(cleared.x), LO(y));
    FieldRunPlace();
}

/*
 * @routine C0:005D FieldRunPlace
 * WHAT IT DOES: Enters a place and runs it: the main loop of the field. A world map's number goes to the
 * world map program instead, and a number past those to the error screen.
 * HOW: Resets the field's state, loads the map, sets up the objects and their scripts, builds the picture
 * and fades in. Then each turn: buttons pressed are gathered for the scripts, the buttons of the pause
 * and the menus are looked at, whatever the scripts or the player have asked for is done (battle, exit,
 * door, chest), the map scrolls, the talk button is looked at, windows and screen effects go on, the
 * objects move, and the next frame is waited for.
 * WAITS: the vertical blank, once in every turn; does not come back.
 * Entry: the place's number, coordinates and facing, in work RAM. Exit: none.
 */
void FieldRunPlace(void)
{
    u16 place;

    FieldDarkenScreen();
    FieldHookBlank();
    FieldHookLine();
    place = rd16(place_number);
    if (!below(place, FIRST_WORLD_MAP)) {
        WorldEntry();
        return;
    }
    if (!below(place, PAST_WORLD_MAPS)) {
        FieldErrorScreen(0x7C00);
        return;
    }
    FieldResetState();
    FieldLoadPlace();
    ObjectSpritesClear();
    EventStartPlace();
    FieldForgetDoors();
    FieldShowPlace();
    for (;;) {
        set8(script_pad_pressed, rd8(pad_pressed));
        set8(script_action_pressed, rd8(action_pressed));
        FieldCheckMenuButtons();
        FieldDoRequests();
        MapWalkAndScroll();
        FieldCheckTalkButton();
        FieldRunTextWindow();
        FieldStepEffect();
        FieldRunLetterLines();
        FieldRunObjects();
        FieldWaitForBlank();
    }
}

/*
 * @routine C0:00BF FieldRunObjects
 * WHAT IT DOES: One frame of the objects: their scripts, their movement and their sprites, with the line
 * tables and the scroll positions of the frame.
 * HOW: Queues and runs the scripts, builds the line tables, copies the scroll positions, moves the
 * objects, animates them for as long as there is time, and writes the sprite list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldRunObjects(void)
{
    struct r_a16_y16 scroll;

    EventQueueObjects();
    EventRunQueue();
    FieldBuildLineTables();
    scroll = FieldMoveColoursEntry();
    ObjectsMoveAndShow(scroll.a);
    ObjectPosesRun();
    SpriteListBuild();
}

/*
 * @routine C0:00DE FieldBuildLines
 * WHAT IT DOES: Builds the line tables and the scroll positions of the next frame while the objects stand
 * still.
 * HOW: Two calls.
 * WAITS: no.
 * Entry: nothing. Exit: y as the second routine leaves it.
 */
u16 FieldBuildLines(void)
{
    FieldBuildLineTables();
    return FieldMoveColoursEntry().y;
}

/*
 * @routine C0:00EB FieldStandStillFrame
 * WHAT IT DOES: One frame in which the map may scroll but no object moves.
 * HOW: Scrolls, builds the line tables and waits.
 * WAITS: the vertical blank.
 * Entry: nothing. Exit: y as the line tables' routine leaves it.
 */
u16 FieldStandStillFrame(void)
{
    u16 y;

    MapWalkAndScroll();
    y = FieldBuildLines();
    FieldWaitForBlank();
    return y;
}

/* The bytes of the jump the interrupt vector leads to. */
static void write_interrupt_jump(u32 opcode, u32 target, u32 bank, u16 handler)
{
    enum { JUMP_LONG = 0x5C };

    wr8(opcode, JUMP_LONG);
    wr16(target, handler);
    wr8(bank, 0xC0);
}

/*
 * @routine C0:0B4E FieldDarkenScreen
 * WHAT IT DOES: Turns the picture and all transfers off, so that video memory can be loaded freely.
 * HOW: Interrupts are masked, the screen is blanked, and the vertical blank interrupt, DMA and HDMA are
 * turned off.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldDarkenScreen(void)
{
    wr8(INIDISP, 0x80);
    wr8(NMITIMEN, 0);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C0:0B64 FieldHookBlank
 * WHAT IT DOES: Makes the vertical blank interrupt go to the field's handler.
 * HOW: Writes a long jump in work RAM, where the interrupt vector leads.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldHookBlank(void)
{
    write_interrupt_jump(blank_interrupt_jump, blank_interrupt_jump + 1, blank_interrupt_jump + 3, 0xEA63);
}

/*
 * @routine C0:0B75 FieldHookLine
 * WHAT IT DOES: Makes the line interrupt go to the field's handler.
 * HOW: Writes a long jump in work RAM, where the interrupt vector leads.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldHookLine(void)
{
    write_interrupt_jump(line_interrupt_jump, line_interrupt_jump + 1, line_interrupt_jump + 3, 0xECCC);
}
