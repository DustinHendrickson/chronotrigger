/* The small jobs the field has done by the menu's program: who is in the party, healing, equipment,
   the bag. */
#include "ct.h"

enum {
    NOBODY = 0x80,              /* bit 7 in the marching order: nobody here, or not here now */
    PARTY = 3, ALL_MEMBERS = 9,
    MEMBER_BYTES = 0x50, MEMBERS_END = 0x2830,
    NOT_THERE = 0xFF,
    MOST_HIT_POINTS = 999
};

/*
 * @routine C2:8C36 MenuFieldJob
 * WHAT IT DOES: Does one of thirteen small jobs on the party and the bag for the field.
 * HOW: The job's number picks a routine from a table: 0 is he in the party, 1 put him into it, 2 take him out
 * of it, 3 is he with us at all, 4 let him join, 5 have him go away, 6 fill all hit points, 7 fill all magic
 * points, 8 set a mark in the cartridge RAM, 9 look for saved games, 10 put an item on him or take all off,
 * 11 nothing, 12 how many of an item we have. Jobs 6, 7 and 10 give back a word, the others a byte.
 * WAITS: no.
 * Entry: the job; the item; the character. Exit: the job's answer; x and y have no meaning.
 */
struct r_a16_x8_y8 MenuFieldJob(u16 job, u8 item, u8 member)
{
    enum { FILL_HIT_POINTS = 6, FILL_MAGIC_POINTS = 7, EQUIP = 10 };
    u8 index = (u8)(LO(job) << 1);
    u16 answer;

    wr8(job_member, member);
    wr8(item_chosen, item);
    answer = MenuFieldJobTable(index, W(HI(job), index));
    switch (index >> 1) {
    case FILL_HIT_POINTS:
    case FILL_MAGIC_POINTS:
    case EQUIP:
        return MenuFieldJobDone_a16x16(answer);
    default:
        return MenuFieldJobDone(answer);
    }
}

/*
 * @routine C2:8C4D MenuFieldJobDone
 * WHAT IT DOES: Ends a job for the field.
 * HOW: The answer is put by at $04C1 while the rest of the game's data about the party is brought up to date.
 * After a job that answers with a byte the high byte handed back is 0. Entered with wide registers it keeps
 * both bytes.
 * WAITS: no.
 * Entry: the answer. Exit: the answer, and x and y as the update left them.
 */
struct r_a16_x8_y8 MenuFieldJobDone(u16 answer)
{
    struct r_x16_y16 at;
    u8 kept;

    wr8(job_answer, LO(answer));
    at = MenuUpdateParty();
    kept = rd8(job_answer);
    MenuFieldJobNothing();
    return (struct r_a16_x8_y8){ kept, LO(at.x), LO(at.y) };
}

struct r_a16_x8_y8 MenuFieldJobDone_a16x16(u16 answer)
{
    struct r_x16_y16 at;
    u16 kept;

    wr16(job_answer, answer);
    at = MenuUpdateParty();
    kept = rd16(job_answer);
    MenuFieldJobNothing();
    return (struct r_a16_x8_y8){ kept, LO(at.x), LO(at.y) };
}

/*
 * @routine C2:8C5A MenuFieldJobNothing
 * WHAT IT DOES: Nothing: it is job 11, and the end of all of them.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFieldJobNothing(void)
{
}

/*
 * @routine C2:8C75 MenuIsInParty
 * WHAT IT DOES: Tells whether a character is in the active party.
 * HOW: Looks through the first three places.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: 0 if he is, with his place, else $FF.
 */
struct r_a8_y8_z MenuIsInParty(void)
{
    return MenuFindInOrder(PARTY);
}

/*
 * @routine C2:8C79 MenuPutInParty
 * WHAT IT DOES: Puts a character into the active party.
 * HOW: He is taken from where he stood. He gets the first free of the three places; if there is none he takes
 * the third, and who stood there goes to those who wait.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: the last number written or moved.
 */
u8 MenuPutInParty(void)
{
    u8 place, replaced;

    (void)MenuGoAway();
    for (place = 0; place < PARTY; place++) {
        if (rd8(party_members + place) & NOBODY) {
            return MenuTakePlace(place);
        }
    }
    replaced = rd8(party_members + 2);
    wr8(party_members + 2, rd8(job_member));
    return MenuPutWithWaiting(replaced);
}

/*
 * @routine C2:8C93 MenuTakePlace
 * WHAT IT DOES: Gives a character a place in the marching order.
 * HOW: He is also marked as one of those who have joined, at $29AF.
 * WAITS: no.
 * Entry: the place; the character at $04C0. Exit: the character.
 */
u8 MenuTakePlace(u8 place)
{
    u8 member = rd8(job_member);

    set8(members_joined, rd8(bit_masks_high_first + member));
    member = rd8(job_member);
    wr8(party_members + place, member);
    return member;
}

