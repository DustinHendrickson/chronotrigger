/* The text codes that put something in the place of a letter: names, numbers and words of the dictionary. */
#include "ct.h"

/* Where the text reader takes its next letter from. */
enum {
    FROM_WORD = 1,              /* a name or a word of the dictionary, one glyph after the other */
    FROM_DIGITS = 2,            /* the values 0 to 9, one a byte */
    FROM_GLYPHS = 3             /* glyphs already made, for a number in base 16 */
};

enum {
    WORK_BANK = 0x7E,
    NAME_BANK = 0xCC,           /* the names of items, techniques and enemies */
    WORD_BANK = VER(0xDE, 0xF6),
    NUMBER_GLYPHS = 0x0240,     /* the digits, in work RAM */
    ITEM_NAMES = 0x0B5E,
    TECHNIQUE_NAMES = VER(0x15C4, 0x13E0),
    ENEMY_NAMES = VER(0x6500, 0x6700),
    FIRST_MEMBER_NAME = 0x2C23, /* the names the player gave, six bytes each */
    SECOND_MEMBER_NAME = 0x2C29,
    CRAFT_NAME = 0x2C4D
};

#if !JP
enum { NAME_LENGTH = 11, MARK_GLYPH = 0x2F, SHORT_NAME = 0x6146, SHORT_NAME_LENGTH = 5 };
#else
enum { NAME_LENGTH = 8 };
#endif

/* The next byte of the parameters that whoever started the text left for it. */
static u8 next_parameter(void)
{
    u8 v = rd8(rd24(text_inserts));

    inc16(text_inserts);
    return v;
}

/* The next byte of the text itself. */
static u8 next_code(void)
{
    u8 v = rd8(rd24(text_pointer));

    inc16(text_pointer);
    return v;
}

static void point_at(u16 place, u8 bank)
{
    wr16(text_word_pointer, place);
    wr8(text_word_bank, bank);
}

/* A name of up to five letters in work RAM, whose place has been noted, and its first letter. */
static void say_given_name(void)
{
    wr8(text_reads_from, FROM_WORD);
    wr8(text_word_left, WorldTextGivenNameLength());
    WorldTextWordLetter(0);
}

/* Where an entry of a table of fixed length names lies. */
static u16 name_place(u16 number, u16 table)
{
#if !JP
    wr8(WRMPYA, LO(number));
    wr8(WRMPYB, NAME_LENGTH);
    return (u16)(rd16(RDMPYL) + table);
#else
    /* Eight bytes a name. The last shift's carry goes into the sum: 0 while the high byte is small. */
    return (u16)(number * NAME_LENGTH + table + (number >> 13 & 1));
#endif
}

/*
 * @routine C2:5A11 WorldTextSayHexNumber
 * WHAT IT DOES: Starts writing a number in base 16, whose glyphs stand ready.
 * HOW: Points the reader at the glyphs at $0240 and goes on with the first of them.
 * WAITS: no.
 * Entry: A, how many digits. Exit: nothing.
 */
void WorldTextSayHexNumber(u8 digits)
{
    wr8(text_word_left, digits);
    point_at(NUMBER_GLYPHS, 0);
    wr8(text_reads_from, FROM_GLYPHS);
    WorldTextHexDigit(0);
}

/*
 * @routine C2:5A26 WorldTextSayNumberedMember
 * WHAT IT DOES: Text code 17: writes the name of the character whose number is the next parameter.
 * HOW: The names the player gave lie in work RAM; a table has the place of each.
 * WAITS: no.
 * Entry: the high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
 */
void WorldTextSayNumberedMember(u16 a)
{
    u16 member = W(HI(a), next_parameter());

    point_at(rd16(text_character_names + (u16)(member << 1)), WORK_BANK);
    say_given_name();
}

/*
 * @routine C2:5A4C WorldTextExtraCode
 * WHAT IT DOES: Text code 18: the byte after it is either another code, or a word of the
 * second part of the dictionary.
 * HOW: Bytes under 8 go through a table, which has only two entries: technique and enemy
 * names. From 8 on the byte less 8 counts on from word 31. A word begins with its length.
 * WAITS: no.
 * Entry: the high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
 */
void WorldTextExtraCode(u16 a)
{
    u8 code = next_code();
    u16 index;

    if (code >= 8) {
        wr8(text_word_code, code);
        index = (u16)((W(HI(a), code - 8) + 0x1F) << 1);
        point_at(rd16(text_common_words + index), WORD_BANK);
        wr8(text_word_left, rd8(rd24(text_word_pointer)));
        inc16(text_word_pointer);
        wr8(text_reads_from, FROM_WORD);
        WorldTextWordLetter(0);
        return;
    }
    index = W(HI(a), code << 1);
    WorldTextItemKind(index, index);
}

/*
 * @routine C2:5A8E WorldTextSayTechnique
 * WHAT IT DOES: Writes the name of the technique whose number is the next parameter.
 * HOW: The names have a fixed length, 11 letters in the US version and 8 in the Japanese one;
 * an end mark shortens it. In the US version a name may begin with a sign that is no letter;
 * it is left out and the rest counted again.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game; the Japanese version multiplies it along. Exit: nothing.
 */
void WorldTextSayTechnique(u16 a)
{
    u16 number = W(HI(a), next_parameter());

    point_at(name_place(number, TECHNIQUE_NAMES), NAME_BANK);
#if !JP
    wr8(text_word_left, WorldTextLongNameLength());
    if (rd8(rd24(text_word_pointer)) == MARK_GLYPH) {
        inc16(text_word_pointer);
        wr8(text_word_left, WorldTextNameLength());
    }
#else
    wr8(text_word_left, WorldTextNameLength());
#endif
    WorldTextSayWord();
}

