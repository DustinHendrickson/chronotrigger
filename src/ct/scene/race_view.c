/* The bike race's tasks for its view, its scripts and the race that is only watched. */
#include "ct.h"

enum {
    TASK_COUNT_DOWN = 0x4283,   /* where the task lies that ends the watched race */
    ANGLE_MASK = 0x03FF,
    HALF_SCREEN_WIDTH = 0x007F,
    SCREEN_HEIGHT = 0x00E0,
    BUTTON_X = 0x0040,
    BUTTON_A = 0x0080,
    LONGEST_VIEW = 0x007F,
    SHORTEST_VIEW = 0x0060
};

/* One step nearer to the goal, none if it is reached. */
static void step_towards(u32 place, u16 goal)
{
    u16 now = rd16(place);

    if (now == goal) {
        return;
    }
    if ((u16)(now - goal) & 0x8000) {
        (void)inc16(place);
    } else {
        (void)dec16(place);
    }
}

/*
 * @routine 7E:3F59 SceneRacePickScript
 * WHAT IT DOES: Lets chance choose how an object of the race goes on.
 * HOW: Sets the place in the object's script to one of two, by a bit of a random number. The interpreter goes
 * on two bytes after it.
 * WAITS: no.
 * Entry: page the object's page. Exit: nothing.
 */
void SceneRacePickScript(u16 page)
{
    u16 choice = SceneRandomByte() & 0x02;

    wr16(AT(0x00, page + 0x20), rd16(race_script_choices + choice));
}

/*
 * @routine 7E:416D SceneRaceSettleView
 * WHAT IT DOES: A frame task: takes the race's view back to its usual length, horizon and distance.
 * HOW: In two frames out of four each of the three goes a step towards its goal.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSettleView(void)
{
    if (rd16(frame_count) & 0x02) {
        return;
    }
    step_towards(view_size, 0x00A0);
    step_towards(horizon_line_or_title_wave, 0x0038);
    step_towards(view_scroll_y, 0x0090);
}

/*
 * @routine 7E:424D SceneRaceStopWatching
 * WHAT IT DOES: A frame task: any button ends the race that is only watched.
 * HOW: Starts the window's wipe, the way being written over by the scene, with a sound of its own if no other
 * command is under way. Then the task that ends the scene takes its place, with 32 frames to go.
 * WAITS: for the sound program to take the command.
 * Entry: list carried through; task its place in the list. Exit: the same, and whether the task ended itself.
 */
struct r_y16_drop SceneRaceStopWatching(u16 list, u16 task)
{
    if (rd16(pad_buttons) == 0 || rd8(window_shape_work_50) != 0) {
        return (struct r_y16_drop){ list, false };
    }
    wr8(window_shape_work_50, rd8(window_wipe_kind_operand));
    if (rd8(scene_without_sound) == 0) {
        wr16(sound_value_1, 0x80BA);
        wr8(sound_command, 0x18);
        (void)SceneSoundDirect();
    }
    wr16(frames_until_restart, 0x0020);
    wr8(watched_race_mark, 0);
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_COUNT_DOWN, list, task), true };
}

/*
 * @routine 7E:4283 SceneRaceCountDown
 * WHAT IT DOES: A frame task: ends the scene when the frames given have gone by.
 * HOW: Counts down and sets the end mark at 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceCountDown(void)
{
    if (dec16(frames_until_restart) == 0) {
        (void)inc16(scene_over_or_bank_start);
    }
}

/*
 * @routine 7E:428B SceneRaceScrollRoad
 * WHAT IT DOES: A frame task: moves the road on under the view and sets the point it turns about.
 * HOW: The road's place grows by its speed and wraps at 1024. The offset of the point looked at is added to
 * give the scroll, and half a screen across and a whole one down give the centre.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceScrollRoad(void)
{
    u16 place;

    place = rd16(view_scroll_x);
    place = (u16)(place + rd16(end_script_wait)) & ANGLE_MASK;
    wr16(view_scroll_x, place);
    place = rd16(view_scroll_x);
    place = (u16)(place + rd16(view_offset_x));
    wr16(road_scroll + 4, place);
    wr16(road_centre_x, (u16)(place + HALF_SCREEN_WIDTH));
    place = rd16(object_b_work_04);
    place = (u16)(place + rd16(view_offset_y));
    wr16(road_scroll + 6, place);
    wr16(road_centre_y, (u16)(place + SCREEN_HEIGHT));
}

/*
 * @routine 7E:42BD SceneRaceTurnPads
 * WHAT IT DOES: A frame task: moves three words of buttons on by one place each.
 * HOW: The second becomes the first, the third the second, and the first the third, which the race takes the
 * held buttons from.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceTurnPads(void)
{
    wr16(scene_scratch, rd16(pad_buttons));
    wr16(pad_buttons, rd16(pad_buttons_put_aside));
    wr16(pad_buttons_put_aside, rd16(held_buttons));
    wr16(held_buttons, rd16(scene_scratch));
}

/*
 * @routine 7E:42CE SceneRaceKeepGround
 * WHAT IT DOES: A frame task: has the ground's line table worked out anew when the view has changed.
 * HOW: Compares length, angle, horizon, nearness and line step with those the table was made for. From the
 * first that differs on, all are noted. If the length differs, the table of lines by depth is cleared too.
 * WAITS: no.
 * Entry: line carried through. Exit: the same if nothing changed, else the place after the table's last line.
 */
