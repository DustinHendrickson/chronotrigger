/*
 * The field's line tables. Eight registers or pairs of registers get new values while the picture is drawn:
 * the maps' addresses, the scroll positions of three backgrounds, the layers on the two screens, the first
 * window's edges, the colour mixing and one edge of the second window. Each has a table of entries of three
 * bytes: a number of lines and the address of the value. With bit 7 set the value is a new one for every
 * line. There are two sets of tables: one is shown while the other is written.
 *
 * The dialogue window opens from its middle line, at the top or at the bottom of the picture. On its lines
 * the tables point at other values, so that the window's frame, text and shaded ground stand over the map.
 */
#include "ct.h"

enum {
    ENTRY_SIZE = 3,
    EACH_LINE = 0x80,        /* a new value for every line */
    MOST_LINES = 100,
    HALF_WINDOW = 41,        /* half the window's lines when it is wide open, and the line in its middle */
    WAVE_LINES = 16,         /* the wave repeats after so many lines */
    WAVE_BYTES = 0x40,
    WAVE_RUNS = 13,          /* 13 times 16 lines */
    LAYER_EDGE_LINES = 10
};

/* One set: where its eight tables lie, and the values that it does not share with the other. */
struct line_set {
    u32 maps, bg1, bg2, bg3, layers, window, colour, edge;
    u32 bg1_scroll, bg2_scroll, bg3_scroll, colour_values, colour_in_window;
    u32 whole_line;          /* a first window that covers the line */
    u32 shades;              /* the window ground's colour, line by line */
    u32 wave;                /* the scroll position of 16 lines, twice */
    u32 window_edges;        /* the first window's two edges on each line */
};

static const struct line_set set_one = {
    line_maps_one, line_bg1_one, line_bg2_one, line_bg3_one, line_layers_one, line_window_one,
        line_colour_one, line_edge_one,
    lines_bg1_scroll_one, lines_bg2_scroll_one, lines_bg3_scroll_one, lines_colour_one, lines_no_colour_one,
    lines_whole_window_one, dialogue_shades_one, wave_lines_one, window_edges_one
};

static const struct line_set set_two = {
    line_maps_two, line_bg1_two, line_bg2_two, line_bg3_two, line_layers_two, line_window_two,
        line_colour_two, line_edge_two,
    lines_bg1_scroll_two, lines_bg2_scroll_two, lines_bg3_scroll_two, lines_colour_two, lines_no_colour_two,
    lines_whole_window_two, dialogue_shades_two, wave_lines_two, window_edges_two
};

/* Writes one entry; hands back where the next one goes. */
static u32 put_lines(u32 entry, u8 lines, u16 value_at)
{
    wr8(entry, lines);
    wr16(entry + 1, value_at);
    return entry + ENTRY_SIZE;
}

/* The same value on every line of the picture. */
static void put_one_value(u32 table, u16 value_at)
{
    table = put_lines(table, MOST_LINES, value_at);
    table = put_lines(table, 112, value_at);
    wr8(table, 0);
}

/* The 16 lines of the wave over and over, down the whole picture. */
static void put_wave(u32 table, u16 wave)
{
    u16 i;

    for (i = 0; i < WAVE_RUNS; i++) {
        wr8(table + ENTRY_SIZE * i, EACH_LINE | WAVE_LINES);
    }
    wr8(table + ENTRY_SIZE * WAVE_RUNS, 0);
    for (i = 0; i < WAVE_RUNS; i++) {
        wr16(table + ENTRY_SIZE * i + 1, wave);
    }
}

/* Half the window's lines are open: the lines from its middle to its edge. */
static u8 open_lines(void)
{
    return rd8(dialogue_window_open_lines);
}

/* The map lines between the window's edge and where the edge will be when it is wide open. */
static u8 lines_before(void)
{
    return (u8)(HALF_WINDOW - open_lines());
}

static u8 window_lines(void)
{
    return (u8)(open_lines() << 1);
}

/* Moves a pointer over so many two-byte values. */
static void pass_values(u8 lines)
{
    u16 bytes = (u16)(lines << 1);

    wr16(field_scratch_word, (u16)(bytes + rd16(field_scratch_word)));
}

