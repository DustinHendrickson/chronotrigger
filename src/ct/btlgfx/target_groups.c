/* Finding whom an attack, a tech or an item can go to: one routine for each kind of target. They
   leave a list of up to eleven fighters, the place of the hand in it, and whom to point at. */
#include "ct.h"

enum {
    MEMBERS = 3, FIGHTERS = 11, NOBODY = 0x80, WHOLE_GROUP = 0x80,
    FORWARD = 0x09, BACK = 0x06,        /* right or up, left or down */
    FROG = 4, ROBOT = 3, AYLA = 5, MAGUS = 6
};

/*
 * @routine C1:1F79 BattleGfxFindTargets
 * WHAT IT DOES: Finds the targets that can be chosen for what was picked in the menu.
 * HOW: Both lists are emptied, then the routine for the kind of target fills them; kinds above 32
 * count as 32. For a kind with the top bit set the menu is put aside first: its level is kept and
 * the panel is shown. If nobody was found that is noted.
 * WAITS: as the kind's routine does.
 * Entry: the high byte of A; the kind has a place of its own. Exit: 0, and the carry: true if
 * nobody was found, else as the kind's routine or the last compare leaves it.
 */
struct r_a16_c BattleGfxFindTargets(u16 a)
{
    enum { LAST_KIND = 0x20 };
    struct r_a16_c now = { a, false };
    u8 kind, target;
    u16 i;

    wr16(targeting_member, W(HI(a), rd8(active_menu_member)));
    wr8(no_target_mark, 0);
    wr8(whole_group_mark, 0);
    wr8(one_target_only, 0);
    wr8(target_mark_cleared, 0);
    wr8(target_mark_cleared_too, 0);
    for (i = FIGHTERS; !(i & 0x8000); i--) {
        wr8(area_fighters_found + i, 0xFF);
        wr8(targets_shown + i, 0xFF);
    }
    if ((rd8(target_kind) & 0x80) && rd8(menu_to_return_to) == 0) {
        wr8(menu_to_return_to, (u8)(rd8(open_window_kind) + 1));
        wr8(open_window_kind, 0);
        wr8(drawn_window, 0xFE);
        inc8(panel_held);
        now = BattleGfxClearWindowLayer();
    }
    kind = rd8(target_kind) & 0x7F;
    if (kind > LAST_KIND) {
        kind = LAST_KIND;
    }
    i = W(HI(now.a), kind << 1);
    now.c = BattleGfxTargetKind(i, i, false);
    i = 0;
    do {
        target = rd8(targets_shown + i);
        if (!(target & NOBODY)) {
            return (struct r_a16_c){ 0, now.c };
        }
        i++;
        now.c = i == FIGHTERS;
    } while (i != FIGHTERS);
    wr8(no_target_mark, target);
    return (struct r_a16_c){ 0, true };
}

/*
 * @routine C1:1FDD BattleGfxFindGroup
 * WHAT IT DOES: Service 7: finds the targets of a shape on the field for the battle's logic: a
 * line, a circle, a triangle, a band.
 * HOW: Seven shapes; other numbers do nothing.
 * WAITS: no.
 * Entry: the high byte of A; the shape has a place of its own. Exit: the high byte of A, and the
 * carry.
 */
struct r_a16_c BattleGfxFindGroup(u16 a)
{
    u8 shape = rd8(search_area_shape);
    u16 index;

    if (shape >= 7) {
        return (struct r_a16_c){ a, true };
    }
    index = W(HI(a), shape << 1);
    return BattleGfxAreaShape(index, index);
}

/*
 * @routine C1:203A BattleGfxTargetOneMember
 * WHAT IT DOES: Kind: one member of the party.
 * HOW: Goes through the first three fighters.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the list's routine.
 */
bool BattleGfxTargetOneMember(void)
{
    wr16(gfx_work_1, MEMBERS);
    inc8(one_target_only);
    return BattleGfxListFighters(0).c;
}

