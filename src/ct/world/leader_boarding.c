/* The leader getting on and off a craft on the world map: the walk to the Epoch or the Dactyls,
 * down or up first and then across, and stepping out again where the craft stands. */
#include "ct.h"

enum { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3 };

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/* The leader's walking picture, for the way the leader looks. */
static void show_leader_walking(void)
{
    wr8(world_argument_1, rd8(party_members));
    WorldWalkerShowWalking();
}

/*
 * @routine C2:3489 WorldLeaderBoards
 * WHAT IT DOES: The leader is on the way to a craft to get on.
 * HOW: The object's state picks the handler: start, walk up or down, walk across, on board.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoards(u16 a)
{
    u16 slot = rd16(world_current_object);

    return WorldLeaderBoardState(W(HI(a), rd8(world_object_state + slot) << 1));
}

/*
 * @routine C2:349B WorldLeaderLeavesCraft
 * WHAT IT DOES: The leader gets off the craft.
 * HOW: The kind of craft picks the handler.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldLeaderLeavesCraft(u16 a)
{
    return WorldLeaderLeaveKind(W(HI(a), rd8(world_craft_kind) << 1));
}

/*
 * @routine C2:34AB WorldLeaderLeavesNothing
 * WHAT IT DOES: Nothing: there is no such craft to get off.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderLeavesNothing(void)
{
    return false;
}

/*
 * @routine C2:34AD WorldLeaderLeavesEpoch
 * WHAT IT DOES: The leader steps out of the Epoch, right where it stands.
 * HOW: The state starts over, leader and party get the Epoch's place, and there is one aboard less.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderLeavesEpoch(void)
{
    u16 slot = rd16(world_current_object);
    u16 place;

    wr8(world_object_state + slot, 0);
    place = rd16(world_epoch_x);
    wr16(world_object_x + slot, place);
    wr16(world_walker_places, place);
    place = rd16(world_epoch_y);
    wr16(world_object_y + slot, place);
    wr16(world_walker_places + 2, place);
    dec8(world_epoch_status);
    return WorldLeaderOnGround(slot);
}

/*
 * @routine C2:34CD WorldLeaderLeavesDactyl
 * WHAT IT DOES: The leader steps down from the Dactyl, right where it stands.
 * HOW: The state starts over, leader and party get the Dactyl's place, and there is one aboard less.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderLeavesDactyl(void)
{
    u16 slot = rd16(world_current_object);
    u16 place;

    wr8(world_object_state + slot, 0);
    place = rd16(world_dactyl_x);
    wr16(world_object_x + slot, place);
    wr16(world_walker_places, place);
    place = rd16(world_dactyl_y);
    wr16(world_object_y + slot, place);
    wr16(world_walker_places + 2, place);
    dec8(world_dactyl_status);
    return WorldLeaderOnGround(slot);
}

/*
 * @routine C2:34EB WorldLeaderOnGround
 * WHAT IT DOES: The leader, just off a craft, looks down and is on the tile where it stands.
 * HOW: Clears the step of the walk, sets the way to look and works out the party's tile.
 * WAITS: no.
 * Entry: x: the leader's slot. Exit: carry clear: the object stays.
 */
bool WorldLeaderOnGround(u16 x)
{
    wr8(world_object_foot_or_limit + x, 0);
    wr8(party_way, DOWN);
    WorldPartyTileFromPlace();
    return false;
}

