/* The party members' facing and pictures on the map: one routine for each way of moving, chosen by the
   speeds, and the pictures of walking, running, standing, climbing and idling. A new picture starts from its
   beginning. */
#include "ct.h"

enum {
    FACE_UP = 0,
    FACE_DOWN = 1,
    FACE_LEFT = 2,
    FACE_RIGHT = 3,

    PICTURE_STAND = 0x00,       /* numbers of moving pictures every party member has */
    PICTURE_WALK = 0x01,
    PICTURE_RUN = 0x06,
    PICTURE_RUN_STOPPED = 0x17,
    PICTURE_CHOOSING = 0x19,
    PICTURE_CLIMB = 0x1B,
    PICTURE_IDLE = 0x21,

    CHOICE_OPEN = 2,            /* the player is choosing a line in the text window */
    IDLE_TIME = 0x02FF          /* frames without moving before the leader does something */
};

/* Gives an object another moving picture, from its first step; the same one goes on. */
static void set_picture(u8 object, u8 picture)
{
    if (rd8(object_animation + object) != picture) {
        wr8(object_animation + object, picture);
        wr8(object_animation_step + object, 0);
        wr8(object_pose_ticks + object, 0);
    }
}

/* Turns the object handled. */
static void face(u8 facing)
{
    u8 object = rd8(current_object);

    wr8(object_facing + object, facing);
}

/* A slanting way: the object turns only if it faces neither of the way's two sides. */
static void face_slanting(u8 sideways, u8 up_or_down)
{
    u8 object = rd8(current_object);
    u8 now = rd8(object_facing + object);

    if (now != sideways && now != up_or_down) {
        wr8(object_facing + object, sideways);
    }
}

/*
 * @routine C0:9FF2 PartyMoveNone
 * WHAT IT DOES: A member who does not move: the standing picture, or what goes in its place.
 * HOW: The facing stays. The object's number is looked up for nothing.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyMoveNone(u8 y)
{
    (void)rd8(current_object);
    PartyPictureStand(y);
}

/*
 * @routine C0:A079 PartyWalkLeft
 * WHAT IT DOES: A member walks left.
 * HOW: Turns it that way, then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkLeft(u8 y)
{
    face(FACE_LEFT);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A083 PartyWalkRight
 * WHAT IT DOES: A member walks right.
 * HOW: Turns it that way, then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkRight(u8 y)
{
    face(FACE_RIGHT);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A08D PartyWalkUp
 * WHAT IT DOES: A member walks up.
 * HOW: Turns it that way, then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkUp(u8 y)
{
    face(FACE_UP);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A097 PartyWalkDown
 * WHAT IT DOES: A member walks down.
 * HOW: Turns it that way, then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkDown(u8 y)
{
    face(FACE_DOWN);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A0A1 PartyRunLeft
 * WHAT IT DOES: A member runs left.
 * HOW: Turns it that way, then the running picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunLeft(u8 y)
{
    face(FACE_LEFT);
    PartyPictureRun(y);
}

/*
 * @routine C0:A0AB PartyRunRight
 * WHAT IT DOES: A member runs right.
 * HOW: Turns it that way, then the running picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunRight(u8 y)
{
    face(FACE_RIGHT);
    PartyPictureRun(y);
}

/*
 * @routine C0:A0B5 PartyRunUp
 * WHAT IT DOES: A member runs up.
 * HOW: Turns it that way, then the running picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunUp(u8 y)
{
    face(FACE_UP);
    PartyPictureRun(y);
}

/*
 * @routine C0:A0BF PartyRunDown
 * WHAT IT DOES: A member runs down.
 * HOW: Turns it that way, then the running picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunDown(u8 y)
{
    face(FACE_DOWN);
    PartyPictureRun(y);
}

/*
 * @routine C0:A0C9 PartyWalkDownLeft
 * WHAT IT DOES: A member walks down and left.
 * HOW: It turns left, unless it already faces left or down. Then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkDownLeft(u8 y)
{
    face_slanting(FACE_LEFT, FACE_DOWN);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A0DE PartyWalkDownRight
 * WHAT IT DOES: A member walks down and right.
 * HOW: It turns right, unless it already faces right or down. Then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkDownRight(u8 y)
{
    face_slanting(FACE_RIGHT, FACE_DOWN);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A0F3 PartyWalkUpLeft
 * WHAT IT DOES: A member walks up and left.
 * HOW: It turns left, unless it already faces left or up. Then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkUpLeft(u8 y)
{
    face_slanting(FACE_LEFT, FACE_UP);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A108 PartyWalkUpRight
 * WHAT IT DOES: A member walks up and right.
 * HOW: It turns right, unless it already faces right or up. Then the walking picture.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyWalkUpRight(u8 y)
{
    face_slanting(FACE_RIGHT, FACE_UP);
    PartyPictureWalk(y);
}

/*
 * @routine C0:A11D PartyRunDownLeft
 * WHAT IT DOES: A member runs down and left.
 * HOW: It turns left, unless it already faces left or down. Then the running picture. It also
 * serves where one of the two speeds is that of walking.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunDownLeft(u8 y)
{
    face_slanting(FACE_LEFT, FACE_DOWN);
    PartyPictureRun(y);
}

/*
 * @routine C0:A132 PartyRunDownRight
 * WHAT IT DOES: A member runs down and right.
 * HOW: It turns right, unless it already faces right or down. Then the running picture. It also
 * serves where one of the two speeds is that of walking.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunDownRight(u8 y)
{
    face_slanting(FACE_RIGHT, FACE_DOWN);
    PartyPictureRun(y);
}

/*
 * @routine C0:A147 PartyRunUpLeft
 * WHAT IT DOES: A member runs up and left.
 * HOW: It turns left, unless it already faces left or up. Then the running picture. It also
 * serves where one of the two speeds is that of walking.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunUpLeft(u8 y)
{
    face_slanting(FACE_LEFT, FACE_UP);
    PartyPictureRun(y);
}

/*
 * @routine C0:A15C PartyRunUpRight
 * WHAT IT DOES: A member runs up and right.
 * HOW: It turns right, unless it already faces right or up. Then the running picture. It also
 * serves where one of the two speeds is that of walking.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyRunUpRight(u8 y)
{
    face_slanting(FACE_RIGHT, FACE_UP);
    PartyPictureRun(y);
}

/* The time without moving begins again. */
static void restart_idle_time(void)
{
    wr8(still_frame_count, 0);
    wr8(still_frame_count + 1, 0);
}