/*
 * @routine C1:2045 BattleGfxListFighters
 * WHAT IT DOES: Lists the fighters that can be chosen, from a first one to a last one.
 * HOW: One counts if he is there, not hidden and not barred; one marked as out only for kind 4.
 * The active member goes to the front of the list, the others follow.
 * If he is not among them the list moves up by one. The one at the hand's place is pointed at,
 * or all of them if the kind takes the whole group.
 * WAITS: no.
 * Entry: x, the first fighter; the one after the last has a place of its own. Exit: the high byte
 * of A, and the carry.
 */
struct r_a16_c BattleGfxListFighters(u16 x)
{
    enum { EVEN_IF_OUT = 4 };
    struct r_a16_c now;
    u16 found = 0;
    u16 i;

    do {
        if (rd8(fighter_present + x) != 0 && !(rd8(fighter_hidden + x) & 0x80)
            && (rd8(fighter_is_out + x) == 0 || (rd8(target_kind) & 0x7F) == EVEN_IF_OUT)
            && rd8(fighter_sits_out + x) == 0) {
            if (x == rd16(targeting_member)) {
                wr8(area_fighters_found, rd8(targeting_member));
            } else {
                wr8(area_fighters_found + 1 + found, LO(x));
                found++;
            }
        }
        x++;
    } while (x != rd16(gfx_work_1));
    now = BattleGfxCloseListGap(0, true);
    wr8(targets_shown, rd8(area_fighters_found + W(HI(now.a), rd8(target_hand))));
    if (rd8(whole_group_mark) & WHOLE_GROUP) {
        for (i = FIGHTERS - 1; !(i & 0x8000); i--) {
            wr8(targets_shown + i, rd8(area_fighters_found + i));
        }
    }
    return now;
}

/*
 * @routine C1:209A BattleGfxTargetParty
 * WHAT IT DOES: Kind: the whole party.
 * HOW: Goes through the first three fighters and takes them all.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the list's routine.
 */
bool BattleGfxTargetParty(void)
{
    wr16(gfx_work_1, MEMBERS);
    wr8(whole_group_mark, WHOLE_GROUP);
    return BattleGfxListFighters(0).c;
}

/*
 * @routine C1:20A9 BattleGfxTargetOneEnemy
 * WHAT IT DOES: Kind: one enemy.
 * HOW: Goes through the eight fighters after the party.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A, and the carry of the list's routine.
 */
struct r_a16_c BattleGfxTargetOneEnemy(void)
{
    wr16(gfx_work_1, FIGHTERS);
    inc8(one_target_only);
    return BattleGfxListFighters(MEMBERS);
}

/*
 * @routine C1:20B6 BattleGfxTargetEnemies
 * WHAT IT DOES: Kind: all enemies.
 * HOW: Goes through the eight fighters after the party and takes them all.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the list's routine.
 */
bool BattleGfxTargetEnemies(void)
{
    wr16(gfx_work_1, FIGHTERS);
    wr8(whole_group_mark, WHOLE_GROUP);
    return BattleGfxListFighters(MEMBERS).c;
}

/*
 * @routine C1:20C6 BattleGfxTargetEveryone
 * WHAT IT DOES: Kind: everyone on the field.
 * HOW: Goes through all eleven fighters and takes them all.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the list's routine.
 */
bool BattleGfxTargetEveryone(void)
{
    wr16(gfx_work_1, FIGHTERS);
    wr8(whole_group_mark, WHOLE_GROUP);
    return BattleGfxListFighters(0).c;
}