/*
 * @routine C2:37BD WorldLeaderBoardStart
 * WHAT IT DOES: The walk to the craft begins: where to is the craft's business.
 * HOW: The kind of craft picks the handler that sets the target.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardStart(void)
{
    u16 index = (u16)((rd16(world_craft_kind) & 0x00FF) << 1);

    return WorldLeaderBoardKind(index, index);
}

/*
 * @routine C2:37D2 WorldLeaderBoardNoCraft
 * WHAT IT DOES: There is no craft: the walk goes to whatever target the leader had.
 * HOW: Sets out with the leader's own slot.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardNoCraft(void)
{
    return WorldLeaderBoardSetOut(rd16(world_current_object));
}

/*
 * @routine C2:37D6 WorldLeaderBoardCraftOne
 * WHAT IT DOES: Sets out for a craft of kind 1, which no code found ever makes the current one.
 * HOW: The leader's slot is not fetched here, so the table offset it comes with stands in for the
 * slot and the walk would be written into the wrong memory.
 * WAITS: no.
 * Entry: x: what the jump left there. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardCraftOne(u16 x)
{
    return WorldLeaderBoardSetOut(x);
}

/*
 * @routine C2:37D8 WorldLeaderBoardEpoch
 * WHAT IT DOES: The leader sets out for the Epoch.
 * HOW: The Epoch's place is the target.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardEpoch(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_object_target_x + slot, rd16(world_epoch_x));
    wr16(world_object_target_y + slot, rd16(world_epoch_y));
    return WorldLeaderBoardSetOut(slot);
}

/*
 * @routine C2:37E8 WorldLeaderBoardDactyl
 * WHAT IT DOES: The leader sets out for the Dactyl.
 * HOW: The Dactyl's place is the target.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardDactyl(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_object_target_x + slot, rd16(world_dactyl_x));
    wr16(world_object_target_y + slot, rd16(world_dactyl_y));
    return WorldLeaderBoardSetOut(slot);
}

/*
 * @routine C2:37F6 WorldLeaderBoardSetOut
 * WHAT IT DOES: The leader begins to walk up or down towards the craft.
 * HOW: The sign of the way to go gives one pixel a frame up or down and the way to look; on the same
 * line there is no speed. The walking picture comes on and the first step is done at once.
 * WAITS: no.
 * Entry: x: the leader's slot. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardSetOut(u16 x)
{
    u16 goal, distance;

    stop_moving(x);
    goal = rd16(world_object_target_y + x);
    distance = (u16)(goal - rd16(world_object_y + x));
    if ((distance & 0x8000) != 0) {
        wr8(world_object_y_speed + x, 0xFF);
        wr8(world_layer_1_x_high + x, 0xFF);
        wr8(world_object_way + x, UP);
    } else if (distance != 0) {
        wr8(world_object_y_speed + x, 1);
        wr8(world_layer_1_x_high + x, 0);
        wr8(world_object_way + x, DOWN);
    }
    inc8(world_object_state + x);
    show_leader_walking();
    return WorldLeaderBoardVertical();
}

/*
 * @routine C2:3837 WorldLeaderBoardVertical
 * WHAT IT DOES: The leader walks up or down until level with the craft, then turns towards it.
 * HOW: Moves, keeps the party's place, scrolls the two layers down along. On the target line the
 * sign of the way across gives the speed and the way to look for the second leg.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardVertical(void)
{
    u16 slot, place, distance;

    WorldMoveObject();
    WorldWrapPlace();
    slot = rd16(world_current_object);
    wr16(world_walker_places, rd16(world_object_x + slot));
    wr16(world_walker_places + 2, rd16(world_object_y + slot));
    WorldPartyTileFromPlace();
    wr8(world_argument_2, rd8(world_object_y_speed + slot));
    wr8(world_argument_1, 1);
    WorldScrollUpOrDown();
    wr8(world_argument_1, 2);
    WorldScrollUpOrDown();
    slot = rd16(world_current_object);
    wr16(world_moved_x, rd16(world_object_x_speed + slot));
    wr16(world_moved_y, rd16(world_object_y_speed + slot));
    slot = rd16(world_current_object);
    place = rd16(world_object_y + slot);
    if (place == rd16(world_object_target_y + slot)) {
        stop_moving(slot);
        distance = rd16(world_object_target_x + slot);
        distance = (u16)(distance - rd16(world_object_x + slot));
        if ((distance & 0x8000) != 0) {
            wr8(world_object_x_speed + slot, 0xFF);
            wr8(world_screen_blank + slot, 0xFF);
            wr8(world_object_way + slot, LEFT);
        } else if (distance != 0) {
            wr8(world_object_x_speed + slot, 1);
            wr8(world_screen_blank + slot, 0);
            wr8(world_object_way + slot, RIGHT);
        }
        inc8(world_object_state + slot);
        show_leader_walking();
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:38C5 WorldLeaderBoardAcross
 * WHAT IT DOES: The leader walks across to the craft and gets on.
 * HOW: Moves; at the craft's place the state goes on and one more is counted aboard. Keeps the
 * party's place and scrolls the two layers across along.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldLeaderBoardAcross(void)
{
    u16 slot, place;

    WorldMoveObject();
    slot = WorldWrapPlace().x;
    place = rd16(world_object_x + slot);
    if (place == rd16(world_object_target_x + slot)) {
        inc8(world_object_state + slot);
        WorldCraftCountBoarder();
    }
    slot = rd16(world_current_object);
    wr16(world_walker_places, rd16(world_object_x + slot));
    wr16(world_walker_places + 2, rd16(world_object_y + slot));
    WorldPartyTileFromPlace();
    wr8(world_argument_2, rd8(world_object_x_speed + slot));
    wr8(world_argument_1, 1);
    WorldScrollAcross();
    wr8(world_argument_1, 2);
    WorldScrollAcross();
    slot = rd16(world_current_object);
    wr16(world_moved_x, rd16(world_object_x_speed + slot));
    wr16(world_moved_y, rd16(world_object_y_speed + slot));
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:391A WorldLeaderAboard
 * WHAT IT DOES: The leader is on board and waits for the followers.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldLeaderAboard(void)
{
    return false;
}

/*
 * @routine C2:3AB1 WorldCraftCountBoarder
 * WHAT IT DOES: One more member of the party is aboard the craft.
 * HOW: The kind of craft picks the counter.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldCraftCountBoarder(void)
{
    WorldCraftCountKind((u8)(rd8(world_craft_kind) << 1));
}

/*
 * @routine C2:3AC2 WorldCraftCountNone
 * WHAT IT DOES: Nothing: there is no such craft.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldCraftCountNone(void)
{
}

/*
 * @routine C2:3AC3 WorldEpochCountBoarder
 * WHAT IT DOES: One more is aboard the Epoch.
 * HOW: The low two bits of the Epoch's status count them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldEpochCountBoarder(void)
{
    inc8(world_epoch_status);
}

/*
 * @routine C2:3AC7 WorldDactylCountBoarder
 * WHAT IT DOES: One more is up on the Dactyls.
 * HOW: The low two bits of the Dactyls' status count them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldDactylCountBoarder(void)
{
    inc8(world_dactyl_status);
}
