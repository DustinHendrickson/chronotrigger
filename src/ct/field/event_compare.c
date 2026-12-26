/* The comparisons that the script's conditional jumps use: eight ways for bytes and eight for words. The
   first value is a variable or a flag byte, the second what it is compared with; both are in scratch
   memory. An answer of true means that the comparison does NOT hold, and the script jumps. */
#include "ct.h"

/*
 * @routine C0:6487 EventCompareByteEqual
 * WHAT IT DOES: Tells whether the two bytes are equal.
 * HOW: Way 0: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteEqual(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first == second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:648F EventCompareByteNotEqual
 * WHAT IT DOES: Tells whether the two bytes differ.
 * HOW: Way 1: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteNotEqual(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first != second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:6497 EventCompareByteGreater
 * WHAT IT DOES: Tells whether the first byte is greater than the second.
 * HOW: Way 2: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteGreater(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first > second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64A1 EventCompareByteLess
 * WHAT IT DOES: Tells whether the first byte is less than the second.
 * HOW: Way 3: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteLess(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first < second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64A9 EventCompareByteAtLeast
 * WHAT IT DOES: Tells whether the first byte is as great as the second or greater.
 * HOW: Way 4: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteAtLeast(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first >= second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64B3 EventCompareByteHolds
 * WHAT IT DOES: The answer that a comparison of bytes holds, so that the script goes on without a jump.
 * HOW: Shared end of the eight comparisons.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EventCompareByteHolds(void)
{
    return false;
}

/*
 * @routine C0:64B5 EventCompareByteAtMost
 * WHAT IT DOES: Tells whether the first byte is as great as the second or less.
 * HOW: Way 5: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteAtMost(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if (first <= second) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64BF EventCompareByteAnyBit
 * WHAT IT DOES: Tells whether the two bytes have a bit in common.
 * HOW: Way 6: the two are ANDed.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteAnyBit(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if ((first & second) != 0) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64C7 EventCompareByteEitherBit
 * WHAT IT DOES: Tells whether either byte has any bit set.
 * HOW: Way 7: the two are ORed.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareByteEitherBit(void)
{
    u8 first = rd8(field_scratch_word);
    u8 second = rd8(field_scratch_count);

    if ((first | second) != 0) {
        return EventCompareByteHolds();
    }
    return true;
}

/*
 * @routine C0:64CF EventCompareWordEqual
 * WHAT IT DOES: Tells whether the two words are equal.
 * HOW: Way 0: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordEqual(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first == second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:64DB EventCompareWordNotEqual
 * WHAT IT DOES: Tells whether the two words differ.
 * HOW: Way 1: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordNotEqual(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first != second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:64E7 EventCompareWordGreater
 * WHAT IT DOES: Tells whether the first word is greater than the second.
 * HOW: Way 2: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordGreater(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first > second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:64F5 EventCompareWordLess
 * WHAT IT DOES: Tells whether the first word is less than the second.
 * HOW: Way 3: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordLess(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first < second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:6503 EventCompareWordAtLeast
 * WHAT IT DOES: Tells whether the first word is as great as the second or greater.
 * HOW: Way 4: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordAtLeast(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first >= second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:6511 EventCompareWordAtMost
 * WHAT IT DOES: Tells whether the first word is as great as the second or less.
 * HOW: Way 5: one compare without signs.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordAtMost(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if (first <= second) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:651F EventCompareWordHolds
 * WHAT IT DOES: The answer that a comparison of words holds, so that the script goes on without a jump.
 * HOW: Shared end of the eight comparisons.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EventCompareWordHolds(void)
{
    return false;
}

/*
 * @routine C0:6523 EventCompareWordAnyBit
 * WHAT IT DOES: Tells whether the two words have a bit in common.
 * HOW: Way 6: the two are ANDed.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordAnyBit(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if ((first & second) != 0) {
        return EventCompareWordHolds();
    }
    return true;
}

/*
 * @routine C0:652F EventCompareWordEitherBit
 * WHAT IT DOES: Tells whether either word has any bit set.
 * HOW: Way 7: the two are ORed.
 * WAITS: no.
 * Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
 */
bool EventCompareWordEitherBit(void)
{
    u16 first = rd16(field_scratch_word);
    u16 second = rd16(field_scratch_count);

    if ((first | second) != 0) {
        return EventCompareWordHolds();
    }
    return true;
}