/*
 * @routine C1:20D6 BattleGfxTargetSelf
 * WHAT IT DOES: Kind: the active member himself.
 * HOW: Puts him at the front of the list and points at him.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetSelf(void)
{
    u8 self = rd8(active_menu_member);

    wr8(area_fighters_found, self);
    wr8(targets_shown, self);
}

/*
 * @routine C1:20E0 BattleGfxTargetFallen
 * WHAT IT DOES: Kind: one member who has fallen.
 * HOW: Each of the three counts if he is there, not barred, and the top bit of his state is set.
 * With nobody found that is noted at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetFallen(void)
{
    u16 found = 0;
    u8 member;

    inc8(one_target_only);
    for (member = 0; member != MEMBERS; member++) {
        if (rd8(fighter_present + member) != 0 && rd8(fighter_sits_out + member) == 0
            && (rd8(fighter_down_state + member * 0x80) & 0x80)) {
            wr8(area_fighters_found + found, member);
            found++;
        }
    }
    if (rd8(area_fighters_found) & NOBODY) {
        wr8(no_target_mark, 0x80);
    }
    wr8(targets_shown, rd8(area_fighters_found + rd8(target_hand)));
}

/*
 * @routine C1:2136 BattleGfxTargetAyla
 * WHAT IT DOES: Kind: character 5 (Ayla), wherever she stands in the party.
 * HOW: Puts her number down and runs on into the search.
 * WAITS: no.
 * Entry: the carry. Exit: the carry, true if she was found.
 */
bool BattleGfxTargetAyla(bool c)
{
    wr8(gfx_work_1, AYLA);
    return BattleGfxTargetCharacter(c);
}

/*
 * @routine C1:213A BattleGfxTargetCharacter
 * WHAT IT DOES: Finds a certain character in the party and points at him.
 * HOW: Looks at the three members from the last to the first. If he is not there, or barred, it is
 * noted that nobody was found.
 * WAITS: no.
 * Entry: the carry; the character's number has a place of its own. Exit: the carry of the last
 * compare: true if he was found.
 */
bool BattleGfxTargetCharacter(bool c)
{
    u16 member;

    inc8(one_target_only);
    for (member = MEMBERS - 1; !(member & 0x8000); member--) {
        if (rd8(fighter_present + member) != 0 && rd8(fighter_sits_out + member) == 0) {
            u8 character = rd8(party_members + member);
            u8 wanted = rd8(gfx_work_1);

            c = character >= wanted;
            if (character == wanted) {
                wr8(area_fighters_found, LO(member));
                wr8(targets_shown, LO(member));
                return true;
            }
        }
    }
    wr8(no_target_mark, 0x80);
    return c;
}

/*
 * @routine C1:2163 BattleGfxTargetFrog
 * WHAT IT DOES: Kind: character 4 (Frog), wherever he stands in the party.
 * HOW: Puts his number down and goes to the search.
 * WAITS: no.
 * Entry: the carry. Exit: the carry, true if he was found.
 */
bool BattleGfxTargetFrog(bool c)
{
    wr8(gfx_work_1, FROG);
    return BattleGfxTargetCharacter(c);
}

/* Lists the enemies and moves the hand on in the list, for a line or a band. Every direction goes to
   the next one: the way back is never taken here. */
static u16 choose_far_enemy(void)
{
    u16 a = BattleGfxTargetOneEnemy().a;

    wr8(one_target_only, 0);
    wr8(whole_group_mark, WHOLE_GROUP);
    if (rd8(battle_presses + 1) & FORWARD) {
        BattleGfxHandSound();
        a = BattleGfxHandForward();
    } else if (rd8(battle_presses + 1) & BACK) {
        BattleGfxHandSound();
        a = BattleGfxHandForward();
    }
    return a;
}

/* Lists the enemies and moves the hand in the list as the buttons say. */
static u16 choose_enemy(void)
{
    u16 a = BattleGfxTargetOneEnemy().a;

    wr8(one_target_only, 0);
    if (rd8(battle_presses + 1) & FORWARD) {
        BattleGfxHandSound();
        a = BattleGfxHandForward();
    } else if (rd8(battle_presses + 1) & BACK) {
        BattleGfxHandSound();
        a = BattleGfxHandBack();
    }
    return a;
}

/* The enemy at the hand. */
static u8 chosen_enemy(u16 a)
{
    return rd8(area_fighters_found + W(HI(a), rd8(target_hand)));
}

