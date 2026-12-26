/* The slots that objects' pictures have in the sprites' video memory, each noted as free or with the object
   it belongs to. The event commands that load a character or an enemy give the slots out themselves; the
   routine here that would look for a free one is no longer called. */
#include "ct.h"

enum {
    SLOTS_CLEARED = 30,
    SMALL_FROM = 25,            /* objects of one slot look from here down */
    LARGE_FROM = 12,            /* objects of two slots look from here up */
    LARGE_END = 24,
    FREE = 0x80
};

/*
 * @routine C0:6F79 SpriteSlotsFree
 * WHAT IT DOES: Marks every slot for objects' pictures as free.
 * HOW: 30 bytes of $80 through the work RAM port.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteSlotsFree(void)
{
    wr16(WMADDL, PTR(sprite_slot_owners));
    wr8(WMADDH, 0);
    for (int slot = 0; slot < SLOTS_CLEARED; slot++) {
        wr8(WMDATA, FREE);
    }
}

/*
 * @routine C0:6F9A SpriteSlotTake
 * WHAT IT DOES: Nothing is known to call this. It would give the object at work a slot for its pictures, by
 * the object's type.
 * HOW: Only objects of types 3 and 4 get one here; for the others the table leads to a routine that does
 * nothing. It is made for 8-bit index registers, as its two loops show, and for a direct page at 0: with
 * the one the field uses now, the object at work lies 256 bytes further on.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: nothing.
 */
void SpriteSlotTake(void)
{
    u8 type = rd8(object_type + rd8(slot_object));

    if (type & 0x80) {
        return;
    }
    SpriteSlotForType((u8)(type * 2));
}

/*
 * @routine C0:6FB9 SpriteSlotNone
 * WHAT IT DOES: Nothing: the types of object that get no slot this way.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SpriteSlotNone(void)
{
}

/* Works out where a slot's tiles lie and stores that for the object at work. There are two slots to a group
   of 32 tiles. */
static void place_in_slot(u8 slot)
{
    u16 tile;
    u8 object;

    wr16(slot_scratch, (u16)((slot & 0xFE) * 16));
    tile = (u16)((slot & 0x01) * 8);
    tile = (u16)(tile + rd16(slot_scratch));
    wr8(slot_scratch, slot);
    object = rd8(slot_object);
    wr16(object_first_tile + object, tile);
    wr16(object_sprite_list + object, (u16)(rd8(slot_scratch) * 32));
}

/*
 * @routine C0:6FBA SpriteSlotFind
 * WHAT IT DOES: Looks for a free slot for the pictures of the object at work, or for two side by side if it
 * is a large one. Only the dead routine before it leads here.
 * HOW: The object's size is two bits of its picture data. Small ones look from slot 25 down to slot 1,
 * large ones from slot 12 to 23 in steps of two. The slot's first tile and its number times 32 are stored
 * for the object. If all are taken nothing changes. The original also says in the carry whether it found
 * one, and nobody asks. It is made for 8-bit index registers.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: nothing.
 */
void SpriteSlotFind(void)
{
    u8 slot;

    if ((rd8(object_size + rd8(slot_object)) & 0x03) == 0) {
        for (slot = SMALL_FROM; slot != 0; slot--) {
            if (rd8(sprite_slot_owners + slot) & FREE) {
                wr8(sprite_slot_owners + slot, rd8(slot_object));
                place_in_slot(slot);
                return;
            }
        }
        return;
    }
    for (slot = LARGE_FROM; slot < LARGE_END; slot = (u8)(slot + 2)) {
        if (rd8(sprite_slot_owners + slot) & FREE && rd8(sprite_slot_neighbour + slot) & FREE) {
            u8 object = rd8(slot_object);
            wr8(sprite_slot_owners + slot, object);
            wr8(sprite_slot_neighbour + slot, object);
            place_in_slot(slot);
            return;
        }
    }
}

/*
 * @routine C0:7056 SpriteSlotGiveBack
 * WHAT IT DOES: Gives back the slot of the object at work, if the slot is noted as his.
 * HOW: The slot's number comes from the number of its tiles. If the next slot is his too, both are given
 * back.
 * WAITS: no.
 * Entry: the object, in work RAM. Exit: a; only its high byte means anything.
 */
u16 SpriteSlotGiveBack(void)
{
    u16 slot_word = rd16(object_sprite_list + rd8(current_object)) >> 5;
    u8 slot = LO(slot_word);
    u8 object = rd8(current_object);

    if (object != rd8(sprite_slot_owners + slot)) {
        return W(HI(slot_word), object);
    }
    if (object == rd8(sprite_slot_neighbour + slot)) {
        wr8(sprite_slot_neighbour + slot, FREE);
    }
    wr8(sprite_slot_owners + slot, FREE);
    return W(HI(slot_word), FREE);
}
