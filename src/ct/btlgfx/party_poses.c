/* The party's short poses at the start and at the end of a battle, and the first drawing of the fighters. */
#include "ct.h"

enum {
    PARTY = 3,
    FIGHTERS = 11,
    POSE_STEPS = 8,
    SERVICE_NEAREST = 5,        /* the battle display's service that looks for the nearest fighter */
    POSE_IDLE = 0x00,           /* poses are counted in steps: eight of them each */
    POSE_ESCAPE = 0x20,
    POSE_VICTORY = 0x28,
    POSE_READY = 0x30
};

/*
 * @routine C1:34A7 BattleGfxDrawAllFighters
 * WHAT IT DOES: Makes the picture of every fighter on the field, once, when a battle starts.
 * HOW: Goes through the eleven fighters (three of the party, eight enemies) and asks for the frame
 * each one is to show first. Afterwards the counter and the two bytes after it hold 1, 2 and 3, the
 * order in which fighters are drawn from then on.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte as the drawing left it.
 */
u16 BattleGfxDrawAllFighters(void)
{
    u16 high = 0;

    wr16(member_frame_waits, 0);
    do {
        u16 fighter = rd16(member_frame_waits);

        if (rd8(fighter_present + fighter) != 0) {
            wr8(picture_fighter, rd8(member_frame_waits));
            wr8(picture_number, rd8(start_directions + fighter));
            high = BattleGfxBuildPictureNow(high).a;
        }
        inc8(member_frame_waits);
    } while (rd8(member_frame_waits) != FIGHTERS);
    wr8(member_frame_waits, 1);
    wr8(member_frame_wait_second, 2);
    wr8(member_frame_wait_third, 3);
    return high;
}

/* Gives every member of the party the pose, but the idle one to those who sit this battle out. */
static void choose_poses(u8 pose)
{
    for (int member = PARTY - 1; member >= 0; member--) {
        bool sits_out = rd8(fighter_sits_out + member) != 0;

        wr8(script_part_pointers + 52 + 2 * member, sits_out ? POSE_IDLE : pose);
        wr8(script_part_pointers + 53 + 2 * member, 0);
    }
}

/*
 * @routine C1:34DB BattleGfxPartyReadyPose
 * WHAT IT DOES: Shows the party getting ready when a battle starts: everybody turns to the nearest
 * enemy and draws the weapon.
 * HOW: Turns the members, chooses the ready pose for all who take part, and plays it.
 * WAITS: for the frames the pose takes.
 * Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
 */
struct r_a16_c BattleGfxPartyReadyPose(u16 a)
{
    u16 high = BattleGfxPartyFaceEnemies(a);

    choose_poses(POSE_READY);
    wr8(script_part_pointers + 32, 1);
    wr8(script_part_pointers + 33, 0);
    return BattleGfxPlayPartyPose(high);
}

/*
 * @routine C1:350F BattleGfxPartyFaceEnemies
 * WHAT IT DOES: Turns each member of the party towards the enemy nearest to him.
 * HOW: Asks the display's own search for the nearest fighter of kind 2, works out the angle from the
 * member to it, and looks up which of the four ways that is. A's high byte goes into the counter's
 * upper half, as in the original; it is zero in the game.
 * WAITS: no.
 * Entry: A's high byte. Exit: A's high byte, zero after the angle.
 */
u16 BattleGfxPartyFaceEnemies(u16 a)
{
    u16 high = a;
    u16 member, enemy;
    u8 facing;

    wr8(search_kind, 2);
    wr16(gfx_work_9, W(HI(high), PARTY - 1));
    do {
        wr8(search_fighter, rd8(gfx_work_9));
        high = BattleGfxService(W(HI(high), SERVICE_NEAREST)).a;
        member = rd16(gfx_work_9);
        wr8(way_start_x, rd8(fighter_x + member));
        wr8(way_start_y, rd8(fighter_y + member));
        enemy = W(HI(high), rd8(found_fighter));
        wr8(way_end_x, rd8(fighter_x + enemy));
        wr8(way_end_y, rd8(fighter_y + enemy));
        high = BattleGfxAngleBetween();
        facing = rd8(facing_of_angle + high);
        wr8(fighter_facing + rd16(gfx_work_9), facing);
    } while (!(dec8(gfx_work_9) & 0x80));
    return high;
}

