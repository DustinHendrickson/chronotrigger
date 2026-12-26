/* The object scripts' commands that act on the scene: tasks, sounds, places in work RAM, registers and calls.
   */
#include "ct.h"

enum {
    SCRIPT_BANK = 0x7E,
    PLACE = 0x20,               /* in the object's page: where it is in its script */
    FIRST_PAGE = 0x0A00,
    SOUND_TRIES = 0x0200
};

/* The word at the object's place in its script. */
static u16 script_word(u16 page)
{
    return rd16(AT(SCRIPT_BANK, rd16(AT(0x00, page + PLACE))));
}

static u8 script_byte(u16 page)
{
    return rd8(AT(SCRIPT_BANK, rd16(AT(0x00, page + PLACE))));
}

static void skip_byte(u16 page)
{
    (void)inc16(AT(0x00, page + PLACE));
}

/* Lists of tasks are words, 0 where nothing stands. Both searches go on until they find what they look for.
   */
static void take_out(u32 list, u16 task)
{
    u16 at = 0;

    while (rd16(list + at) != task) {
        at += 2;
    }
    wr16(list + at, 0);
}

static void put_in(u32 list, u16 task)
{
    u16 at = 0;

    while (rd16(list + at) != 0) {
        at += 2;
    }
    wr16(list + at, task);
}

/*
 * @routine C3:0BAB SceneScriptAddFrameTask
 * WHAT IT DOES: Script command $FA: from now on a routine of the scene program runs every frame.
 * HOW: The word that follows is the routine; it is put into the list of frame tasks.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptAddFrameTask(u16 list, u16 page)
{
    ScenePutInFrameTask(script_word(page));
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0BBC SceneScriptRemoveFrameTask
 * WHAT IT DOES: Script command $F9: a routine of the scene program no longer runs every frame.
 * HOW: The word that follows is the routine; it is taken out of the list of frame tasks.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptRemoveFrameTask(u16 list, u16 page)
{
    SceneTakeOutFrameTask(script_word(page));
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0BC4 SceneScriptAddBlankTask
 * WHAT IT DOES: Script command $F8: from now on a routine of the scene program runs in every vertical blank.
 * HOW: The word that follows is the routine; it is put into the list of vertical blank tasks.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptAddBlankTask(u16 list, u16 page)
{
    ScenePutInBlankTask(script_word(page));
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0BCC SceneScriptRemoveBlankTask
 * WHAT IT DOES: Script command $F7: a routine of the scene program no longer runs in the vertical blank.
 * HOW: The word that follows is the routine; it is taken out of the list of vertical blank tasks.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptRemoveBlankTask(u16 list, u16 page)
{
    SceneTakeOutBlankTask(script_word(page));
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0BD4 SceneScriptSound
 * WHAT IT DOES: Script command $F6: gives a command to the sound system.
 * HOW: The four bytes that follow are the command. If another is under way it is dropped, though its bytes
 * have been put in place.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptSound(u16 list, u16 page)
{
    wr16(sound_command, script_word(page));
    skip_byte(page);
    skip_byte(page);
    wr16(sound_value_2, script_word(page));
    if (rd8(scene_without_sound) == 0) {
        SoundDoorRequest();
    }
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0BEF SceneScriptSoundDirect
 * WHAT IT DOES: An older way to give a sound command, straight to the sound program. Nothing found calls it.
 * HOW: Puts the four bytes on the ports and waits until the first comes back; after 512 looks it puts them
 * there again. Then it would go on with the script. The page here stands for the one it was meant to run
 * with.
 * WAITS: for the sound program's answer.
 * Entry: the command in work RAM. Exit: nothing.
 */
void SceneScriptSoundDirect(void)
{
    for (;;) {
        u8 command;

        wr8(APUIO3, rd8(sound_value_3));
        wr8(APUIO2, rd8(sound_value_2));
        wr8(APUIO1, rd8(sound_value_1));
        command = rd8(sound_command);
        wr8(APUIO0, command);
        for (u16 tries = SOUND_TRIES; tries != 0; tries--) {
            if (command == rd8(APUIO0)) {
                (void)SceneScriptSkipWord(0, FIRST_PAGE);
                return;
            }
        }
    }
}

