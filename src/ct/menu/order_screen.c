/* The screen for the party's order: taking a member and putting the member in another place. */
#include "ct.h"

/* The record of what goes to video memory (bank C2). */
enum { SEND_TEXT = VER(0xFBE3, 0xFCC2) };
enum { CONFIRM = 0x80, CANCEL = 0x40 };
/* Marks of a place in the party: nobody there, or somebody who has to stay. */
enum { PLACE_EMPTY = 0x80, PLACE_FIXED = 0x40, NO_PLACE = 0xFF };
enum { ACTIVE_MEMBERS = 3 };
enum { FIGURE_BYTES = 0x40, ALL_FIGURES = 0x01C0 };

/*
 * @routine C2:C627 MenuOrderStart
 * WHAT IT DOES: First step of the screen for the party's order.
 * HOW: With fewer than two members who can change places it goes back to the menu's list with the sound for
 * no. Otherwise the cursor goes to the first who can.
 * WAITS: no.
 * Entry: the cursor's last place at $7F. Exit: nothing.
 */
void MenuOrderStart(void)
{
    u8 place = rd8(list_scroll_first);
    u8 members = rd8(setting_shown_or_movable_active);

    members = (u8)(members + rd8(setting_shown_or_movable_reserve));
    if (members < 2) {
        wr8(menu_screen, 0);
        inc8(menu_step);
        MenuSoundOne();
        return;
    }
    MenuOrderFindPlace(place);
    (void)MenuCursorSound(0);
    MenuOrderOpen();
}

/*
 * @routine C2:C648 MenuOrderNextPlace
 * WHAT IT DOES: Goes on to the next place of the party in the search for somebody who can be moved.
 * HOW: Goes into the routine below, which comes back here for a place that will not do.
 * WAITS: no.
 * Entry: X is the place. Exit: nothing.
 */
void MenuOrderNextPlace(u8 x)
{
    MenuOrderFindPlace((u8)(x + 1));
}

/*
 * @routine C2:C649 MenuOrderFindPlace
 * WHAT IT DOES: Puts the cursor on the first member, from a place on, who can be moved.
 * HOW: Places that are empty or whose member has to stay are left out. Nobody is taken yet, and the screen
 * goes on a step.
 * WAITS: no.
 * Entry: X is the place to begin with. Exit: the cursor at $54.
 */
void MenuOrderFindPlace(u8 x)
{
    if (rd8(order_screen_places + x) & (PLACE_EMPTY | PLACE_FIXED)) {
        MenuOrderNextPlace(x);
        return;
    }
    wr8(menu_cursor, x);
    wr8(screen_work, NO_PLACE);
    wr8(exchange_second_place, NO_PLACE);
    inc8(menu_step);
}

/*
 * @routine C2:C65D MenuOrderTakeStep
 * WHAT IT DOES: Second step of the screen for the party's order: choosing the member to move.
 * HOW: Confirm takes the member, cancel leaves the screen, all else moves the cursor.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderTakeStep(void)
{
    u8 buttons, before;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (buttons & CONFIRM) {
        MenuOrderTake();
        return;
    }
    if (buttons & CANCEL) {
        MenuOrderLeave();
        return;
    }
    MenuOrderMove();
    before = rd8(cursor_before);
    if (before != rd8(menu_cursor)) {
        (void)MenuCursorSound(0);
    }
}

/*
 * @routine C2:C674 MenuOrderTake
 * WHAT IT DOES: Takes the member under the cursor, to be put in another place or to be exchanged.
 * HOW: The place and the list's first row are noted, a second cursor stays on the member, and one of the
 * list of reserve members gets a frame of tiles copied from the maps.
 * WAITS: no.
 * Entry: the cursor's place at $7F, the member's at $0F0D. Exit: nothing.
 */
void MenuOrderTake(void)
{
    u8 place, row;

    (void)MenuCursorSound(0);
    wr8(second_hand_list_scroll, rd8(order_list_scroll));
    place = rd8(list_scroll_first);
    wr8(menu_cursor, place);
    wr8(second_hand_row, place);
    row = (u8)(place - ACTIVE_MEMBERS);
    if (!(row & 0x80)) {
        bool carry;

        wr8(menu_work, (u8)(row << 1));
        carry = (row & 0x40) != 0;
        row = (u8)(row << 2);
        row = add8(row, rd8(menu_work), &carry);
        wr8(window_command + 1, (u8)(row + 2));
        wr8(window_command, 0x13);
        wr16(tile_map_place, PTR(layer_1_map));
        wr16(window_command + 2, 0x2002);
        wr16(window_command + 4, 0x060A);
        MenuCommandCopy();
    }
    wr8(screen_work, rd8(gauge_chosen_or_order_place));
    inc8(menu_step);
    MenuStartOrderHand();
}

/*
 * @routine C2:C6B3 MenuOrderLeave
 * WHAT IT DOES: Leaves the screen for the party's order; the menu's list gets the cursor again.
 * HOW: Forgets what was taken, then goes to the routine all screens leave by.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderLeave(void)
{
    MenuOrderForget();
    MenuBackToMain();
}

/*
 * @routine C2:C6B9 MenuOrderPutStep
 * WHAT IT DOES: Third step of the screen for the party's order: choosing where the member who was taken
 * goes.
 * HOW: Confirm exchanges the two places, unless the member there has to stay; cancel gives up. Both go back
 * to choosing a member.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderPutStep(void)
{
    u8 buttons;

    (void)MenuReadButtons(0, 0);
    buttons = rd8(menu_buttons);
    if (!(buttons & (CONFIRM | CANCEL))) {
        u8 before;

        MenuOrderMove();
        before = rd8(cursor_before);
        if (before != rd8(menu_cursor)) {
            (void)MenuCursorSound(0);
        }
        return;
    }
    if ((buttons & CONFIRM) && !(rd8(gauge_chosen_or_order_place) & PLACE_FIXED)) {
        wr8(exchange_second_place, rd8(gauge_chosen_or_order_place));
        MenuOrderExchange();
    }
    (void)MenuCursorSound(0);
    wr8(menu_cursor, rd8(list_scroll_first));
    dec8(menu_step);
    MenuOrderForget();
}

/*
 * @routine C2:C6E7 MenuOrderForget
 * WHAT IT DOES: Forgets which member was taken and puts the second cursor and the lit figure away.
 * HOW: Stops the second cursor's task and takes the colours back in the seven figures' slots.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderForget(void)
{
    u16 slot;

    wr8(screen_work, NO_PLACE);
    wr8(exchange_second_place, NO_PLACE);
    (void)MenuTasksStop(0x40, 0);
    slot = rd16(menu_zero);
    do {
        wr8(figure_pose + slot, 0);
        slot = (u16)(slot + FIGURE_BYTES);
    } while (slot < ALL_FIGURES);
}