/*
 * @routine C1:354D BattleGfxPartyEscapePose
 * WHAT IT DOES: Shows the party's pose when a battle ends without the enemies being beaten.
 * HOW: Runs one frame's display work, stops the enemies' walking, gives all three members the pose,
 * and plays it, the fallen members' too.
 * WAITS: for the frames the pose takes.
 * Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
 */
struct r_a16_c BattleGfxPartyEscapePose(u16 a)
{
    u16 high = BattleGfxScreenWorkEntry(a, false).a;

    inc8(battle_over_mark);
    BattleGfxWaitFrame();
    wr16(script_part_pointers + 52, POSE_ESCAPE);
    wr16(script_part_pointers + 54, POSE_ESCAPE);
    wr16(script_part_pointers + 56, POSE_ESCAPE);
    wr8(script_part_pointers + 32, 0);
    wr8(script_part_pointers + 33, 1);
    return BattleGfxPlayPartyPose(high);
}

/*
 * @routine C1:356D BattleGfxPartyVictoryPose
 * WHAT IT DOES: Shows the party's pose after the last enemy has fallen.
 * HOW: Halts the enemies, takes away what shows the members' conditions, closes each member's
 * command menu, redraws the windows without one, and plays the pose. A battle whose settings have
 * bit 0 set ends without the pose.
 * WAITS: for the frames it takes.
 * Entry: A's high byte. Exit: A's high byte and the carry as the last call left them.
 */
struct r_a16_c BattleGfxPartyVictoryPose(u16 a)
{
    u16 high = BattleGfxScreenWorkEntry(a, false).a;
    struct r_a16_c done;

    inc8(battle_over_mark);
    for (int enemy = 7; enemy >= 0; enemy--) {
        wr8(enemy_walks + enemy, 0);
    }
    wr16(gfx_work_9, PARTY - 1);
    do {
        BattleGfxStateShowsNot(high);
    } while (!(dec8(gfx_work_9) & 0x80));
    wr8(menu_member_or_priority, 0);
    (void)BattleGfxRemoveMember();
    BattleGfxWaitFrame();
    inc8(menu_member_or_priority);
    (void)BattleGfxRemoveMember();
    BattleGfxWaitFrame();
    inc8(menu_member_or_priority);
    high = BattleGfxRemoveMember().a;
    BattleGfxWaitFrame();
    wr8(active_menu_member, 0xFF);
    done = BattleGfxDrawMenu(high);
    if (rd8(battle_setup_flags) & 0x01) {
        return done;
    }
    choose_poses(POSE_VICTORY);
    wr8(script_part_pointers + 32, 0);
    wr8(script_part_pointers + 33, 0);
    return BattleGfxPlayPartyPose(done.a);
}

/* Copies the eight times and the eight pictures of one member's pose. The times count halves of frames. */
static void copy_pose(u16 member)
{
    u16 list, at, to;

    wr16(gfx_work_3, (u16)(member << 3));
    at = rd16(script_part_pointers + 52 + (u16)(member << 1));
    list = (u16)(member * 3);
    wr16(fighter_time_lists, (u16)(at + rd16(battler_duration_pointers + list)));
    at = rd16(script_part_pointers + 52 + (u16)(member << 1));
    at = (u16)(at + rd16(battler_movement_pointers + list));
    wr16(fighter_picture_lists, (u16)(at + rd16(word_product)));

    to = rd16(gfx_work_3);
    at = rd16(fighter_time_lists);
    wr8(gfx_work_2, POSE_STEPS);
    do {
        wr8(number_sprites + to++, rd8(pose_data + at++) >> 1);
    } while (dec8(gfx_work_2) != 0);
    wr8(gfx_work_2, POSE_STEPS);
    at = rd16(fighter_picture_lists);
    to = rd16(gfx_work_3);
    do {
        wr8(pose_step_pictures + to++, rd8(pose_data + at++));
    } while (dec8(gfx_work_2) != 0);
}

/*
 * @routine C1:35DD BattleGfxPlayPartyPose
 * WHAT IT DOES: Plays the pose chosen for each member of the party, all three at once, for 64 frames.
 * HOW: A character's pictures lie in lists, eight steps to a pose: one list of times, and one of
 * pictures for each way he can face. Both are copied for each member on the field; then every frame
 * runs the display's work and one turn of the player below.
 * WAITS: 64 frames.
 * Entry: A's high byte. Exit: A's high byte and the carry as the player left them.
 */
