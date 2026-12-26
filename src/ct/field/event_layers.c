/* Event commands for the map's layers: pieces of the map that change, scrolling, and the staff's names on
   the third layer. */
#include "ct.h"

enum {
    THIRD_LAYER = 0x04,         /* that layer's bit where every layer has one */
    COPY_IN_BLANK_WANTED = 0x20
};

/* How far the scrolling to a tile is. */
enum { SCROLL_NOT_BEGUN, SCROLL_UNDER_WAY };

static u8 operand(u16 command, u8 n)
{
    return rd8(script_data + (u16)(command + n));
}

static u16 operand16(u16 command, u8 n)
{
    return rd16(script_data + (u16)(command + n));
}

/* The script goes on there at once. */
static struct r_x16_c go_on(u16 at)
{
    return (struct r_x16_c){ at, true };
}

/* The object is done for this frame, and goes on there. */
static struct r_x16_c stop_at(u16 at)
{
    return (struct r_x16_c){ at, false };
}

/* The rectangle to copy, its goal, and which layers and how. Hands back the last of these. */
static u8 read_map_copy(u16 command)
{
    u8 how;

    wr16(map_copy_first_column, operand16(command, 1));
    wr16(map_copy_last_column, operand16(command, 3));
    wr16(map_copy_target, operand16(command, 5));
    how = operand(command, 7);
    wr8(map_copy_layers, how);
    return how;
}

/*
 * @routine C0:3D97 EventCopyMapPiece
 * WHAT IT DOES: Event command $E4: copies a rectangle of the map over another part of it, such as an open
 * door over a shut one.
 * HOW: Keeps the corners of the rectangle, the tile it goes to and the byte that says which layers are
 * copied, and has the copy made at once.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte as the copy leaves it, carry clear:
 * the object is done for this frame.
 */
struct r_x16_y8_c EventCopyMapPiece(u16 y)
{
    u8 last_y;

    (void)read_map_copy(y);
    wr16(script_position_kept, (u16)(y + 7));
    last_y = MapCopyBlock((u8)y);
    return (struct r_x16_y8_c){ (u16)(rd16(script_position_kept) + 1), last_y, false };
}

/*
 * @routine C0:3DC5 EventCopyMapPieceLater
 * WHAT IT DOES: Event command $E5: like $E4, but the main loop makes the copy.
 * HOW: Keeps the same values, and those of the layers once more, and sets the flag that asks for the
 * copy.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventCopyMapPieceLater(u16 y)
{
    u8 how = read_map_copy(y);

    wr8(layers_to_redraw, how & 0x07);
    set8(field_requests, COPY_IN_BLANK_WANTED);
    return stop_at((u16)(y + 8));
}

/*
 * @routine C0:3DF4 EventScrollLayers
 * WHAT IT DOES: Event command $E6: makes some of the three layers scroll by a value of its own.
 * HOW: The value is a word and goes to the place of every layer whose bit is set in the command's fourth
 * byte. The fifth byte says for how many frames, 0 for no end.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, y's low byte is the value's if any layer was named,
 * carry set.
 */
struct r_x16_y8_c EventScrollLayers(u16 y)
{
    static const u32 layer_values[3] = { event_scroll_1_x, event_scroll_2_x, event_scroll_3_x };
    u8 last_y = (u8)y;
    u8 layers, i;

    wr16(field_scratch_count, operand16(y, 1));
    wr8(field_scratch_word, operand(y, 3));
    wr8(event_scroll_frames, operand(y, 4));
    layers = rd8(field_scratch_word);
    for (i = 0; i < 3; i++) {
        if (layers & (1 << i)) {
            u16 value = rd16(field_scratch_count);

            last_y = LO(value);
            wr16(layer_values[i], value);
        }
    }
    return (struct r_x16_y8_c){ (u16)(y + 5), last_y, true };
}

/*
 * @routine C0:3E30 EventScrollTo
 * WHAT IT DOES: Event command $E7: scrolls the view until a tile of the map is at its corner, and waits
 * until it is there.
 * HOW: A state says how far that is: the first time the goal is kept, in half tiles, and the state counts
 * up. The part that scrolls sets it on when the goal is reached; then this command clears it.
 * WAITS: for the scrolling, by stopping the script for the frame.
 * Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
 */
struct r_x16_c EventScrollTo(u16 y)
{
    u8 state = rd8(scroll_command_state);

    if (state == SCROLL_NOT_BEGUN) {
        wr8(scroll_goal_column, (u8)(operand(y, 1) << 1));
        wr8(scroll_goal_row, (u8)(operand(y, 2) << 1));
        inc8(scroll_command_state);
        wr8(player_control, 0);
        return stop_at(y);
    }
    if (state == SCROLL_UNDER_WAY) {
        return stop_at(y);
    }
    wr8(scroll_command_state, SCROLL_NOT_BEGUN);
    return go_on((u16)(y + 3));
}

