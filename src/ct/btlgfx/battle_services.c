/* The battle display's front doors: the jumps other banks come in by, the numbered services, and
   the wait for a frame. */
#include "ct.h"

/* A service number or index, doubled for a table of words; the high byte of A goes along. */
static u16 word_index(u16 a)
{
    return W(HI(a), LO(a) << 1);
}

/*
 * @routine C1:0000 BattleGfxStartEntry
 * WHAT IT DOES: The door by which the field program starts a battle's display.
 * HOW: Jumps on.
 * WAITS: as the battle's start does.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartEntry(void)
{
    BattleGfxGoToStart();
}

/*
 * @routine C1:0003 BattleGfxServiceEntry
 * WHAT IT DOES: The door to the numbered display services, used all through the battle's logic.
 * HOW: Jumps on.
 * WAITS: as the service does.
 * Entry: a, the service's number in the low byte. Exit: the high byte of A and the carry as the
 * service leaves them.
 */
struct r_a16_c BattleGfxServiceEntry(u16 a)
{
    return BattleGfxService(a);
}

/*
 * @routine C1:0006 BattleGfxLeaveEntry
 * WHAT IT DOES: The door by which the battle goes back to the program that started it.
 * HOW: Jumps on. What the battle's start had pushed is pulled over there.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxLeaveEntry(u16 a)
{
    BattleGfxGoToLeave(a);
}

/*
 * @routine C1:0009 BattleGfxFrameTransferEntry
 * WHAT IT DOES: The door to one of the display jobs done in the vertical blank.
 * HOW: Jumps on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxFrameTransferEntry(void)
{
    BattleGfxGoToFrameTransfer();
}

/*
 * @routine C1:000C BattleGfxFrameSpritesEntry
 * WHAT IT DOES: The door to the second of the display jobs done in the vertical blank.
 * HOW: Jumps on.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxFrameSpritesEntry(u16 a)
{
    BattleGfxGoToFrameSprites(a);
}

/*
 * @routine C1:000F BattleGfxStartStepEntry
 * WHAT IT DOES: The door to the loading of fonts and window tiles, a step at a time, while a
 * battle starts.
 * HOW: Jumps on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxStartStepEntry(void)
{
    BattleGfxGoToStartStep();
}

/*
 * @routine C1:0012 BattleGfxMenuStepEntry
 * WHAT IT DOES: The door by which the waits of the effect program keep the battle menus alive.
 * HOW: Jumps on.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the same two as the menus leave them.
 */
struct r_a16_c BattleGfxMenuStepEntry(u16 a, bool c)
{
    return BattleGfxMenuStep(a, c);
}

/*
 * @routine C1:0015 BattleGfxNothingEntry
 * WHAT IT DOES: Nothing. No code is known to come here.
 * HOW: Jumps to a return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxNothingEntry(void)
{
    BattleGfxServiceDone();
}

/*
 * @routine C1:0018 BattleGfxTextServiceEntry
 * WHAT IT DOES: The door to the second, one-entry table of services: splitting up a line of text.
 * HOW: Jumps on.
 * WAITS: no.
 * Entry: a, the service's number. Exit: the high byte of A.
 */
u16 BattleGfxTextServiceEntry(u16 a)
{
    return BattleGfxTextService(a);
}

/*
 * @routine C1:001B BattleGfxGoToStart
 * WHAT IT DOES: Goes on to the battle's start in another bank.
 * HOW: A long jump.
 * WAITS: as the battle's start does.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxGoToStart(void)
{
    BattleGfxOpen();
}

/*
 * @routine C1:001F BattleGfxGoToLeave
 * WHAT IT DOES: Goes on to the battle's end in another bank.
 * HOW: A long jump.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxGoToLeave(u16 a)
{
    BattleGfxClose(a);
}

/*
 * @routine C1:0023 BattleGfxStart
 * WHAT IT DOES: Service 0: sets up the whole display of a battle and brings it up.
 * HOW: Fills the battle's variables, draws the panel at the bottom, works out where everyone
 * stands, readies the sprite table, loads the first picture of every fighter, and starts the
 * opening effect. Then it asks over and over whether that is done, and goes on to the last step.
 * WAITS: until the opening effect says that it is done.
 * Entry: nothing. Exit: the high byte of A and the carry as the last step leaves them.
 */
