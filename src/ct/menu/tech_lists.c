/* Which techniques the party knows and can use: the lists behind the technique screen. */
#include "ct.h"

enum {
    CHARACTERS = 7,
    PARTY = 9,                  /* everybody in the marching order */
    NOBODY = 0x80,
    DOUBLES = 15,               /* pairs of characters with techniques together */
    TRIPLES = 15,
    SOME_TRIPLES = 5            /* the triples whose techniques are looked at one by one */
};

/* Takes the bits of all who are there out of a byte that has one for each character, bit 7 the first. */
static void clear_present(u32 absent)
{
    int place;

    wr8(absent, 0xFE);
    for (place = PARTY - 1; place >= 0; place--) {
        u8 character = rd8(party_members + (u32)place);

        if ((character & NOBODY) == 0) {
            clear8(absent, rd8(bit_masks_high_first + character));
        }
    }
}

/* Techniques the menu can use by themselves: the healing ones. */
static void mark_healing(void)
{
    enum { USABLE_IN_MENU = 0x80 };

    set8(item_or_tech_flags + 9, USABLE_IN_MENU);
    set8(item_or_tech_flags + 12, USABLE_IN_MENU);
    set8(item_or_tech_flags + 15, USABLE_IN_MENU);
    set8(item_or_tech_flags + 26, USABLE_IN_MENU);
    set8(item_or_tech_flags + 29, USABLE_IN_MENU);
    set8(item_or_tech_flags + 33, USABLE_IN_MENU);
    set8(item_or_tech_flags + 36, USABLE_IN_MENU);
    set8(item_or_tech_flags + 39, USABLE_IN_MENU);
    set8(item_or_tech_flags + 41, USABLE_IN_MENU);
}

/*
 * Shows each character's next technique beside those known, unless it is magic and nobody has taught him
 * any.
 */
static void show_next_ones(void)
{
    enum { ALL = 8, NEXT = 0x40, KIND_BITS = 0x1E };
    u8 character;

    wr8(menu_work + 2, rd8(story_progress + 480));
    for (character = 0; character < CHARACTERS; character++) {
        u8 known;
        u8 taught;
        u8 bit;
        u8 flags;

        /* The first technique is bit 7: the lowest bit set tells how many are known. */
        wr8(menu_work, ALL);
        known = rd8(techs_shown + character);
        do {
            if (known & 1) {
                break;
            }
            known >>= 1;
        } while (dec8(menu_work) != 0);

        taught = rd8(menu_work + 2);
        wr8(menu_work + 2, taught >> 1);
        if ((taught & 1) == 0) {
            u8 count = rd8(menu_work);

            if (count >= rd8(untaught_tech_limits + character)) {
                continue;
            }
        }
        bit = rd8(bit_masks_high_first + rd8(menu_work));
        if (bit == 0) {
            continue;
        }
        set8(techs_shown + character, bit);
        flags = (u8)(character * 8);
        flags = (u8)(flags + rd8(menu_work));
        wr8(item_or_tech_flags + 1 + flags, (rd8(item_or_tech_flags + 1 + flags) & KIND_BITS) | NEXT);
    }
}

/* Notes for both characters of each pair which of their techniques the pair's three need. */
static void list_doubles(void)
{
    enum { EACH = 3 };

    wr16(menu_work + 6, 0);
    wr16(menu_work_pointer, PTR(group_tech_needs));
    wr16(screen_steps_bank, BANK(group_tech_needs));
    do {
        u16 pair = rd16(menu_work + 6);
        u16 entry = (u16)(pair * 2);
        u16 needs;

        entry = (u16)(entry + rd16(menu_work + 6));
        wr16(menu_work + 8, (u16)(entry * 2));
        wr16(menu_work, (rd16(pair_members + entry) & 0xFF00) >> 2);
        wr16(menu_work + 2, (rd16(pair_members + 1 + entry) & 0xFF00) >> 2);
        needs = rd16(menu_work + 8);
        wr8(menu_work + 4, EACH);
        do {
            u16 character = rd16(menu_work);
            u8 tech = rd8(pair_tech_needs + needs);

            wr8(rd24(menu_work_pointer) + character, tech);
            needs++;
            character = rd16(menu_work + 2);
            tech = rd8(pair_tech_needs + needs);
            wr8(rd24(menu_work_pointer) + character, tech);
            inc8(menu_work_pointer);
            needs++;
        } while (dec8(menu_work + 4) != 0);
        inc8(menu_work + 6);
    } while (rd8(menu_work + 6) < DOUBLES);
}