/* The window's lines in the table of layers: its first and last ones show the frame alone. */
static u32 put_window_layers(u32 entry)
{
    u8 lines, open;

    lines = open_lines() > LAYER_EDGE_LINES ? LAYER_EDGE_LINES : (u8)(open_lines() - 1);
    entry = put_lines(entry, lines, PTR(lines_dialogue_edge_layers));
    open = open_lines();
    lines = open > LAYER_EDGE_LINES ? (u8)((open << 1) - 2 * LAYER_EDGE_LINES) : 2;
    entry = put_lines(entry, lines, PTR(lines_dialogue_layers));
    lines = open_lines() > LAYER_EDGE_LINES ? LAYER_EDGE_LINES : (u8)(open_lines() - 1);
    return put_lines(entry, lines, PTR(lines_dialogue_edge_layers));
}

/* The window's lines in the table of colours: the shades around the middle line, then a line without
   colour. */
static u32 put_window_colour(u32 entry, const struct line_set *set)
{
    u16 first;

    wr8(entry, (u8)(window_lines() - 1) | EACH_LINE);
    first = (u8)(HALF_WINDOW - 1 - open_lines()) & 0x3F;
    wr16(entry + 1, (u16)((first << 1) + PTR(set->shades)));
    return put_lines(entry + ENTRY_SIZE, 1, PTR(set->colour_in_window));
}

/*
 * @routine FD:C2C1 FieldBuildLineTables
 * WHAT IT DOES: Writes the set of line tables that is not shown, for the dialogue window as it is now, and
 * makes it the one to be shown next.
 * HOW: The lowest bit of the picture state says which set is next and is turned over. The window's place
 * (none, top, bottom) picks the routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldBuildLineTables(void)
{
    enum { SECOND_SET = 0x01 };

    if (!(rd8(line_table_state) & SECOND_SET)) {
        FieldLineTablesTwo((u8)(rd8(dialogue_window_place) << 1));
        set8(line_table_state, SECOND_SET);
    } else {
        FieldLineTablesOne((u8)(rd8(dialogue_window_place) << 1));
        clear8(line_table_state, SECOND_SET);
    }
}

/* Without a dialogue window: the tables before the one for background 2. */
static void put_plain_maps(const struct line_set *set)
{
    put_one_value(set->maps, PTR(lines_map_addresses));
    put_one_value(set->bg1, PTR(set->bg1_scroll));
}

/* Without a dialogue window: background 3 and all after it but the last. */
static void put_plain_rest(const struct line_set *set)
{
    u32 entry;

    if (rd8(bg3_waves) == 0) {
        put_one_value(set->bg3, PTR(set->bg3_scroll));
    } else {
        put_wave(set->bg3, PTR(set->wave));
    }
    put_one_value(set->layers, PTR(lines_map_layers));
    entry = put_lines(set->window, EACH_LINE | MOST_LINES, PTR(set->window_edges));
    entry = put_lines(entry, EACH_LINE | 112, PTR(set->window_edges + 2 * MOST_LINES));
    wr8(entry, 0);
    put_one_value(set->colour, PTR(set->colour_values));
}

/* The scroll positions the battle keeps, in place of the map's. */
static void take_battle_values(const struct line_set *set)
{
    u8 mixing;

    wr16(set->bg1_scroll, rd16(battle_bg1_across));
    wr16(set->bg1_scroll + 2, rd16(battle_bg1_down));
    wr16(set->bg2_scroll, rd16(battle_bg2_across));
    wr16(set->bg2_scroll + 2, rd16(battle_bg2_down));
    wr16(set->bg3_scroll, rd16(battle_bg3_across));
    wr16(set->bg3_scroll + 2, rd16(battle_bg3_down));
    wr8(set->colour_values + 1, rd8(field_fixed_colour));
    mixing = rd8(battle_colour_mixing);
    wr8(set->colour_values, mixing);
    wr8(set->colour_in_window, mixing);
}

