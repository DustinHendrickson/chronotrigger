/* The bike race's bumps: how the two bikes throw each other forward, back and aside when they touch. */
#include "ct.h"

/* A word gains or loses another word, with the carry of the sum before. */
static void add_to(u32 place, u32 amount, bool *c)
{
    u16 value = rd16(place);

    wr16(place, add16(value, rd16(amount), c));
}

static void take_from(u32 place, u32 amount, bool *c)
{
    u16 value = rd16(place);

    wr16(place, sub16(value, rd16(amount), c));
}

/*
 * @routine 7E:4C3F SceneRaceBumpPlayerAhead
 * WHAT IT DOES: The player's bike, ahead of the rival's, was run into from behind: he is thrown on and the
 * rival back, and they exchange speeds.
 * HOW: The overlap of the two bikes in 32 bits is added to the player's place. The rival's place loses only
 * the overlap's high word, from both of its words: an original bug, by which it hardly moves. Then
 * SceneRaceSwapSpeeds. Carries run from sum to sum.
 * WAITS: no.
 * Entry: nothing. Exit: the last difference's carry.
 */
bool SceneRaceBumpPlayerAhead(void)
{
    bool c = true;

    wr16(scene_scratch, sub16(rd16(player_place_or_figure_pose), 0x0100, &c));
    wr16(scene_scratch + 2, sub16(rd16(figure_character + 1), 0, &c));
    c = false;
    wr16(scene_scratch + 6, add16(rd16(rival_place), 0x00C0, &c));
    wr16(scene_scratch + 8, add16(rd16(light_corner_3_height + 1), 0, &c));
    c = true;
    take_from(scene_scratch + 6, scene_scratch, &c);
    take_from(scene_scratch + 8, scene_scratch + 2, &c);

    add_to(player_place_or_figure_pose, scene_scratch + 6, &c);
    add_to(figure_character + 1, scene_scratch + 8, &c);
    take_from(rival_place, scene_scratch + 8, &c);
    take_from(light_corner_3_height + 1, scene_scratch + 8, &c);
    SceneRaceSwapSpeeds();
    return c;
}

/*
 * @routine 7E:4C84 SceneRaceBumpPlayerBehind
 * WHAT IT DOES: The player's bike, behind the rival's, has run into it: the rival is thrown on and the player
 * back, and they exchange speeds.
 * HOW: As SceneRaceBumpPlayerAhead with the bikes changed about, and with the same bug in the place of the
 * one thrown back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceBumpPlayerBehind(void)
{
    bool c = true;

    wr16(scene_scratch, sub16(rd16(rival_place), 0x00C0, &c));
    wr16(scene_scratch + 2, sub16(rd16(light_corner_3_height + 1), 0, &c));
    c = false;
    wr16(scene_scratch + 6, add16(rd16(player_place_or_figure_pose), 0x0100, &c));
    wr16(scene_scratch + 8, add16(rd16(figure_character + 1), 0, &c));
    c = true;
    take_from(scene_scratch + 6, scene_scratch, &c);
    take_from(scene_scratch + 8, scene_scratch + 2, &c);

    add_to(rival_place, scene_scratch + 6, &c);
    add_to(light_corner_3_height + 1, scene_scratch + 8, &c);
    take_from(player_place_or_figure_pose, scene_scratch + 8, &c);
    take_from(figure_character + 1, scene_scratch + 8, &c);
    SceneRaceSwapSpeeds();
}

/*
 * @routine 7E:4CC7 SceneRaceSwapSpeeds
 * WHAT IT DOES: The two bikes of the race exchange their speeds.
 * HOW: Reads both, writes both.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSwapSpeeds(void)
{
    u16 player = rd16(scene_work_4a);

    wr16(scene_work_4a, rd16(rival_speed_or_sway_y));
    wr16(rival_speed_or_sway_y, player);
}

/*
 * @routine 7E:4CD0 SceneRaceBumpPlayerLeft
 * WHAT IT DOES: The bikes touch with the player's on the left: he is thrown to the left and the rival to the
 * right, and they exchange their sideways pushes.
 * HOW: Each is moved by the overlap of the two. The carry runs from sum to sum.
 * WAITS: no.
 * Entry: c the carry the first sum takes in. Exit: nothing.
 */
void SceneRaceBumpPlayerLeft(bool c)
{
    u16 overlap = add16(rd16(scene_work_4e), 0x1000, &c);

    wr16(scene_scratch, sub16(overlap, rd16(rival_side_or_light_height), &c));
    take_from(scene_work_4e, scene_scratch, &c);
    add_to(rival_side_or_light_height, scene_scratch, &c);
    SceneRaceSwapPushes();
}

/*
 * @routine 7E:4CE7 SceneRaceBumpPlayerRight
 * WHAT IT DOES: The bikes touch with the player's on the right: he is thrown to the right and the rival to
 * the left, and they exchange their sideways pushes.
 * HOW: Each is moved by the overlap of the two. The carry runs from sum to sum.
 * WAITS: no.
 * Entry: c the carry the first sum takes in. Exit: nothing.
 */
void SceneRaceBumpPlayerRight(bool c)
{
    u16 overlap = add16(rd16(rival_side_or_light_height), 0x1000, &c);

    wr16(scene_scratch, sub16(overlap, rd16(scene_work_4e), &c));
    add_to(scene_work_4e, scene_scratch, &c);
    take_from(rival_side_or_light_height, scene_scratch, &c);
    SceneRaceSwapPushes();
}

/*
 * @routine 7E:4CFC SceneRaceSwapPushes
 * WHAT IT DOES: The two bikes of the race exchange their sideways pushes, the left ones and the right ones.
 * HOW: Reads both of a pair, writes both, twice.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceSwapPushes(void)
{
    u16 player = rd16(player_push_left);

    wr16(player_push_left, rd16(rival_push_left));
    wr16(rival_push_left, player);
    player = rd16(scene_work_65);
    wr16(scene_work_65, rd16(rival_push_right));
    wr16(rival_push_right, player);
}
