/* The name of a place on the world map: a line of text in letters of their own widths, made of
 * eight sprites, that hangs over the leader or under the Epoch. */
#include "ct.h"

enum { NAME_WAITS = 1, CODE_BANK = 0xC2, WORK_BANK = 0x7E };

/*
 * @routine C2:5628 WorldPlaceNameRun
 * WHAT IT DOES: The object of the place's name, once a frame.
 * HOW: The object's state picks the handler: start, wait for a name, draw the letters, show.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldPlaceNameRun(u16 x)
{
    return WorldPlaceNameState((u16)((rd16(world_object_state + x) & 0x00FF) << 1));
}

/*
 * @routine C2:563F WorldPlaceNameStart
 * WHAT IT DOES: Sets the object of the place's name up.
 * HOW: Sets the sprite's attributes and gives it a picture of eight sprites that is built in work
 * RAM, because how many are shown can change. Goes straight on to waiting for a name.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldPlaceNameStart(void)
{
    u16 slot = rd16(world_current_object);

    inc8(world_object_state + slot);
    wr8(world_object_look + slot, 0xB0);
    wr8(world_object_tiles + slot, 0);
    wr8(world_object_tiles_high + slot, 0);
    WorldPlaceNameBuildPicture();
    slot = rd16(world_current_object);
    wr16(world_object_animation + slot, PTR(world_place_name_picture));
    wr8(world_object_animation_bank + slot, WORK_BANK);
    return WorldPlaceNameWait();
}

/*
 * @routine C2:5663 WorldPlaceNameWait
 * WHAT IT DOES: Waits until there is a name to show, and has its text begun.
 * HOW: The name's number, the list of names, the way of drawing and the room for the letters are given
 * to the text program. The first letter is drawn at once.
 * WAITS: no; looks again each frame.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldPlaceNameWait(void)
{
    enum { PLACE_NAMES = 0xF400, NAMES_BANK = 0xC6, ONE_LINE = 2 };
    u16 slot;

    if (rd8(world_place_name) == 0) {
        return false;
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    wr8(world_other_y_or_animation_wait + slot, 0);
    wr8(text_number, rd8(world_place_name));
    wr16(text_list_pointer, PLACE_NAMES);
    wr8(text_list_bank, NAMES_BANK);
    wr8(text_manner, ONE_LINE);
    wr16(text_letters_pointer, PTR(world_place_name_letters));
    wr8(text_letters_pointer_bank, WORK_BANK);
    TextStart();
    return WorldPlaceNameDraw();
}

/*
 * @routine C2:5699 WorldPlaceNameDraw
 * WHAT IT DOES: Draws one letter of the name a frame, and at the end asks for the picture to be sent.
 * HOW: The text program says when it has more to come. The finished letters are two rows of 384 bytes;
 * both are put on the list of what the next vertical blank sends to video memory. The list is
 * marked as being written meanwhile. Shows the name in the same frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldPlaceNameDraw(void)
{
    enum { MORE_TO_COME = 0x10, TO_VIDEO = 0x80, ROW_BYTES = 0x0180 };
    u16 slot;
    u8 entry;

    wr8(text_letters_per_call, 1);
    TextStep();
    if (rd8(text_stop) == MORE_TO_COME) {
        return false;
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    inc8(world_transfers_being_listed);
    entry = rd8(world_transfers_end);
    wr8(world_transfers + 2 + entry, WORK_BANK);
    wr8(world_transfers + 10 + entry, WORK_BANK);
    wr8(world_transfers + 7 + entry, TO_VIDEO);
    wr8(world_transfers + 15 + entry, TO_VIDEO);
    wr16(world_transfers + entry, PTR(world_place_name_letters));
    wr16(world_transfers + 8 + entry, PTR(world_place_name_letters) + 0x0200);
    wr16(world_transfers + 3 + entry, 0x1E00);
    wr16(world_transfers + 11 + entry, 0x1F00);
    wr16(world_transfers + 5 + entry, ROW_BYTES);
    wr16(world_transfers + 13 + entry, ROW_BYTES);
    wr8(world_transfers_end, (u8)(entry + 0x10));
    wr8(world_transfers_being_listed, 0);
    return WorldPlaceNameShow();
}

/*
 * @routine C2:56F9 WorldPlaceNameShow
 * WHAT IT DOES: Shows the name, centred over the leader or 64 pixels below the Epoch.
 * HOW: When there is no name any more, or it is to be drawn anew, the letters are cleared and the
 * object waits again. While the Epoch goes through time nothing is shown. The American version
 * always shows six sprites and moves the name left by half the width the letters came to. The
 * Japanese one, whose letters are all as wide, takes the number of sprites and the way to the left
 * from two lists by the number of letters.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldPlaceNameShow(void)
{
    enum { IN_TIME = 0x10, BY_EPOCH = 2 };
    u16 slot = rd16(world_current_object);
    u16 aside;
#if JP
    u8 letters;
#endif

    if (rd8(world_place_name) == 0) {
        wr8(world_object_state + slot, NAME_WAITS);
        WorldPlaceNameClear();
    } else if (rd8(world_place_name_again) != 0) {
        wr8(world_object_state + slot, NAME_WAITS);
        wr8(world_place_name_again, 0);
        WorldPlaceNameClear();
        return false;
    }
    if ((rd8(world_epoch_status) & IN_TIME) != 0) {
        return false;
    }
    slot = rd16(world_current_object);
    if ((rd16(world_travel_by) & 0x00FF) == BY_EPOCH) {
        wr16(world_object_x + slot, rd16(world_epoch_x));
        wr16(world_object_y + slot, (u16)(rd16(world_epoch_y) + 64));
    } else {
        wr16(world_object_x + slot, rd16(world_walker_places));
        wr16(world_object_y + slot, rd16(world_walker_places + 2));
    }
#if JP
    letters = rd8(text_letters_in_line);
    wr8(world_place_name_picture + 4, rd8(world_place_name_sprites + letters));
    aside = rd8(world_place_name_offsets + letters);
    if ((aside & 0x0080) != 0) {
        aside |= 0xFF00;
    }
#else
    wr8(world_place_name_picture + 4, 6);
    aside = (u16)-((rd16(text_pixel_x) & 0x00FF) >> 1);
#endif
    slot = rd16(world_current_object);
    wr16(world_object_x + slot, (u16)(aside + rd16(world_object_x + slot)));
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:5775 WorldPlaceNameBuildPicture
 * WHAT IT DOES: Lays the picture of the place's name in work RAM: how eight sprites side by side make a
 * line.
 * HOW: Copies 4 bytes of an animation script and the 25 bytes of the picture it shows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPlaceNameBuildPicture(void)
{
    enum { PICTURE_BYTES = 25 };

    wr16(world_place_name_picture, rd16(world_place_name_picture_source));
    wr16(world_place_name_picture + 2, rd16(world_place_name_picture_source + 2));
    move_up(world_place_name_picture + 4, AT(CODE_BANK, VER(0x57C6, 0x57CF)), PICTURE_BYTES);
}

/*
 * @routine C2:5798 WorldPlaceNameClear
 * WHAT IT DOES: Clears the room the letters of a place's name are drawn in.
 * HOW: Writes a zero word and copies it along, 1024 bytes in all.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldPlaceNameClear(void)
{
    enum { LETTER_BYTES = 0x0400 };

    wr16(world_place_name_letters, 0);
    move_up(world_place_name_letters + 1, world_place_name_letters, LETTER_BYTES - 1);
}