/*
 * @routine FD:C2EB FieldPlainLinesOne
 * WHAT IT DOES: Writes the first set of line tables for a picture without a dialogue window.
 * HOW: Every table gives one value for all lines, but the two windows' edges, which change on every line,
 * and background 3 when it waves. While the picture goes from the map to a battle (bit 7 of the picture
 * state) the scroll positions are the battle's.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldPlainLinesOne(void)
{
    bool c;

    put_plain_maps(&set_one);
    FieldBackground2LinesOne();
    put_plain_rest(&set_one);
    c = FieldWindowEdgeOne();
    if (rd8(line_table_state) & 0x80) {
        take_battle_values(&set_one);
        return;
    }
    FieldLineScrollOne(c);
}

/* One edge of the second window for every line. The edges lie in two lists of 224 bytes; each frame
   shows one of them. */
static void put_second_window(u32 table, bool second_list)
{
    u32 edges = second_list ? window_edges_one_rest : window_edges_one;

    table = put_lines(table, EACH_LINE | MOST_LINES, PTR(edges));
    table = put_lines(table, EACH_LINE | 112, PTR(edges + MOST_LINES));
    wr8(table, 0);
}

/*
 * @routine FD:C439 FieldWindowEdgeOne
 * WHAT IT DOES: Writes the first set's table for one edge of the second window.
 * HOW: The lowest bit of a byte in the second bank of work RAM chooses one of two lists of 224 bytes. When
 * it is clear the second list is taken; the routine for the other set does it the other way round.
 * WAITS: no.
 * Entry: nothing. Exit: the bit, as the carry that the next sums take along.
 */
bool FieldWindowEdgeOne(void)
{
    bool bit = rd8(window_edge_choice) & 0x01;

    put_second_window(set_one.edge, !bit);
    return bit;
}

/*
 * @routine FD:C477 FieldWindowEdgeTwo
 * WHAT IT DOES: Writes the second set's table for one edge of the second window.
 * HOW: As for the first set, but the second list is taken when the bit is set.
 * WAITS: no.
 * Entry: nothing. Exit: the bit, as the carry that the next sums take along.
 */
bool FieldWindowEdgeTwo(void)
{
    bool bit = rd8(window_edge_choice) & 0x01;

    put_second_window(set_two.edge, bit);
    return bit;
}

static void put_background_2(const struct line_set *set)
{
    if (rd8(bg2_waves) == 0) {
        put_one_value(set->bg2, PTR(set->bg2_scroll));
    } else {
        put_wave(set->bg2, PTR(set->wave));
    }
}

/*
 * @routine FD:C4B5 FieldBackground2LinesOne
 * WHAT IT DOES: Writes the first set's table for background 2's scroll position: one for the whole picture,
 * or a wave.
 * HOW: The wave is 16 lines long and given 13 times.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldBackground2LinesOne(void)
{
    put_background_2(&set_one);
}

/*
 * @routine FD:C52E FieldBackground2LinesTwo
 * WHAT IT DOES: Writes the second set's table for background 2's scroll position: one for the whole
 * picture, or a wave.
 * HOW: As for the first set, with the second set's values.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldBackground2LinesTwo(void)
{
    put_background_2(&set_two);
}

/* The scroll positions and the colour mixing that one set's tables point at. */
static void take_map_values(const struct line_set *set, bool c)
{
    u8 mixing;

    wr16(set->bg1_scroll, rd16(bg1_scroll_across));
    wr16(set->bg1_scroll + 2, rd16(bg1_scroll_down));
    wr16(set->bg2_scroll, rd16(bg2_scroll_across));
    wr16(set->bg2_scroll + 2, rd16(bg2_scroll_down));
    if (rd16(bg3_waves) == 0 && rd16(bg2_waves) == 0) {
        wr16(set->bg3_scroll, rd16(bg3_scroll_across));
        wr16(set->bg3_scroll + 2, rd16(bg3_scroll_down));
    } else {
        u16 start = inc8(layer3_wave_line) & 0x3E;
        u16 down, i;

        for (i = 0; i < WAVE_BYTES; i += 4) {
            u16 across = rd16(small_wave_offsets + start + i);

            across = add16(across, rd16(bg3_scroll_across), &c);
            wr16(set->wave + i, across);
        }
        down = rd16(bg3_scroll_down);
        for (i = 0; i < WAVE_BYTES; i += 4) {
            wr16(set->wave + 2 + i, down);
        }
        move_up(set->wave + WAVE_BYTES, set->wave, WAVE_BYTES);
    }
    wr8(set->colour_values + 1, rd8(field_fixed_colour));
    mixing = rd8(field_colour_mixing);
    wr8(set->colour_values, mixing);
    wr8(set->colour_in_window, mixing);
}