/*
 * @routine C3:0C19 SceneScriptPutByte
 * WHAT IT DOES: Script command $F1: writes a byte into low work RAM or a register.
 * HOW: A word with the place, then the byte. The place is one of bank 0.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptPutByte(u16 list, u16 page)
{
    u16 target = script_word(page);

    skip_byte(page);
    skip_byte(page);
    wr8(AT(0x00, target), script_byte(page));
    return SceneScriptSkipByteFar(list, page);
}

/*
 * @routine C3:0C2A SceneScriptWaitForMusic
 * WHAT IT DOES: Script command $F5: the script goes on once the music has reached a mark.
 * HOW: The sound program shows a counter on its third port, read until two looks agree. While its low four
 * bits are below the byte that follows, the script steps back to the command and the frame ends.
 * WAITS: only for two equal looks at the port.
 * Entry: list carried through; page the object's page. Exit: the counter and the last carry, or what the last
 * command left.
 */
struct r_a8_y16_c SceneScriptWaitForMusic(u16 list, u16 page)
{
    u8 mark, wanted;

    do {
        mark = rd8(APUIO2);
    } while (mark != rd8(APUIO2));
    mark &= 0x0F;
    wanted = script_byte(page);
    if (((u8)(mark - wanted) & 0x80) == 0) {
        return SceneScriptSkipByteFar(list, page);
    }
    (void)dec16(AT(0x00, page + PLACE));
    return (struct r_a8_y16_c){ mark, list, mark >= wanted };
}

/*
 * @routine C3:0C41 SceneScriptPutWord
 * WHAT IT DOES: Script command $F2: writes a word into low work RAM or a pair of registers.
 * HOW: A word with the place, then the word to write. The place is one of bank 0. Written to an object's
 * place in its script, it sets that object to another script.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptPutWord(u16 list, u16 page)
{
    u16 target = script_word(page);

    skip_byte(page);
    skip_byte(page);
    wr16(AT(0x00, target), script_word(page));
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0C51 SceneScriptRunRoutine
 * WHAT IT DOES: Script command $F0: runs a routine of the scene program once.
 * HOW: The word that follows is its address, kept in work RAM for the jump. A routine that sets the script's
 * place itself has 2 added to it here.
 * WAITS: whatever the routine waits for.
 * Entry: list handed to the routine; carry the last one; page the object's page. Exit: what the last command
 * left.
 */
struct r_a8_y16_c SceneScriptRunRoutine(u16 list, bool carry, u16 page)
{
    wr16(system_scene_scratch, script_word(page));
    list = SceneRunForScript(list, carry, page);
    return SceneScriptSkipWord(list, page);
}

/*
 * @routine C3:0C5F SceneScriptPutRegister
 * WHAT IT DOES: Script command $FB: writes a byte into one of the picture unit's registers.
 * HOW: The byte, then the register's low byte.
 * WAITS: no.
 * Entry: list carried through; page the object's page. Exit: what the last command left.
 */
struct r_a8_y16_c SceneScriptPutRegister(u16 list, u16 page)
{
    u8 value = script_byte(page);

    skip_byte(page);
    wr8(INIDISP + LO(script_word(page)), value);
    return SceneScriptSkipByte(list, page);
}

/*
 * @routine C3:0CB8 SceneTakeOutFrameTask
 * WHAT IT DOES: Takes a routine out of the list of those that run every frame.
 * HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneTakeOutFrameTask(u16 task)
{
    take_out(frame_tasks, task);
}

/*
 * @routine C3:0CCD SceneTakeOutBlankTask
 * WHAT IT DOES: Takes a routine out of the list of those that run in every vertical blank.
 * HOW: Looks through the list and clears its word. If it is not there, the search runs on through work RAM.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void SceneTakeOutBlankTask(u16 task)
{
    take_out(vblank_tasks, task);
}

/*
 * @routine C3:0CE2 ScenePutInFrameTask
 * WHAT IT DOES: Puts a routine into the list of those that run every frame.
 * HOW: Takes the first free word; a full list is not looked for.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void ScenePutInFrameTask(u16 task)
{
    put_in(frame_tasks, task);
}

/*
 * @routine C3:0CF8 ScenePutInBlankTask
 * WHAT IT DOES: Puts a routine into the list of those that run in every vertical blank.
 * HOW: Takes the first free word; a full list is not looked for.
 * WAITS: no.
 * Entry: task the routine. Exit: nothing.
 */
void ScenePutInBlankTask(u16 task)
{
    put_in(vblank_tasks, task);
}
