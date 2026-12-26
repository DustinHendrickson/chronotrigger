/* The drawing order of the objects: a list for each row of the screen, so that who stands lower is drawn over
   who stands higher. An object knows the one before and the one after it in its row's list. */
#include "ct.h"

enum {
    NOBODY = 0x80               /* no object, in the heads of the rows and in the objects' links */
};

/* The row an object is in: pairs of screen lines, as an index of the heads, which are two bytes apart. */
static u8 row_of(u8 object)
{
    return (rd8(object_screen_y + object) >> 1) & 0xFE;
}

/*
 * @routine C0:A98A ObjectRowLeave
 * WHAT IT DOES: Takes an object out of the list of its row.
 * HOW: The one before it, or the head of the row if it is the first, is joined to the one after it. An object
 * that is in no list is left as it is.
 *   The one before is stored for the one after even where there is none. That falls on the state of the map's
 * first object, which then counts as not on the screen.
 * WAITS: no.
 * Entry: the object handled; the high byte of a is only handed through. Exit: the high byte is the caller's,
 * or the one after the object.
 */
u16 ObjectRowLeave(u16 a)
{
    u8 object = rd8(current_object);
    u8 before, after, row;

    if (rd8(object_row_state + object) & 0x80) {
        return a;
    }
    before = rd8(object_before_in_row + object);
    if (before & 0x80) {
        row = row_of(object);
        after = rd8(object_after_in_row + object);
        wr8(row_first_object + row, after);
        if (!(after & 0x80)) {
            wr8(object_before_in_row + after, NOBODY);
            after = NOBODY;
        }
        wr8(object_after_in_row + object, after);
        wr8(object_row_state + object, after);
        return a;
    }
    after = rd8(object_after_in_row + object);
    wr8(object_after_in_row + before, after);
    wr8(object_before_in_row + after, before);
    wr8(object_before_in_row + object, NOBODY);
    wr8(object_after_in_row + object, NOBODY);
    wr8(object_row_state + object, NOBODY);
    return W(after, NOBODY);
}

/*
 * @routine C0:A9CD ObjectRowEnter
 * WHAT IT DOES: Puts an object at the head of the list of the row it stands in.
 * HOW: The one that was the head comes after it. An object that is in a list already is left as it is.
 * WAITS: no.
 * Entry: the object handled, with its place on the screen worked out. Exit: nothing.
 */
void ObjectRowEnter(void)
{
    u8 object = rd8(current_object);
    u8 row, head;

    if (!(rd8(object_row_state + object) & 0x80)) {
        return;
    }
    row = row_of(object);
    head = rd8(row_first_object + row);
    if (head & 0x80) {
        wr8(row_first_object + row, object);
        wr8(object_row_state + object, 0);
        wr8(object_before_in_row + object, NOBODY);
        wr8(object_after_in_row + object, NOBODY);
        return;
    }
    wr8(field_scratch_c5, row);
    wr8(object_before_in_row + head, object);
    wr8(object_after_in_row + object, head);
    row = rd8(field_scratch_c5);
    wr8(row_first_object + row, object);
    wr8(object_row_state + object, 0);
}

/*
 * @routine C0:B204 ObjectListsClear
 * WHAT IT DOES: Empties the drawing lists: no row has an object and no object has a neighbour. It means to
 * clear the objects' states as well.
 * HOW: 32 bytes of $80 go through the work RAM port and are copied over the rest of the page in three steps.
 * For the objects' states, two words are written to the port for each object. The port takes one byte only;
 * the other falls on the register of the port's address and sets it back to the beginning of the page. So $FF
 * goes to the second byte of the first object, and all that follows to its first byte, $FF and 0 in turn,
 * which leaves 0 there.
 * WAITS: no.
 * Entry: the number of objects is known. Exit: nothing.
 */
void ObjectListsClear(void)
{
    u8 i;

    wr16(WMADDL, PTR(row_first_object));
    wr8(WMADDH, 0);
    for (i = 0; i < 0x10; i++) {
        wr8(WMDATA, NOBODY);
        wr8(WMDATA, NOBODY);
    }
    move_up(row_first_object + 0x20, row_first_object, 0x20);
    move_up(row_first_object + 0x40, row_first_object, 0x40);
    move_up(row_first_object + 0x80, row_first_object, 0x80);

    wr16(WMADDL, PTR(object_on_screen + 1));
    wr8(WMADDH, 0);
    i = rd8(script_object_count);
    do {
        wr16(WMDATA, 0x00FF);
        wr16(WMDATA, 0x0000);
        i--;
    } while (i != 0);
}
