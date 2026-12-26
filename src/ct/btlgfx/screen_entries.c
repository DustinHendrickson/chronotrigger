/* The list of entries at the head of the battle's screen bank: other banks call these, each goes on to its
   routine. */
#include "ct.h"

/*
 * @routine CD:0000 BattleGfxScreenStartEntry
 * WHAT IT DOES: Starts the battle's screen: colours, layers and the frame routines.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenStartEntry(void)
{
    BattleGfxScreenStart();
}

/*
 * @routine CD:0003 BattleGfxScreenLiveEntry
 * WHAT IT DOES: Lets the frame routine do its whole work from the next frame on.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenLiveEntry(void)
{
    BattleGfxScreenLive();
}

/*
 * @routine CD:0006 BattleGfxScreenEndEntry
 * WHAT IT DOES: Ends the battle on the screen and goes over to what comes after it.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a, of which only the high byte counts. Exit: nothing.
 */
void BattleGfxScreenEndEntry(u16 a)
{
    BattleGfxEndBattle(a);
}

/*
 * @routine CD:0009 BattleGfxScreenWorkEntry
 * WHAT IT DOES: Does the screen's work of a frame that need not wait for the vertical blank.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a, of which only the high byte counts, and carry. Exit: both as the work leaves them.
 */
struct r_a16_c BattleGfxScreenWorkEntry(u16 a, bool c)
{
    return BattleGfxScreenWork(a, c);
}

/*
 * @routine CD:000C BattleGfxScreenOpenEntry
 * WHAT IT DOES: Opens the battle windows from the edges of the picture.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxScreenOpenEntry(u16 a)
{
    return BattleGfxOpenWindows(a);
}

/*
 * @routine CD:000F BattleGfxScreenCloseEntry
 * WHAT IT DOES: Closes the battle windows. Nothing is known to use this entry; the end of the battle calls
 * the routine itself.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenCloseEntry(void)
{
    BattleGfxCloseWindows(0);
}

/*
 * @routine CD:0012 BattleGfxScreenMovingEntry
 * WHAT IT DOES: Tells whether the battle windows still open or close.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: nothing. Exit: true when they stand still.
 */
bool BattleGfxScreenMovingEntry(void)
{
    return BattleGfxWindowsStandStill();
}

/*
 * @routine CD:0015 BattleGfxFourSpriteSetsEntry
 * WHAT IT DOES: Loads the four sprite sets of an action.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the action's number of sprite sets. Exit: A's high byte.
 */
u16 BattleGfxFourSpriteSetsEntry(u16 a)
{
    return BattleGfxLoadFourSpriteSets(a);
}

/*
 * @routine CD:0018 BattleGfxScreenEffectEntry
 * WHAT IT DOES: Starts a screen effect and goes on without waiting for it.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the effect's number. Exit: A's high byte.
 */
u16 BattleGfxScreenEffectEntry(u16 a)
{
    return BattleGfxStartScreenEffect(a);
}

/*
 * @routine CD:001B BattleGfxScreenShakeEntry
 * WHAT IT DOES: Starts a shaking of the screen.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxScreenShakeEntry(u16 a)
{
    return BattleGfxScreenShakeStart(a);
}

/*
 * @routine CD:001E BattleGfxMessageStayEntry
 * WHAT IT DOES: Shows a battle message and goes on. Nothing is known to use this entry.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the message. Exit: nothing.
 */
void BattleGfxMessageStayEntry(u8 a)
{
    BattleGfxMessageStay(a);
}

/*
 * @routine CD:0021 BattleGfxMessageEntry
 * WHAT IT DOES: Shows a battle message and waits until it has been read.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the message. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxMessageEntry(u16 a)
{
    return BattleGfxMessage(a);
}

/*
 * @routine CD:0024 BattleGfxDissolveEntry
 * WHAT IT DOES: Makes a defeated enemy dissolve.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the battler. Exit: A's high byte.
 */
u16 BattleGfxDissolveEntry(u16 a)
{
    return BattleGfxDissolveBattler(a);
}

/*
 * @routine CD:0027 BattleGfxTechHelpEntry
 * WHAT IT DOES: Shows the explanation of a tech above the windows.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the tech and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxTechHelpEntry(u16 a, bool c)
{
    return BattleGfxTechHelp(a, c);
}

/*
 * @routine CD:002A BattleGfxTwoSpriteSetsEntry
 * WHAT IT DOES: Loads the two sprite sets of an action.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the action's number of sprite sets. Exit: A's high byte.
 */
u16 BattleGfxTwoSpriteSetsEntry(u16 a)
{
    return BattleGfxLoadTwoSpriteSets(a);
}

/*
 * @routine CD:002D BattleGfxHelp11Entry
 * WHAT IT DOES: Shows battle message 11, the explanation of an item, above the windows.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a what is explained and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxHelp11Entry(u16 a, bool c)
{
    return BattleGfxHelpMessage11(a, c);
}

/*
 * @routine CD:0030 BattleGfxHelp12Entry
 * WHAT IT DOES: Shows battle message 12, a second kind of explanation, above the windows.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a what is explained and carry. Exit: A's high byte and carry.
 */
struct r_a16_c BattleGfxHelp12Entry(u16 a, bool c)
{
    return BattleGfxHelpMessage12(a, c);
}

/*
 * @routine CD:0033 BattleGfxEnemySpeechEntry
 * WHAT IT DOES: Shows a line of an enemy's speech.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: a the line. Exit: A's high byte.
 */
u16 BattleGfxEnemySpeechEntry(u16 a)
{
    return BattleGfxEnemySpeech(a);
}

/*
 * @routine CD:0036 BattleGfxScreenIdleEntry
 * WHAT IT DOES: Holds the battle while a full screen effect has the machine to itself.
 * HOW: Goes on to the routine that does it.
 * WAITS: as the routine it goes to.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenIdleEntry(void)
{
    BattleGfxHoldForFullScreen();
}

/*
 * @routine CD:0039 BattleGfxScreenStart
 * WHAT IT DOES: Starts the battle's screen.
 * HOW: Calls the routine in the other bank that does it.
 * WAITS: as that routine does.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxScreenStart(void)
{
    BattleGfxStartScreen();
}

/*
 * @routine CD:003E BattleGfxScreenShakeStart
 * WHAT IT DOES: Starts a shaking of the screen.
 * HOW: Calls the routine in the other bank that does it; the kind of shaking lies in work RAM.
 * WAITS: no.
 * Entry: a, of which only the high byte counts. Exit: A's high byte.
 */
u16 BattleGfxScreenShakeStart(u16 a)
{
    return BattleGfxScreenOrder(a);
}
