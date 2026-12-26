/* The two Dactyls that carry the followers on the world map. In the air they keep their places
 * beside the leader's Dactyl, a new course every four frames; on the ground they stand with it. */
#include "ct.h"

enum { DOWN = 1 };
enum { COMING_DOWN = 0x20, UNDER_WAY = 0x40, WAY_UNKNOWN = 0xFF };
enum { WING_STANDS = 1, WING_HEADS = 3, WING_LANDS = 5 };
enum { FIRST_FLAPPING = 0x6F, SECOND_FLAPPING = 0x74, HEIGHT = 24 };

/* The speeds of the object in all directions are nothing. */
static void stop_moving(u16 slot)
{
    wr16(world_object_x_speed_fraction + slot, 0);
    wr16(world_object_x_speed + slot, 0);
    wr16(world_object_y_speed_fraction + slot, 0);
    wr16(world_object_y_speed + slot, 0);
}

/*
 * @routine C2:5097 WorldWingDactylRun
 * WHAT IT DOES: A follower's Dactyl, once a frame.
 * HOW: The object's state picks the handler: start, stand, take off, take a new course, fly it, land.
 * WAITS: no.
 * Entry: x: the object's slot. Exit: carry clear: the object stays.
 */
bool WorldWingDactylRun(u16 x)
{
    return WorldWingDactylState((u8)(rd8(world_object_state + x) << 1));
}

