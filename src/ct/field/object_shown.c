/* Which of the map's objects are on the screen: they are taken in when they come near its edges and let go
   when they leave, with their pictures, palettes and places in the lists the sprites are drawn from. */
#include "ct.h"

enum {
    SHOWN = 0x80,               /* an object's state */
    NOBODY = 0x80,              /* in the lists: no object */
    MEMBER_KINDS = 3,           /* the kinds of an object: 0 to 2 are the party's three, */
    KIND_FIXED = 7,             /* pictures that do not change, */
    KIND_EVENT = 8,             /* and those events move by themselves */
    FIRST_MEMBER_PALETTE = 5,   /* the party's three have sprite palettes 5 to 7 */
    WINDOW_ROLLS_UP = 0x0D      /* a step of the text window */
};

/*
 * @routine C0:A7E9 ObjectStatesClear
 * WHAT IT DOES: Begins a map with no object on the screen.
 * HOW: Two bytes for each of the map's objects, 0 and $FF, go through the work RAM port.
 * WAITS: no.
 * Entry: the number of objects is known. Exit: nothing.
 */
void ObjectStatesClear(void)
{
    u8 left;

    wr16(WMADDL, PTR(object_on_screen));
    wr8(WMADDH, 0);
    left = rd8(script_object_count);
    do {
        wr8(WMDATA, 0);
        wr8(WMDATA, 0xFF);
        left--;
    } while (left != 0);
}

/* An object that has just been moved and is on the screen: its picture's next step, and its place in the
   lists by the row it now stands in. */
static u16 show_object(u16 a)
{
    ObjectAnimationTick();
    (void)ObjectRowLeave(a);
    a = ObjectScreenPlace();
    ObjectRowEnter();
    return a;
}

/* A member of the party goes to the head of its row's list, so that it is drawn over the others there. */
static u16 bring_to_front(u16 a, u8 member)
{
    if (rd8(object_on_screen + member) != 0) {
        wr8(current_object, member);
        a = ObjectRowLeave(a);
        ObjectRowEnter();
    }
    return a;
}

/*
 * @routine C0:A810 ObjectsMoveAndShow
 * WHAT IT DOES: The objects' frame: moves each, sees whether it is on the screen, and brings its picture and
 * its place in the drawing order up to date.
 * HOW: Goes through all objects by kind. The party's three and the others have a routine each for moving. One
 * kind is only looked at, and one is left alone here. In the end the second member and then the leader are
 * put at the head of their rows, but not when the last object of the map is one of the party.
 *   The end of the loop is a comparison with a sign, so it holds for up to 64 objects.
 * WAITS: no.
 * Entry: the high byte of a is only handed through. Exit: nothing.
 */
void ObjectsMoveAndShow(u16 a)
{
    u8 object = 0;
    u8 member;
    bool party;

    wr8(object_loop_end, (u8)(rd8(script_object_count) << 1));
    do {
        u8 kind;

        wr8(current_object, object);
        kind = rd8(object_type + object);
        party = kind < MEMBER_KINDS;
        if (party) {
            struct r_a16_c shown = ObjectShownCheck(ObjectMoveMember(a));

            a = shown.c ? show_object(shown.a) : shown.a;
        } else if (kind == KIND_FIXED) {
            ObjectFixedShownCheck();
        } else if (kind != KIND_EVENT) {
            struct r_a16_c shown = ObjectShownCheck(ObjectMove(a));

            a = shown.c ? show_object(shown.a) : shown.a;
        }
        object = (u8)(rd8(current_object) + 2);
    } while ((u8)(object - rd8(object_loop_end)) & 0x80);
    if (party) {
        return;
    }

    member = rd8(second_member_object);
    if (!(member & 0x80)) {
        a = bring_to_front(a, member);
    }
    member = rd8(leader_object);
    if (!(member & 0x80)) {
        (void)bring_to_front(a, member);
    }
}

/* The view's edges with a margin, in half tiles, kept for the comparison: none goes past 0 or 255. */
static void view_with_margin(void)
{
    u8 edge = rd8(view_left);

    wr8(field_scratch_c3, edge >= 4 ? (u8)(edge - 4) : 0);
    edge = rd8(view_right);
    wr8(shown_right_edge, edge < 0xFC ? (u8)(edge + 4) : 0xFF);
    edge = rd8(view_top);
    wr8(field_scratch_c5, edge >= 2 ? (u8)(edge - 2) : 0);
    edge = rd8(view_bottom);
    wr8(shown_lower_edge, edge < 0xFB ? (u8)(edge + 5) : 0xFF);
}

