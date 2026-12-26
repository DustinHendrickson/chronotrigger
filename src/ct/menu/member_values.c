/* What a character is worth with what he wears: attack, defence, and the seven abilities; and the
   hidden bag. */
#include "ct.h"

enum {
    ABILITIES = 7,
    MOST_HIT_POINTS = 999,
    RECORD_VALUES = 0x36,       /* where the values worked out stand in a character's record */
    VALUE_BYTES = 11
};

/*
 * @routine C2:90FC MenuHideBag
 * WHAT IT DOES: Shows an empty bag for as long as the story keeps the party's things from them.
 * HOW: If $0D7E is set the 256 items and their counts are copied away to $9B96, and the items are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHideBag(void)
{
    if (rd16(bag_hidden) == 0) {
        return;
    }
    move_up(bag_put_by, bag_items, 0x0200);
    wr16(bag_items, 0);
    move_up(bag_items + 2, bag_items, 0x00FE);
}

/*
 * @routine C2:9121 MenuShowBagAgain
 * WHAT IT DOES: Puts the real bag back after an empty one was shown.
 * HOW: If $0D7E is set the items and counts are copied back.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuShowBagAgain(void)
{
    if (rd16(bag_hidden) == 0) {
        return;
    }
    move_up(bag_items, bag_put_by, 0x0200);
}

/*
 * @routine C2:9137 MenuUpdateMemberValues
 * WHAT IT DOES: Works a character's values out again and writes them into his record.
 * HOW: The working out is done on the copy; accessory $A8 doubles the sixth ability afterwards. The hit
 * points, which may have come down to a lower most, and the eleven bytes of values go into the record, the
 * values into the copy too.
 * WAITS: no.
 * Entry: his record copied, and its address at $6F. Exit: nothing.
 */
void MenuUpdateMemberValues(void)
{
    enum { DOUBLES_ONE = 0xA8 };
    u16 record;

    MenuWorkOutValues();
    if (rd8(member_copy + 42) == DOUBLES_ONE) {
        wr8(new_abilities + 5, (u8)(rd8(new_abilities + 5) << 1));
    }
    record = rd16(member_record_place);
    wr16(menu_work + 3 + record, rd16(member_copy + 3));
    move_up(AT(0x7E, record + RECORD_VALUES), new_abilities, VALUE_BYTES);
    move_up(member_copy + 54, new_abilities, VALUE_BYTES);
}

/*
 * @routine C2:916E MenuWorkOutValues
 * WHAT IT DOES: Works out what the character in the copy is worth with what he wears.
 * HOW: The four things worn are gone through, accessory first; they give the most hit points, the sum of
 * armour and helmet, the weapon's strength, and what is added to the abilities. Each ability gets its sum, up
 * to its own most. The attack is a sum of the character's own kind divided by 3 or 9, the defence his second
 * ability, stamina, and the armour; both stop at 255.
 * WAITS: no.
 * Entry: the record copied to $9A90. Exit: nothing; the values are at $9B1C.
 */
void MenuWorkOutValues(void)
{
    s8 i;
    u8 divisor, value, high;
    bool over = false;

    wr16(worn_abilities, 0);
    move_up(worn_abilities + 2, worn_abilities, 7);
    wr8(worn_place, 3);
    do {
        MenuAddWornThing();
    } while (!(dec8(worn_place) & 0x80));

    for (i = ABILITIES - 1; i >= 0; i--) {
        u8 ability = rd8(ability_numbers + (u8)i);

        value = rd8(member_copy + 11 + ability);
        value = (u8)(value + rd8(worn_abilities + ability));
        if (value >= rd8(number_limits + (u8)i)) {
            value = rd8(number_limits + (u8)i);
        }
        wr8(new_abilities + ability, value);
    }

    divisor = MenuAttackTable((u8)((rd8(member_copy) & 0x07) << 1));
    wr8(WRDIVB, divisor);
    value = rd8(new_abilities + 1);
    value = add8(value, rd8(worn_defence), &over);
    if (over) {
        value = 0xFF;
    }
    wr8(new_defence, value);
    value = rd8(RDDIVL);
    high = rd8(RDDIVH);
    if (high != 0) {
        value = 0xFF;
    }
    wr8(new_attack, value);
}

/*
 * @routine C2:91EB MenuAttackByPower
 * WHAT IT DOES: Works out the attack of those who strike with a weapon in the hand.
 * HOW: Five times the weapon and twelve times the first ability, power, to be divided by nine.
 * WAITS: no.
 * Entry: nothing. Exit: the divisor; the sum is in the divider.
 */
u8 MenuAttackByPower(void)
{
    u16 sum;

    wr8(WRMPYA, 5);
    wr8(WRMPYB, rd8(worn_attack));
    wr16(menu_work, rd16(RDMPYL));
    wr8(WRMPYA, 12);
    wr8(WRMPYB, rd8(new_abilities));
    sum = rd16(menu_work);
    sum = (u16)(sum + rd16(RDMPYL));
    wr16(WRDIVL, sum);
    return 9;
}

/*
 * @routine C2:9223 MenuAttackByAim
 * WHAT IT DOES: Works out the attack of the two who shoot.
 * HOW: Twice the weapon and the fifth ability, aim, to be divided by three.
 * WAITS: no.
 * Entry: nothing. Exit: the divisor; the sum is in the divider.
 */
u8 MenuAttackByAim(void)
{
    u16 sum;

    wr8(menu_work + 1, 0);
    wr8(menu_work, rd8(worn_attack));
    sum = rd8(new_abilities + 4);
    sum = (u16)(sum + rd16(menu_work));
    wr16(WRDIVL, (u16)(sum << 1));
    return 3;
}