/*
 * @routine C2:8CA2 MenuTakeFromParty
 * WHAT IT DOES: Takes a character out of the active party, to those who wait.
 * HOW: Those behind him move up, the third place is marked as empty, and he goes to the first free place
 * further on.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: $FF if he was not in the party, else the last number moved.
 */
u8 MenuTakeFromParty(void)
{
    struct r_a8_y8_z found = MenuIsInParty();
    u8 place;

    if (!found.z) {
        MenuOrderDone();
        return found.a;
    }
    for (place = found.y; place != PARTY - 1; place++) {
        wr8(party_members + place, rd8(party_members + 1 + place));
    }
    wr8(party_members + place, rd8(party_members + place) | NOBODY);
    return MenuPutWithWaiting(rd8(job_member));
}

/*
 * @routine C2:8CBE MenuPutWithWaiting
 * WHAT IT DOES: Puts a character among those who wait.
 * HOW: He takes the fourth place, who stood there the fifth, and so on, until one takes an empty place.
 * WAITS: no.
 * Entry: the character. Exit: what stood in the last place filled.
 */
u8 MenuPutWithWaiting(u8 member)
{
    u8 place;

    for (place = PARTY; place < ALL_MEMBERS; place++) {
        u8 before = rd8(party_members + place);

        wr8(party_members + place, member);
        member = before;
        if (member & NOBODY) {
            break;
        }
    }
    MenuOrderDone();
    return member;
}

/*
 * @routine C2:8CCE MenuOrderDone
 * WHAT IT DOES: The common end of the routines above.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuOrderDone(void)
{
}

/*
 * @routine C2:8CCF MenuIsWithUs
 * WHAT IT DOES: Tells whether a character is with the party, active or waiting.
 * HOW: Looks through all nine places.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: 0 if he is, with his place, else $FF.
 */
struct r_a8_y8_z MenuIsWithUs(void)
{
    return MenuFindInOrder(ALL_MEMBERS);
}

/*
 * @routine C2:8CD1 MenuFindInOrder
 * WHAT IT DOES: Looks for a character in the first places of the marching order.
 * HOW: The number of places is kept at $04C2 and each is compared.
 * WAITS: no.
 * Entry: how many places; the character at $04C0. Exit: 0 and his place, or $FF and the number of places; z
 * is set for 0.
 */
struct r_a8_y8_z MenuFindInOrder(u8 places)
{
    u8 place = 0;

    wr8(order_places, places);
    do {
        u8 member = rd8(party_members + place);

        if (member == rd8(job_member)) {
            return (struct r_a8_y8_z){ 0, place, true };
        }
        place++;
    } while (place < rd8(order_places));
    return (struct r_a8_y8_z){ NOT_THERE, place, false };
}

/*
 * @routine C2:8CE5 MenuJoin
 * WHAT IT DOES: Lets a character join, among those who wait.
 * HOW: If he is not there already he gets the first free place from the fourth on. If there is none nothing
 * happens.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: 0 if he was there, else the last number looked at or written.
 */
u8 MenuJoin(void)
{
    struct r_a8_y8_z found = MenuIsWithUs();
    u8 place, answer = found.a;

    if (found.z) {
        return answer;
    }
    for (place = PARTY; place < ALL_MEMBERS; place++) {
        answer = rd8(party_members + place);
        if (answer & NOBODY) {
            return MenuTakePlace(place);
        }
    }
    return answer;
}

/*
 * @routine C2:8CF7 MenuGoAway
 * WHAT IT DOES: Has a character go away.
 * HOW: His place in the marching order is marked as empty.
 * WAITS: no.
 * Entry: the character at $04C0. Exit: his number with bit 7 set, or $FF if he was not there.
 */
u8 MenuGoAway(void)
{
    struct r_a8_y8_z found = MenuIsWithUs();

    if (found.z) {
        found.a = rd8(party_members + found.y) | NOBODY;
        wr8(party_members + found.y, found.a);
    }
    return found.a;
}

/*
 * @routine C2:8D05 MenuFillHitPoints
 * WHAT IT DOES: Fills everybody's hit points.
 * HOW: All seven records.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MenuFillHitPoints(void)
{
    u16 record;

    for (record = PTR(member_records); record < MEMBERS_END; record += MEMBER_BYTES) {
        (void)MenuFillHitPointsOne(record);
    }
    return 0;
}

/*
 * @routine C2:8D1C MenuFillHitPointsOne
 * WHAT IT DOES: Fills one character's hit points.
 * HOW: The most he can have is his own number, with a half more for accessory $A1 and a quarter more for $A0,
 * and never above 999.
 * WAITS: no.
 * Entry: the record. Exit: the hit points.
 */
u16 MenuFillHitPointsOne(u16 record)
{
    enum { QUARTER_MORE = 0xA0, HALF_MORE = 0xA1 };
    u16 accessory = rd16(record_accessory + record) & 0x00FF;
    u16 more = rd16(menu_work + 5 + record);
    u16 points;

    if (accessory == HALF_MORE) {
        more >>= 1;
    } else if (accessory == QUARTER_MORE) {
        more >>= 2;
    } else {
        more = 0;
    }
    points = (u16)(more + rd16(menu_work + 5 + record));
    if (points >= MOST_HIT_POINTS) {
        points = MOST_HIT_POINTS;
    }
    wr16(menu_work + 3 + record, points);
    return points;
}

