/* Opening the menu and leaving it: the doors other programs come in by, the first set-up, and the
   ways out. */
#include "ct.h"

enum {
    MEMBER_BYTES = 0x50,        /* one character's record */
    MEMBERS_END = 0x2830,       /* just past the seventh record */
    NOBODY = 0x80,              /* a place in the marching order with nobody in it */
    PARTY = 3,
    ALL_MEMBERS = 9,
    SCREEN_OFF = 0x80
};

/*
 * @routine C2:8000 MenuOpenEntry
 * WHAT IT DOES: The door by which the field and the world map open a menu screen.
 * HOW: Goes on to the opening itself. The menu takes over the stack and comes back to the caller by the way
 * out that stands on the stack it keeps, so nothing is handed back here and the caller is never skipped.
 * WAITS: as long as the menu is open.
 * Entry: code says which screen (0 the start, 1 the main menu, 2 a shop, 3 naming, 4 a new game with kept
 * things, 5 changing members, 6 saving); argument is for that screen. Exit: false.
 */
bool MenuOpenEntry(u8 code, u16 argument)
{
    MenuOpen(code, argument, 0);
    return false;
}

/*
 * @routine C2:8002 MenuReadPadEntry
 * WHAT IT DOES: The door by which the other parts of the game have the joypad read.
 * HOW: Goes on to the next door.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: y goes along untouched. Exit: nothing; every register comes back.
 */
void MenuReadPadEntry(u8 y)
{
    MenuReadPadFar(y);
}

/*
 * @routine C2:8004 MenuFieldHelperEntry
 * WHAT IT DOES: The door by which the field asks for one of the small jobs on the party and the bag.
 * HOW: Goes on to the next door.
 * WAITS: no.
 * Entry: job is its number, x and y its arguments. Exit: the job's answer, and x and y.
 */
struct r_a16_x8_y8 MenuFieldHelperEntry(u16 job, u8 x, u8 y)
{
    return MenuFieldHelperFar(job, x, y);
}

/*
 * @routine C2:8006 MenuReadPadFar
 * WHAT IT DOES: Has the joypad read for a caller in another bank.
 * HOW: Calls the reader, which lies in this bank.
 * WAITS: for the hardware to finish reading the joypad.
 * Entry: y goes along untouched. Exit: nothing; every register comes back.
 */
void MenuReadPadFar(u8 y)
{
    MenuReadPad(y);
}

/*
 * @routine C2:800A MenuFieldHelperFar
 * WHAT IT DOES: Has one of the small jobs on the party and the bag done for a caller in another bank.
 * HOW: Calls the chooser, which lies in this bank.
 * WAITS: no.
 * Entry: job is its number, x and y its arguments. Exit: the job's answer, and x and y.
 */
struct r_a16_x8_y8 MenuFieldHelperFar(u16 job, u8 x, u8 y)
{
    return MenuFieldJob(job, x, y);
}

/*
 * @routine C2:800E MenuOpen
 * WHAT IT DOES: Opens the menu on the screen asked for, or starts a new game where nothing has been saved up
 * yet.
 * HOW: The picture and all transfers are switched off and the caller's stack pointer is kept, for the way
 * back. With code 0 and no game in memory the party, the bag and the event memory are emptied, the two marks
 * beside the saved games are cleared, a number that depends on the frame is kept, and the field is started.
 * Otherwise the menu is set up on a stack of its own, the first screen is looked up by the code, the vertical
 * blank is allowed again and the tasks begin.
 * WAITS: it does not come back; the menu's way out returns to the caller.
 * Entry: code and argument as at the door; the last parameter means nothing. Exit: none.
 */
void MenuOpen(u8 code, u16 argument, u8 s1)
{
    (void)s1;
    wr8(menu_code, code);
    wr16(menu_argument, argument);
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, 0x01);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
    wr16(menu_caller_stack, stack_pointer());

    if (rd8(menu_code) == 0 && rd8(game_in_memory) == 0) {
        (void)MenuNewGameMemory();
        wr8(game_in_memory, 1);
        wr8(saved_new_game_plus, 0);
        wr8(saved_rounds, 0);
        wr8(new_game_number, rd8(menu_frame_count));
        MenuStartField();
        return;
    }

    MenuSetUp();
    wr8(member_row, rd8(menu_argument));
    wr8(play_time_stopped, 0);
    code = rd8(menu_code);
    wr8(menu_screen, rd8(menu_code_screens + code));
    wr8(button_repeat_next, 1);
    wr8(button_repeat_wait, 1);
    wr8(NMITIMEN, 0x81);
    MenuTasksBegin();
}

