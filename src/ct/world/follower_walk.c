/* The two followers on the world map. Each is an object that walks after the leader along the trail
 * of places the leader has been, in at most two straight legs, and stops when near enough. */
#include "ct.h"

enum { UP = 0, DOWN = 1, LEFT = 2, RIGHT = 3, WALKING = 0x80 };
enum { FOLLOWER_WAITS = 1, FOLLOWER_ACROSS = 2, FOLLOWER_VERTICAL = 3 };
enum { ACROSS_FIRST = 0x10, VERTICAL_FIRST = 0x20 };
enum { STEP_FRAMES = 8 };

/*
 * @routine C2:3AE2 WorldFollowerRun
 * WHAT IT DOES: A follower's object, once a frame: does what suits who has the pad now (the leader
 * on foot, the Epoch, a Dactyl, or somebody getting on or off).
 * HOW: Nothing when there is no such member in the party. When the means of travel or the kind of
 * guidance has just changed, the state starts over at 0. The means of travel picks the handler.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldFollowerRun(u16 x)
{
    u8 member = rd8(world_object_member_or_tiles + x);
    u16 slot;
    u8 now, index;

    if ((rd8(party_members + member) & 0x80) != 0) {
        return false;
    }
    slot = rd16(world_current_object);
    now = rd8(world_travel_by);
    if (now != rd8(world_travel_by_before)) {
        wr8(world_object_state + slot, 0);
    }
    now = rd8(world_guidance);
    if (now != rd8(world_guidance_before)) {
        wr8(world_object_state + slot, 0);
    }
    index = (u8)(rd8(world_travel_by) << 1);
    return WorldFollowerByTravel(index, index);
}

/*
 * @routine C2:3B1B WorldFollowerOnFoot
 * WHAT IT DOES: A follower on foot, behind the leader or led by a script.
 * HOW: While the main loop is on its way elsewhere the follower stands. Otherwise eight handlers times
 * the kind of guidance (0 the pad, 1 a script), plus the object's state, pick the handler.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldFollowerOnFoot(u16 a)
{
    enum { MAIN_WALK = 1 };
    u8 main_state = rd8(world_main_state);
    u16 slot, index;
    u8 state;
    bool carry;

    if (main_state != MAIN_WALK && main_state != 0) {
        slot = rd16(world_current_object);
        wr8(world_object_way + slot, rd8(world_object_way + slot) & 0x7F);
        index = W(HI(a), rd8(world_object_member_or_tiles + slot));
        wr8(world_argument_1, rd8(party_members + index));
        WorldWalkerShowStanding();
        WorldPictureScript();
        return false;
    }
    wr8(world_argument_1, (u8)(rd8(world_guidance) << 3));
    slot = rd16(world_current_object);
    state = rd8(world_object_state + slot);
    carry = (state & 0x80) != 0;
    index = W(HI(a), add8((u8)(state << 1), rd8(world_argument_1), &carry));
    return WorldFollowerFootState(index, index);
}

/*
 * @routine C2:3B68 WorldFollowerNothing
 * WHAT IT DOES: Nothing this frame: the follower rides along.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldFollowerNothing(void)
{
    return false;
}

/*
 * @routine C2:3BC2 WorldFollowerFootStart
 * WHAT IT DOES: Puts a follower on the map, on foot, at the party's place.
 * HOW: Sets the sprite's attributes (another set in one of the worlds), a palette and pictures of the
 * follower's own, the place, no speed and the way to look, and shows the standing picture. Goes
 * straight on to the waiting state.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerFootStart(void)
{
    enum { WORLD_FIVE = 0x01F5 };
    u16 slot = rd16(world_current_object);
    u8 way;

    inc8(world_object_state + slot);
    wr8(world_object_look + slot, rd16(place_number) != WORLD_FIVE ? 0xA0 : 0xB0);
    if (rd8(world_object_member_or_tiles + slot) == 1) {
        set8(world_object_look + slot, 0x0A);
        wr8(world_object_tiles + slot, 0x20);
        wr8(world_object_tiles_high + slot, 0);
    } else {
        set8(world_object_look + slot, 0x0C);
        wr8(world_object_tiles + slot, 0x40);
        wr8(world_object_tiles_high + slot, 0);
    }
    wr16(world_object_x + slot, rd16(world_walker_places));
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y + slot, rd16(world_walker_places + 2));
    wr16(world_object_y_fraction + slot, 0);
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
    wr16(world_object_frames + slot, 0);
    way = rd8(party_way) & 0x03;
    wr8(world_object_old_way + slot, way);
    wr8(world_object_way + slot, way);
    wr8(world_object_foot_or_limit + slot, 0);
    WorldFollowerShowStanding(slot);
    return WorldFollowerWait();
}

/* The follower stands. After four seconds a waiting picture of its own comes on and stays. */
static void follower_idles(u16 slot, u32 counter, u8 picture)
{
    enum { LONG_WAIT = 0xF0, WAITING_ON = 0xFE };
    u8 frames;

    inc8(counter);
    frames = rd8(counter);
    if (frames < LONG_WAIT) {
        WorldFollowerShowStanding(slot);
        return;
    }
    if (frames != 0xFF) {
        WorldSetPicture(picture);
    }
    wr8(counter, WAITING_ON);
}