struct r_a16_c BattleGfxStart(void)
{
    u16 a;

    BattleGfxStartRecords();
    BattleGfxDrawPanel();
    BattleGfxFindAllBoxes();
    BattleGfxStartSprites();
    a = BattleGfxDrawAllFighters();
    BattleGfxScreenLiveEntry();
    a = BattleGfxScreenOpenEntry(a);
    while (!BattleGfxScreenMovingEntry()) {
    }
    return BattleGfxPartyReadyPose(a);
}

/*
 * @routine C1:0045 BattleGfxService
 * WHAT IT DOES: Carries out one of the ten display services by its number: 0 sets up the display,
 * 1 puts a character in the line of those who may choose, 2 takes one out, 3 runs one frame of the
 * battle, 5 answers a question about where fighters stand, 6 clears the fallen away, 7 finds the
 * targets of a group kind; the others play the battle's actions.
 * HOW: Twice the number is the index in the table of routines. X, Y and the number come back.
 * WAITS: as the service does.
 * Entry: a, the number. Exit: the number, with the high byte and the carry the service leaves.
 */
struct r_a16_c BattleGfxService(u16 a)
{
    u16 index = word_index(a);
    struct r_a16_c done = BattleGfxServiceTable(index, index, (LO(a) & 0x80) != 0);

    BattleGfxServiceDone();
    done.a = W(HI(done.a), LO(a));
    return done;
}

/*
 * @routine C1:0050 BattleGfxServiceDone
 * WHAT IT DOES: Nothing: the return at the end of the services.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxServiceDone(void)
{
}

/*
 * @routine C1:0065 BattleGfxTextService
 * WHAT IT DOES: Carries out a service of the second table, which has one entry only.
 * HOW: Twice the number is the index in the table of routines.
 * WAITS: no.
 * Entry: a, the number, 0. Exit: the high byte of A.
 */
u16 BattleGfxTextService(u16 a)
{
    return BattleGfxEmptyService(word_index(a));
}

/*
 * @routine C1:006D BattleGfxClearFallen
 * WHAT IT DOES: Service 6: takes the fighters that have fallen off the field.
 * HOW: The work is done in another bank.
 * WAITS: as that routine does.
 * Entry: the high byte of A. Exit: the high byte of A, and the carry.
 */
struct r_a16_c BattleGfxClearFallen(u16 a)
{
    return BattleGfxRemoveFallen(a);
}

/*
 * @routine C1:0072 BattleGfxGoToStartStep
 * WHAT IT DOES: Goes on to the loading of fonts and window tiles.
 * HOW: A long jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxGoToStartStep(void)
{
    BattleGfxStartVramStep();
}

/*
 * @routine C1:0076 BattleGfxGoToFrameTransfer
 * WHAT IT DOES: Goes on to the first of the vertical blank's display jobs.
 * HOW: A long jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxGoToFrameTransfer(void)
{
    BattleGfxBlankTransfers();
}

/*
 * @routine C1:007A BattleGfxGoToFrameSprites
 * WHAT IT DOES: Goes on to the second of the vertical blank's display jobs.
 * HOW: A long jump.
 * WAITS: no.
 * Entry: the high byte of A. Exit: nothing.
 */
void BattleGfxGoToFrameSprites(u16 a)
{
    BattleGfxFrameWork(a);
}

/*
 * @routine C1:007E BattleGfxWaitFrame
 * WHAT IT DOES: Waits until the battle's vertical blank has run once.
 * HOW: Raises a flag that the vertical blank takes down, and has the effect program do its
 * between-frames step until the flag is down.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxWaitFrame(void)
{
    inc8(battle_frame_awaited);
    do {
        BattleGfxScreenIdleEntry();
    } while (rd8(battle_frame_awaited) != 0);
}