/* Give the sound program an order. */
static void sound_order(u8 order)
{
    wr8(sound_command, order);
    SoundDoorRequest();
}

/*
 * @routine C2:8096 MenuSetUp
 * WHAT IT DOES: Gets everything ready that all menu screens share.
 * HOW: The two jumps for the vertical blank and the timer are copied to $0500. The sound program is told to
 * silence or level what plays (orders $70, $18, $19, $82, $83). The registers are put in order, the lists the
 * screens keep are emptied, and then: screen graphics, the saved games' summary, sprites, the first transfer,
 * who is in the party, the settings, the windows' faces, and the item tables. The two versions call the
 * graphics and the saved games' summary in the other order.
 * WAITS: for the sound program, if it is behind.
 * Entry: nothing. Exit: nothing.
 */
void MenuSetUp(void)
{
    enum { INTERRUPT_JUMPS = 0x8406 };

    move_up(blank_interrupt_jump, AT(0xC2, INTERRUPT_JUMPS), 8);
    wr8(sound_command, 0x70);
    wr8(sound_value_1, 0x00);
    SoundDoorRequest();
    wr8(sound_command, 0x18);
    wr8(sound_value_1, 0xFF);
    wr8(sound_value_2, 0x80);
    SoundDoorRequest();
    sound_order(0x19);
    wr8(sound_command, 0x82);
    wr8(sound_value_1, 0x01);
    wr8(sound_value_2, 0xFF);
    SoundDoorRequest();
    sound_order(0x83);

    MenuResetPicture();
    wr16(layer_1_scroll_down, 0xFFFF);
    wr16(layer_2_scroll_down, 0xFFFF);
    wr16(layer_3_scroll_down, 0xFFFF);
    wr16(menu_zero, 0);
    wr16(cursor_mirrored, 0);
    wr16(blank_letters, 0xFFFF);
    move_up(blank_letters + 2, blank_letters, 0x1E);
    wr16(member_list, 0xFFFF);
    move_up(member_list + 2, member_list, 7);
#if JP
    MenuSlotsRead();
    MenuLoadPictures();
#else
    MenuLoadPictures();
    MenuSlotsRead();
#endif
    MenuHideSprites();
    (void)MenuSendQueue(0);         /* what goes in only comes out again */
    MenuListMembers();
    MenuUnpackSettings();
    MenuFiguresStart();
    MenuBuildItemTables();
    MenuCountLowHitPoints();
}

/*
 * @routine C2:813C MenuCountLowHitPoints
 * WHAT IT DOES: Works out for every character the hit points below which the menu shows them as low.
 * HOW: The most hit points of each of the seven records, divided by ten, into the list at $0D38.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuCountLowHitPoints(void)
{
    u16 member = rd16(menu_zero);
    u16 row = member;

    do {
        wr16(WRDIVL, rd16(member_records + 63 + member));
        wr8(WRDIVB, 10);
        member += MEMBER_BYTES;
        row += 2;
        wr16(active_members_only + row, rd16(RDDIVL));
    } while (row < 14);
}

/*
 * @routine C2:816A MenuListMembers
 * WHAT IT DOES: Lists who is with the party, without gaps.
 * HOW: The nine places of the marching order are gone through. Whoever stands there goes into the list at
 * $0D5F and his place into the one at $0D68. The first three places are also counted at $73, all of them at
 * $75.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuListMembers(void)
{
    u8 place, row = 0;

    wr8(party_count, 0);
    wr8(members_count, 0);
    for (place = 0; place < ALL_MEMBERS; place++) {
        u8 member = rd8(party_members + place);

        if (member & NOBODY) {
            continue;
        }
        wr8(member_list + row, member);
        wr8(member_places + row, place);
        row++;
        if (place < PARTY) {
            inc8(party_count);
        }
        inc8(members_count);
    }
}

/* The picture goes dark, and no interrupt or transfer runs any more. */
static void switch_off(void)
{
    wr8(INIDISP, SCREEN_OFF);
    wr8(NMITIMEN, 0x01);
    wr8(MDMAEN, 0);
    wr8(HDMAEN, 0);
}