/*
 * @routine FD:C5A7 FieldLineScrollOne
 * WHAT IT DOES: Gives the first set of line tables the map's scroll positions and colour mixing.
 * HOW: When background 2 or 3 waves, the wave moves on by one and the positions of 16 lines are worked out
 * from background 3's position and a table of a sine, then copied once more behind themselves, so that a
 * run may begin at any line. The carry is never cleared between the sums: it comes in from the caller, and
 * a negative offset mostly makes the next line's position one greater.
 * WAITS: no.
 * Entry: the carry of the routine before. Exit: nothing.
 */
void FieldLineScrollOne(bool c)
{
    take_map_values(&set_one, c);
}

/*
 * @routine FD:C6F7 FieldLineScrollTwo
 * WHAT IT DOES: Gives the second set of line tables the map's scroll positions and colour mixing.
 * HOW: As for the first set, with the second set's places.
 * WAITS: no.
 * Entry: the carry of the routine before. Exit: nothing.
 */
void FieldLineScrollTwo(bool c)
{
    take_map_values(&set_two, c);
}

/*
 * @routine FD:C847 FieldPlainLinesTwo
 * WHAT IT DOES: Writes the second set of line tables for a picture without a dialogue window.
 * HOW: As for the first set, with the second set's places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldPlainLinesTwo(void)
{
    bool c;

    put_plain_maps(&set_two);
    FieldBackground2LinesTwo();
    put_plain_rest(&set_two);
    c = FieldWindowEdgeTwo();
    if (rd8(line_table_state) & 0x80) {
        take_battle_values(&set_two);
        return;
    }
    FieldLineScrollTwo(c);
}

/* A table with a window at the top: map lines, the window's lines with a value of their own, map lines. */
static void put_top_window(u32 entry, u16 map_value, u16 window_value)
{
    entry = put_lines(entry, 7, map_value);
    entry = put_lines(entry, lines_before(), map_value);
    entry = put_lines(entry, window_lines(), window_value);
    entry = put_lines(entry, (u8)(MOST_LINES - open_lines()), map_value);
    entry = put_lines(entry, 30, map_value);
    wr8(entry, 0);
}

/* The window's lines in a waving background 3, between two runs of the wave. */
static u16 put_window_in_wave(u32 table, u16 at, u16 window_value)
{
    (void)put_lines(table + at, window_lines(), window_value);
    FieldWaveLinesSkip(window_lines());
    return (u16)(at + ENTRY_SIZE);
}

/* A window at the top: layers, first window and colours. */
static void put_top_rest(const struct line_set *set)
{
    u32 entry;
    u8 lines;

    entry = put_lines(set->layers, 7, PTR(lines_map_layers));
    entry = put_lines(entry, lines_before(), PTR(lines_map_layers));
    entry = put_window_layers(entry);
    entry = put_lines(entry, lines_before(), PTR(lines_map_layers));
    entry = put_lines(entry, (u8)(MOST_LINES - open_lines()), PTR(lines_map_layers));
    entry = put_lines(entry, 30, PTR(lines_map_layers));
    wr8(entry, 0);

    entry = put_lines(set->window, EACH_LINE | 7, PTR(set->window_edges));
    lines = lines_before();
    wr8(field_scratch_count, lines);
    wr8(entry, lines | EACH_LINE);
    wr16(field_scratch_word, PTR(set->window_edges + 2 * 7));
    wr16(entry + 1, PTR(set->window_edges + 2 * 7));
    entry += ENTRY_SIZE;
    pass_values(rd8(field_scratch_count));
    lines = window_lines();
    wr8(entry, lines);
    pass_values(lines);
    wr16(entry + 1, PTR(set->whole_line));
    entry += ENTRY_SIZE;
    lines = (u8)(MOST_LINES - open_lines());
    wr8(field_scratch_count, lines);
    wr8(entry, lines | EACH_LINE);
    wr16(entry + 1, rd16(field_scratch_word));
    entry += ENTRY_SIZE;
    pass_values(rd8(field_scratch_count));
    wr8(entry, EACH_LINE | 71);
    wr16(entry + 1, rd16(field_scratch_word));
    wr8(entry + ENTRY_SIZE, 0);

    entry = put_lines(set->colour, 7, PTR(set->colour_values));
    entry = put_lines(entry, lines_before(), PTR(set->colour_values));
    entry = put_window_colour(entry, set);
    entry = put_lines(entry, (u8)(MOST_LINES - open_lines()), PTR(set->colour_values));
    entry = put_lines(entry, 30, PTR(set->colour_values));
    wr8(entry, 0);
}