/*
 * @routine C2:3C39 WorldFollowerWait
 * WHAT IT DOES: A follower stands and, when the leader has gone too far ahead, sets out after.
 * HOW: Every 8 frames the distance is tested: 16 pixels for the first follower, 32 for the second. If
 * the leader is out of that box, a place on the trail is the target, the way there is planned as
 * one or two legs, and the first leg begins in the same frame. Otherwise the follower stands, and
 * after 240 frames shows a waiting picture.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerWait(void)
{
    enum { FIRST_WAITING = 0xA3, SECOND_WAITING = 0xA4 };
    u16 slot = rd16(world_current_object);
    u16 way;
    bool near;

    if (rd16(world_object_frames + slot) >= STEP_FRAMES) {
        if ((rd16(world_object_member_or_tiles + slot) & 0x0001) != 0) {
            near = WorldFollowerNearFirst(slot);
        } else {
            near = WorldFollowerNearSecond(slot);
        }
        if (!near) {
            WorldFollowerTargetTrail(slot);
            WorldFollowerDistance(slot);
            slot = WorldFollowerPlan();
            WorldFollowerFirstLeg(slot);
            way = WorldFollowerTurn(slot);
            slot = WorldFollowerShowWalking(way, slot);
            wr8(world_object_frames + slot, 0);
            wr8(world_sprite_x_or_work_word + slot, 0);
            if ((rd8(world_object_plan + slot) & ACROSS_FIRST) != 0) {
                wr8(world_object_state + slot, FOLLOWER_ACROSS);
                return WorldFollowerAcross();
            }
            wr8(world_object_state + slot, FOLLOWER_VERTICAL);
            return WorldFollowerVertical();
        }
        wr16(world_object_frames + slot, 0);
    }
    if (rd8(world_object_member_or_tiles + slot) != 2) {
        follower_idles(slot, world_idle_frames + 1, FIRST_WAITING);
    } else {
        follower_idles(slot, world_idle_frames + 2, SECOND_WAITING);
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:3CDA WorldFollowerAcross
 * WHAT IT DOES: A follower walks a leg to the left or right.
 * HOW: After at least 8 frames, whenever on a whole tile, the way is planned anew. Until then it
 * moves on; at the end of the leg the second leg, up or down, begins if there is one, or the
 * follower stands.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerAcross(void)
{
    u16 slot = rd16(world_current_object);
    u16 place, way;
    u8 legs;

    if (rd16(world_object_frames + slot) >= STEP_FRAMES && (rd16(world_object_x + slot) & 0x0007) == 0) {
        wr8(world_object_state + slot, FOLLOWER_WAITS);
        return WorldFollowerWait();
    }
    place = rd16(world_object_x + slot);
    if (place != rd16(world_object_target_x + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
    } else {
        legs = (u8)((rd16(world_object_plan + slot) & 0x000F) - 1);
        if (legs != 0) {
            wr8(world_object_plan + slot, legs);
            wr8(world_object_state + slot, FOLLOWER_VERTICAL);
            WorldFollowerGoVertical(slot);
            way = WorldFollowerTurn(slot);
            WorldFollowerShowWalking(way, slot);
        } else {
            wr8(world_object_state + slot, FOLLOWER_WAITS);
            WorldFollowerShowStanding(slot);
        }
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:3D3B WorldFollowerVertical
 * WHAT IT DOES: A follower walks a leg up or down.
 * HOW: Like the leg across, with the other coordinate; a second leg goes left or right.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerVertical(void)
{
    u16 slot = rd16(world_current_object);
    u16 place, way;
    u8 legs;

    if (rd16(world_object_frames + slot) >= STEP_FRAMES && (rd16(world_object_y + slot) & 0x0007) == 0) {
        wr8(world_object_state + slot, FOLLOWER_WAITS);
        return WorldFollowerWait();
    }
    place = rd16(world_object_y + slot);
    if (place != rd16(world_object_target_y + slot)) {
        WorldMoveObject();
        WorldWrapPlace();
    } else {
        legs = (u8)((rd16(world_object_plan + slot) & 0x000F) - 1);
        if (legs != 0) {
            wr8(world_object_plan + slot, legs);
            wr8(world_object_state + slot, FOLLOWER_ACROSS);
            WorldFollowerGoAcross(slot);
            way = WorldFollowerTurn(slot);
            WorldFollowerShowWalking(way, slot);
        } else {
            wr8(world_object_state + slot, FOLLOWER_WAITS);
            WorldFollowerShowStanding(slot);
        }
    }
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:3D9C WorldFollowerScriptStart
 * WHAT IT DOES: A script leads the follower: once it has named the follower's own script, that
 * starts.
 * HOW: Until an address is given nothing happens. It then becomes the object's script and runs its
 * first steps at once.
 * WAITS: no; asks again each frame until there is an address.
 * Entry: a: only its high byte means anything, 0. Exit: carry clear: the object stays.
 */