/*
 * @routine C0:A171 PartyPictureWalk
 * WHAT IT DOES: Gives a member the walking picture.
 * HOW: The time without moving begins again.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyPictureWalk(u8 y)
{
    restart_idle_time();
    set_picture(y, PICTURE_WALK);
}

/*
 * @routine C0:A18C PartyPictureRun
 * WHAT IT DOES: Gives a member the running picture, or the leader another one when it runs without getting
 * on.
 * HOW: That other picture is for the leader alone, when it does not move at all this frame and the ground
 * does not push it. The time without moving begins again.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyPictureRun(u8 y)
{
    restart_idle_time();
    if (rd8(leader_step_x) == 0 && rd8(leader_step_y) == 0 && y == rd8(leader_object)
        && rd8(field_scratch_e5) == 0) {
        set_picture(y, PICTURE_RUN_STOPPED);
    } else {
        set_picture(y, PICTURE_RUN);
    }
}

/*
 * @routine C0:A1D2 PartyPictureChoosing
 * WHAT IT DOES: Gives the leader the picture it has while the player chooses a line in the text window.
 * HOW: From its beginning if it is new.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyPictureChoosing(u8 y)
{
    set_picture(y, PICTURE_CHOOSING);
}

/*
 * @routine C0:A1E9 PartyPictureStand
 * WHAT IT DOES: Gives a member who does not move the standing picture, and now and then, after a long time
 * without moving, a small idle one.
 * HOW: While a choice is open the leader has a picture of its own. When the player has control and 767
 * frames have gone by, and then each 128th frame, a random number is drawn: less than 8 of 256 gives the
 * idle picture, others the standing one. The counter's top bit is set at a draw. Between two draws nothing
 * changes, so the idle picture plays on.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyPictureStand(u8 y)
{
    if (rd8(choice_state) == CHOICE_OPEN && y == rd8(leader_object)) {
        PartyPictureChoosing(y);
        return;
    }
    if (rd8(player_control) != 0) {
        u16 time = rd16(still_frame_count);

        if (time >= IDLE_TIME) {
            if (time != IDLE_TIME && (time & 0x7F) != 0x7F) {
                return;
            }
            set16(still_frame_count, 0x8000);
            inc8(field_random_index);
            if (rd8(random_numbers + rd8(field_random_index)) < 8) {
                set_picture(y, PICTURE_IDLE);
                return;
            }
        }
    }
    set_picture(y, PICTURE_STAND);
}

/*
 * @routine C0:A254 PartyPictureClimb
 * WHAT IT DOES: Gives a member the climbing picture of a ladder.
 * HOW: From its beginning if it is new.
 * WAITS: no.
 * Entry: y = the object. Exit: nothing.
 */
void PartyPictureClimb(u8 y)
{
    set_picture(y, PICTURE_CLIMB);
}