/*
 * @routine C2:923C MenuAttackByLevel
 * WHAT IT DOES: Works out the attack of the one who fights with bare hands.
 * HOW: Sixteen times the first ability, power, and a number from a table by the level, to be divided by nine.
 * WAITS: no.
 * Entry: nothing. Exit: the divisor; the sum is in the divider.
 */
u8 MenuAttackByLevel(void)
{
    u16 sum;
    u8 level;

    wr8(WRMPYA, 16);
    wr8(WRMPYB, rd8(new_abilities));
    level = (u8)(rd8(member_copy + 18) << 1);
    sum = rd16(bare_hand_attack + level);
    sum = (u16)(sum + rd16(RDMPYL));
    wr16(WRDIVL, sum);
    return 9;
}

/*
 * @routine C2:9261 MenuAddWornThing
 * WHAT IT DOES: Counts in one of the four things worn.
 * HOW: The place at $0DAD, 0 weapon, 1 armour, 2 helmet, 3 accessory, picks the routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAddWornThing(void)
{
    MenuWornThingTable((u8)(rd8(worn_place) << 1));
}

/*
 * @routine C2:9276 MenuAddWeapon
 * WHAT IT DOES: Counts in the weapon.
 * HOW: Its strength is kept at $0DB5; then what it does for the abilities.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAddWeapon(void)
{
    u8 weapon = rd8(member_copy + 41);

    wr8(worn_attack, rd8(item_strengths + weapon));
    MenuAddToAbilities(weapon);
}

/*
 * @routine C2:9281 MenuAddArmour
 * WHAT IT DOES: Counts in the armour.
 * HOW: As something that protects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAddArmour(void)
{
    MenuAddProtection(rd8(member_copy + 40));
}

/*
 * @routine C2:9286 MenuAddHelmet
 * WHAT IT DOES: Counts in the helmet.
 * HOW: As something that protects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAddHelmet(void)
{
    MenuAddProtection(rd8(member_copy + 39));
}

/*
 * @routine C2:9289 MenuAddProtection
 * WHAT IT DOES: Counts in something that protects.
 * HOW: Its strength is added at $0DB6; then what it does for the abilities.
 * WAITS: no.
 * Entry: item. Exit: nothing.
 */
void MenuAddProtection(u8 item)
{
    u8 strength = rd8(item_strengths + item);

    wr8(worn_defence, (u8)(strength + rd8(worn_defence)));
    MenuAddToAbilities(item);
}

/*
 * @routine C2:9295 MenuAddAccessory
 * WHAT IT DOES: Counts in the accessory.
 * HOW: Works out the most hit points: a half more with $A1, a quarter more with $A0, at most 999. If the
 * character has more than that now he loses what is over. Then what it does for the abilities.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuAddAccessory(void)
{
    enum { QUARTER_MORE = 0xA0, HALF_MORE = 0xA1 };
    u8 accessory = rd8(member_copy + 42);
    u16 most = rd16(member_copy + 5);

    if (accessory == HALF_MORE) {
        most >>= 1;
    } else if (accessory == QUARTER_MORE) {
        most >>= 2;
    } else {
        most = 0;
    }
    most = (u16)(most + rd16(member_copy + 5));
    if (most >= MOST_HIT_POINTS) {
        most = MOST_HIT_POINTS;
    }
    wr16(new_most_hit_points, most);
    if (most < rd16(member_copy + 3)) {
        wr16(member_copy + 3, most);
    }
    MenuAddToAbilities(accessory);
}

/*
 * @routine C2:92C1 MenuAddToAbilities
 * WHAT IT DOES: Counts in what a thing worn adds to the abilities.
 * HOW: The item names one of a list of extras: a byte with a bit for each ability, and how much is added to
 * those.
 * WAITS: no.
 * Entry: item. Exit: nothing.
 */
void MenuAddToAbilities(u8 item)
{
    u16 extra = rd16(item_ability_extras + item) & 0x00FF;
    u8 i = 0;

    if (extra == 0) {
        return;
    }
    wr16(menu_work, rd16(ability_extras + LO(extra << 1)) & 0xFFFE);
    do {
        u8 bits = rd8(menu_work);

        wr8(menu_work, (u8)(bits << 1));
        if (bits & 0x80) {
            u8 ability = rd8(ability_numbers + i);
            u8 more = rd8(menu_work + 1);

            wr8(worn_abilities + ability, (u8)(more + rd8(worn_abilities + ability)));
        }
        i++;
    } while (rd8(menu_work) != 0);
}

/* Who may wear the item at $04C9: is the character in the copy one of them? */
static u8 may_wear(void)
{
    u8 item = rd8(item_chosen);
    u8 who = rd8(item_wearers + item);
    u8 member;

    wr8(item_users, who);
    member = rd8(member_copy);
    return who & rd8(bit_masks_high_first + member);
}

/*
 * @routine C2:93A8 MenuCanWear
 * WHAT IT DOES: Tells whether the character shown can wear an item.
 * HOW: The item has a bit for each character; the whole byte is kept at $0D71 for others to look at. It does
 * the same whichever width the index registers have.
 * WAITS: no.
 * Entry: the item at $04C9, the character's record at $9A90. Exit: his bit, or 0.
 */
u8 MenuCanWear(void)
{
    return may_wear();
}

u8 MenuCanWear_x16(void)
{
    return may_wear();
}