/*
 * @routine C2:50AC WorldWingDactylStart
 * WHAT IT DOES: Puts a follower's Dactyl on the map as it was left: standing with the leader's, or in
 * the air beside it.
 * HOW: Both cases start at the leader's Dactyl. Each of the two has a palette of its own. In the air
 * the way it looked is set to one that never is, so that the picture is chosen, and its place is
 * noted for the object that goes along with it.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylStart(void)
{
    enum { ON_GROUND = 0x24 };
    u16 slot = rd16(world_current_object);

    wr16(world_object_x + slot, rd16(world_dactyl_x));
    wr16(world_object_y + slot, rd16(world_dactyl_y));
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y_fraction + slot, 0);
    wr16(world_object_tiles + slot, 0);
    wr8(world_object_way + slot, DOWN);
    wr8(world_object_old_way + slot, DOWN);
    wr8(world_object_look + slot, rd8(world_object_member_or_tiles + slot) == 1 ? 0xAA : 0xAC);
    if ((rd8(world_dactyl_status) & UNDER_WAY) == 0) {
        inc8(world_object_state + slot);
        WorldSetPicture(ON_GROUND);
        return false;
    }
    wr8(world_object_state + slot, WING_HEADS);
    set8(world_object_look + slot, 0x30);
    wr8(world_object_old_way + slot, WAY_UNKNOWN);
    slot = WorldWingDactylShowWay(0, slot);
    WorldWingDactylNotePlace(slot);
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:5110 WorldWingDactylStand
 * WHAT IT DOES: A follower's Dactyl stands until the party is up; then it takes off.
 * HOW: The means of travel says when everybody is up. The first moves half a pixel a frame to the
 * right and the second to the left, both one pixel up; each gets its picture, and the first step is
 * done at once.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylStand(void)
{
    enum { BY_DACTYL = 3 };
    u16 slot;
    bool first;

    if (rd8(world_travel_by) != BY_DACTYL) {
        return false;
    }
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    wr8(world_object_frames + slot, 0);
    first = rd8(world_object_member_or_tiles + slot) == 1;
    wr16(world_object_x_speed + slot, first ? 0 : 0xFFFF);
    wr16(world_object_x_speed_fraction + slot, 0x8000);
    wr16(world_object_y_speed + slot, 0xFFFF);
    wr16(world_object_y_speed_fraction + slot, 0);
    WorldSetPicture(first ? FIRST_FLAPPING : SECOND_FLAPPING);
    return WorldWingDactylTakeOff();
}

/*
 * @routine C2:514C WorldWingDactylTakeOff
 * WHAT IT DOES: A follower's Dactyl rises for 48 frames and then takes its place beside the leader's.
 * HOW: After 8 frames it is drawn in front of what stands on the ground. When it is up, its place goes
 * down by 24 pixels, as the drawing takes the height into account from here on, and its picture is
 * chosen anew.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylTakeOff(void)
{
    enum { RISE_FRAMES = 0x30 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) == 8) {
        set8(world_object_look + slot, 0x30);
    }
    if (rd8(world_object_frames + slot) < RISE_FRAMES) {
        WorldMoveObject();
        slot = WorldWrapPlace().x;
        WorldWingDactylNotePlace(slot);
        WorldPictureScript();
        return false;
    }
    inc8(world_object_state + slot);
    set8(world_object_look + slot, 0x30);
    wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) + HEIGHT));
    stop_moving(slot);
    wr16(world_object_frames + slot, 0);
    wr8(world_object_old_way + slot, WAY_UNKNOWN);
    WorldWingDactylShowWay(WAY_UNKNOWN, slot);
    return WorldWingDactylHead();
}

/*
 * @routine C2:51A5 WorldWingDactylHead
 * WHAT IT DOES: A follower's Dactyl takes a new course: to its place beside the leader's, or, when the
 * leader comes down, to the ground beside it.
 * HOW: Coming down, the leader's Dactyl is the target, the speed is what gets there in 48 frames, and
 * it looks down. In the air the target is the place beside the leader's Dactyl; the angle there
 * gives a speed and a way to look, and on the spot it stands still in the air, looking the party's
 * way. The course is flown at once.
 * Coming down, the way it looked is taken from a place in scratch memory and not from the object:
 * the original forgets the slot there. Nothing reads it before it is written again.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylHead(void)
{
    struct r_a16_c course;
    u16 slot, passed;

    if ((rd8(world_dactyl_status) & COMING_DOWN) != 0) {
        slot = rd16(world_current_object);
        wr8(world_object_state + slot, WING_LANDS);
        wr8(world_object_frames + slot, 0);
        wr8(world_object_tiles_above + slot, 0);
        wr16(world_object_y + slot, (u16)(rd16(world_object_y + slot) - HEIGHT));
        WorldWingDactylTargetLeader();
        WorldObjectSpeedFor48Frames();
        slot = rd16(world_current_object);
        wr8(world_object_old_way + slot, rd8(world_object_way));
        wr8(world_object_way + slot, DOWN);
        WorldSetPicture(rd8(world_object_member_or_tiles + slot) == 1 ? FIRST_FLAPPING : SECOND_FLAPPING);
        WorldPictureScript();
        return false;
    }
    WorldWingDactylTarget(0);
    course = WorldWingDactylCourse();
    if (course.c) {
        WorldWingDactylLookAlong();
        passed = rd16(world_look_x);
    } else {
        slot = rd16(world_current_object);
        stop_moving(slot);
        course.a = rd8(world_object_way + slot);
        wr8(world_object_old_way + slot, LO(course.a));
        course.a = rd8(party_way) & 0x03;
        wr8(world_object_way + slot, LO(course.a));
        passed = slot;
    }
    WorldWingDactylShowWay(course.a, passed);
    slot = rd16(world_current_object);
    inc8(world_object_state + slot);
    wr8(world_object_frames + slot, 0);
    return WorldWingDactylFly();
}

/*
 * @routine C2:5227 WorldWingDactylFly
 * WHAT IT DOES: A follower's Dactyl flies its course for four frames, then takes a new one.
 * HOW: The speed is held down so that it does not fly past its target. Its place is noted for the
 * object that goes along with it.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylFly(void)
{
    enum { COURSE_FRAMES = 4 };
    u16 slot = rd16(world_current_object);

    if (rd8(world_object_frames + slot) >= COURSE_FRAMES) {
        dec8(world_object_state + slot);
        return WorldWingDactylHead();
    }
    WorldWingDactylHoldSpeed(slot);
    WorldMoveObject();
    slot = WorldWrapPlace().x;
    WorldWingDactylNotePlace(slot);
    WorldPictureScript();
    return false;
}

/*
 * @routine C2:5249 WorldWingDactylLand
 * WHAT IT DOES: A follower's Dactyl comes down beside the leader's for 49 frames, and stands.
 * HOW: Moves by the speed set before. At the end it is drawn among what stands on the ground.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
 */
bool WorldWingDactylLand(void)
{
    enum { SINK_FRAMES = 0x31 };
    u16 slot = rd16(world_current_object);
    u8 attributes;

    if (rd8(world_object_frames + slot) < SINK_FRAMES) {
        WorldMoveObject();
        slot = WorldWrapPlace().x;
        WorldWingDactylNotePlace(slot);
        WorldPictureScript();
        return false;
    }
    wr8(world_object_state + slot, WING_STANDS);
    attributes = rd8(world_object_look + slot) & 0xCF;
    wr8(world_object_look + slot, attributes | 0x20);
    wr16(world_object_x_fraction + slot, 0);
    wr16(world_object_y_fraction + slot, 0);
    stop_moving(slot);
    WorldPictureScript();
    return false;
}

/* Holds one speed down to the distance that is left, and says whether the speed, now positive, must
   be made negative again. The shorter way round the map is taken as if it were 1024 pixels wide. */