struct r_a16_c BattleGfxPlayPartyPose(u16 a)
{
    struct r_a16_c state = { a, true };

    for (int i = 0x17; i >= 0; i--) {
        wr8(number_sprites + i, 0);
    }
    wr16(gfx_work_1, 0);
    do {
        u16 member = rd16(gfx_work_1);

        if (rd8(fighter_present + member) != 0) {
            wr8(product_factor_byte, rd8(fighter_facing + member));
            wr8(product_factor_word, rd8(pose_list_lengths + member));
            wr8(product_factor_word + 1, rd8(pose_list_lengths_high + member));
            (void)BattleGfxMultiplyWord();
            copy_pose(rd16(gfx_work_1));
            state.a = 0;
        }
        inc8(gfx_work_1);
    } while (rd8(gfx_work_1) != PARTY);

    wr8(script_part_pointers, 1);
    wr8(script_part_pointers + 1, 2);
    wr8(script_part_pointers + 2, 3);
    wr8(script_part_pointers + 4, 0xFF);
    wr8(script_part_pointers + 5, 0xFF);
    wr8(script_part_pointers + 6, 0xFF);
    wr8(figure_tiles_allowed, 0);
    wr8(figure_tile_turn, 0);
    wr8(script_part_pointers + 12, 0x40);
    do {
        BattleGfxWaitFrame();
        state = BattleGfxScreenWorkEntry(state.a, state.c);
        state = BattleGfxPartyPoseStep(state.a, state.c);
    } while (dec8(script_part_pointers + 12) != 0);
    wr8(figure_tiles_allowed, 0);
    wr8(figure_tile_turn, 0);
    return state;
}

/* One member's turn in the player. Hands back A's high byte. */
static u16 step_pose(u16 high)
{
    u16 member, at;
    u8 time;

    if (rd8(script_part_pointers + 33) == 0) {
        high = BattleGfxFindFighter(W(HI(high), rd8(script_part_pointers + 8))).a;
        if (rd8(fighter_down_state + rd16(battle_record_offset)) & 0x80) {
            return high;
        }
    }
    member = rd16(script_part_pointers + 8);
    if (rd8(fighter_present + member) == 0 || dec8(script_part_pointers + member) != 0) {
        return high;
    }
    inc8(script_part_pointers + 4 + member);
    if (rd8(script_part_pointers + 4 + member) == POSE_STEPS) {
        return high;
    }
    wr8(gfx_work_1, rd8(script_part_pointers + 4 + member));
    at = (u8)(rd8(script_part_pointers + 8) << 3);
    at = W(HI(high), at + rd8(gfx_work_1));
    time = rd8(number_sprites + at);
    wr8(script_part_pointers + member, time);
    if (time == 0) {
        (void)rd8(script_part_pointers + 32);
        return high;
    }
    wr8(picture_fighter, rd8(script_part_pointers + 8));
    wr8(picture_number, rd8(pose_step_pictures + at));
    return BattleGfxBuildPicture(high).a;
}

/*
 * @routine C1:369A BattleGfxPartyPoseStep
 * WHAT IT DOES: Moves the party's pose on: every second frame, whoever's picture has been shown long
 * enough gets the next one.
 * HOW: A switch lets only every other call through. A member who has fallen is passed over unless the
 * pose is one that all make. A step whose time is 0 changes no picture. One flag is read there whose
 * two outcomes are the same.
 * WAITS: no.
 * Entry: A's high byte and the carry. Exit: the same two; both come back unchanged from a call that
 * does nothing, else the carry is set.
 */
struct r_a16_c BattleGfxPartyPoseStep(u16 a, bool c)
{
    u16 high = 0;

    if (rd8(figure_tiles_allowed) == 0) {
        inc8(figure_tiles_allowed);
        return (struct r_a16_c){ a, c };
    }
    wr8(figure_tiles_allowed, 0);
    wr8(figure_tile_turn, 1);
    wr16(script_part_pointers + 8, 0);
    do {
        high = step_pose(high);
        inc8(script_part_pointers + 8);
    } while (rd8(script_part_pointers + 8) != PARTY);
    wr8(figure_tile_turn, 0);
    wr8(figure_tiles_allowed, 0);
    return (struct r_a16_c){ high, true };
}