bool WorldFollowerScriptStart(u16 a)
{
    enum { SCRIPT_BANK = 0x7F };
    u16 slot = rd16(world_current_object);
    u16 order = W(HI(a), rd8(world_object_member_or_tiles + slot) << 1);
    u16 script = rd16(world_walker_scripts + order);

    if (script != 0) {
        wr16(world_object_script + slot, script);
        wr8(world_object_script_bank + slot, SCRIPT_BANK);
        wr8(world_look_y_or_script_wait + slot, 0);
        inc8(world_object_state + slot);
        WorldRunScript();
    }
    return false;
}

/*
 * @routine C2:3DC1 WorldFollowerScriptRun
 * WHAT IT DOES: A follower's script goes on.
 * HOW: Runs the script for this frame; at its end the state goes on to one that does nothing. The
 * place is kept in the follower's entry of the list the party's place heads.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldFollowerScriptRun(void)
{
    u16 slot, entry;

    if (WorldRunScript().c) {
        slot = rd16(world_current_object);
        inc8(world_object_state + slot);
    }
    slot = rd16(world_current_object);
    entry = (u16)(rd16(world_object_member_or_tiles + slot) << 2);
    wr16(world_walker_places + entry, rd16(world_object_x + slot));
    wr16(world_walker_places + 2 + entry, rd16(world_object_y + slot));
    return false;
}

/*
 * @routine C2:3DE3 WorldFollowerScriptDone
 * WHAT IT DOES: The follower's script is over: nothing until the party is given back.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: carry clear: the object stays.
 */
bool WorldFollowerScriptDone(void)
{
    return false;
}

/* Is the party's place in the box that reaches so many pixels to all sides of the object? The six
   scratch words keep the box and the place. The box does not go round the map's edges. */
static bool party_within(u16 slot, u16 reach)
{
    u16 place;

    wr16(world_argument_1, (u16)(rd16(world_object_y + slot) - reach));
    wr16(world_object_state, (u16)(rd16(world_object_y + slot) + reach + 1));
    wr16(world_sprite_x_or_work_word, (u16)(rd16(world_object_x + slot) - reach));
    wr16(world_try_y, (u16)(rd16(world_object_x + slot) + reach + 1));
    wr16(world_look_x, rd16(world_walker_places));
    wr16(world_look_y_or_script_wait, rd16(world_walker_places + 2));
    place = rd16(world_look_y_or_script_wait);
    if (place < rd16(world_argument_1) || place >= rd16(world_object_state)) {
        return false;
    }
    place = rd16(world_look_x);
    return place >= rd16(world_sprite_x_or_work_word) && place < rd16(world_try_y);
}

/*
 * @routine C2:3EE1 WorldFollowerNearFirst
 * WHAT IT DOES: Says whether the first follower is near enough to the leader to stay where it is.
 * HOW: The party's place must be within 16 pixels on every side. Near the map's edges the box does
 * not go round.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: carry set if near.
 */
bool WorldFollowerNearFirst(u16 x)
{
    return party_within(x, 0x0010);
}

/*
 * @routine C2:3F27 WorldFollowerNearSecond
 * WHAT IT DOES: Says whether the second follower is near enough to the leader to stay where it is.
 * HOW: The party's place must be within 32 pixels on every side. Near the map's edges the box does
 * not go round.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: carry set if near.
 */
bool WorldFollowerNearSecond(u16 x)
{
    return party_within(x, 0x0020);
}