static bool hold_speed_down(u32 fraction, u32 speed, u32 target, u32 place, u16 half_way)
{
    u16 pixels, distance;
    bool carry = false;

    wr16(world_look_y_or_script_wait, 0);
    pixels = rd16(speed);
    if ((pixels & 0x8000) != 0) {
        inc16(world_look_y_or_script_wait);
        add16((u16)~rd16(fraction), 1, &carry);
        pixels = add16((u16)~rd16(speed), 0, &carry);
    }
    wr16(world_look_x, pixels);
    distance = rd16(target);
    distance = (u16)(distance - rd16(place));
    if ((distance & 0x8000) != 0) {
        distance = (u16)-distance;
    }
    if (distance >= half_way) {
        distance = (u16)-(distance - 0x0400);
    }
    if (distance >= rd16(world_look_x)) {
        return false;
    }
    wr16(speed, distance);
    wr16(fraction, 0);
    return rd16(world_look_y_or_script_wait) != 0;
}

/*
 * @routine C2:528A WorldWingDactylHoldSpeed
 * WHAT IT DOES: Keeps a follower's Dactyl from flying past its target.
 * HOW: For each coordinate, a speed larger than the distance left becomes that distance, with the
 * speed's sign. The way round the map's edge is taken when it is shorter. For x the original
 * reckons with half the map's width, 768 pixels, but takes 1024 for the whole, which is 1536.
 * WAITS: no.
 * Entry: x: the Dactyl's slot. Exit: nothing.
 */
void WorldWingDactylHoldSpeed(u16 x)
{
    if (hold_speed_down(world_object_x_speed_fraction + x, world_object_x_speed + x,
        world_object_target_x + x, world_object_x + x, 0x0300)) {
        WorldTurnSpeedAcross(x);
    }
    if (hold_speed_down(world_object_y_speed_fraction + x, world_object_y_speed + x,
        world_object_target_y + x, world_object_y + x, 0x0200)) {
        WorldTurnSpeedDown(x);
    }
}

/*
 * @routine C2:531D WorldWingDactylTarget
 * WHAT IT DOES: The target of a follower's Dactyl is its place behind and beside the leader's.
 * HOW: A list gives the two distances for each way the party looks and each of the two Dactyls, 24
 * pixels to either side. The target is on a whole tile and goes round the map's edges.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0. Exit: nothing.
 */
void WorldWingDactylTarget(u16 a)
{
    enum { MAP_WIDTH = 0x0600 };
    u16 slot = rd16(world_current_object);
    u16 offsets, across, down;
    u8 which;

    wr8(world_argument_1, (u8)((rd8(party_way) & 0x03) << 1));
    which = (u8)(rd8(world_object_member_or_tiles + slot) - 1);
    which |= rd8(world_argument_1);
    offsets = W(HI(a), which << 2);
    across = rd16(world_wing_places + offsets);
    across = (u16)(across + rd16(world_dactyl_x)) & 0xFFF8;
    if ((across & 0x8000) != 0) {
        across = (u16)(across + MAP_WIDTH);
    } else if (across >= MAP_WIDTH) {
        across = (u16)(across - MAP_WIDTH);
    }
    wr16(world_object_target_x + slot, across);
    down = rd16(world_wing_places + 2 + offsets);
    wr16(world_object_target_y + slot, (u16)(down + rd16(world_dactyl_y)) & 0x03F8);
}

/*
 * @routine C2:5361 WorldWingDactylTargetLeader
 * WHAT IT DOES: The target of a follower's Dactyl is the leader's Dactyl itself.
 * HOW: Copies the place, x and y.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: nothing.
 */
void WorldWingDactylTargetLeader(void)
{
    u16 slot = rd16(world_current_object);

    wr16(world_object_target_x + slot, rd16(world_dactyl_x));
    wr16(world_object_target_y + slot, rd16(world_dactyl_y));
}

/* The high byte of a speed's pixels follows the sign of the low one. */
static u8 spread_sign(u32 pixels, u32 high)
{
    u8 low = rd8(pixels);

    if ((low & 0x80) != 0) {
        low = 0xFF;
        wr8(high, low);
    }
    return low;
}

/*
 * @routine C2:5374 WorldWingDactylCourse
 * WHAT IT DOES: Gives a follower's Dactyl the speed that leads straight to its target.
 * HOW: The angle from place to target, 0 to 255, is kept. Its sine and cosine, 1 being 128, times 4
 * are the fractions of the speed across and down, so that it flies 2 pixels a frame.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: a: only its high byte means anything, 0
 * after a new course; carry clear if it is at its target.
 */
struct r_a16_c WorldWingDactylCourse(void)
{
    struct r_a16_x16 found;
    u16 slot = rd16(world_current_object);
    u16 part;

