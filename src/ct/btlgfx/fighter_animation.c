/* The fighters' animation: which figures are looked at in a frame, how far each one's animation has
   run, and which picture it needs now. */
#include "ct.h"

enum { GROUP = 3, NOBODY = 0x80, WAITING = 3 };

/* The order the three figures of a group are looked at in. */
static void set_order(u8 first, u8 second, u8 third)
{
    wr8(group_order, first);
    wr8(group_order + 1, second);
    wr8(group_order + 2, third);
}

/* A figure of the group that had to wait last time goes first; true if this is the one. */
static bool waited(u32 figure)
{
    if (rd8(figure) == 0) {
        return false;
    }
    wr8(figure, 0);
    return true;
}

/* Where the frames and the times of the pose he shows lie. */
static void find_member_animation(u16 *a)
{
    u16 record, times_four;
    u8 three;

    three = (u8)(rd8(gfx_work_9) << 1);
    three = (u8)(three + rd8(gfx_work_9));
    record = W(HI(*a), three);
    wr8(fighter_picture_lists, rd8(battler_movement_pointers + record));
    wr8(fighter_picture_lists + 1, rd8(battler_movement_pointers + 1 + record));
    wr8(fighter_time_lists, rd8(battler_duration_pointers + record));
    wr8(fighter_time_lists + 1, rd8(battler_duration_pointers + 1 + record));
    times_four = (u16)(W(HI(*a), rd8(pose_found)) << 2);
    wr16(gfx_work_2, times_four);
    wr16(fighter_time_lists, (u16)(times_four + rd16(fighter_time_lists)));
    times_four = rd16(gfx_work_2);
    wr16(fighter_picture_lists, (u16)(times_four + rd16(fighter_picture_lists)));
    *a = 0;
}

/* One member of the party. */
static void animate_member(u16 *a)
{
    enum { PACE = 5, ESCAPE_POSE = 0x2B };
    u16 member = W(HI(*a), rd8(group_order + rd16(gfx_work_8)));
    u16 at;
    u8 time, pose;

    wr16(gfx_work_9, member);
    if (rd8(fighter_present + member) == 0) {
        return;
    }
    if (rd8(picture_made) == 1) {
        inc8(picture_put_off + member);            /* one picture a frame: this one goes first next time */
        return;
    }
    if (dec8(member_frame_waits + rd16(gfx_work_9)) != 0) {
        return;
    }
    *a = BattleGfxFindPose(*a);
    *a = BattleGfxFaceEnemy(*a);
    *a = BattleGfxShowState(*a);
    if (rd8(pose_found) == WAITING) {
        u8 held = rd8(escape_held_frames);             /* L and R are held */

        held |= rd8(escape_held_frames + 1);
        if (held != 0) {
            wr8(pose_found, ESCAPE_POSE);
            wr8(member_pose_steps + rd16(gfx_work_9), 0xFF);
        }
    }
    find_member_animation(a);

    member = rd16(gfx_work_9);
    wr8(product_factor_byte, rd8(fighter_facing + member));
    wr8(product_factor_word, rd8(pose_list_lengths + member));
    wr8(product_factor_word + 1, rd8(pose_list_lengths_high + member));
    *a = BattleGfxMultiplyWord().a;
    wr16(gfx_work_2, rd16(word_product));
    wr8(picture_fighter, rd8(gfx_work_9));

    /* the next frame; a time of 0 is the end, and the first one follows */
    member = rd16(gfx_work_9);
    at = W(HI(*a), rd8(member_pose_steps + member) + 1);
    for (;;) {
        wr8(member_pose_steps + member, LO(at));
        at = (u16)(at + rd16(fighter_time_lists));
        *a = 0;
        time = rd8(pose_data + at);
        if (time != 0) {
            break;
        }
        at = 0;
        member = rd16(gfx_work_9);
    }
    member = rd16(gfx_work_9);
    wr8(dividend, time);
    wr8(dividend + 1, 0);
    wr8(division_divisor, PACE);
    *a = BattleGfxDivide();
    time = rd8(division_quotient);
    if (time == 0) {
        time = 1;
    }
    wr8(member_frame_waits + member, time);

    at = W(HI(*a), rd8(member_pose_steps + rd16(gfx_work_9)));
    at = (u16)(at + rd16(gfx_work_2));
    at = (u16)(at + rd16(fighter_picture_lists));
    *a = 0;
    wr8(picture_number, rd8(pose_data + at));

    member = rd16(gfx_work_9);
    pose = rd8(pose_found);
    if (pose != rd8(member_poses_before + member)) {
        wr8(member_poses_before + member, pose);
    } else if (pose == WAITING && rd8(gfx_work_1) == 0) {
        u8 active = rd8(active_menu_member);

        if (active != rd8(gfx_work_9)) {
            return;                         /* he stands and waits: his picture stays */
        }
    }
    *a = BattleGfxBuildPicture(*a).a;
}