/*
 * @routine C2:3F6D WorldFollowerTargetTrail
 * WHAT IT DOES: The follower's target becomes a place the leader has been.
 * HOW: The newest place on the trail for the first follower, the one before it for the second.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerTargetTrail(u16 x)
{
    u16 back = (rd16(world_object_member_or_tiles + x) & 0x0001) != 0 ? 2 : 4;
    u16 at = (u16)(rd16(world_trail_at) - back) & 0x001F;

    wr16(world_object_target_x + x, rd16(world_trail_x + at));
    wr16(world_object_target_y + x, rd16(world_trail_y + at));
}

/*
 * @routine C2:3FA7 WorldFollowerDistance
 * WHAT IT DOES: Works out how far the follower has to go to its target, across and down.
 * HOW: Target minus place, signed. The way round the map's edge is not considered.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerDistance(u16 x)
{
    u16 target = rd16(world_object_target_x + x);

    wr16(world_object_x_distance_or_tiles + x, (u16)(target - rd16(world_object_x + x)));
    target = rd16(world_object_target_y + x);
    wr16(world_object_y_distance + x, (u16)(target - rd16(world_object_y + x)));
}

/*
 * @routine C2:40E4 WorldFollowerTurn
 * WHAT IT DOES: The follower looks the way it goes.
 * HOW: The old way is kept beside the new one, and the sign for walking stays. The speed across comes
 * before the one down. With no speed at all the original stays in a loop for ever; the legs are
 * planned so that this does not happen.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: a: only its high byte means anything, 0.
 */
u16 WorldFollowerTurn(u16 x)
{
    u16 speed;
    u8 way;

    wr8(world_object_old_way + x, rd8(world_object_way + x) & 0x7F);
    wr8(world_object_way + x, rd8(world_object_way + x) & WALKING);
    speed = rd16(world_object_x_speed + x);
    if (speed != 0) {
        way = (speed & 0x8000) != 0 ? LEFT : RIGHT;
    } else {
        speed = rd16(world_object_y_speed + x);
        if (speed == 0) {
            for (;;) {
            }
        }
        way = (speed & 0x8000) != 0 ? UP : DOWN;
    }
    way |= rd8(world_object_way + x);
    wr8(world_object_way + x, way);
    return way;
}

/*
 * @routine C2:4125 WorldFollowerFirstLeg
 * WHAT IT DOES: Gives the follower the speed for the first leg of its way.
 * HOW: The plan says whether that goes up or down, or across.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerFirstLeg(u16 x)
{
    if ((rd8(world_object_plan + x) & VERTICAL_FIRST) != 0) {
        WorldFollowerGoVertical(x);
    } else {
        WorldFollowerGoAcross(x);
    }
}

/*
 * @routine C2:4138 WorldFollowerGoAcross
 * WHAT IT DOES: The follower goes left or right, one pixel a frame.
 * HOW: By the sign of the distance; the other speeds are 0.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerGoAcross(u16 x)
{
    bool left = (rd16(world_object_x_distance_or_tiles + x) & 0x8000) != 0;

    wr16(world_object_x_speed + x, left ? 0xFFFF : 0x0001);
    wr16(world_object_x_speed_fraction + x, 0);
    wr16(world_object_y_speed + x, 0);
    wr16(world_object_y_speed_fraction + x, 0);
}

/*
 * @routine C2:4152 WorldFollowerGoVertical
 * WHAT IT DOES: The follower goes up or down, one pixel a frame.
 * HOW: By the sign of the distance; the other speeds are 0.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerGoVertical(u16 x)
{
    bool up = (rd16(world_object_y_distance + x) & 0x8000) != 0;

    wr16(world_object_y_speed + x, up ? 0xFFFF : 0x0001);
    wr16(world_object_y_speed_fraction + x, 0);
    wr16(world_object_x_speed + x, 0);
    wr16(world_object_x_speed_fraction + x, 0);
}

/*
 * @routine C2:416C WorldFollowerShowStanding
 * WHAT IT DOES: The follower stands: its standing picture, the way it looks.
 * HOW: Takes off the sign for walking and asks for the picture of the character in the follower's
 * place in the party.
 * WAITS: no.
 * Entry: x: the follower's slot. Exit: nothing.
 */
void WorldFollowerShowStanding(u16 x)
{
    u8 member;

    wr8(world_object_way + x, rd8(world_object_way + x) & 0x7F);
    member = rd8(world_object_member_or_tiles + x);
    wr8(world_argument_1, rd8(party_members + member));
    WorldWalkerShowStanding();
}

/*
 * @routine C2:4184 WorldFollowerShowWalking
 * WHAT IT DOES: The follower walks: its walking picture, if it did not walk that way already.
 * HOW: The counter for the waiting picture starts over. The old way and the new one are compared,
 * and the sign for walking.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0; x: the follower's slot. Exit: the slot.
 */
u16 WorldFollowerShowWalking(u16 a, u16 x)
{
    u16 counter = W(HI(a), rd8(world_object_member_or_tiles + x));
    u8 way, member;

    wr8(world_idle_frames + counter, 0);
    way = rd8(world_object_way + x) & 0x7F;
    if (way == rd8(world_object_old_way + x) && (rd8(world_object_way + x) & WALKING) != 0) {
        return x;
    }
    set8(world_object_way + x, WALKING);
    member = rd8(world_object_member_or_tiles + x);
    wr8(world_argument_1, rd8(party_members + member));
    return WorldWalkerShowWalking();
}
