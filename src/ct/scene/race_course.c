/* The bike race itself: speeds, steering, boosts and points of the two bikes, and what happens at the end. */
#include "ct.h"

enum {
    SCENE_KIND = 0x000F,        /* of the scene's number: 0 the race against the rival, else its other form */
    NO_SOUND = 0x00FF,
    COURSE_END = 8,             /* high word of a bike's place at the end of the course */
    TOP_SPEED = 0x7FFF,
    ROAD_EDGE = 0x7000,         /* sideways places go from 0 to here */
    ROAD_MIDDLE = 0x4000,
    STRONGEST_PUSH = 0x0210,
    BUTTON_B = 0x8000,
    BUTTON_A = 0x0080,
    /* what the rival does in this frame */
    RIVAL_DRIVES = 0x8000,
    RIVAL_STEERS_LEFT = 0x0100, /* left is toward place 0 */
    RIVAL_STEERS_RIGHT = 0x0200,
    RUNNING = 0,
    WON_ENDING = 1,             /* the race's step after the player's win */
    BOOST_TIME = 0x80,
    /* the program's own tasks and object scripts, by their addresses */
    TASK_FADE_AND_END = 0x34E3,
    TASK_TURN_CAMERA = 0x4339,
    TASK_LISTEN = 0x4755,
    TASK_AFTER_WIN = 0x4677,
    TASK_CLOSE_VIEW = 0x416D,
    TASK_DRAIN_POINTS = 0x44CE,
    TASK_SCROLL_BACKDROP = 0x449C,
    TASK_STRIP_RESTORE = 0x464D,
    TASK_STRIP_BLANK = 0x4643,
    SCRIPT_WON = 0x41A6,
    SCRIPT_LOST = 0x4211
};

/* The original goes by the top bit of the difference, not by the carry. */
static bool below(u16 a, u16 b)
{
    return ((u16)(a - b) & 0x8000) != 0;
}

/* Moves a bike sideways toward a place, 128 a frame. The compare's carry goes into the sum. */
static void glide_to(u32 place, u16 goal)
{
    u16 at = rd16(place);
    bool c = at >= goal;

    if (at == goal) {
        return;
    }
    at = below(at, goal) ? add16(at, 0x0080, &c) : sub16(at, 0x0080, &c);
    wr16(place, at & 0xFF80);
}

/* One of the four sideways pushes: it grows while the bike is steered that way and dies away all the time. */
static void sideways_push(u32 place, bool steered, u16 growth, bool *c)
{
    u16 push;

    if (steered) {
        push = add16(rd16(place), growth, c);
        *c = push >= STRONGEST_PUSH;
        if (!below(push, STRONGEST_PUSH)) {
            push = STRONGEST_PUSH;
        }
        wr16(place, push);
    }
    push = sub16(rd16(place), 0x0010, c);
    if (push & 0x8000) {
        push = 0;
    }
    wr16(place, push);
}

/* 32 bits down by five; the high word is worked in the scratch word. c is the last bit shifted out. */
static u16 thirty_second(u16 low, bool *c)
{
    int i;

    for (i = 0; i < 5; i++) {
        u16 high = rd16(scene_scratch);

        wr16(scene_scratch, high >> 1);
        *c = low & 1;
        low = (u16)(low >> 1 | high << 15);
    }
    return low;
}

/* A bike goes on along the course by its speed over 64. */
static void go_on(u32 speed, u32 place)
{
    u32 step = (rd16(speed) >> 6) & 0x01FF;
    u32 low = step + rd16(place);

    wr16(place, (u16)low);
    wr16(place + 2, (u16)(rd16(place + 2) + (low >> 16)));
}

/* A bike goes sideways by its two pushes and stays on the road. */
static void go_sideways(u32 place, u32 up, u32 down)
{
    u16 at = rd16(place);

    at = (u16)(at + rd16(up));
    if (!below(at, ROAD_EDGE)) {
        at = ROAD_EDGE;
    }
    wr16(place, at);
    at = rd16(place);
    at = (u16)(at - rd16(down));
    if (at & 0x8000) {
        at = 0;
    }
    wr16(place, at);
}