/*
 * @routine C0:3E84 EventBeginCredits
 * WHAT IT DOES: Event command $29: gets the third layer ready for the staff's names and chooses the first
 * line.
 * HOW: Takes the third layer out of the map's scrolling, stops its movement, and loads what the names
 * need. The low seven bits are the line's number; its top bit chooses one of two shapes of the layer. The
 * lines lie one after another, each ended by a byte with its top bit set, and are counted through to the
 * one wanted.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventBeginCredits(u16 y)
{
    u8 name;
    u16 text = 0;

    set8(layers_on_their_own, THIRD_LAYER);
    set8(layers_drawn_whole, THIRD_LAYER);
    wr8(layer3_drift_x, 0);
    wr8(layer3_drift_y, 0);
    MapLoadOtherLayer3Tiles();
    MapClearLayerBuffer();
    name = operand(y, 1);
    wr8(field_scratch_word, name & 0x7F);
    wr8(map_layer_sizes, (name & 0x80) ? 2 : 1);
    wr16(script_position_kept, (u16)(y + 1));
    wr8(field_scratch_row, 0);
    for (;;) {
        name = rd8(field_scratch_word);
        if (name == rd8(field_scratch_row)) {
            break;
        }
        while (!(rd8(staff_names + text) & 0x80)) {
            text++;
        }
        text++;
        inc8(field_scratch_row);
    }
    wr16(credits_text_at, text);
    return go_on((u16)(rd16(script_position_kept) + 1));
}

/*
 * @routine C0:3ED6 EventClearCreditsUpper
 * WHAT IT DOES: Event command $2A: empties one half of the third layer, on which the staff's names stand.
 * HOW: Sets bit 2 of the field's flags; the frame loop makes the map and has it sent in the vertical
 * blank.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventClearCreditsUpper(u16 y)
{
    return EventSetCreditsFlags(0x04, y);
}

/*
 * @routine C0:3ED8 EventSetCreditsFlags
 * WHAT IT DOES: Sets bits of the field's flags; the common part of three commands for the staff's names.
 * HOW: Leaves the other bits alone.
 * WAITS: no.
 * Entry: a = the bits, y = the command. Exit: x = the next command, carry clear: the object is done for
 * this frame.
 */
struct r_x16_c EventSetCreditsFlags(u8 a, u16 y)
{
    set8(field_state_switches, a);
    return stop_at((u16)(y + 1));
}

/*
 * @routine C0:3EDE EventClearCreditsLower
 * WHAT IT DOES: Event command $2B: empties the other half of the third layer, on which the staff's names
 * stand.
 * HOW: Sets bit 3 of the field's flags; the frame loop makes the map and has it sent in the vertical
 * blank.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventClearCreditsLower(u16 y)
{
    return EventSetCreditsFlags(0x08, y);
}

/*
 * @routine C0:3EE2 EventNextCreditsLine
 * WHAT IT DOES: Event command $32: shows the next line of the staff's names.
 * HOW: Sets bit 4 of the field's flags; the frame loop then writes the line and moves on to the one after
 * it.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventNextCreditsLine(u16 y)
{
    return EventSetCreditsFlags(0x10, y);
}

/*
 * @routine C0:3EE6 EventPlaceThirdLayer
 * WHAT IT DOES: Event command $2C: puts the third layer at a position.
 * HOW: The two bytes are in tiles of eight pixels and become the layer's position in pixels; what was
 * left over of its movement is cleared.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
 */
struct r_x16_c EventPlaceThirdLayer(u16 y)
{
    u16 tiles;

    wr8(layer3_travel_x, 0);
    wr8(layer3_travel_y, 0);
    wr8(bg3_scroll_down + 1, 0);
    tiles = operand(y, 1);
    wr16(bg3_scroll_across, (u16)(tiles << 3));
    tiles = operand16(y, 2) & 0x00FF;
    wr16(bg3_scroll_down, (u16)(tiles << 3));
    return stop_at((u16)(y + 3));
}

/*
 * @routine C0:3F12 EventPlaceCreditsLine
 * WHAT IT DOES: Event command $2F: sets where the next line of the staff's names goes.
 * HOW: Keeps the column and the line.
 * WAITS: no.
 * Entry: y = the command. Exit: x = the next command, carry set.
 */
struct r_x16_c EventPlaceCreditsLine(u16 y)
{
    wr8(credits_column, operand(y, 1));
    wr8(credits_row, operand(y, 2));
    return go_on((u16)(y + 3));
}