/*
 * @routine FD:C995 FieldTopWindowLinesOne
 * WHAT IT DOES: Writes the first set of line tables for a picture with a dialogue window at the top.
 * HOW: While no line of the window is open the picture is the plain one. Else each table gives the map's
 * value down to the window's edge, the window's own for twice the open lines, and the map's again.
 * Background 2 goes on as it is behind the window, and background 3 carries the window's text. When
 * background 3 waves, the wave is cut at the window and goes on after it with the line it would have come
 * to. The table of layers has one entry of map lines more than the picture needs; it falls below the last
 * line.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTopWindowLinesOne(void)
{
    u32 table = set_one.bg3;

    if (open_lines() == 0) {
        FieldPlainLinesOne();
        return;
    }
    put_top_window(set_one.maps, PTR(lines_map_addresses), PTR(lines_dialogue_addresses));
    put_top_window(set_one.bg1, PTR(set_one.bg1_scroll), PTR(top_dialogue_bg1_scroll));
    FieldBackground2LinesOne();
    if (rd8(bg3_waves) == 0) {
        put_top_window(table, PTR(set_one.bg3_scroll), PTR(top_dialogue_bg3_scroll));
    } else {
        u16 at = FieldWaveLinesStart();

        at = FieldWaveLinesOne(7, at);
        at = FieldWaveLinesOne(lines_before(), at);
        at = put_window_in_wave(table, at, PTR(top_dialogue_bg3_scroll));
        at = FieldWaveLinesOne((u8)(130 - open_lines()), at);
        at = FieldWaveLinesOne(30, at);
        wr8(table + at, 0);
    }
    put_top_rest(&set_one);
    FieldLineScrollOne(FieldWindowEdgeOne());
}

/*
 * @routine FD:CC58 FieldWaveLinesStart
 * WHAT IT DOES: Begins a table for a waving background 3 that a dialogue window cuts through.
 * HOW: Sets the count of lines given so far to 0.
 * WAITS: no.
 * Entry: nothing. Exit: 0, the offset of the table's first entry.
 */
u16 FieldWaveLinesStart(void)
{
    wr16(direction_or_pose_wanted, 0);
    return 0;
}

/* So many lines of the wave, 16 at most in an entry, from the line of the wave that the picture has come
   to. */
static u16 put_wave_lines(u32 table, u16 wave, u8 lines, u16 at)
{
    for (;;) {
        bool last = lines < WAVE_LINES;
        u8 rest = last ? lines : (u8)(lines - WAVE_LINES);
        u16 line;
        u8 done;

        wr8(field_scratch_word, rest);
        wr8(table + at, last ? lines | EACH_LINE : WAVE_LINES | EACH_LINE);
        line = rd8(direction_or_pose_wanted) & (WAVE_LINES - 1);
        wr16(table + 1 + at, (u16)((line << 2) + wave));
        at += ENTRY_SIZE;
        done = rd8(direction_or_pose_wanted);
        if (last) {
            wr8(direction_or_pose_wanted, (u8)(done + rd8(field_scratch_word)));
            return at;
        }
        wr8(direction_or_pose_wanted, (u8)(done + WAVE_LINES));
        lines = rd8(field_scratch_word);
        if (lines == 0) {
            return at;
        }
    }
}