/*
 * @routine 7E:45D6 SceneRaceSetUp
 * WHAT IT DOES: Gives the bike race its starting values: speeds, sideways places, boosts and the steering
 * buttons.
 * HOW: The race's other form (flag set) changes numbers inside the sprite pictures and the routines that
 * place the markers; the plain race starts with three boosts and a filling gauge. The steering masks are the
 * table's first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSetUp(void)
{
    if (rd8(scene_work_44) != 0) {
        wr8(race_sprite_column_1, 0xD8);
        wr8(gauge_length_operand, 0xD8);
        wr8(gauge_end_operand, 0xD8);
        wr8(race_sprite_column_2, 0xE8);
        wr8(race_large_sprites, 0x06);
        wr8(race_small_sprites, 0x01);
    } else {
        wr8(boost_wait, BOOST_TIME);
        wr8(boosts_left, 3);
    }
    wr16(player_limit_ahead_or_figure_y, 0x4000);
    wr16(player_limit_behind, 0x4000);
    wr16(rival_limit_ahead, 0x3000);
    wr16(rival_limit_behind, 0x5000);
    wr16(player_steers, 0);
    wr16(scene_work_4e, 0x6000);
    wr16(rival_side_or_light_height, 0x2000);
    wr16(bikes_apart_before, 0x0020);
    wr16(strip_changed, 1);
    wr16(boost_button_down, 1);
    wr16(rival_gone, 0);
    wr16(steer_left_mask, rd16(steer_left_buttons));
    wr16(steer_right_mask, rd16(steer_right_buttons));
    SceneRaceForgetLines();
}

/*
 * @routine 7E:44CE SceneRaceDrainPoints
 * WHAT IT DOES: After a lost race, counts the player's points down to nothing.
 * HOW: Every fourth frame the largest of 2000, 200, 20 and 2 that still fits is taken away. When none fits
 * the task ends itself.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended itself.
 */
struct r_y16_drop SceneRaceDrainPoints(u16 y, u16 s1)
{
    static const u16 parts[4] = { 2000, 200, 20, 2 };
    u16 points;
    int i;

    if (rd16(frame_count) & 3) {
        return (struct r_y16_drop){ y, false };
    }
    points = rd16(race_points);
    for (i = 0; i < 4; i++) {
        if (points >= parts[i]) {
            wr16(race_points, (u16)(points - parts[i]));
            return (struct r_y16_drop){ y, false };
        }
    }
    return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
}