/*
 * @routine C1:2D9F BattleGfxAnimate
 * WHAT IT DOES: Moves the animation of one group of fighters on: the party, or one of the three
 * groups of other figures.
 * HOW: For the party each member's count is taken down; when it runs out his pose is found from his
 * state, he is turned towards an enemy, and the next frame of the pose's animation is looked up
 * for the way he looks. Only one picture is built in a round: who comes too late goes first the
 * next time. A member who waits takes the pose for escaping while L and R are held. One who only
 * stands and waits keeps his picture, unless he is the active one, has been turned, or his pose is
 * new. A frame lasts a fifth of the table's number.
 * WAITS: no.
 * Entry: the high byte of A; the group has a place of its own. Exit: nothing.
 */
void BattleGfxAnimate(u16 a)
{
    u8 group;

    wr8(picture_made, 0);
    group = rd8(figure_tile_turn);
    if (group != 0) {
        BattleGfxAnimateEnemies(W(HI(a), group));
        return;
    }
    wr8(gfx_work_3, 3);
    if (waited(picture_put_off)) {
        set_order(0, 1, 2);
    } else if (waited(picture_put_off + 1)) {
        set_order(1, 2, 0);
    } else if (waited(picture_put_off + 2)) {
        set_order(2, 0, 1);
    } else {
        set_order(0, 1, 2);
    }
    a = 0;
    wr16(gfx_work_8, 0);
    do {
        animate_member(&a);
        inc8(gfx_work_8);
    } while (rd8(gfx_work_8) != GROUP);
}

/*
 * @routine C1:2F1F BattleGfxAnimateNothing
 * WHAT IT DOES: Nothing. No code is known to come here.
 * HOW: Jumps to a return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimateNothing(void)
{
    BattleGfxAnimateDone();
}

/* The order for one of the three groups after the party. False if there is no such group. */
static bool order_group(u16 *a)
{
    u8 group = LO(*a);

    if (group == 0 || group > 3) {
        return false;
    }
    dec8(figure_tile_turn);
    if (group == 1) {
        *a = 0;
        if (waited(picture_put_off + 3)) {
            set_order(0, 1, 2);
        } else if (waited(picture_put_off + 4)) {
            set_order(1, 2, 0);
        } else if (waited(picture_put_off + 5)) {
            set_order(2, 0, 1);
        } else {
            set_order(0, 1, 2);
        }
    } else if (group == 2) {
        if (waited(picture_put_off + 6)) {
            set_order(3, 4, 5);
        } else if (waited(picture_put_off + 7)) {
            set_order(4, 5, 3);
        } else if (waited(picture_put_off + 8)) {
            set_order(5, 3, 4);
        } else {
            set_order(3, 4, 5);
        }
    } else {
        if (waited(picture_put_off + 9)) {
            set_order(6, 7, 0xFF);
        } else if (waited(picture_put_off + 10)) {
            set_order(7, 6, 0xFF);
        } else {
            set_order(6, 7, 0xFF);
        }
    }
    return true;
}

/* An enemy's pose or the way it looks has changed: takes up to eight frames and their times out of
   its tables. */
static void load_enemy_animation(u16 *a, u16 enemy)
{
    enum { FRAMES = 8 };
    u16 i, at, record;
    u8 kind, three;

    wr8(enemy_walk_kinds + enemy, rd8(enemy_wanted_moves + enemy));
    wr8(enemy_facing_before + enemy, rd8(fighter_facing + 3 + enemy));
    three = (u8)(LO(enemy) << 1);
    three = (u8)(three + rd8(wandering_enemy));
    record = W(HI(*a), three);
    for (i = 0; i != 3; i++) {
        wr8(enemy_times_pointer + i, rd8(battler_duration_pointers + 9 + record + i));
    }
    for (i = 0; i != 3; i++) {
        wr8(enemy_frames_pointer + i, rd8(battler_movement_pointers + 9 + record + i));
    }
    enemy = rd16(wandering_enemy);
    wr8(product_factor_byte, rd8(fighter_facing + 3 + enemy));
    wr8(product_factor_word, rd8(pose_list_lengths + 3 + enemy));
    wr8(product_factor_word + 1, rd8(pose_list_lengths_high + 3 + enemy));
    *a = BattleGfxMultiplyWord().a;

    /* where the frames for this kind of pose begin */
    kind = rd8(enemy_move_kinds + W(HI(*a), rd8(enemy_walk_kinds + rd16(wandering_enemy))));
    if (kind == 0) {
        kind = 0x0C;
    } else if (kind == 1) {
        wr8(enemy_stands_watching + rd16(wandering_enemy), 0);
        kind = 0x04;
    } else {
        kind = 0x18;
    }
    wr8(gfx_work_4, kind);
    at = W(HI(*a), kind);
    wr16(gfx_work_2, (u16)(at + rd16(word_product)));
    *a = 0;

    wr8(gfx_work_1, FRAMES);
    record = rd8(enemy_frame_places + rd16(wandering_enemy));
    i = record;
    at = rd16(gfx_work_2);
    do {
        wr8(enemy_frames + i, rd8(rd24(enemy_frames_pointer) + at));
        at++;
        i++;
    } while (dec8(gfx_work_1) != 0);
    wr8(gfx_work_1, FRAMES);
    wr16(gfx_work_3, record);
    at = rd8(gfx_work_4);
    do {
        u8 time = rd8(enemy_time_fifths + rd8(rd24(enemy_times_pointer) + at));

        wr8(enemy_frame_times + rd16(gfx_work_3), time);
        at++;
        inc8(gfx_work_3);
    } while (dec8(gfx_work_1) != 0);
}