u16 SceneRaceKeepGround(u16 line)
{
    static const u32 watched[][2] = {
        { view_angle, shown_view_angle },
        { horizon_line_or_title_wave, shown_horizon },
        { ground_nearness, shown_nearness },
        { matrix_b_or_line_step, shown_line_step }
    };
    u16 now = rd16(view_size);
    bool changed = now != rd16(shown_view_size);

    if (changed) {
        wr16(shown_view_size, now);
        SceneRaceForgetLines();
    }
    for (int i = 0; i < 4; i++) {
        now = rd16(watched[i][0]);
        if (changed || now != rd16(watched[i][1])) {
            wr16(watched[i][1], now);
            changed = true;
        }
    }
    return changed ? SceneGroundBuild() : line;
}

/*
 * @routine 7E:4309 SceneRaceForgetLines
 * WHAT IT DOES: Forgets on which line of the road each depth lies.
 * HOW: Clears the table of 256 bytes: a word of 0, carried on by a block move.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceForgetLines(void)
{
    wr16(road_line_of_depth, 0);
    move_up(road_line_of_depth + 1, road_line_of_depth, 0xFF);
}

/*
 * @routine 7E:4339 SceneRaceLookAround
 * WHAT IT DOES: A frame task: turns and lifts the race's view by the buttons, and finds which buttons steer.
 * HOW: In the race's other form L and R turn the view, each with a swing that builds up. The way the view
 * faces, in eighths of a turn, picks the buttons for left and right. X and A take the view's length, distance
 * and horizon a step up or down in every second frame, between two limits.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceLookAround(void)
{
    u16 angle, way;

    if (rd16(scene_work_44) != 0) {
        u16 buttons = rd16(held_buttons);

        SceneRaceSwingRight(buttons);
        SceneRaceSwingLeft(buttons);
        wr16(object_a_scratch, rd16(swing_right) >> 2);
        wr16(object_a_scratch + 2, rd16(swing_left) >> 2);
        angle = rd16(view_angle);
        angle = (u16)(angle + rd16(object_a_scratch));
        angle = (u16)(angle - rd16(object_a_scratch + 2));
        wr16(view_angle, angle);
    }
    way = (u16)(rd16(view_angle) + 0x40) >> 6 & 0x0E;
    wr16(steer_left_mask, rd16(steer_left_buttons + way));
    wr16(steer_right_mask, rd16(steer_right_buttons + way));
    if (rd16(held_buttons) & BUTTON_X && rd16(frame_count) & 1) {
        if ((u16)(rd16(view_size) - LONGEST_VIEW) & 0x8000) {
            (void)inc16(view_scroll_y);
            (void)inc16(view_size);
            (void)inc16(horizon_line_or_title_wave);
        }
        return;
    }
    if (rd16(held_buttons) & BUTTON_A && rd16(frame_count) & 1) {
        if (((u16)(rd16(view_size) - SHORTEST_VIEW) & 0x8000) == 0) {
            (void)dec16(view_scroll_y);
            (void)dec16(view_size);
            (void)dec16(horizon_line_or_title_wave);
        }
    }
}
