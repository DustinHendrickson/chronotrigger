/* Healing in the menu: giving hit points and magic points back, and the numbers that jump up over
   the figures. */
#include "ct.h"

enum {
    /* $0DBD, what an item or a technique does */
    HEALS_HIT_POINTS = 0x80, HEALS_MAGIC_POINTS = 0x40, FOR_ALL = 0x08,
    /* the top bit but one of $0DC0, seen as the high byte of the word at $0DBF: fill completely */
    FILL_UP = 0x4000,
    MOST_POINTS = 999,
    NO_NUMBER = 0x8000,
    NUMBERS_TASK = 0x38
};

/*
 * @routine C2:8E2D MenuHeal
 * WHAT IT DOES: Gives hit points, magic points or both back to the chosen character or to the whole party.
 * HOW: The six amounts, three characters for each kind, are first made $FFFF, no number. How much each gets
 * is worked out, then the character at $0DBE is healed, or with bit 3 of $0DBD each one in turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuHeal(void)
{
    u16 a;

    wr16(shown_hit_points, 0xFFFF);
    move_up(shown_hit_points + 2, shown_hit_points, 10);
    a = MenuHealAmounts();
    wr8(member_row, rd8(target_row));
    wr8(menu_work, 1);
    if (rd8(effect_kind) & FOR_ALL) {
        wr8(menu_work, rd8(party_count));
        wr8(member_row, 0);
    }
    do {
        u16 row, record;

        a = MenuCopyChosenMember_x16(a);
        /* The high byte left over is 0 for everybody who is there. */
        row = W(HI(a), (u8)(rd8(member_row) << 1));
        record = rd16(member_record_place);
        if (rd8(effect_kind) & HEALS_HIT_POINTS) {
            a = MenuHealHitPoints(row, record);
        }
        if (rd8(effect_kind) & HEALS_MAGIC_POINTS) {
            a = MenuHealMagicPoints(row, record);
        }
        inc8(member_row);
    } while (dec8(menu_work) != 0);
}

/*
 * @routine C2:8E82 MenuHealHitPoints
 * WHAT IT DOES: Gives one character hit points back.
 * HOW: The amount worked out for his row, or his most if everything is to be filled, but not over 999; it is
 * kept for the number shown. He never gets above his most.
 * WAITS: no.
 * Entry: row, twice the character's row; his record. Exit: his hit points.
 */
u16 MenuHealHitPoints(u16 row, u16 record)
{
    u16 points = rd16(DP(menu_work_22, row));
    u16 most;

    if (rd16(effect_strength) & FILL_UP) {
        points = rd16(record_most_hit_points + record);
    }
    if (points >= MOST_POINTS) {
        points = MOST_POINTS;
    }
    wr16(shown_hit_points + row, points);
    points = (u16)(points + rd16(menu_work + 3 + record));
    most = rd16(record_most_hit_points + record);
    if (points >= most) {
        points = rd16(record_most_hit_points + record);
    }
    wr16(menu_work + 3 + record, points);
    return points;
}

/*
 * @routine C2:8EAB MenuHealMagicPoints
 * WHAT IT DOES: Gives one character magic points back.
 * HOW: Like the hit points, from the second three amounts. All is done with words: the bytes behind the two
 * numbers in the record go along in the sums.
 * WAITS: no.
 * Entry: row, twice the character's row; his record. Exit: his magic points and the byte behind.
 */
u16 MenuHealMagicPoints(u16 row, u16 record)
{
    u16 points = rd16(DP(menu_work_28, row));
    u16 most;

    if (rd16(effect_strength) & FILL_UP) {
        points = rd16(menu_work + 9 + record);
    }
    wr16(shown_magic_points + row, points);
    points = (u16)(points + rd16(menu_work + 7 + record));
    most = rd16(menu_work + 9 + record);
    if (points >= most) {
        points = rd16(menu_work + 9 + record);
    }
    wr16(menu_work + 7 + record, points);
    return points;
}

/*
 * @routine C2:8ECC MenuHealAmounts
 * WHAT IT DOES: Works out how much each of the three characters gets back, for both kinds.
 * HOW: The strength at $0DBF times the number at $0DC0. With bit 7 of the strength all six amounts are the
 * same. Without it each gets a little more by chance: a number from the table of random numbers, picked by
 * the frame count, times the strength and one, divided by 256. With bit 7 of $0DC0 the sum is made negative.
 * WAITS: no.
 * Entry: nothing. Exit: the last amount.
 */