/* Whether the object's tile is inside the edges kept. */
static bool inside_view(u8 object)
{
    u8 at = (u8)(rd8(object_map_column + object) << 1);

    if (at < rd8(field_scratch_c3)) {
        return false;
    }
    if (at >= rd8(shown_right_edge)) {
        return false;
    }
    at = (u8)(rd8(object_map_row + object) << 1);
    if (at < rd8(field_scratch_c5)) {
        return false;
    }
    return at < rd8(shown_lower_edge);
}

/* Whether a member of the party gets no palette, because an object with other colours has his. */
static bool palette_refused(u8 object)
{
    u8 type = rd8(object_type + object);
    u8 owner;

    if ((rd8(field_state_switches) & 0x80) || type >= MEMBER_KINDS) {
        return false;
    }
    owner = rd8(sprite_palette_owners + FIRST_MEMBER_PALETTE + type);
    return !(owner & NOBODY) && rd16(object_colours_address + owner) != rd16(object_colours_address + object);
}

/* An object comes onto the screen: in no list yet, its picture from the beginning, and by its type a palette
   and a slot for its pictures. A member whose palette is refused comes back from there with a 16 bits wide,
   and SpriteSlotTake, which has no slot for him, then leaves his type and kind in it, times 2. */
static u16 take_in(u16 a, u8 object)
{
    bool refused = palette_refused(object);

    wr8(object_before_in_row + object, NOBODY);
    wr8(object_after_in_row + object, NOBODY);
    wr8(object_on_screen + object, SHOWN);
    wr8(object_animation_step + object, 0);
    wr8(object_pose_ticks + object, 0);
    wr8(object_sprite_state + object, 0);
    wr8(object_pose + object, 0xFF);
    a = SpriteSlotTake(ObjectTakePalette(a));
    if (refused) {
        a = rd16(object_type + object);
        if (!(a & 0x8000)) {
            a = (u16)(a * 2);
        }
    }
    return a;
}

/*
 * @routine C0:A88D ObjectShownCheck
 * WHAT IT DOES: Tells whether an object is on the screen or near it, and does what goes with its coming and
 * going.
 * HOW: Only an object of a kind, whose drawing is switched on, can be there. Its tile is compared with the
 * view's edges, a margin added to each. One that comes in is set up, gets a palette and a slot for its
 * pictures and goes into the list of its row; one that goes out gives all of that back, and its pictures'
 * room. If the one that goes was speaking and the script has asked for no place of the text window, the
 * window rolls up. A counted animation of an object that is not there is held at two turns to go.
 * WAITS: no.
 * Entry: the object handled; the high byte of a is only handed through. Exit: c = true if it is to be
 * drawn.
 */
struct r_a16_c ObjectShownCheck(u16 a)
{
    u8 object = rd8(current_object);

    if (!(rd8(object_type + object) & 0x80)) {
        u8 drawn = rd8(object_drawing_state + object);

        if (drawn != 0 && !(drawn & 0x80)) {
            view_with_margin();
            object = rd8(current_object);
            if (inside_view(object)) {
                if (!(rd8(object_on_screen + object) & 0x80)) {
                    a = take_in(a, object);
                    ObjectRowEnter();
                }
                return (struct r_a16_c){ a, true };
            }
        }
    }

    if (rd8(object_on_screen + object) & 0x80) {
        wr8(object_on_screen + object, 0);
        ObjectTileRoomFreeAll();
        ObjectReleasePalette();
        a = SpriteSlotGiveBack();
        a = ObjectRowLeave(a);
        object = rd8(current_object);
        if (rd8(object_text_shown + object) != 0 && rd8(dialogue_place_wanted) == 0) {
            wr8(dialogue_step, WINDOW_ROLLS_UP);
        }
    }
    if (rd8(object_animation_turns + object) != 0) {
        wr8(object_animation_turns + object, 2);
    }
    return (struct r_a16_c){ a, false };
}

/*
 * @routine C0:A942 ObjectPaletteLetGo
 * WHAT IT DOES: Gives an object's palette back, and says no in the carry. Nothing calls it.
 * HOW: One call.
 * WAITS: no.
 * Entry: the object handled. Exit: nothing.
 */
