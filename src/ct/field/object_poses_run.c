/*
 * object_poses_run.c: when an object needs a new picture. Animations count
 * down here, objects whose picture is due wait in a queue, and the queue is
 * worked off while the frame has time.
 */
#include "ct.h"

enum {
    NO_OBJECT = 0x80,
    ANIMATION_COUNTED = 2,      /* an animation played a number of times */
    POSE_LIST_END = 0xFF
};

/* The object goes to the end of the queue. */
static bool queue_last(u8 object)
{
    u8 last;

    if (object == rd8(pose_queue_last)) {
        return false;
    }
    if ((rd8(pose_queue_last) & 0x80) == 0 && (rd8(object_queue_next + object) & 0x80) == 0) {
        return false;
    }
    last = rd8(pose_queue_last);
    if ((last & 0x80) != 0) {
        wr8(pose_queue_last, object);
        wr8(pose_queue_first, object);
    } else {
        wr8(object_queue_next + last, object);
        wr8(pose_queue_last, object);
    }
    inc8(object_animation_step + object);
    return true;
}

/* The object goes to the front of the queue. */
static bool queue_first(u8 object)
{
    u8 first;

    if (object == rd8(pose_queue_first)) {
        return false;
    }
    first = rd8(pose_queue_first);
    if ((first & 0x80) != 0) {
        wr8(pose_queue_last, object);
        wr8(pose_queue_first, object);
    } else {
        wr8(object_queue_next + object, first);
        wr8(pose_queue_first, object);
    }
    inc8(object_animation_step + object);
    return true;
}

/*
 * @routine C0:C98A ObjectAnimationTick
 * WHAT IT DOES: One frame of the current object's animation. When the picture has been
 * shown long enough the animation goes one step on and the object is put in the queue for
 * a new picture.
 * HOW: The object type decides the place in the queue: type 0 goes to the front, all
 * others to the end; types 1 and 2 go to the front once when the flag for party members
 * just put in place stands at 2 (it is cleared here). Hidden types, and an object that is
 * in the queue already, stop here. The time of the new step comes from the animation's
 * list of times, four steps to an animation; a time of 0 is the end, and the first step's
 * time is taken. Most animations then start over. One played a number of times takes 2 off
 * its count and starts over; with 2 left the count becomes 1, and with 1 or 2 left the
 * animation stays on its last step.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectAnimationTick(void)
{
    u8 object = rd8(current_object);
    u8 type, kind, animation, time, turns;
    bool queued, carry = false;
    u16 step;

    if (rd8(object_pose_ticks + object) != 0) {
        if (dec8(object_pose_ticks + object) != 0) {
            return;
        }
    }

    type = rd8(object_type + object);
    if (type == 0) {
        queued = queue_first(object);
    } else if ((type & 0x80) != 0) {
        return;
    } else if (type <= 2 && rd8(party_placed_flag) == 2) {
        wr8(party_placed_flag, 0);
        queued = queue_first(object);
    } else {
        queued = queue_last(object);
    }
    if (!queued) {
        return;
    }

    object = rd8(current_object);
    kind = rd8(object_animation_kind + object);
    animation = kind < 2 ? rd8(object_animation + object) : rd8(object_counted_animation + object);
    wr16(field_scratch_c1, add16((u16)(animation << 2), rd16(object_pose_times + object), &carry));
    step = rd16(object_animation_step + object) & 0x00FF;
    step = add16(step, rd16(field_scratch_c1), &carry);
    time = rd8(pose_data + step);
    if (time != 0) {
        wr8(object_pose_ticks + rd8(current_object), time);
        return;
    }

    time = rd8(pose_data + rd16(field_scratch_c1));
    object = rd8(current_object);
    wr8(object_pose_ticks + object, time);
    if (rd8(object_animation_kind + object) == ANIMATION_COUNTED) {
        turns = rd8(object_animation_turns + object);
        if (turns == 1) {
            dec8(object_animation_step + object);
            return;
        }
        if (turns == 2) {
            wr8(object_animation_turns + object, 1);
            dec8(object_animation_step + object);
            return;
        }
        wr8(object_animation_turns + object, (u8)(turns - 2));
    }
    wr8(object_animation_step + object, 0);
}

/*
 * @routine C0:CA76 ObjectPosesRun
 * WHAT IT DOES: Makes new pictures for the objects in the queue until the beam has come
 * too far down the screen.
 * HOW: Nothing is done while the last pictures still wait to be sent to video RAM. Before
 * each piece of work the screen line is read: from the line limit to line 239 it stops.
 * An object whose picture is made in parts stays first in the queue until the last part
 * is done; then its successor takes the first place.
 * WAITS: no. It works until the line limit when an object asks to be called again.
 * Entry: nothing. Exit: nothing.
 */
void ObjectPosesRun(void)
{
    if (rd8(object_upload_waiting) != 0) {
        return;
    }
    wr8(object_upload_slot, 0);
    (void)rd8(STAT78);
    for (;;) {
        u8 low, high, first, object;
        u16 line;
        bool again;

        (void)rd8(SLHV);
        low = rd8(OPVCT);
        high = rd8(OPVCT) & 0x01;
        line = W(high, low);
        if (line < 0x00F0 && line >= rd16(pose_line_limit)) {
            return;
        }

        first = rd8(pose_queue_first);
        if ((first & 0x80) != 0) {
            return;
        }
        wr8(current_object, first);
        first = rd8(pose_queue_first);
        if (first != rd8(pose_queue_last)) {
            again = ObjectPoseMake();
            if (!again) {
                object = rd8(pose_queue_first);
                wr8(pose_queue_first, rd8(object_queue_next + object));
                wr8(object_queue_next + object, NO_OBJECT);
            }
        } else {
            again = ObjectPoseMake();
            if (!again) {
                object = rd8(pose_queue_first);
                wr8(object_queue_next + object, NO_OBJECT);
                wr8(pose_queue_first, NO_OBJECT);
                wr8(pose_queue_last, NO_OBJECT);
            }
        }
    }
}