/*
 * @routine C2:5AD0 WorldTextSayEnemy
 * WHAT IT DOES: Writes the name of the enemy whose number is the next parameter.
 * HOW: The full fixed length is written, blanks at its end too.
 * WAITS: no.
 * Entry: the high byte of A, 0 in the game; the Japanese version multiplies it along. Exit: nothing.
 */
void WorldTextSayEnemy(u16 a)
{
    u16 number = W(HI(a), next_parameter());

    point_at(name_place(number, ENEMY_NAMES), NAME_BANK);
    wr8(text_word_left, NAME_LENGTH);
    WorldTextSayWord();
}

/*
 * @routine C2:5AFC WorldTextSayWord
 * WHAT IT DOES: Goes on with the first letter of a name that has been looked up.
 * HOW: Sets the reader to names and words and calls it.
 * WAITS: no.
 * Entry: the name's place and length are noted. Exit: nothing.
 */
void WorldTextSayWord(void)
{
    wr8(text_reads_from, FROM_WORD);
    WorldTextWordLetter(0);
}

/*
 * @routine C2:5B06 WorldTextSayWideLetter
 * WHAT IT DOES: Text codes 1 and 2: a letter whose number does not fit in one byte.
 * HOW: The code is the high byte of the glyph's number, the byte after it the low one.
 * WAITS: no.
 * Entry: Y, the code. Exit: nothing.
 */
void WorldTextSayWideLetter(u8 code)
{
    TextDrawLetter(W(code, next_code()));
}

/*
 * @routine C2:5B14 WorldTextNothing
 * WHAT IT DOES: Text code 16: nothing. The step ends here without having written all its letters.
 * HOW: A plain return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextNothing(void)
{
}

/*
 * @routine C2:5B15 WorldTextSayCharacter
 * WHAT IT DOES: Text codes 19 to 25: writes the name of one of the seven characters.
 * HOW: The code less 19 is the character; a table has the place of the name the player gave.
 * WAITS: no.
 * Entry: Y, the code. The high byte of A takes part in the index; it is 0 in the game. Exit: nothing.
 */
void WorldTextSayCharacter(u16 a, u8 code)
{
    u16 index = W(HI(a), (code - 19) << 1);

    point_at(rd16(text_character_names + index), WORK_BANK);
    say_given_name();
}

/*
 * @routine C2:5B3B WorldTextSayFirstNickname
 * WHAT IT DOES: Text code 26: the first character's name, as a friend says it: the Japanese
 * version writes two letters of it at most, the US version all of it.
 * HOW: The name the player gave, with its length cut.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextSayFirstNickname(void)
{
    u8 length;

    point_at(FIRST_MEMBER_NAME, WORK_BANK);
    length = WorldTextGivenNameLength();
#if JP
    if (length >= 3) {
        length = 2;
    }
#endif
    wr8(text_word_left, length);
    wr8(text_reads_from, FROM_WORD);
    WorldTextWordLetter(0);
}

/*
 * @routine C2:5B56 WorldTextSaySecondNickname
 * WHAT IT DOES: Text code 30: the other name of the second character. The US version writes a
 * name of five letters that stands in the program, the Japanese one the first three letters of
 * the name the player gave.
 * HOW: Notes the place and the length and goes on with the first letter.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextSaySecondNickname(void)
{
    u8 length;

#if !JP
    point_at(SHORT_NAME, 0xC2);
    length = SHORT_NAME_LENGTH;
#else
    point_at(SECOND_MEMBER_NAME, WORK_BANK);
    length = WorldTextGivenNameLength();
    if (length >= 4) {
        length = 3;
    }
#endif
    wr8(text_word_left, length);
    wr8(text_reads_from, FROM_WORD);
    WorldTextWordLetter(0);
}

/*
 * @routine C2:5B70 WorldTextSayPartyMember
 * WHAT IT DOES: Text codes 27 to 29: writes the name of whoever stands first, second or third in the party.
 * HOW: The party's list gives the character, and a table the place of the name.
 * WAITS: no.
 * Entry: Y, the code. The high byte of A takes part in both indexes; it is 0 in the game. Exit: nothing.
 */
void WorldTextSayPartyMember(u16 a, u8 code)
{
    u8 member = rd8(party_members + W(HI(a), code - 27));

    point_at(rd16(text_character_names + W(HI(a), member << 1)), WORK_BANK);
    say_given_name();
}

/*
 * @routine C2:5B9B WorldTextSayItem
 * WHAT IT DOES: Text code 31: writes the name of the item an event has chosen.
 * HOW: The item's number is a byte of the events' memory. A name is 11 bytes in the US version
 * and 9 in the Japanese one; its first byte, the picture before it, is left out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextSayItem(void)
{
    u16 item = rd16(text_item) & 0xFF;
    u16 place;

#if !JP
    wr8(WRMPYA, (u8)item);
    wr8(WRMPYB, NAME_LENGTH);
    place = rd16(RDMPYL);
#else
    wr16(text_insert_value, item);
    place = (u16)(item << 3);
    place = (u16)(place + rd16(text_insert_value));
#endif
    point_at((u16)(place + ITEM_NAMES + 1), NAME_BANK);
    wr8(text_word_left, WorldTextNameLength());
    wr8(text_reads_from, FROM_WORD);
    WorldTextWordLetter(0);
}

/*
 * @routine C2:5BD6 WorldTextSayCraft
 * WHAT IT DOES: Text code 32: writes the name the player gave to the flying machine.
 * HOW: It stands behind the seven characters' names.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WorldTextSayCraft(void)
{
    point_at(CRAFT_NAME, WORK_BANK);
    say_given_name();
}