void ObjectPaletteLetGo(void)
{
    ObjectReleasePalette();
}

/*
 * @routine C0:A947 ObjectFixedShownCheck
 * WHAT IT DOES: Marks an object of the fixed kind as on the screen or not; nothing else goes with it.
 * HOW: The edges get a margin, but none above, and are not held between 0 and 255. The comparisons look at
 * the sign of the differences.
 * WAITS: no.
 * Entry: the object handled. Exit: nothing.
 */
void ObjectFixedShownCheck(void)
{
    u8 object, at;
    bool inside = false;

    wr8(field_scratch_c3, (u8)(rd8(view_left) - 4));
    wr8(shown_right_edge, (u8)(rd8(view_right) + 4));
    wr8(field_scratch_c5, rd8(view_top));
    wr8(shown_lower_edge, (u8)(rd8(view_bottom) + 5));
    object = rd8(current_object);
    at = (u8)(rd8(object_map_column + object) << 1);
    if (!((u8)(at - rd8(field_scratch_c3)) & 0x80) && ((u8)(at - rd8(shown_right_edge)) & 0x80)) {
        at = (u8)(rd8(object_map_row + object) << 1);
        inside = !((u8)(at - rd8(field_scratch_c5)) & 0x80) && ((u8)(at - rd8(shown_lower_edge)) & 0x80);
    }
    wr8(object_on_screen + object, inside ? SHOWN : 0);
}

/*
 * @routine C0:B0E6 ObjectsShowAtStart
 * WHAT IT DOES: Shows the objects that are on the screen when a map begins, before its first picture.
 * HOW: Each object with a kind, except the fixed ones, is tested. For one that came in follow its place on
 * the screen and in the lists, all of its picture's transfers sent at once, and its entry in a short list
 * cleared. Then the list of sprites is built.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectsShowAtStart(void)
{
    u8 object = 0;

    wr8(object_loop_end, (u8)(rd8(script_object_count) << 1));
    do {
        u8 kind;

        wr8(current_object, object);
        kind = rd8(object_type + object);
        if (!(kind & 0x80) && kind != KIND_FIXED && ObjectTakeInAtStart(object)) {
            (void)ObjectScreenPlace();
            ObjectRowEnter();
            wr8(object_upload_slot, 0);
            while (ObjectPoseMake()) {
            }
            (void)ObjectPicturesUpload(0);
            ObjectTileRoomFreeAll();
        }
        object = (u8)(rd8(current_object) + 2);
    } while (object < rd8(object_loop_end));
    SpriteListBuild();
}

/*
 * @routine C0:B127 ObjectTakeInAtStart
 * WHAT IT DOES: Sets an object up if it is on the screen when a map begins.
 * HOW: As the check of every frame, with other margins: none above, and the left edge is held at 0 by its
 * sign. It is set up whether it was on the screen before or not, and is in no list yet.
 * WAITS: no.
 * Entry: x = the object. Exit: true if it is on the screen.
 */
bool ObjectTakeInAtStart(u8 x)
{
    u8 drawn = rd8(object_drawing_state + x);
    u8 edge;

    if (drawn == 0 || (drawn & 0x80)) {
        return false;
    }
    edge = (u8)(rd8(view_left) - 4);
    wr8(field_scratch_c3, (edge & 0x80) ? 0 : edge);
    wr8(shown_right_edge, (u8)(rd8(view_right) + 4));
    edge = rd8(view_top);
    wr8(field_scratch_c5, (edge & 0x80) ? 0 : edge);
    wr8(shown_lower_edge, (u8)(rd8(view_bottom) + 5));
    x = rd8(current_object);
    if (!inside_view(x)) {
        return false;
    }
    (void)take_in(0, x);
    return true;
}

/*
 * @routine C0:B192 ObjectSpritesClear
 * WHAT IT DOES: Marks every object as having no sprites built yet, and empties a list of four objects.
 * HOW: A byte of every object is set to 0, then the routine for the list goes on.
 * WAITS: no.
 * Entry: the number of objects is known. Exit: nothing.
 */
void ObjectSpritesClear(void)
{
    u8 left = rd8(script_object_count);
    u8 object = 0;

    do {
        wr8(DP(object_sprite_state, object), 0);
        object = (u8)(object + 2);
        left--;
    } while (left != 0);
    ObjectTileRoomClear();
}