/* Whether the object is one that is drawn: a type, switched on and on the screen. */
static bool is_drawn(u8 object)
{
    u8 shown;

    if ((rd8(object_type + object) & 0x80) != 0) {
        return false;
    }
    shown = rd8(object_drawing_state + object);
    if (shown == 0 || (shown & 0x80) != 0) {
        return false;
    }
    return rd8(object_on_screen + object) != 0;
}

/*
 * @routine C0:CAD9 ObjectPoseMake
 * WHAT IT DOES: Makes the current object's next picture ready, or a part of it.
 * HOW: Objects that are not drawn have none. The size says which routine makes it; the
 * largest size, 24 sprites, has one picture made when the map starts.
 * WAITS: no.
 * Entry: the current object. Exit: carry set: call again, there is more to do.
 */
bool ObjectPoseMake(void)
{
    u8 object = rd8(current_object);

    if (!is_drawn(object)) {
        return false;
    }
    switch (rd8(object_size + object) & 0x03) {
    case 0:
        return ObjectPoseMake4(object);
    case 1:
        return ObjectPoseMake8(object);
    case 2:
        return ObjectPoseMake12(object);
    default:
        return false;
    }
}

/*
 * @routine C0:CB0A ObjectPoseRestore
 * WHAT IT DOES: Builds the current object's list of sprites again from the pose it has,
 * without touching its tiles.
 * HOW: Chooses by size, as ObjectPoseMake does; the list goes straight to the shown one.
 * WAITS: no.
 * Entry: the current object. Exit: nothing.
 */
void ObjectPoseRestore(void)
{
    u8 object = rd8(current_object);

    if (!is_drawn(object)) {
        return;
    }
    switch (rd8(object_size + object) & 0x03) {
    case 0:
        ObjectPoseRestore4();
        break;
    case 1:
        ObjectPoseRestore8(object);
        break;
    case 2:
        ObjectPoseRestore12(object);
        break;
    default:
        break;
    }
}

/*
 * @routine C0:CB3A ObjectPoseLookUp
 * WHAT IT DOES: Finds the number of the pose an object's animation shows at its present
 * step.
 * HOW: The poses lie in one block for each of the four ways an object can face, four
 * steps to an animation. $FF is the end of the list. In an animation played a number of
 * times the end counts one turn off, unless one is left, and the pose stays as it is. In
 * the others the first step's pose is taken, and the step set to $FF so that the next
 * tick makes it 0.
 * WAITS: no.
 * Entry: X the object; the bank of the pose lists is in the pointer's third byte.
 * Exit: carry set: A the pose. Carry clear: no new pose.
 */
struct r_a8_c ObjectPoseLookUp(u8 object)
{
    u8 facing = rd8(object_facing + object);
    bool carry = false;
    u16 list, step, animation;
    u8 pose, turns;

    if (facing == 0) {
        list = rd16(object_pose_lists + object);
    } else if (facing == 2) {
        list = (u16)(rd16(object_facing_list_size + object) << 1);
        list = (u16)(list + rd16(object_pose_lists + object));
    } else if (((facing - 2) & 0x80) == 0) {
        list = rd16(object_facing_list_size + object);
        wr16(field_scratch_word, list);
        list = add16(list, rd16(field_scratch_word), &carry);
        list = add16(list, rd16(field_scratch_word), &carry);
        list = add16(list, rd16(object_pose_lists + object), &carry);
    } else {
        list = rd16(object_facing_list_size + object);
        list = (u16)(list + rd16(object_pose_lists + object));
    }
    wr16(field_list_pointer, list);

    wr16(field_scratch_word, rd16(object_animation_step + object) & 0x00FF);
    if ((rd16(object_animation_kind + object) & 0x00FF) == ANIMATION_COUNTED) {
        animation = rd16(object_counted_animation + object) & 0x00FF;
        step = (u16)((animation << 2) + rd16(field_scratch_word));
        wr16(field_list_pointer, (u16)(step + rd16(field_list_pointer)));
        pose = rd8(rd24(field_list_pointer));
        if (pose != POSE_LIST_END) {
            return (struct r_a8_c){ pose, true };
        }
        turns = (u8)(rd8(object_animation_turns + object) - 1);
        if (turns != 0) {
            wr8(object_animation_turns + object, turns);
        }
        return (struct r_a8_c){ turns, false };
    }

    animation = rd16(object_animation + object) & 0x00FF;
    step = (u16)((animation << 2) + rd16(field_scratch_word));
    wr16(field_list_pointer, (u16)(step + rd16(field_list_pointer)));
    pose = rd8(rd24(field_list_pointer));
    if (pose == POSE_LIST_END) {
        list = rd16(field_list_pointer);
        wr16(field_list_pointer, (u16)(list - rd16(field_scratch_word)));
        wr8(object_animation_step + object, 0xFF);
        pose = rd8(rd24(field_list_pointer));
    }
    return (struct r_a8_c){ pose, true };
}