/*
 * @routine 7E:4677 SceneRaceAfterWin
 * WHAT IT DOES: The frame task of the bike race once the player has won: the bikes ride on, the player's
 * glides to its last place on the road, and the scene fades when the A button is pressed.
 * HOW: The button starts the fade task once. A little past the end the strip across the road is put back. In
 * the other form of the race both bikes glide, to the far sides from each other's; in the plain one only the
 * player's does, to the middle. When it is there and the difference in speed has died away, the step goes on
 * and the rival is no longer drawn. The riding itself is SceneRaceRide, without buttons.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceAfterWin(void)
{
    u16 lead;
    u8 closing;

    if (rd16(race_leaving) == 0 && (rd16(held_buttons) & BUTTON_A)) {
        inc16(race_leaving);
        SceneAddFrameTask(TASK_FADE_AND_END);
    }
    if (rd16(strip_changed) != 0 && rd16(bikes_middle + 2) == COURSE_END && rd16(bikes_middle) >= 0x0400) {
        wr16(strip_changed, 0);
        SceneAddBlankTask(TASK_STRIP_RESTORE);
    }
    wr16(held_buttons, 0);
    if (rd16(race_step) != WON_ENDING) {
        SceneRaceRide();
        return;
    }
    wr16(rival_orders_or_companion_y, 0);
    if (rd16(scene_work_44) != 0) {
        wr16(rival_orders_or_companion_y, RIVAL_DRIVES);
    }
    if (rd16(scene_number) & SCENE_KIND) {
        if (rd16(scene_without_sound) & NO_SOUND) {
            SceneRaceRide();
            return;
        }
        glide_to(scene_work_4e, rd16(player_glide_goal));
        glide_to(rival_side_or_light_height, rd16(rival_glide_goal));
    } else {
        wr16(player_hidden_or_figure_times, 0);
        lead = rd16(player_place_or_figure_pose);
        lead = (u16)(lead - rd16(rival_place));
        if (!below(lead, 0x1000)) {
            wr16(rival_hidden, 1);
        }
        if (rd16(scene_without_sound) & NO_SOUND) {
            SceneRaceRide();
            return;
        }
        glide_to(scene_work_4e, ROAD_MIDDLE);
    }
    closing = rd8(kept_lead);
    if (closing != 0) {
        wr8(kept_lead, (u8)(closing & 0x80 ? closing + 1 : closing - 1));
    }
    if (rd16(kept_lead) == 0 && rd16(rival_hidden) != 0 && (rd16(scene_work_4e) & 0xFFFE) == ROAD_MIDDLE) {
        wr16(scene_work_65, 0);
        wr16(player_push_left, 0);
        inc16(race_step);
        inc16(rival_gone);
    }
    SceneRaceRide();
}

/*
 * @routine 7E:4755 SceneRaceWaitForMusic
 * WHAT IT DOES: After the win, waits for the winner's music to reach its cue and then starts the closing
 * camera.
 * HOW: The cue is the low four bits of the sound program's fourth port. Nothing happens while the scene runs
 * without sound. The camera's script is started over, and the task becomes the one that turns the view.
 * WAITS: no; it looks once a frame.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
 */
struct r_y16_drop SceneRaceWaitForMusic(u16 y, u16 s1)
{
    if (rd8(scene_without_sound) != 0 || (rd8(APUIO3) & 0x0F) == 0) {
        return (struct r_y16_drop){ y, false };
    }
    wr8(frame_count, 0);
    wr16(object_a_script, SCRIPT_WON);
    return (struct r_y16_drop){ SceneReplaceFrameTask(TASK_CLOSE_VIEW, y, s1), true };
}

/*
 * @routine 7E:4788 SceneRaceWon
 * WHAT IT DOES: The player's bike has reached the end first: sets the result, a mark for special points, and
 * the ending.
 * HOW: The points shown are half those counted. Exactly 777 gives mark 2; 123 or 1234 mark 3; 1000, 2000 or
 * 3000 mark 4; a number of equal digits (111, 222 and so on, 1111, 2222, 3333) mark 1. Three bits more tell
 * of at least 1300, 1500 and 2000 points. The camera's task stops, the one that listens to the music starts,
 * and this one becomes SceneRaceAfterWin. If the player's bike is the one to the right, the two gliding goals
 * change places.
 * WAITS: no.
 * Entry: y is handed on; s2 the task's place in the list. Exit: y.
 */