/*
 * @routine FD:CC5E FieldWaveLinesOne
 * WHAT IT DOES: Adds so many lines of the wave to the first set's table for background 3.
 * HOW: Entries of 16 lines, then one for the rest. Each begins at the line of the wave that the count of
 * lines given so far has come to.
 * WAITS: no.
 * Entry: the number of lines and the offset of the next entry. Exit: the offset after the entries written.
 */
u16 FieldWaveLinesOne(u8 lines, u16 at)
{
    return put_wave_lines(set_one.bg3, PTR(set_one.wave), lines, at);
}

/*
 * @routine FD:CCB2 FieldWaveLinesSkip
 * WHAT IT DOES: Counts lines that do not wave, so that the wave goes on in step after them.
 * HOW: Adds them to the count of lines given so far.
 * WAITS: no.
 * Entry: the number of lines. Exit: nothing.
 */
void FieldWaveLinesSkip(u8 lines)
{
    wr8(direction_or_pose_wanted, (u8)(lines + rd8(direction_or_pose_wanted)));
}

/*
 * @routine FD:CCB8 FieldWaveLinesTwo
 * WHAT IT DOES: Adds so many lines of the wave to the second set's table for background 3.
 * HOW: As for the first set, with the second set's places.
 * WAITS: no.
 * Entry: the number of lines and the offset of the next entry. Exit: the offset after the
 * entries written.
 */
u16 FieldWaveLinesTwo(u8 lines, u16 at)
{
    return put_wave_lines(set_two.bg3, PTR(set_two.wave), lines, at);
}

/*
 * @routine FD:CD0C FieldTopWindowLinesTwo
 * WHAT IT DOES: Writes the second set of line tables for a picture with a dialogue window at the top.
 * HOW: As for the first set, with the second set's places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldTopWindowLinesTwo(void)
{
    u32 table = set_two.bg3;

    if (open_lines() == 0) {
        FieldPlainLinesTwo();
        return;
    }
    put_top_window(set_two.maps, PTR(lines_map_addresses), PTR(lines_dialogue_addresses));
    put_top_window(set_two.bg1, PTR(set_two.bg1_scroll), PTR(top_dialogue_bg1_scroll));
    FieldBackground2LinesTwo();
    if (rd8(bg3_waves) == 0) {
        put_top_window(table, PTR(set_two.bg3_scroll), PTR(top_dialogue_bg3_scroll));
    } else {
        u16 at = FieldWaveLinesStart();

        at = FieldWaveLinesTwo(7, at);
        at = FieldWaveLinesTwo(lines_before(), at);
        at = put_window_in_wave(table, at, PTR(top_dialogue_bg3_scroll));
        at = FieldWaveLinesTwo((u8)(130 - open_lines()), at);
        at = FieldWaveLinesTwo(30, at);
        wr8(table + at, 0);
    }
    put_top_rest(&set_two);
    FieldLineScrollTwo(FieldWindowEdgeTwo());
}

/* The map lines above a window at the bottom, in two entries, and those down to its edge. */
static u32 put_above_window(u32 entry, u16 map_value)
{
    entry = put_lines(entry, MOST_LINES, map_value);
    entry = put_lines(entry, 29, map_value);
    return put_lines(entry, (u8)(lines_before() + 1), map_value);
}

/* A table with a window at the bottom. */
static void put_bottom_window(u32 entry, u16 map_value, u16 window_value)
{
    entry = put_above_window(entry, map_value);
    entry = put_lines(entry, window_lines(), window_value);
    entry = put_lines(entry, (u8)(lines_before() - 1), map_value);
    wr8(entry, 0);
}