/* Which of its eight frames an enemy is at: the place in the table of all enemies. */
static u16 enemy_frame(u16 a, u16 enemy)
{
    u8 first = BattleGfxTimes8(rd8(wandering_enemy));

    wr8(gfx_work_1, first);
    return W(HI(a), first + rd8(enemy_pose_steps + enemy));
}

/* One of the figures after the party. */
static void animate_enemy(u16 *a)
{
    enum { MOST_FRAMES = 4, TOO_LARGE = 3 };
    u8 who = rd8(group_order + W(HI(*a), rd8(figure_in_group)));
    u16 enemy, at, fighter;
    u8 number, built, time;
    bool can_build;

    if (who & NOBODY) {
        return;
    }
    enemy = W(HI(*a), who);
    wr16(wandering_enemy, enemy);
    if (rd8(enemies_present + enemy) == 0) {
        return;
    }
    number = rd8(enemy_walk_kinds + enemy);
    if (number != rd8(enemy_wanted_moves + enemy)) {
        load_enemy_animation(a, enemy);
    } else {
        number = rd8(fighter_facing + 3 + enemy);
        if (number != rd8(enemy_facing_before + enemy)) {
            load_enemy_animation(a, enemy);
        }
    }

    enemy = rd16(wandering_enemy);
    if (dec8(enemy_frame_waits + enemy) != 0) {
        return;
    }
    at = enemy_frame(*a, enemy);
    if (rd8(enemy_frame_times + at) == 0) {
        wr8(enemy_pose_steps + enemy, 0);
        at = W(HI(*a), rd8(gfx_work_1));
    }
    wr8(picture_number, rd8(enemy_frames + at));
    number = (u8)(rd8(wandering_enemy) + 3);
    wr8(picture_fighter, number);
    fighter = W(HI(*a), number);
    built = rd8(picture_made);
    can_build = built == 0;
    if (built == 1 && rd8(battler_sizes + fighter) == 0) {
        number = rd8(picture_fighter);
        can_build = number == 4 || number >= 6;
    }
    if (!can_build) {
        inc8(picture_put_off + fighter);
        inc8(enemy_frame_waits + rd16(wandering_enemy));
        return;
    }
    if (rd8(battler_sizes + fighter) < TOO_LARGE) {
        *a = BattleGfxBuildPicture(*a).a;
    }

    enemy = rd16(wandering_enemy);
    inc8(enemy_pose_steps + enemy);
    if (rd8(enemy_pose_steps + enemy) == MOST_FRAMES) {
        wr8(enemy_pose_steps + enemy, 0);
    }
    at = enemy_frame(*a, enemy);
    time = rd8(enemy_frame_times + at);
    if (time == 0) {
        wr8(enemy_pose_steps + enemy, 0);
        time = rd8(enemy_frame_times + W(HI(*a), rd8(gfx_work_1)));
    }
    wr8(enemy_frame_waits + enemy, time);
}

/*
 * @routine C1:3234 BattleGfxAnimateEnemies
 * WHAT IT DOES: Moves the animation of three of the eight figures after the party on.
 * HOW: The group's number says which three; who had to wait for his picture last time goes first.
 * When an enemy's pose or the way it looks has changed, its frames and times are taken out of its
 * tables; the times are made a fifth as long by a table. When its count runs out, the frame's
 * picture is built, if there is room for it in this round, and the count is set to the next
 * frame's time; a time of 0 is the end, and four frames are the most. The group's number is taken
 * down by one at the start and put right again at the end.
 * WAITS: no.
 * Entry: a, the group in the low byte. Exit: nothing.
 */
void BattleGfxAnimateEnemies(u16 a)
{
    u8 group;

    wr8(figure_in_group, 0);
    if (!order_group(&a)) {
        BattleGfxAnimateDone();
        return;
    }
    do {
        animate_enemy(&a);
        inc8(figure_in_group);
    } while (rd8(figure_in_group) != GROUP);
    group = rd8(figure_tile_turn);
    if (group != rd8(group_before) && group < 3) {
        inc8(figure_tile_turn);
    }
    BattleGfxAnimateDone();
}

/*
 * @routine C1:34A6 BattleGfxAnimateDone
 * WHAT IT DOES: Nothing: the return at the end of the animation.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxAnimateDone(void)
{
}