/*
 * @routine C2:82B2 MenuLeave
 * WHAT IT DOES: Leaves the menu and goes back to whoever opened it. It is a step of the menu's main task.
 * HOW: All tasks are stopped, what other parts keep about the party is brought up to date, and the picture
 * fades out. Then the stack pointer kept at the opening is taken back, and with it the caller's
 * registers and the way back to it.
 * WAITS: for the picture to fade.
 * Entry: nothing. Exit: it goes on after the call that opened the menu.
 */
void MenuLeave(void)
{
    struct r_x16_y16 at;

    (void)MenuTasksStop(0xFF, 0);
    at = MenuUpdateParty();
    MenuFadeOut(at.x, at.y);
    switch_off();
    resume_stack(rd16(menu_caller_stack));
}

/*
 * @routine C2:82E1 MenuMarkWornAccessories
 * WHAT IT DOES: Notes for the battles which of five special accessories somebody wears.
 * HOW: Five bytes from $2857 are cleared. In each of the seven records an accessory from $AE to $B2 marks its
 * byte with $80, if its own byte among the five from $04A4 is not 0.
 * WAITS: no.
 * Entry: nothing. Exit: x and y as the loop left them, of which only the low bytes count.
 */
struct r_x8_y8 MenuMarkWornAccessories(void)
{
    enum { FIRST = 0xAE, AFTER_LAST = 0xB3 };
    u16 member, last = 0x285C;

    wr16(accessories_worn, 0);
    move_up(accessories_worn + 2, accessories_worn, 3);
    for (member = PTR(member_records); member < MEMBERS_END; member += MEMBER_BYTES) {
        u8 worn = rd8(record_accessory + member);

        if (worn < FIRST || worn >= AFTER_LAST) {
            continue;
        }
        last = worn;
        if (rd8(accessory_marks_base + worn) != 0) {
            wr8(accessory_worn_base + worn, 0x80);
        }
    }
    return (struct r_x8_y8){ LO(MEMBERS_END), LO(last) };
}

/*
 * @routine C2:8320 MenuLeaveToGame
 * WHAT IT DOES: Leaves the start screen for the game, once a saved game has been loaded or a new one begun.
 * HOW: Like the usual way out, but it does not go back to the caller: it runs on into starting the field.
 * WAITS: for the picture to fade.
 * Entry: nothing. Exit: it does not come back.
 */
void MenuLeaveToGame(void)
{
    struct r_x16_y16 at;

    (void)MenuTasksStop(0xFF, 0);
    at = MenuUpdateParty();
    MenuFadeOut(at.x, at.y);
    MenuStartField();
}

/*
 * @routine C2:832F MenuStartField
 * WHAT IT DOES: Starts the game in the field.
 * HOW: Picture, interrupts and transfers off, the stack back to its usual place, and the field's own start.
 * WAITS: it does not come back.
 * Entry: nothing. Exit: none.
 */
void MenuStartField(void)
{
    switch_off();
    FieldEnter();
}

/*
 * @routine C2:834D MenuUpdateParty
 * WHAT IT DOES: Brings up to date what the rest of the game reads about the party after the menu changed it.
 * HOW: For each of the first three places with somebody in it six bytes are copied from bank $D1 to $21BA,
 * $20 bytes on for every one copied; a routine works out from the character and his weapon which six. Then
 * the techniques they know are worked out again, and the special accessories they wear.
 * WAITS: no.
 * Entry: nothing. Exit: x and y as the last part left them.
 */
struct r_x16_y16 MenuUpdateParty(void)
{
    u16 to = PTR(party_weapon_colours);
    u16 place;
    struct r_x8_y8 last;

    for (place = 0; place < PARTY; place++) {
        u8 member = rd8(party_members + place);
        struct r_a16_x16 from;

        if (member & NOBODY) {
            continue;
        }
        from = MenuWeaponColours(member, place);
        move_up(AT(0x7E, to), AT(0xD1, from.x), (u32)from.a + 1);
        to = (u16)(to + from.a + 1 + 0x1A);
    }
    MenuTriplesKnown();
    last = MenuMarkWornAccessories();
    return (struct r_x16_y16){ last.x, last.y };
}