/*
 * @routine C2:8D45 MenuFillMagicPoints
 * WHAT IT DOES: Fills everybody's magic points.
 * HOW: In all seven records the most he can have is copied over what he has.
 * WAITS: no.
 * Entry: nothing. Exit: 0.
 */
u16 MenuFillMagicPoints(void)
{
    u16 record;

    for (record = PTR(member_records); record < MEMBERS_END; record += MEMBER_BYTES) {
        wr8(menu_work + 7 + record, rd8(menu_work + 9 + record));
    }
    return 0;
}

/*
 * @routine C2:8D63 MenuSetSavedMark
 * WHAT IT DOES: Sets a mark that stays in the cartridge RAM.
 * HOW: $FF at $30:7FE2, beside the saved games. Beginning a new game without any clears it.
 * WAITS: no.
 * Entry: nothing. Exit: $FF.
 */
u8 MenuSetSavedMark(void)
{
    wr8(saved_new_game_plus, 0xFF);
    return 0xFF;
}

/*
 * @routine C2:8D6A MenuLookForSavedGames
 * WHAT IT DOES: Finds out at the start whether there is a saved game, and empties the game's memory.
 * HOW: The three saves are tested. With a good one only the event memory is emptied and $7F:0061 is 2, so
 * that the start screen comes up; with none everything is made as for a new game and it is 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0 or 2 in the low byte.
 */
u16 MenuLookForSavedGames(void)
{
    enum { SAVES = 3, PAGE = 0x0400 };
    u8 answer;
    u16 a;

    wr8(save_tested, 0);
    do {
        if (MenuSaveCheck(PAGE) == 0) {
            a = MenuClearEventMemory();
            answer = 2;
            wr8(game_in_memory, answer);
            return W(HI(a), answer);
        }
        inc8(save_tested);
    } while (rd8(save_tested) < SAVES);
    a = MenuNewGameMemory();
    answer = 0;
    wr8(game_in_memory, answer);
    return W(HI(a), answer);
}

/*
 * @routine C2:8D8F MenuEquipForField
 * WHAT IT DOES: Puts an item on a character, or takes everything off him.
 * HOW: With item 0 the four places get the numbers that stand for nothing worn; the sixth character, who
 * fights with bare hands, keeps what stands for a weapon. What was worn is lost. With a thing to wear, what
 * he wore in its place goes into the bag, the new thing goes on him and one of it is taken out of the bag.
 * Then his hit points are filled. Items of no class to wear are passed over.
 * WAITS: no.
 * Entry: the character at $04C0, the item at $04C9; of A the high byte goes on. Exit: the hit points, or for
 * an item nobody wears the class, 4.
 */
u16 MenuEquipForField(u16 a)
{
    enum { PLACES = 4, BARE_HANDED = 0x2790 };
    u16 record, class, place;
    u8 item;

    wr8(WRMPYA, rd8(job_member));
    wr8(WRMPYB, MEMBER_BYTES);
    wr8(pieces_chosen, 1);
    item = rd8(item_chosen);
    wr8(job_item, item);
    if (item == 0) {
        wr16(item_class, 0);
        record = (u16)(rd16(RDMPYL) + PTR(member_records));
        wr16(job_record, record);
        if (record == BARE_HANDED) {
            inc16(item_class);
        }
        do {
            class = rd16(item_class);
            place = rd16(class_record_places + class) & 0x00FF;
            place = (u16)(place + rd16(job_record));
            wr8(menu_work + place, rd8(nothing_worn_items + class));
            inc8(item_class);
        } while (rd8(item_class) < PLACES);
        return MenuFillHitPointsOne(rd16(job_record));
    }

    item = MenuItemClass(item);
    class = rd16(item_class);
    if (class >= PLACES) {
        return W(HI(a), item);
    }
    wr16(job_record, (u16)(rd16(RDMPYL) + PTR(member_records)));
    place = rd16(class_record_places + class) & 0x00FF;
    place = (u16)(place + rd16(job_record));
    wr8(item_chosen, rd8(menu_work + place));
    (void)MenuBagAdd();
    item = rd8(job_item);
    wr8(item_chosen, item);
    wr8(menu_work + place, item);
    MenuBagTake();
    return MenuFillHitPointsOne(rd16(job_record));
}

/*
 * @routine C2:8E1E MenuCountItem
 * WHAT IT DOES: Tells how many of an item are in the bag.
 * HOW: Looks for it and reads the count of its place.
 * WAITS: no.
 * Entry: the item at $04C9. Exit: how many, 0 for none.
 */
u8 MenuCountItem(void)
{
    if (MenuBagFind(rd8(item_chosen)).c) {
        return 0;
    }
    return rd8(bag_counts + rd8(bag_place_found));
}
