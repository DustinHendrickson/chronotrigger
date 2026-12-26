/* The figures of the whirl scene: which way one lies from the middle, and the pictures they are drawn with.
   */
#include "ct.h"

enum { TILE_BYTES = 32, TILES_A_PICTURE = 16 };

/*
 * @routine 7E:5872 SceneFigureAngle
 * WHAT IT DOES: Finds the direction in which a figure of the whirl scene lies from the screen's middle, 1024
 * for a full turn.
 * HOW: The quotient of down over across is looked up in a table of tangents, and the two signs pick the
 * quarter. The divisor is one less than the distance across; for a distance of 0 or 1 the figure lies
 * straight up or down.
 * WAITS: only as long as the divider needs.
 * Entry: across and down, both signed. Exit: the direction.
 */
u16 SceneFigureAngle(u16 across, u16 down)
{
    enum { FULL_TURN = 0x0400, HALF_TURN = 0x0200, UP = 0x0100, DOWN = 0x0300, TABLE_END = 0x80 };
    u16 quotient, entry, angle, left;

    wr16(scene_scratch, 0);
    if (across & 0x8000) {
        across = (u16)-across;
        inc16(scene_scratch);
    }
    wr16(scene_scratch + 2, 0);
    if (down & 0x8000) {
        down = (u16)-down;
        inc16(scene_scratch + 2);
    }
    wr16(WRDIVL, (u16)(down << 8));
    if (across <= 1) {
        return rd16(scene_scratch + 2) != 0 ? UP : DOWN;
    }
    wr8(WRDIVB, (u8)(across - 1));
    quotient = rd16(RDDIVL);
    entry = 2;
    while (quotient >= rd16(tangent_table + entry)) {
        entry += 2;
        if (entry == TABLE_END) {
            break;
        }
    }
    angle = (u16)((entry - 2) << 1);
    left = rd16(scene_scratch);
    if (left != rd16(scene_scratch + 2)) {
        return (u16)((rd16(scene_scratch + 2) != 0 ? HALF_TURN : FULL_TURN) - angle);
    }
    left = rd16(scene_scratch);
    if (left & rd16(scene_scratch + 2)) {
        return angle;
    }
    return (u16)(angle + HALF_TURN);
}

/*
 * @routine 7E:6E42 SceneFigureBuildPicture
 * WHAT IT DOES: Builds the picture of a figure's pose, 16 tiles, in work RAM.
 * HOW: Two tables of long addresses, one for the lists of tiles and one for the tiles themselves, are looked
 * up by the character. The tiles' address and bank are written into the copying routine's instructions, which
 * then runs 16 times.
 * WAITS: no.
 * Entry: pose how far into the character's lists the pose's own begins, character three times its number,
 * target where the tiles go. Exit: nothing.
 */
void SceneFigureBuildPicture(u16 pose, u16 character, u16 target)
{
    u16 address;
    u8 bank;
    int i;

    wr16(figure_list_pointer, (u16)(pose + rd16(figure_layouts_table + character)));
    address = rd16(figure_tiles_table + character);
    wr16(figure_tiles_plain, address);
    wr16(figure_tiles_turned, address);
    wr8(figure_list_pointer_bank, rd8(figure_layouts_table + 2 + character));
    bank = rd8(figure_tiles_table + 2 + character);
    wr8(figure_tiles_plain_bank, bank);
    wr8(figure_tiles_turned_bank, bank);
    wr8(WMADDH, 0);
    wr16(WMADDL, target);
    for (i = 0; i < TILES_A_PICTURE; i++) {
        target = SceneFigureCopyTile(target);
    }
}

/*
 * @routine 7E:6E9E SceneFigureCopyTile
 * WHAT IT DOES: Copies the next tile of a figure's picture to work RAM, turned left to right if the list says
 * so.
 * HOW: The list's word is the tile's number, with bit 14 for the turn. A plain tile is one block move; a
 * turned one has every byte looked up in a table of mirrored bytes. A bit shifted out of the number is
 * carried into the address.
 * WAITS: no.
 * Entry: target where the tile goes. Exit: the place after it.
 */
u16 SceneFigureCopyTile(u16 target)
{
    enum { MIRRORED = 0x4000 };
    u16 entry, source;
    u32 from;
    bool c;
    int i;

    entry = rd16(rd24(figure_list_pointer));
    inc16(figure_list_pointer);
    inc16(figure_list_pointer);
    source = (u16)(entry << 5);
    c = (entry >> 11) & 1;
    if (!(entry & MIRRORED)) {
        source = add16(source, rd16(figure_tiles_plain), &c);
        move_up(AT(0x00, target), AT(rd8(figure_tiles_plain_bank), source), TILE_BYTES);
        return (u16)(target + TILE_BYTES);
    }
    source = add16(source, rd16(figure_tiles_turned), &c);
    wr16(WMADDL, target);
    wr16(scene_scratch, target);
    from = AT(rd8(figure_tiles_turned_bank), source);
    for (i = 0; i < TILE_BYTES; i++) {
        wr8(WMDATA, rd8(mirrored_bytes + rd8(from + (u32)i)));
    }
    target = (u16)(rd16(scene_scratch) + TILE_BYTES);
    wr16(WMADDL, target);
    return target;
}