u16 SceneRaceWon(u16 y, u16 s2)
{
    enum { EQUAL_DIGITS = 11 };
    u16 points;
    u8 mark = 0, bits = 0;
    int i;

    wr16(scene_result, 1);
    wr16(kept_lead, rd16(player_lead) & 0x00FF);
    if ((rd16(scene_number) & SCENE_KIND) == 0) {
        wr16(player_limit_ahead_or_figure_y, 0x7000);
        wr16(player_limit_behind, 0x7000);
    } else {
        wr16(rival_limit_ahead, 0x4000);
        wr16(rival_limit_behind, 0x4000);
    }
    wr16(object_b_work_0c, 0x0FFF);
    wr16(scene_fade_frames, 0x0505);
    points = rd16(race_points) >> 1;
    wr16(race_points_or_text_place, points);
    if (points == 777) {
        mark = 2;
    } else if (points == 123 || points == 1234) {
        mark = 3;
    } else if (points == 1000 || points == 2000 || points == 3000) {
        mark = 4;
    } else {
        for (i = EQUAL_DIGITS; i > 0; i--) {
            if (points == rd16(special_points + 2 * (u32)i)) {
                mark = 1;
                break;
            }
        }
    }
    if (mark != 0) {
        wr8(scene_result_marks, mark);
    }
    wr8(scene_music, 0x1B);
    points = rd16(race_points_or_text_place);
    if (points >= 1300) {
        bits = 0x20;
    }
    if (points >= 1500) {
        bits |= 0x40;
    }
    if (points >= 2000) {
        bits |= 0x80;
    }
    set8(scene_result_marks, bits);
    SceneRemoveFrameTask(TASK_TURN_CAMERA);
    SceneAddFrameTask(TASK_LISTEN);
    inc16(strip_changed);
    inc16(race_step);
    wr16(scene_can_pause, 0);
    wr16(scene_work_65, 0);
    wr16(player_push_left, 0);
    points = rd16(scene_work_4e);
    if (!below(points, rd16(rival_side_or_light_height))) {
        wr16(player_glide_goal, 0x6000);
        wr16(rival_glide_goal, 0x2000);
    }
    return SceneReplaceFrameTask(TASK_AFTER_WIN, y, s2);
}

/*
 * @routine 7E:485D SceneRaceRun
 * WHAT IT DOES: The frame task of the running bike race: looks who has reached the end, sees to the strip
 * across the road, and lets the bikes ride.
 * HOW: The player at the end first is a win. The rival first is a loss: the result is 2, the camera stops,
 * the points are counted down, the end script starts, the boost and rival markers are switched off, and this
 * task ends. The strip is put back once the bikes are away from the start, and blanked shortly before the
 * end. When the player leads by $1000 or more, neither bike is drawn.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended or became
 * another.
 */
struct r_y16_drop SceneRaceRun(u16 y, u16 s1)
{
    enum { RETURN_OPCODE = 0x60 };
    u16 place, low, high, speeds;
    bool c;

    inc16(race_frames);
    if (rd16(figure_character + 1) == COURSE_END) {
        return (struct r_y16_drop){ SceneRaceWon(y, s1), true };
    }
    if (rd16(light_corner_3_height + 1) == COURSE_END) {
        wr16(scene_result, 2);
        SceneRemoveFrameTask(TASK_TURN_CAMERA);
        wr8(marker_opcode, RETURN_OPCODE);
        speeds = rd16(scene_work_4a);
        speeds = (u16)(speeds + rd16(rival_speed_or_sway_y) + 1);
        wr16(end_script_wait, HI(speeds) >> 3);
        SceneAddBlankTask(TASK_SCROLL_BACKDROP);
        SceneAddFrameTask(TASK_DRAIN_POINTS);
        wr16(object_a_script, SCRIPT_LOST);
        return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
    }
    if (rd16(bikes_middle + 2) == 0) {
        place = rd16(bikes_middle);
        if (!below(place, 0x1000) && rd16(strip_changed) != 0) {
            wr16(strip_changed, 0);
            SceneAddBlankTask(TASK_STRIP_RESTORE);
        }
    }
    if (rd16(bikes_middle + 2) == COURSE_END - 1 && rd16(bikes_middle) >= 0xF200
        && rd16(strip_changed) == 0) {
        inc16(strip_changed);
        SceneAddBlankTask(TASK_STRIP_BLANK);
    }
    wr16(rival_hidden, 0);
    wr16(player_hidden_or_figure_times, 0);
    c = true;
    low = rd16(player_place_or_figure_pose);
    wr16(scene_scratch, sub16(low, rd16(rival_place), &c));
    high = rd16(figure_character + 1);
    wr16(scene_scratch + 2, sub16(high, rd16(light_corner_3_height + 1), &c));
    if (!(rd16(scene_scratch + 2) & 0x8000) && !below(rd16(scene_scratch), 0x1000)) {
        inc16(player_hidden_or_figure_times);
        inc16(rival_hidden);
    }
    SceneRaceRide();
    return (struct r_y16_drop){ y, false };
}