u16 MenuHealAmounts(void)
{
    enum { AMOUNTS = 6, ALWAYS_THE_SAME = 0x80, NEGATIVE = 0x8000 };
    u8 strength = rd8(effect_strength);
    u16 amount;
    u8 i;

    if (strength & ALWAYS_THE_SAME) {
        wr8(WRMPYA, strength & 0x7F);
        wr8(WRMPYB, rd8(effect_amount) & 0x0F);
        amount = rd16(RDMPYL);
        for (i = AMOUNTS; i != 0; i--) {
            wr16(menu_work_22 + 2 * (i - 1), amount);
        }
        return amount;
    }

    wr8(WRMPYA, strength);
    wr8(WRMPYB, rd8(effect_amount) & 0x1F);
    i = rd8(menu_frame_count);
    wr16(menu_work + 2, rd16(random_numbers + i));
    wr16(menu_work + 4, rd16(random_numbers_next + 1 + i));
    wr16(menu_work + 6, rd16(random_numbers_next + 3 + i));
    wr16(menu_work + 8, rd16(RDMPYL));
    wr8(WRMPYA, (u8)(rd8(effect_strength) + 1));
    amount = 0;
    for (i = 0; i < AMOUNTS; i++) {
        wr8(WRMPYB, rd8(menu_work + 2 + (AMOUNTS - 1 - i)));
        amount = rd16(RDMPYH) & 0x00FF;
        amount = (u16)(amount + rd16(menu_work + 8));
        if (rd16(effect_strength) & NEGATIVE) {
            amount = (u16)-amount;
        }
        wr16(menu_work_22 + 2 * i, amount);
    }
    return amount;
}

/*
 * @routine C2:8F55 MenuHealAndShow
 * WHAT IT DOES: Heals and lets the numbers jump up over the figures.
 * HOW: The healing, the colours of the numbers, then the showing.
 * WAITS: until the numbers have gone.
 * Entry: nothing. Exit: 0.
 */
u16 MenuHealAndShow(void)
{
    MenuHeal();
    move_up(menu_colours + 264, number_colours, 8);
    return MenuShowNumbers();
}

/*
 * @routine C2:8F6C MenuShowNumbers
 * WHAT IT DOES: Lets the numbers jump up over the figures of those who got something.
 * HOW: The digits are sent to the video memory. For each of the party the two amounts are turned into digits;
 * whoever has one gets his figure's place on the screen noted at $0F57. $0F5D says which kinds there are. A
 * task of its own moves the numbers.
 * WAITS: until that task has ended.
 * Entry: nothing. Exit: 0.
 */
u16 MenuShowNumbers(void)
{
    enum { SEND_DIGITS = VER(0xFC5A, 0xFD39) };
    u16 left;

    MenuBarTiles();
    (void)MenuQueueTransfer(SEND_DIGITS);
    wr8(member_row, rd8(target_row));
    inc8(palettes_changed);
    wr16(numbers_shown_count, 0);
    wr16(number_kinds, 0);
    wr16(member_row, 0);
    wr16(menu_work, 0);
    do {
        u16 has_numbers;

        wr16(menu_work + 4, 0);
        MenuHitPointDigits();
        MenuMagicPointDigits();
        has_numbers = rd16(menu_work + 4);
        if (has_numbers != 0) {
            u16 figure, i;

            (void)MenuCopyChosenMember_a16x16(has_numbers);
            figure = MenuFigureSlot_a16(LO(rd16(member_copy)));
            i = rd16(menu_work);
            wr16(number_figure_line + i, rd16(figure_place + figure));
            inc16(numbers_shown_count);
            inc16(menu_work);
            inc16(menu_work);
        }
        inc16(member_row);
        left = rd16(member_row);
    } while (left < rd16(party_count));
    MenuTaskStart(at_MenuNumbersTask, NUMBERS_TASK);

    do {
        MenuTaskPause_a16x16();
        left = rd16(menu_tasks + 56);
    } while (left != 0);
    return left;
}

/*
 * @routine C2:8FCB MenuHitPointDigits
 * WHAT IT DOES: Turns the hit points a character got into digits.
 * HOW: The amount of the row at $71 is made a decimal number and put into the next place of the same list.
 * An amount with its top bit set is none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; $04 goes up if there is a number.
 */
void MenuHitPointDigits(void)
{
    u16 row = rd16(member_row);
    u16 at = (u16)(PTR(shown_hit_points) + (u16)(row << 1) + (row >> 15));

    if (rd16(menu_work + at) & NO_NUMBER) {
        return;
    }
    wr16(number_count, 2);
    MenuNumberToDecimal(at, 0x7E);
    at = rd16(menu_work);
    wr16(shown_hit_points + at, rd16(block_width));
    wr16(number_kinds, 1);
    inc16(menu_work + 4);
}

/*
 * @routine C2:8FEF MenuMagicPointDigits
 * WHAT IT DOES: Turns the magic points a character got into digits.
 * HOW: As for the hit points, but from one byte, and with the second list.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; $04 goes up if there is a number.
 */
void MenuMagicPointDigits(void)
{
    u16 row = rd16(member_row);
    u16 at = (u16)(PTR(shown_magic_points) + (u16)(row << 1) + (row >> 15));

    if (rd16(menu_work + at) & NO_NUMBER) {
        return;
    }
    wr16(number_count, 1);
    MenuNumberToDecimal(at, 0x7E);
    at = rd16(menu_work);
    wr16(shown_magic_points + at, rd16(block_width));
    set16(number_kinds, 2);
    inc16(menu_work + 4);
}