    stop_moving(slot);
    wr16(world_look_x, rd16(world_object_x + slot));
    wr16(world_look_y_or_script_wait, rd16(world_object_y + slot));
    wr16(world_other_x, rd16(world_object_target_x + slot));
    wr16(world_other_y_or_animation_wait, rd16(world_object_target_y + slot));
    found = WorldDirectionBetween();
    wr16(world_look_x, found.a);
    if (found.x == 0) {
        return (struct r_a16_c){ found.a, false };
    }
    slot = rd16(world_current_object);
    part = WorldCosine(LO(found.a));
    wr16(world_work_1b + slot, (u16)(part << 2));
    part = WorldSine(LO(rd16(world_look_x)));
    wr16(world_mosaic + slot, (u16)(part << 2));
    spread_sign(world_object_x_speed + slot, world_screen_blank + slot);
    return (struct r_a16_c){ spread_sign(world_object_y_speed + slot, world_layer_1_x_high + slot), true };
}

/* Starts the hardware on a distance divided by 48, in 256ths of a pixel. */
static void divide_distance(u16 distance)
{
    enum { FRAMES = 48 };
    u16 size = (distance & 0x8000) != 0 ? (u16)-distance : distance;

    wr16(WRDIVL, (u16)(size << 8 | size >> 8));
    wr8(WRDIVB, FRAMES);
}

/*
 * @routine C2:53D3 WorldObjectSpeedFor48Frames
 * WHAT IT DOES: Gives the running object the speed that brings it to its target in 48 frames.
 * HOW: The sizes of the two distances are divided by the hardware, one while the other's result is
 * put away; a negative distance makes the speed negative. A distance of 256 pixels or more comes out
 * wrong. The two idle steps before the second result is read only wait for the hardware.
 * WAITS: no.
 * Entry: the slot of the running object in work RAM. Exit: nothing.
 */
void WorldObjectSpeedFor48Frames(void)
{
    u16 slot = rd16(world_current_object);
    u16 distance = rd16(world_object_target_x + slot);

    distance = (u16)(distance - rd16(world_object_x + slot));
    wr16(world_look_x, distance);
    divide_distance(distance);
    stop_moving(slot);
    wr16(world_work_1b + slot, rd16(RDDIVL));
    distance = rd16(world_object_target_y + slot);
    distance = (u16)(distance - rd16(world_object_y + slot));
    wr16(world_look_y_or_script_wait, distance);
    divide_distance(distance);
    if ((rd16(world_look_x) & 0x8000) != 0) {
        WorldTurnSpeedAcross(slot);
    }
    wr16(world_mosaic + slot, rd16(RDDIVL));
    if ((rd16(world_look_y_or_script_wait) & 0x8000) != 0) {
        WorldTurnSpeedDown(slot);
    }
}

/*
 * @routine C2:545C WorldWingDactylLookAlong
 * WHAT IT DOES: A follower's Dactyl looks the way its course goes.
 * HOW: A list gives the nearest of the four ways for each of the 256 angles. The way it looked is
 * kept beside the new one.
 * WAITS: no.
 * Entry: the angle at a scratch place. Exit: nothing.
 */
void WorldWingDactylLookAlong(void)
{
    u16 slot, angle;

    wr8(world_object_script_bank, 0);
    slot = rd16(world_current_object);
    wr8(world_object_old_way + slot, rd8(world_object_way + slot));
    angle = rd16(world_look_x);
    wr8(world_object_way + slot, rd8(facing_of_angle + angle));
}

/*
 * @routine C2:5470 WorldWingDactylShowWay
 * WHAT IT DOES: A follower's Dactyl gets the picture for the way it looks, if it has turned.
 * HOW: A list of four for each of the two Dactyls.
 * WAITS: no.
 * Entry: a: only its high byte means anything, 0; x: goes back as it is when nothing changes.
 * Exit: the slot, or x.
 */
u16 WorldWingDactylShowWay(u16 a, u16 x)
{
    u16 slot = rd16(world_current_object);
    u16 index;
    u8 way = rd8(world_object_way + slot);
    u8 which;
    bool carry;

    if (way == rd8(world_object_old_way + slot)) {
        return x;
    }
    which = (u8)(rd8(world_object_member_or_tiles + slot) - 1);
    carry = (which & 0x40) != 0;
    index = W(HI(a), add8((u8)(which << 2), rd8(world_object_way + slot), &carry));
    return WorldSetPicture(rd8(world_wing_pictures + index)).x;
}

/*
 * @routine C2:5605 WorldWingDactylNotePlace
 * WHAT IT DOES: Notes where a follower's Dactyl is, for the object that goes along with it.
 * HOW: Two places, x and y: one for the first Dactyl, one for the second.
 * WAITS: no.
 * Entry: x: the Dactyl's slot. Exit: nothing.
 */
void WorldWingDactylNotePlace(u16 x)
{
    if ((rd16(world_object_member_or_tiles + x) & 0x0001) != 0) {
        wr16(world_first_wing_x, rd16(world_object_x + x));
        wr16(world_first_wing_y, rd16(world_object_y + x));
    } else {
        wr16(world_second_wing_x, rd16(world_object_x + x));
        wr16(world_second_wing_y, rd16(world_object_y + x));
    }
}