/* The boost: its gauge fills up again bit by bit, and the B button spends one. */
static void boost(bool c)
{
    u8 bar;
    bool bit;
    u16 speed;

    if (rd16(boost_wait) != 0) {
        if (rd16(boosts_left) != 0 && (rd16(boost_wait) & 7) == 0) {
            bar = rd8(boost_gauge_left);
            bit = bar & 1;
            bar = (u8)(0x80 | bar >> 1);
            wr8(boost_gauge_left, bar);
            wr8(boost_gauge_left + 2, bar);
            bar = rd8(boost_gauge_right);
            bar = (u8)((bit ? 0x80 : 0) | bar >> 1);
            wr8(boost_gauge_right, bar);
            wr8(boost_gauge_right + 2, bar);
        }
        dec16(boost_wait);
        return;
    }
    if (!(rd16(held_buttons) & BUTTON_B)) {
        wr16(boost_button_down, 0);
        return;
    }
    if (rd16(boost_button_down) != 0) {
        return;
    }
    inc16(boost_button_down);
    speed = rd16(boosts_left);
    if (speed == 0) {
        return;
    }
    wr16(boosts_left, (u16)(speed - 1));
    wr16(boost_wait, BOOST_TIME);
    wr8(boost_gauge_left, 0);
    wr8(boost_gauge_left + 2, 0);
    wr8(boost_gauge_right, 0);
    wr8(boost_gauge_right + 2, 0);
    speed = add16(rd16(scene_work_4a), 0x1700, &c);
    if (speed & 0x8000) {
        speed = TOP_SPEED;
    }
    wr16(scene_work_4a, speed);
}

/* What the rival does: behind the player it keeps clear of him sideways, ahead of him it steers into his way.
   Points: two up a frame for a lead, one down for being behind. Returns the carry of the last compare. */
static bool rival_drives(bool c)
{
    u16 lead, apart, side;

    wr16(rival_orders_or_companion_y, 0);
    if (rd16(race_step) != RUNNING) {
        return c;
    }
    wr16(rival_orders_or_companion_y, RIVAL_DRIVES);
    lead = rd16(player_lead);
    if (lead != 0 && !(lead & 0x8000)) {
        inc16(race_points);
        inc16(race_points);
        apart = rd16(whirl_wave_angle);
        apart = (u16)(apart - rd16(rival_side_or_light_height + 1));
        if (apart & 0x8000) {
            apart = rd16(rival_side_or_light_height + 1);
            apart = (u16)(apart - rd16(whirl_wave_angle));
        }
        c = apart >= 0x0020;
        if (!below(apart, 0x0020)) {
            return c;
        }
        side = rd16(whirl_wave_angle);
        c = side >= 0x0040;
        set16(rival_orders_or_companion_y, below(side, 0x0040) ? RIVAL_STEERS_RIGHT : RIVAL_STEERS_LEFT);
        return c;
    }
    dec16(race_points);
    side = rd16(scene_work_4e);
    apart = rd16(rival_side_or_light_height);
    c = side >= apart;
    set16(rival_orders_or_companion_y, below(side, apart) ? RIVAL_STEERS_LEFT : RIVAL_STEERS_RIGHT);
    return c;
}

