/*
 * The areas on the ground that an action strikes: the figures handed to the display's search for each shape.
 */
#include "ct.h"

enum { NONE = 0xFF, FIRST_ENEMY = 3 };

/*
 * @routine C1:C731 BattleAreaNothing
 * WHAT IT DOES: Nothing. Nothing is known to reach it.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleAreaNothing(void)
{
}

/*
 * @routine C1:C732 BattleSetAreaFigures
 * WHAT IT DOES: Sets the five figures the display's search needs for an area.
 * HOW: A table of seven routines, one for each way to set them.
 * WAITS: no.
 * Entry: x twice the way's number. Exit: the figures.
 */
void BattleSetAreaFigures(u16 x)
{
    BattleAreaFigures(x);
}

/*
 * @routine C1:C736 BattleSearchByDistance
 * WHAT IT DOES: Lets the display look for a fighter by distance, in place of an area.
 * HOW: The display's service 5, with the shape's number as what to look for.
 * WAITS: no.
 * Entry: A's high byte goes on to the service. Exit: nothing.
 */
void BattleSearchByDistance(u16 a)
{
    wr8(distance_question, rd8(area_shape_or_attack));
    BattleGfxServiceEntry(W(HI(a), 5));
}

/*
 * @routine C1:C741 BattleSearchArea
 * WHAT IT DOES: Lets the display list the fighters who stand in an area.
 * HOW: The display's service 7, with the area's shape.
 * WAITS: no.
 * Entry: A's high byte goes on to the service. Exit: the carry as the service left it.
 */
bool BattleSearchArea(u16 a)
{
    wr8(search_area_shape, rd8(area_shape_or_attack));
    return BattleGfxServiceEntry(W(HI(a), 7)).c;
}

/* The fighter at a place of the party, 255 for no place. A's high byte goes into the index. */
static u8 fighter_at(u8 high, u8 place)
{
    if (place == NONE) {
        return NONE;
    }
    return rd8(member_place_of + W(high, place));
}

/*
 * @routine C1:C74C BattleNoteAreaFighters
 * WHAT IT DOES: Notes who acts, with whom, and at whom, for the areas to be set from.
 * HOW: The three who take part are looked up only for a member's tech; the two partners go into the order for
 * the display as well.
 * WAITS: no.
 * Entry: the actor, the action and the target; A's high byte goes on. Exit: the scratch places.
 */
void BattleNoteAreaFighters(u16 a)
{
    struct r_a16_c r;
    u8 who;

    if (rd8(turn_actor) < FIRST_ENEMY) {
        r = BattleTechCharacters(W(HI(a), rd8(turn_action)), false);
        who = rd8(tech_characters);
        wr8(battle_work_first, rd8(member_place_of + W(HI(r.a), who)));
        who = fighter_at(HI(r.a), rd8(tech_characters + 1));
        wr8(battle_work_fighter, who);
        wr8(action_partners, who);
        who = fighter_at(HI(r.a), rd8(tech_characters + 2));
        wr8(battle_work_record, who);
        wr8(action_partners + 1, who);
    }
    wr8(battle_work_item, rd8(chosen_target));
    wr8(battle_work_fourth, rd8(turn_actor));
}

/*
 * @routine C1:C78D BattleAreaActorToTarget
 * WHAT IT DOES: Area from the actor to the target, with the size and the extra mark.
 * HOW: Side, first of those who take part, target, size, mark.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaActorToTarget(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_first));
    wr8(search_area_figures + 2, rd8(battle_work_item));
    wr8(search_area_figures + 3, rd8(battle_work_second));
    wr8(search_area_figures + 4, rd8(battle_work_table));
}

/*
 * @routine C1:C7A7 BattleAreaAroundTarget
 * WHAT IT DOES: Area around the target.
 * HOW: Side, target, 0, size, 0.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaAroundTarget(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_item));
    wr8(search_area_figures + 2, 0);
    wr8(search_area_figures + 3, rd8(battle_work_second));
    wr8(search_area_figures + 4, 0);
}

/*
 * @routine C1:C7BD BattleAreaBySizeOnly
 * WHAT IT DOES: Area that belongs to no fighter.
 * HOW: Side, size, and 0 three times.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaBySizeOnly(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_second));
    wr8(search_area_figures + 2, 0);
    wr8(search_area_figures + 3, 0);
    wr8(search_area_figures + 4, 0);
}

/*
 * @routine C1:C7D1 BattleAreaBetweenPartners
 * WHAT IT DOES: Area spanned by the first who takes part, the target and the second who takes part.
 * HOW: The three fighters and 0 twice; the side is not given.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaBetweenPartners(void)
{
    wr8(search_area_figures, rd8(battle_work_first));
    wr8(search_area_figures + 1, rd8(battle_work_item));
    wr8(search_area_figures + 2, rd8(battle_work_fighter));
    wr8(search_area_figures + 3, 0);
    wr8(search_area_figures + 4, 0);
}

/*
 * @routine C1:C7E7 BattleAreaAroundPartner
 * WHAT IT DOES: Area around the second who takes part.
 * HOW: Side, that fighter, 0, size, 0.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaAroundPartner(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_fighter));
    wr8(search_area_figures + 2, 0);
    wr8(search_area_figures + 3, rd8(battle_work_second));
    wr8(search_area_figures + 4, 0);
}

/*
 * @routine C1:C7FD BattleAreaAroundActor
 * WHAT IT DOES: Area around the one who acts.
 * HOW: Side, the actor, 0, size, 0.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaAroundActor(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_fourth));
    wr8(search_area_figures + 2, 0);
    wr8(search_area_figures + 3, rd8(battle_work_second));
    wr8(search_area_figures + 4, 0);
}

/*
 * @routine C1:C813 BattleAreaActorNumberToTarget
 * WHAT IT DOES: Area from the one who acts to the target, with the size and the extra mark.
 * HOW: Side, the actor, target, size, mark.
 * WAITS: no.
 * Entry: the scratch places. Exit: the figures.
 */
void BattleAreaActorNumberToTarget(void)
{
    wr8(search_area_figures, rd8(battle_work_third));
    wr8(search_area_figures + 1, rd8(battle_work_fourth));
    wr8(search_area_figures + 2, rd8(battle_work_item));
    wr8(search_area_figures + 3, rd8(battle_work_second));
    wr8(search_area_figures + 4, rd8(battle_work_table));
}
