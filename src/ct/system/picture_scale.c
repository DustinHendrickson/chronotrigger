/* Pictures drawn larger or smaller by the processor: a source picture is read at any step into tiles for
   sprites. */
#include "ct.h"

enum {
    PICTURE_BANK = 0x7F,
    OUT_LINE = 0x20,            /* one line of 64 points in 16 colours */
    SOURCE_LINE_MASK = 0xFFC0,  /* source lines are 64 points of a byte each */
    POINTS = 8,
    PLANES = 4
};

/* Eight points: read from the source line at the step across, then taken apart into one byte for each plane.
   */
static void scale_points(u16 *across, bool *carry)
{
    u16 out;

    for (int i = 0; i < POINTS; i++) {
        u16 line;

        *across = add16(*across, rd16(scaler_step), carry);
        line = rd16(scaler_line_drawn);
        wr16(scaler_points + i, rd16(AT(PICTURE_BANK, line) + HI(*across)));
    }
    out = rd16(scaler_target_next);
    for (int plane = 0; plane < PLANES; plane++) {
        u8 bits = 0;

        for (int i = 0; i < POINTS; i++) {
            u8 point = rd8(scaler_points + i);

            wr8(scaler_points + i, point >> 1);
            bits = (u8)(bits << 1 | (point & 1));
        }
        wr8(system_second_bank_start + plane + out, bits);
    }
    *carry = false;
    wr16(scaler_target_next, add16(out, PLANES, carry));
}

/*
 * @routine C3:0307 SystemScalePicture
 * WHAT IT DOES: Draws a picture at another size: the bikes of the race and the flying craft as they come near
 * or go away.
 * HOW: Line by line. A sum with 7 bits of fraction gives the source line of each line drawn; where it is the
 * same as for the line before, that line is copied, else it is drawn anew, 16 points for each count of the
 * width, the step across being a word with 8 bits of fraction. The points are read as bytes and split into
 * four planes, one byte each, four to eight points. When the lines asked for are done, or the source ends,
 * what the picture before this one had left below is cleared, and the new end is kept. The carries run on
 * from sum to sum.
 * WAITS: no.
 * Entry: carry any; the source's address and end, the steps, the counts and the place to draw to in work RAM.
 * Exit: the last carry.
 */
bool SystemScalePicture(bool carry)
{
    u16 out, left;

    wr16(scaler_line_sum, 0);
    while (dec16(scaler_lines) != 0) {
        u16 down, line, end, last;

        down = rd16(scaler_line_sum);
        down = add16(down, rd16(scaler_scale), &carry);
        wr16(scaler_line_sum, down);
        line = (down >> 1) & SOURCE_LINE_MASK;
        end = rd16(scaler_size);
        carry = line >= end;
        if (((u16)(line - end) & 0x8000) == 0) {
            break;
        }
        line = (u16)(line + rd16(scaler_picture));
        last = rd16(scaler_line_drawn);
        if (line == last) {
            out = rd16(scaler_target);
            move_up(AT(PICTURE_BANK, out), AT(PICTURE_BANK, out - OUT_LINE), OUT_LINE);
        } else {
            u16 across = 0;

            carry = line >= last;
            wr16(scaler_line_drawn, line);
            wr16(scaler_blocks_left, rd16(scaler_blocks));
            do {
                scale_points(&across, &carry);
                scale_points(&across, &carry);
            } while (dec16(scaler_blocks_left) != 0);
        }
        carry = false;
        out = add16(rd16(scaler_target), OUT_LINE, &carry);
        wr16(scaler_target, out);
        wr16(scaler_target_next, out);
    }

    left = rd16(scaler_end_before);
    left = sub16(left, rd16(scaler_target), &carry);
    if (left != 0 && (left & 0x8000) == 0) {
        out = rd16(scaler_target);
        wr16(system_second_bank_start + out, 0);
        move_up(AT(PICTURE_BANK, out + 1), AT(PICTURE_BANK, out), (u32)left + 1);
    }
    wr16(scaler_end_before, rd16(scaler_target));
    return carry;
}