/* A window at the bottom: layers, first window and colours. */
static void put_bottom_rest(const struct line_set *set)
{
    enum { LINES_ABOVE = MOST_LINES + 29 };
    u32 entry;
    u8 lines;

    entry = put_above_window(set->layers, PTR(lines_map_layers));
    entry = put_window_layers(entry);
    entry = put_lines(entry, (u8)(lines_before() - 1), PTR(lines_map_layers));
    wr8(entry, 0);

    entry = put_lines(set->window, EACH_LINE | MOST_LINES, PTR(set->window_edges));
    entry = put_lines(entry, EACH_LINE | 29, PTR(set->window_edges + 2 * MOST_LINES));
    lines = (u8)(lines_before() + 1);
    wr8(field_scratch_count, lines);
    entry = put_lines(entry, lines | EACH_LINE, PTR(set->window_edges + 2 * LINES_ABOVE));
    wr16(field_scratch_word, PTR(set->window_edges + 2 * LINES_ABOVE));
    pass_values(rd8(field_scratch_count));
    lines = window_lines();
    wr8(entry, lines);
    pass_values(lines);
    wr16(entry + 1, PTR(set->whole_line));
    entry += ENTRY_SIZE;
    wr8(entry, (u8)(lines_before() - 1) | EACH_LINE);
    wr16(entry + 1, rd16(field_scratch_word));
    wr8(entry + ENTRY_SIZE, 0);

    entry = put_above_window(set->colour, PTR(set->colour_values));
    entry = put_window_colour(entry, set);
    entry = put_lines(entry, (u8)(lines_before() - 1), PTR(set->colour_values));
    wr8(entry, 0);
}

/*
 * @routine FD:CFCF FieldBottomWindowLinesOne
 * WHAT IT DOES: Writes the first set of line tables for a picture with a dialogue window at the bottom.
 * HOW: As with a window at the top, but 129 map lines come first, and backgrounds 1 and 3 have other scroll
 * positions on the window's lines.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldBottomWindowLinesOne(void)
{
    u32 table = set_one.bg3;

    if (open_lines() == 0) {
        FieldPlainLinesOne();
        return;
    }
    put_bottom_window(set_one.maps, PTR(lines_map_addresses), PTR(lines_dialogue_addresses));
    put_bottom_window(set_one.bg1, PTR(set_one.bg1_scroll), PTR(bottom_dialogue_bg1_scroll));
    FieldBackground2LinesOne();
    if (rd8(bg3_waves) == 0) {
        put_bottom_window(table, PTR(set_one.bg3_scroll), PTR(bottom_dialogue_bg3_scroll));
    } else {
        u16 at = FieldWaveLinesStart();

        at = FieldWaveLinesOne(88, at);
        at = FieldWaveLinesOne(41, at);
        at = FieldWaveLinesOne((u8)(lines_before() + 1), at);
        at = put_window_in_wave(table, at, PTR(bottom_dialogue_bg3_scroll));
        at = FieldWaveLinesOne((u8)(lines_before() - 1), at);
        wr8(table + at, 0);
    }
    put_bottom_rest(&set_one);
    FieldLineScrollOne(FieldWindowEdgeOne());
}

/*
 * @routine FD:D27E FieldBottomWindowLinesTwo
 * WHAT IT DOES: Writes the second set of line tables for a picture with a dialogue window at the bottom.
 * HOW: As for the first set, with the second set's places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FieldBottomWindowLinesTwo(void)
{
    u32 table = set_two.bg3;

    if (open_lines() == 0) {
        FieldPlainLinesTwo();
        return;
    }
    put_bottom_window(set_two.maps, PTR(lines_map_addresses), PTR(lines_dialogue_addresses));
    put_bottom_window(set_two.bg1, PTR(set_two.bg1_scroll), PTR(bottom_dialogue_bg1_scroll));
    FieldBackground2LinesTwo();
    if (rd8(bg3_waves) == 0) {
        put_bottom_window(table, PTR(set_two.bg3_scroll), PTR(bottom_dialogue_bg3_scroll));
    } else {
        u16 at = FieldWaveLinesStart();

        at = FieldWaveLinesTwo(88, at);
        at = FieldWaveLinesTwo(41, at);
        at = FieldWaveLinesTwo((u8)(lines_before() + 1), at);
        at = put_window_in_wave(table, at, PTR(bottom_dialogue_bg3_scroll));
        at = FieldWaveLinesTwo((u8)(lines_before() - 1), at);
        wr8(table + at, 0);
    }
    put_bottom_rest(&set_two);
    FieldLineScrollTwo(FieldWindowEdgeTwo());
}