/*
 * @routine C2:9016 MenuNumbersTask
 * WHAT IT DOES: The task that lets the numbers jump up: first the hit points, then the magic points.
 * HOW: Each kind that is there is run through a list of heights. The hit points have up to four digits, the
 * magic points two, and each has its own sound.
 * WAITS: the parts it calls do, a frame at a time.
 * Entry: nothing. Exit: it ends itself.
 */
void MenuNumbersTask(void)
{
    u8 kinds = rd8(number_kinds);

    wr8(number_kinds, kinds >> 1);
    if (kinds & 1) {
        wr8(number_height_step, 0);
        wr8(number_last_digit, 3);
        wr8(menu_work_pointer, 0);
        MenuJumpNumbers(6);
    }
    kinds = rd8(number_kinds);
    wr8(number_kinds, kinds >> 1);
    if (kinds & 1) {
        wr8(number_height_step, 0x2A);
        wr8(number_last_digit, 1);
        wr8(menu_work_pointer, 6);
        MenuJumpNumbers(7);
    }
    MenuTaskEnd();
}

/*
 * @routine C2:9047 MenuJumpNumbers
 * WHAT IT DOES: Lets the numbers of one kind jump up and stand for a while.
 * HOW: A sound, then a frame for each height in the table until one with bit 7. In every frame the high bits
 * of the sprites are cleared and all numbers there are get drawn at that height above the figures' places.
 * WAITS: one frame for each height.
 * Entry: the sound's number; where in the heights at $0F60, the last digit's number at $0F61, where in the
 * amounts at $16. Exit: nothing.
 */
void MenuJumpNumbers(u8 sound)
{
    MenuSoundLowerVoices(sound);
    for (;;) {
        u8 at, height, i, sprite;

        wr8(sprite_high_table + 8, 0);
        wr8(sprite_high_table + 9, 0);
        wr8(sprite_high_table + 10, 0);
        at = rd8(number_height_step);
        inc8(number_height_step);
        height = rd8(number_heights + at);
        if (height & 0x80) {
            return;
        }
        wr8(menu_work + 4, height);
        wr8(menu_work + 5, 0);
        wr16(menu_work_22, rd16(numbers_shown_count));
        wr16(heal_figure_offset, 0);
        i = rd8(menu_work_pointer);
        sprite = rd8(menu_zero);
        do {
            u16 number = rd16(shown_hit_points + i);

            wr16(block_width, number);
            if (!(number & NO_NUMBER)) {
                wr16(menu_work, rd16(number_last_digit));
                sprite = MenuDrawNumber(sprite);
            }
            inc16(heal_figure_offset);
            inc16(heal_figure_offset);
            i += 2;
        } while (dec16(menu_work_22) != 0);
        (void)MenuTaskPause();
    }
}

/*
 * @routine C2:9093 MenuDrawNumber
 * WHAT IT DOES: Draws one number as sprites over a figure.
 * HOW: From the highest digit to the lowest, eight dots apart. Noughts at the front are passed over; the
 * first digit drawn sets how far to the left the number begins, so that it stands in the middle.
 * WAITS: no.
 * Entry: the next free sprite's offset; the digits at $8A, the first digit's number at $00. Exit: the offset
 * after the last sprite.
 */
u8 MenuDrawNumber(u8 sprite)
{
    enum { NOUGHT = 0x74, LOOK = 0x31 };
    u8 left;

    wr8(menu_work + 2, 0);
    do {
        u8 digit = rd8(menu_work);
        u8 value = rd8(block_width + (digit >> 1));

        value = digit & 1 ? value >> 4 : value & 0x0F;
        if (value != 0 || rd8(menu_work) == 0 || rd8(menu_work + 2) != 0) {
            u8 figure, place;

            if (rd8(menu_work + 2) == 0) {
                u8 first = rd8(menu_work);

                wr8(menu_work + 1, rd8(number_first_columns + first));
            }
            wr8(sprite_table + 130 + sprite, (u8)(NOUGHT + value));
            wr8(sprite_table + 131 + sprite, LOOK);
            figure = rd8(heal_figure_offset);
            place = rd8(number_figure_column + figure);
            place = (u8)(place + rd8(menu_work + 1));
            wr8(sprite_table + 128 + sprite, place);
            place = rd8(number_figure_line + figure);
            place = (u8)(place - rd8(menu_work + 4));
            wr8(sprite_table + 129 + sprite, place);
            inc8(menu_work + 2);
        }
        sprite += 4;
        left = rd8(menu_work + 1);
        wr8(menu_work + 1, (u8)(left + 8));
    } while (!(dec8(menu_work) & 0x80));
    return sprite;
}