/* The bikes touch: which side they were on from each other says who is thrown where. */
static void bump(void)
{
    enum { PLAYER_AHEAD = 0x01, PLAYER_BEHIND = 0x02, PLAYER_LEFT = 0x10, PLAYER_RIGHT = 0x20 };
    bool c;

    switch (rd16(bikes_apart_before)) {
    case PLAYER_AHEAD:
        SceneRaceBumpPlayerAhead();
        wr16(race_points, (u16)(rd16(race_points) + 20));
        break;
    case PLAYER_BEHIND:
        SceneRaceBumpPlayerBehind();
        wr16(race_points, (u16)(rd16(race_points) - 10));
        break;
    case PLAYER_LEFT:
        SceneRaceBumpPlayerLeft(true);
        break;
    case PLAYER_LEFT | PLAYER_AHEAD:
        c = SceneRaceBumpPlayerAhead();
        SceneRaceBumpPlayerLeft(c);
        break;
    case PLAYER_LEFT | PLAYER_BEHIND:
        SceneRaceBumpPlayerLeft(true);
        SceneRaceBumpPlayerBehind();
        break;
    case PLAYER_RIGHT:
        SceneRaceBumpPlayerRight(true);
        break;
    case PLAYER_RIGHT | PLAYER_AHEAD:
        c = SceneRaceBumpPlayerAhead();
        SceneRaceBumpPlayerRight(c);
        break;
    case PLAYER_RIGHT | PLAYER_BEHIND:
        SceneRaceBumpPlayerRight(true);
        SceneRaceBumpPlayerBehind();
        break;
    default:
        break;
    }
    if (rd8(scene_without_sound) == 0) {
        wr8(sound_value_2, 0x80);
        wr8(sound_value_1, 0x98);
        wr8(sound_command, 0x19);
        SceneSoundDirect();
    }
}

/* Looks whether the bikes touch. While they are clear of each other their positions are remembered. Returns
   true when they touch. */
static bool bikes_touch(bool c)
{
    u16 player, rival, side, other, where;

    wr16(bikes_apart, 0);
    player = add16(0x0100, rd16(player_place_or_figure_pose), &c);
    wr16(scene_scratch, player);
    rival = add16(0x00C0, rd16(rival_place), &c);
    wr16(scene_scratch + 2, rival);
    rival = add16(rival, 0x0200, &c);
    player = rd16(scene_scratch);
    c = rival >= player;
    if (below(rival, player)) {
        inc16(bikes_apart);
    } else {
        rival = sub16(rd16(scene_scratch + 2), 0x0180, &c);
        if (!below(rival, rd16(scene_scratch))) {
            inc16(bikes_apart);
            inc16(bikes_apart);
        }
    }
    wr16(bikes_apart_sideways, 0);
    other = (u16)(rd16(rival_side_or_light_height) - 0x1000);
    side = rd16(scene_work_4e);
    c = other >= side;
    if (!below(other, side)) {
        inc16(bikes_apart_sideways);
    } else {
        other = add16(rd16(rival_side_or_light_height), 0x1000, &c);
        side = rd16(scene_work_4e);
        if (below(other, side)) {
            inc16(bikes_apart_sideways);
            inc16(bikes_apart_sideways);
        }
    }
    where = (u16)(rd16(bikes_apart_sideways) << 4);
    where |= rd16(bikes_apart);
    wr16(bikes_apart, where);
    if (where == 0) {
        return true;
    }
    wr16(bikes_apart_before, rd16(bikes_apart));
    return false;
}