/* A character's place in the party; 3 if he is not in it. */
static u16 find_character(u8 character)
{
    u16 member;

    for (member = 0; member != MEMBERS; member++) {
        if (rd8(party_members + member) == character) {
            break;
        }
    }
    return member;
}

/*
 * @routine C1:2169 BattleGfxTargetLine
 * WHAT IT DOES: Kind: a line from the active member through an enemy, and all who stand on it.
 * HOW: The buttons choose the enemy. The line begins at the member; the search takes everybody
 * between its two edges, 16 dots to either side.
 * WAITS: for the sound program, when the hand moves.
 * Entry: nothing. Exit: the carry of the search.
 */
bool BattleGfxTargetLine(void)
{
    u16 a = choose_far_enemy();
    bool c;

    wr8(search_area_figures, 0);
    wr8(search_area_figures + 1, rd8(targeting_member));
    wr8(search_area_figures + 2, chosen_enemy(a));
    wr8(search_area_figures + 3, 2);
    wr8(search_area_figures + 4, 0);
    c = BattleGfxFindInLine(a).c;
    BattleGfxTakeAllTargets();
    return c;
}

/*
 * @routine C1:21AF BattleGfxTargetLineFromRobo
 * WHAT IT DOES: Kind: a line from character 3 (Robo) through an enemy, whoever the active member
 * is.
 * HOW: As the line from the active member; nothing if he is not in the party.
 * WAITS: for the sound program, when the hand moves.
 * Entry: nothing. Exit: the carry of the search, or true.
 */
bool BattleGfxTargetLineFromRobo(void)
{
    u16 member;
    bool c;

    choose_far_enemy();
    member = find_character(ROBOT);
    if (member == MEMBERS) {
        return true;
    }
    wr8(search_area_figures + 1, LO(member));
    wr8(search_area_figures, 0);
    wr8(search_area_figures + 2, chosen_enemy(0));
    wr8(search_area_figures + 3, 2);
    wr8(search_area_figures + 4, 0);
    c = BattleGfxFindInLine(0).c;
    BattleGfxTakeAllTargets();
    return c;
}

/*
 * @routine C1:2203 BattleGfxTargetBand
 * WHAT IT DOES: Kind: the band between the active member and an enemy.
 * HOW: As the line, but the area ends at the enemy instead of going on behind him.
 * WAITS: for the sound program, when the hand moves.
 * Entry: nothing. Exit: the carry of the search.
 */
bool BattleGfxTargetBand(void)
{
    u16 a = choose_far_enemy();
    bool c;

    wr8(search_area_figures, 0);
    wr8(search_area_figures + 1, rd8(targeting_member));
    wr8(search_area_figures + 2, chosen_enemy(a));
    wr8(search_area_figures + 3, 2);
    wr8(search_area_figures + 4, 1);
    c = BattleGfxFindInLine(a).c;
    BattleGfxTakeAllTargets();
    return c;
}

/* The enemies within a circle around a fighter who has been put down as its middle. */
static bool take_circle(u16 a, u8 size)
{
    bool c;

    wr8(search_area_figures + 3, size);
    c = BattleGfxFindInCircle(a).c;
    BattleGfxTakeAllTargets();
    return c;
}

/*
 * @routine C1:224B BattleGfxTargetAroundSelf
 * WHAT IT DOES: Kind: the enemies near the active member.
 * HOW: A circle around him, of size 16.
 * WAITS: no.
 * Entry: the high byte of A. Exit: the carry of the search.
 */
bool BattleGfxTargetAroundSelf(u16 a)
{
    wr8(search_area_figures, 0);
    wr8(search_area_figures + 1, rd8(targeting_member));
    return take_circle(a, 0x10);
}