/* The same for the three characters of each triple, behind the pairs. */
static void list_triples(void)
{
    wr8(menu_work + 4, 0);
    wr8(menu_work + 6, 0);
    do {
        wr8(menu_work, rd8(tech_group_members + 22 + rd16(menu_work + 6)));
        wr8(menu_work + 2, 0);
        wr8(menu_work + 3, 0);
        dec8(menu_work + 3);
        for (;;) {
            u8 members;

            inc8(menu_work + 3);
            members = rd8(menu_work);
            wr8(menu_work, (u8)(members << 1));
            if (members & 0x80) {
                u16 character = rd16(menu_work + 2) >> 2;
                u8 tech = rd8(triple_tech_needs + rd16(menu_work + 4));

                wr8(rd24(menu_work_pointer) + character, tech);
                inc8(menu_work + 4);
            } else if (rd8(menu_work) == 0) {
                break;
            }
        }
        inc8(menu_work + 6);
        inc8(menu_work_pointer);
    } while (rd8(menu_work + 6) < TRIPLES);
}

/*
 * @routine FF:F813 MenuTechListsMake
 * WHAT IT DOES: Makes the lists of the technique screen: what each character knows and will learn next, which
 * techniques of his a double or triple one needs, and which can be used from the menu.
 * HOW: The number of characters shown is one or the other of two counts, by how far the story has gone and a
 * bit of its flags. The bytes of known techniques are copied for the single characters and for those groups
 * who are all there. The next technique is marked; for a character whose magic nobody has woken a table gives
 * how many he can learn before. Then follow the needs of the pairs and triples, 64 bytes a character.
 * WAITS: no.
 * Entry: nothing. Exit: the lists are in work RAM.
 */
void MenuTechListsMake(void)
{
    enum { STORY_LATE = 0x49, ONE_IS_AWAY = 0x01 };
    u8 count = rd8(party_count);
    int group;

    if (rd8(story_progress) >= STORY_LATE && (rd8(story_marks) & ONE_IS_AWAY) == 0) {
        count = rd8(members_count);
    }
    wr8(members_shown_count, count);
    wr8(tech_member_shown, 0);
    mark_healing();
    MenuTriplesKnown();
    clear_present(menu_work);
    for (group = 0x24; group >= 0; group--) {
        u8 members = rd8(tech_group_members + (u32)group);

        if ((members & rd8(menu_work)) == 0) {
            wr8(techs_shown + (u32)group, rd8(techs_known + (u32)group));
        }
    }
    show_next_ones();
    list_doubles();
    list_triples();
}

/*
 * @routine FF:F958 MenuTriplesKnown
 * WHAT IT DOES: Finds out which of the last five triple techniques the party can use.
 * HOW: All three characters must be there and each must know the technique it needs from him. A table has
 * the three techniques' numbers; number less one over 8 is the character, the rest the technique's bit.
 * WAITS: no.
 * Entry: nothing. Exit: five bytes, 1 for each that can be used.
 */
void MenuTriplesKnown(void)
{
    enum { MEMBERS = 3 };

    clear_present(absent_members);
    wr8(triple_tested, 0);
    do {
        u8 triple = rd8(triple_tested);
        u8 members;

        wr8(DP(triples_usable, triple), 0);
        members = rd8(tech_group_members + 32 + triple);
        if ((members & rd8(absent_members)) == 0) {
            u8 entry = (u8)(rd8(triple_tested) * 2);
            bool all = true;

            entry = (u8)(entry + rd8(triple_tested));
            wr8(triple_members_left, MEMBERS);
            do {
                u8 tech = (u8)(rd8(triple_tech_needs + 30 + entry) - 1);
                u8 character = tech >> 3;
                u8 bit;

                wr8(triple_need, tech);
                bit = rd8(bit_masks_high_first + (rd8(triple_need) & 0x07));
                if ((bit & rd8(techs_known + character)) == 0) {
                    all = false;
                    break;
                }
                entry++;
            } while (dec8(triple_members_left) != 0);
            if (all) {
                inc8(DP(triples_usable, rd8(triple_tested)));
            }
        }
        inc8(triple_tested);
    } while (rd8(triple_tested) < SOME_TRIPLES);
}
