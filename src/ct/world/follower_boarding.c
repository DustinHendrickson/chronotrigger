/* The followers getting on and off a craft on the world map: the walk to where the leader got on,
 * by a planned way of two legs, and stepping out again where the craft stands. */
#include "ct.h"

enum { BOARD_START = 0, BOARD_ACROSS = 1, BOARD_VERTICAL = 2, BOARD_DONE = 3 };

/*
 * @routine C2:3B6A WorldFollowerBoards
 * WHAT IT DOES: A follower is on the way to a craft to get on.
 * HOW: The object's state picks the handler: start, walk across, walk up or down, on board.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldFollowerBoards(u16 a)
{
    u16 slot = rd16(world_current_object);

    return WorldFollowerBoardState(W(HI(a), rd8(world_object_state + slot) << 1));
}

/*
 * @routine C2:3B7C WorldFollowerLeavesCraft
 * WHAT IT DOES: A follower gets off the craft.
 * HOW: The kind of craft picks the handler.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldFollowerLeavesCraft(u16 a)
{
    return WorldFollowerLeaveKind(W(HI(a), rd8(world_craft_kind) << 1));
}

/*
 * @routine C2:3B8C WorldFollowerLeavesNothing
 * WHAT IT DOES: Nothing: there is no craft to get off.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldFollowerLeavesNothing(void)
{
    return false;
}

/*
 * @routine C2:3B8E WorldFollowerLeavesEpoch
 * WHAT IT DOES: A follower steps out of the Epoch, right where it stands.
 * HOW: The state starts over, the follower gets the Epoch's place, and there is one aboard less.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerLeavesEpoch(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_state + slot, 0);
    wr16(world_object_x + slot, rd16(world_epoch_x));
    wr16(world_object_y + slot, rd16(world_epoch_y));
    dec8(world_epoch_status);
    return false;
}

/*
 * @routine C2:3BA8 WorldFollowerLeavesDactyl
 * WHAT IT DOES: A follower steps down from a Dactyl, where the leader's Dactyl stands.
 * HOW: The state starts over, the follower gets that Dactyl's place, and there is one aboard less.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerLeavesDactyl(void)
{
    u16 slot = rd16(world_current_object);

    wr8(world_object_state + slot, 0);
    wr16(world_object_x + slot, rd16(world_dactyl_x));
    wr16(world_object_y + slot, rd16(world_dactyl_y));
    dec8(world_dactyl_status);
    return false;
}

/*
 * @routine C2:3DE5 WorldFollowerBoardStart
 * WHAT IT DOES: A follower sets out for the craft.
 * HOW: The party's place on whole tiles is the target; the way there is planned, turned to and shown
 * as when following the leader, and the first leg begins in the same frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerBoardStart(void)
{
    enum { ACROSS_FIRST = 0x10 };
    u16 slot = rd16(world_current_object);
    u16 way;

    WorldFollowerTargetParty(slot);
    WorldFollowerDistance(slot);
    slot = WorldFollowerPlan();
    WorldFollowerFirstLeg(slot);
    way = WorldFollowerTurn(slot);
    slot = WorldFollowerShowWalking(way, slot);
    wr8(world_object_frames + slot, 0);
    wr8(world_sprite_x_or_work_word + slot, 0);
    if ((rd8(world_object_plan + slot) & ACROSS_FIRST) != 0) {
        wr8(world_object_state + slot, BOARD_ACROSS);
        return WorldFollowerBoardAcross();
    }
    wr8(world_object_state + slot, BOARD_VERTICAL);
    return WorldFollowerBoardVertical();
}

/* The way is walked. At the party's place the follower gets on; anywhere else it plans anew. */
static void board_or_plan_again(u16 slot)
{
    u16 place = rd16(world_object_x + slot);

    if (place == rd16(world_walker_places)) {
        place = rd16(world_object_y + slot);
        if (place == rd16(world_walker_places + 2)) {
            WorldCraftCountBoarder();
            slot = rd16(world_current_object);
            wr8(world_object_state + slot, BOARD_DONE);
            return;
        }
    }
    wr8(world_object_state + slot, BOARD_START);
    WorldFollowerShowStanding(slot);
}

/*
 * @routine C2:3E17 WorldFollowerBoardAcross
 * WHAT IT DOES: A follower walks a leg to the left or right on its way to the craft.
 * HOW: At the end of the leg the second leg begins, if there is one. When the way is done and the
 * follower stands where the party does, it is on board; if not, it plans again.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerBoardAcross(void)
{
    u16 slot = rd16(world_current_object);
    u16 place = rd16(world_object_x + slot);
    u16 way;
    u8 legs;

    if (place != rd16(world_object_target_x + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
    } else {
        legs = (u8)((rd16(world_object_plan + slot) & 0x000F) - 1);
        if (legs != 0) {
            wr8(world_object_plan + slot, legs);
            wr8(world_object_state + slot, BOARD_VERTICAL);
            WorldFollowerGoVertical(slot);
            way = WorldFollowerTurn(slot);
            WorldFollowerShowWalking(way, slot);
        } else {
            board_or_plan_again(slot);
        }
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:3E7B WorldFollowerBoardVertical
 * WHAT IT DOES: A follower walks a leg up or down on its way to the craft.
 * HOW: Like the leg across, with the other coordinate; a second leg goes left or right.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerBoardVertical(void)
{
    u16 slot = rd16(world_current_object);
    u16 place = rd16(world_object_y + slot);
    u16 way;
    u8 legs;

    if (place != rd16(world_object_target_y + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
    } else {
        legs = (u8)((rd16(world_object_plan + slot) & 0x000F) - 1);
        if (legs != 0) {
            wr8(world_object_plan + slot, legs);
            wr8(world_object_state + slot, BOARD_ACROSS);
            WorldFollowerGoAcross(slot);
            way = WorldFollowerTurn(slot);
            WorldFollowerShowWalking(way, slot);
        } else {
            board_or_plan_again(slot);
        }
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:3EDF WorldFollowerAboard
 * WHAT IT DOES: The follower is on board.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldFollowerAboard(void)
{
    return false;
}

/*
 * @routine C2:3F94 WorldFollowerTargetParty
 * WHAT IT DOES: The follower's target becomes the party's place, on a whole tile.
 * HOW: Drops the low three bits of x and y.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerTargetParty(u16 x)
{
    wr16(world_object_target_x + x, rd16(world_walker_places) & 0xFFF8);
    wr16(world_object_target_y + x, rd16(world_walker_places + 2) & 0xFFF8);
}