/*
 * @routine C1:225F BattleGfxTargetAroundEnemy
 * WHAT IT DOES: Kind: an enemy and those near it.
 * HOW: The buttons choose the enemy. The circle around it has size 9, or 25 for kind 26.
 * WAITS: for the sound program, when the hand moves.
 * Entry: nothing. Exit: the carry of the search.
 */
bool BattleGfxTargetAroundEnemy(void)
{
    enum { WIDE_KIND = 0x1A };
    u16 a = choose_enemy();

    wr8(search_area_figures, 0);
    wr8(search_area_figures + 1, chosen_enemy(a));
    return take_circle(a, (rd8(target_kind) & 0x7F) == WIDE_KIND ? 0x19 : 0x09);
}

/*
 * @routine C1:22A4 BattleGfxTargetAroundRobo
 * WHAT IT DOES: Kind: the enemies near character 3 (Robo), whoever the active member is.
 * HOW: A circle around him, of size 16, or 25 for kind 20. Nothing if he is not in the party.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the search, or true.
 */
bool BattleGfxTargetAroundRobo(void)
{
    enum { WIDE_KIND = 0x14 };
    u16 member;

    wr8(search_area_figures, 0);
    member = find_character(ROBOT);
    if (member == MEMBERS) {
        return true;
    }
    wr8(search_area_figures + 1, LO(member));
    return take_circle(0, (rd8(target_kind) & 0x7F) == WIDE_KIND ? 0x19 : 0x10);
}

/*
 * @routine C1:22D3 BattleGfxTargetAroundMagus
 * WHAT IT DOES: Kind: the enemies near character 6 (Magus), whoever the active member is.
 * HOW: A circle around him, of size 25. Nothing if he is not in the party.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the search, or true.
 */
bool BattleGfxTargetAroundMagus(void)
{
    u16 member;

    wr8(search_area_figures, 0);
    member = find_character(MAGUS);
    if (member == MEMBERS) {
        return true;
    }
    wr8(search_area_figures + 1, LO(member));
    return take_circle(0, 0x19);
}

/*
 * @routine C1:22F5 BattleGfxTargetRow
 * WHAT IT DOES: Kind: an enemy and all that stand at about its height.
 * HOW: The buttons choose the enemy, the search takes those up to 32 dots above or below it.
 * WAITS: for the sound program, when the hand moves.
 * Entry: nothing. Exit: the carry of the search.
 */
bool BattleGfxTargetRow(void)
{
    u16 a = choose_enemy();
    bool c;

    wr8(search_area_figures, 0);
    wr8(search_area_figures + 1, chosen_enemy(a));
    c = BattleGfxFindInRow(a).c;
    BattleGfxTakeAllTargets();
    return c;
}

/*
 * @routine C1:2328 BattleGfxTargetNothing
 * WHAT IT DOES: Nothing. No code is known to come here.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTargetNothing(void)
{
}

/*
 * @routine C1:2329 BattleGfxTargetTriangle
 * WHAT IT DOES: Kind: the enemies inside the triangle the three members stand in.
 * HOW: The search does it, and all it finds are taken.
 * WAITS: no.
 * Entry: nothing. Exit: the carry of the search.
 */
bool BattleGfxTargetTriangle(void)
{
    bool c;

    wr8(search_area_figures, 0);
    c = BattleGfxFindInTriangle().c;
    BattleGfxTakeAllTargets();
    return c;
}

/*
 * @routine C1:27AD BattleGfxPutMiddleFirst
 * WHAT IT DOES: Puts the fighter an area was measured from at the front of the list, if he is one
 * of those looked for.
 * HOW: When enemies are looked for he must be an enemy, when members are, a member. Runs on into
 * the routine that closes the gap if he is not.
 * WAITS: no.
 * Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A, and the
 * carry.
 */
struct r_a16_c BattleGfxPutMiddleFirst(u16 a)
{
    bool look_for_members = rd8(search_area_figures) != 0;
    u8 middle = rd8(gfx_work_8);
    bool is_enemy = middle >= MEMBERS;