/*
 * @routine 7E:48FD SceneRaceRide
 * WHAT IT DOES: One frame of riding for both bikes: speed, boost, the rival's driving, steering, bumping into
 * each other, the engine's sound, and the new places.
 * HOW: Both speeds fall by 128 and then rise by 256 (248 for the rival) unless they were over the limit; the
 * limits of who is ahead and who is behind differ, so that the bikes stay together. The road's scroll follows
 * the middle of the two bikes. The left and right pushes grow while steered and always die away; the lead is
 * kept as 1/32 of the distance. Sideways and lengthways nearness together make a touch, and the last position
 * before it says how the bikes are thrown. The player's speed goes to the sound program as the engine's
 * pitch. Many sums carry the result of the compare before them along, which makes them one more or less.
 * WAITS: only for the sound program to take the bump's sound.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceRide(void)
{
    u16 speed, mean, distance;
    u32 sum;
    bool c;

    speed = (u16)(rd16(scene_work_4a) - 0x0080);
    wr16(scene_work_4a, speed & 0x8000 ? 0 : speed);
    speed = (u16)(rd16(rival_speed_or_sway_y) - 0x0080);
    wr16(rival_speed_or_sway_y, speed & 0x8000 ? 0 : speed);
    speed = rd16(scene_work_4a);
    wr16(scene_work_4a, (u16)(speed + rd16(scene_work_4c)));
    if (rd16(rival_orders_or_companion_y) & RIVAL_DRIVES) {
        speed = rd16(rival_speed_or_sway_y);
        wr16(rival_speed_or_sway_y, (u16)(speed + rd16(rival_gain_or_light_point_x)));
    }
    wr16(scene_work_4c, 0x0100);
    wr16(rival_gain_or_light_point_x, 0x00F8);
    speed = rd16(player_limit);
    if (below(speed, rd16(scene_work_4a))) {
        wr16(scene_work_4c, 0);
    }
    distance = rd16(rival_limit);
    speed = rd16(rival_speed_or_sway_y);
    c = distance >= speed;
    if (below(distance, speed)) {
        wr16(rival_gain_or_light_point_x, 0);
    }

    if (rd16(race_step) == RUNNING) {
        boost(c);
    }

    wr16(player_limit, rd16(player_limit_ahead_or_figure_y));
    wr16(rival_limit, rd16(rival_limit_ahead));
    if (rd16(player_lead) & 0x8000) {
        wr16(player_limit, rd16(player_limit_behind));
    } else {
        wr16(rival_limit, rd16(rival_limit_behind));
    }

    sum = rd16(player_place_or_figure_pose);
    sum += rd16(rival_place);
    wr16(bikes_middle, (u16)sum);
    c = sum >> 16;
    mean = rd16(figure_character + 1);
    mean = add16(mean, rd16(light_corner_3_height + 1), &c);
    wr16(bikes_middle + 2, mean >> 1);
    mean = (u16)(rd16(bikes_middle) >> 1 | mean << 15);
    wr16(bikes_middle, mean);
    wr16(view_scroll_x, ((mean >> 4) + 0x0375) & 0x03FF);

    c = rival_drives(false);

    wr16(player_steers, 0);
    speed = rd16(held_buttons);
    if (speed & rd16(steer_right_mask)) {
        wr16(player_steers, 1);
        sideways_push(scene_work_65, true, 0x0028, &c);
    } else {
        sideways_push(scene_work_65, false, 0, &c);
    }
    speed = rd16(held_buttons);
    if (speed & rd16(steer_left_mask)) {
        wr16(player_steers, 2);
        sideways_push(player_push_left, true, 0x0028, &c);
    } else {
        sideways_push(player_push_left, false, 0, &c);
    }
    sideways_push(rival_push_right, (rd16(rival_orders_or_companion_y) & RIVAL_STEERS_RIGHT) != 0, 0x0018,
        &c);
    sideways_push(rival_push_left, (rd16(rival_orders_or_companion_y) & RIVAL_STEERS_LEFT) != 0, 0x0018, &c);

    wr16(scene_scratch, rd16(light_corner_3_height + 1));
    wr16(scene_scratch + 2, thirty_second(rd16(rival_place), &c));
    wr16(scene_scratch, rd16(figure_character + 1));
    distance = thirty_second(rd16(player_place_or_figure_pose), &c);
    wr16(player_lead, sub16(distance, rd16(scene_scratch + 2), &c));

    if (rd16(race_step) == RUNNING) {
        if (bikes_touch(c)) {
            bump();
        }
        if (rd8(scene_without_sound) == 0) {
            wr8(APUIO1, rd8(whirl_scripts_allowed));
            wr8(APUIO0, 0x89);
        }
    }

    go_on(scene_work_4a, player_place_or_figure_pose);
    go_on(rival_speed_or_sway_y, rival_place);
    go_sideways(scene_work_4e, scene_work_65, player_push_left);
    go_sideways(rival_side_or_light_height, rival_push_right, rival_push_left);
}