    if (is_enemy != look_for_members) {
        wr8(area_fighters_found, rd8(gfx_work_8));
    }
    return BattleGfxCloseListGap(a, is_enemy);
}

/*
 * @routine C1:27C5 BattleGfxCloseListGap
 * WHAT IT DOES: If the first place in the list of targets is empty, moves the others up by one.
 * HOW: Eleven bytes, each from the place after it.
 * WAITS: no.
 * Entry: the high byte of A, and the carry. Exit: the same if nothing moved; else 0 and true.
 */
struct r_a16_c BattleGfxCloseListGap(u16 a, bool c)
{
    u16 i;

    if (!(rd8(area_fighters_found) & NOBODY)) {
        return (struct r_a16_c){ a, c };
    }
    for (i = 0; i != FIGHTERS; i++) {
        wr8(area_fighters_found + i, rd8(area_fighters_found + 1 + i));
    }
    return (struct r_a16_c){ 0, true };
}

/*
 * @routine C1:27D9 BattleGfxEmptyTargets
 * WHAT IT DOES: Empties both lists of targets: those that can be chosen and those pointed at.
 * HOW: Twelve bytes of $FF in each.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxEmptyTargets(void)
{
    u16 i;

    for (i = FIGHTERS; !(i & 0x8000); i--) {
        wr8(area_fighters_found + i, 0xFF);
        wr8(targets_shown + i, 0xFF);
    }
}

/*
 * @routine C1:27E8 BattleGfxTakeAllTargets
 * WHAT IT DOES: Points at all targets of the list, as a group.
 * HOW: Sets the flag for a group and copies the list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void BattleGfxTakeAllTargets(void)
{
    u16 i;

    wr8(whole_group_mark, WHOLE_GROUP);
    for (i = FIGHTERS - 1; !(i & 0x8000); i--) {
        wr8(targets_shown + i, rd8(area_fighters_found + i));
    }
}

/*
 * @routine C1:27FA BattleGfxHandForward
 * WHAT IT DOES: Moves the hand to the next target of the list.
 * HOW: Nothing with an empty list. Goes on past empty places, from the last to the first.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A.
 */
u16 BattleGfxHandForward(void)
{
    struct r_a16_z list = BattleGfxIsListEmpty();
    u16 a = list.a;
    u8 place;

    if (list.z) {
        return a;
    }
    do {
        inc8(target_hand);
        place = rd8(target_hand);
        if (place == FIGHTERS) {
            place = 0;
            a = 0;
            wr8(target_hand, place);
        }
    } while (rd8(area_fighters_found + W(HI(a), place)) & NOBODY);
    return a;
}

/*
 * @routine C1:2814 BattleGfxHandBack
 * WHAT IT DOES: Moves the hand to the target before this one in the list.
 * HOW: Nothing with an empty list. Goes back past empty places, from the first to the last.
 * WAITS: no.
 * Entry: nothing. Exit: the high byte of A.
 */
u16 BattleGfxHandBack(void)
{
    struct r_a16_z list = BattleGfxIsListEmpty();
    u8 place;

    if (list.z) {
        return list.a;
    }
    do {
        dec8(target_hand);
        place = rd8(target_hand);
        if (place & 0x80) {
            place = FIGHTERS - 1;
            wr8(target_hand, place);
        }
    } while (rd8(area_fighters_found + W(HI(list.a), place)) & NOBODY);
    return list.a;
}

/*
 * @routine C1:282D BattleGfxIsListEmpty
 * WHAT IT DOES: Tells whether the list of targets is empty.
 * HOW: Looks for a place that is not $FF.
 * WAITS: no.
 * Entry: nothing. Exit: 0, and true if the list is empty.
 */
struct r_a16_z BattleGfxIsListEmpty(void)
{
    u16 i;

    for (i = 0; i != FIGHTERS; i++) {
        if (rd8(area_fighters_found + i) != 0xFF) {
            return (struct r_a16_z){ 0, false };
        }
    }
    return (struct r_a16_z){ 0, true };
}
