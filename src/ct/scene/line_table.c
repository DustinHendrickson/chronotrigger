/* The ground seen in depth: a table of matrix numbers for every screen line, worked out by the hardware
   divider. The routines are one loop whose instructions are written over to fit the way the view faces. */
#include "ct.h"

enum {
    FIRST_PAGE = 0x0A00,
    /* the instruction before the sum of the line: it is turned round, or that is stepped over */
    TURN_ROUND = 0x0080,
    AS_IT_IS = 0x0480,
    /* where the two sines of a line go: tables of the matrix's numbers B and C */
    TABLE_B = 0xF0FE,
    TABLE_C = 0xF484,
    /* the instruction that goes on to the next line, as the scenes write it */
    STEP_TWO = 0xE8E8,
    STEP_BACK_TWO = 0xCACA,
    STEP_FROM_PORT = 0x2C80,
    STEP_DOUBLE_LINE = 0x3680,
    LINE_PAIRS = 0x70
};

/* The angle's sine or cosine, without sign, times the length of the view. */
static u16 times_view(struct r_a16_c_n part)
{
    wr16(object_a_scratch, part.n ? (u16)-part.a : part.a);
    wr16(object_a_scratch + 2, rd16(view_size) & 0x00FF);
    SceneMultiply(FIRST_PAGE);
    return rd16(object_a_scratch + 4);
}

/*
 * @routine 7E:357B SceneGroundBuild
 * WHAT IT DOES: Works out the ground's line table anew for the way the view faces and its length.
 * HOW: Cosine and sine times the length go, without their signs, into the loop's two load instructions; their
 * signs go into it as a branch and as the choice which of two tables takes which sign. The scene's own part,
 * whose address it has written into the call, sets the first line, the first divisor and the way from line to
 * line. Then the first division is started and the loop runs.
 * WAITS: no.
 * Entry: angle and length on the first object's page. Exit: the place after the last line.
 */
u16 SceneGroundBuild(void)
{
    struct r_a16_c_n part;
    struct r_x16_y16 first;

    part = SceneCosine(rd16(view_angle));
    wr16(ground_cosine_operand, times_view(part));
    wr16(ground_sign_opcode, part.n ? TURN_ROUND : AS_IT_IS);
    part = SceneSine(rd16(view_angle));
    wr16(ground_sine_operand, times_view(part));
    wr16(ground_sine_table_operand, part.n ? TABLE_C : TABLE_B);
    wr16(ground_negative_sine_operand, part.n ? TABLE_B : TABLE_C);
    first = SceneGroundStart(rd16(scales_start_routine));
    wr16(WRDIVL, rd16(ground_cosine_operand));
    return SceneGroundLine(first.x, first.y);
}

/*
 * @routine 7E:3608 SceneGroundLine
 * WHAT IT DOES: Works out the matrix's numbers for one line of the ground.
 * HOW: The two products are divided by the line's distance, the divisor. The divider works while the loop
 * does other things: each quotient read is that of the division started a step earlier. The first quotient
 * goes, with or without a turned sign, into the tables of the numbers A and D; the second, once as it is and
 * once turned round, into those of B and C. The instruction that follows takes the divisor on to the next
 * line, and the scenes write it over: by one, by two, back by two, or a branch to one of the ways below.
 * WAITS: no; the divider's time is taken up by the instructions between.
 * Entry: divisor the line's; line its place in the tables. Exit: the place after the last line.
 */
u16 SceneGroundLine(u16 divisor, u16 line)
{
    u16 quotient;

    wr16(WRDIVB, divisor);
    wr16(WRDIVL, rd16(ground_sine_operand));
    line += 3;
    quotient = rd16(RDDIVL);
    wr16(WRDIVB, divisor);
    if (rd16(ground_sign_opcode) == TURN_ROUND) {
        quotient = (u16)-quotient;
    }
    wr16(ground_matrix_ab_line_before + 1 + line, quotient);
    wr16(ground_matrix_cd_line_before + 3 + line, quotient);
    wr16(WRDIVL, rd16(ground_cosine_operand));
    line++;
    quotient = rd16(RDDIVL);
    wr16(AT(0x7E, rd16(ground_sine_table_operand)) + line, quotient);
    wr16(AT(0x7E, rd16(ground_negative_sine_operand)) + line, (u16)-quotient);
    switch (rd16(next_line_opcode)) {
    case STEP_FROM_PORT:
        return SceneGroundLineByTable(line);
    case STEP_DOUBLE_LINE:
        return SceneGroundLineDouble(divisor, line);
    case STEP_TWO:
        divisor += 2;
        break;
    case STEP_BACK_TWO:
        divisor -= 2;
        break;
    default:                    /* by one, with a pause before or after */
        divisor++;
        break;
    }
    return SceneGroundLineEnd(divisor, line);
}

/*
 * @routine 7E:3636 SceneGroundLineEnd
 * WHAT IT DOES: Ends the ground's loop at the last line.
 * HOW: The scenes write the last line's place over the number compared with.
 * WAITS: no.
 * Entry: divisor the next line's; line its place in the tables. Exit: the place after the last line.
 */
u16 SceneGroundLineEnd(u16 divisor, u16 line)
{
    if (line != rd16(scales_last_line)) {
        return SceneGroundLine(divisor, line);
    }
    return line;
}

/*
 * @routine 7E:363C SceneGroundLineFlat
 * WHAT IT DOES: A way to the next line that no scene uses: the line after gets all its matrix numbers 0.
 * HOW: Writes one line of the four tables, goes on by one and back to the loop.
 * WAITS: no.
 * Entry: divisor the line's; line its place in the tables. Exit: nothing.
 */
void SceneGroundLineFlat(u16 divisor, u16 line)
{
    wr16(ground_matrix_ab + line, 0);
    wr16(ground_matrix_cd + 2 + line, 0);
    wr16(ground_matrix_ab + 2 + line, 0);
    wr16(ground_matrix_cd + line, 0);
    (void)SceneGroundLineEnd((u16)(divisor + 1), (u16)(line + 4));
}

/*
 * @routine 7E:3658 SceneGroundLineTwice
 * WHAT IT DOES: A way to the next line that no scene uses: it doubles one matrix number of the line just
 * done.
 * HOW: Reads it back from its table, writes it doubled, goes on by one and back to the loop.
 * WAITS: no.
 * Entry: divisor the line's; line its place in the tables. Exit: nothing.
 */
void SceneGroundLineTwice(u16 divisor, u16 line)
{
    u32 place = ground_matrix_cd_line_before + 2 + line;

    wr16(place, (u16)(rd16(place) << 1));
    (void)SceneGroundLineEnd((u16)(divisor + 1), line);
}

/*
 * @routine 7E:3662 SceneGroundLineByTable
 * WHAT IT DOES: A way to the next line: its divisor comes from a table, for ground that is not flat.
 * HOW: The next byte from the work RAM port, which the scene has set to its table. It is read as a word, so
 * the register behind the port is read as well.
 * WAITS: no.
 * Entry: line the next line's place in the tables. Exit: the place after the last line.
 */
u16 SceneGroundLineByTable(u16 line)
{
    return SceneGroundLineEnd(LO(rd16(WMDATA)), line);
}

/*
 * @routine 7E:366C SceneGroundLineDouble
 * WHAT IT DOES: A way to the next line: every line is used twice, which takes half the time.
 * HOW: Copies the four numbers just worked out to the next line and goes on by two.
 * WAITS: no.
 * Entry: divisor the line's; line the next line's place in the tables. Exit: the place after the last line.
 */
u16 SceneGroundLineDouble(u16 divisor, u16 line)
{
    u16 number = rd16(ground_matrix_ab_line_before + line);

    wr16(ground_matrix_ab + line, number);
    wr16(ground_matrix_cd + 2 + line, number);
    wr16(ground_matrix_ab + 2 + line, rd16(ground_matrix_ab_line_before + 2 + line));
    wr16(ground_matrix_cd + line, rd16(ground_matrix_cd_line_before + line));
    return SceneGroundLineEnd((u16)(divisor + 2), (u16)(line + 4));
}

/*
 * @routine 7E:3709 SceneWriteFourInTurn
 * WHAT IT DOES: Writes four numbers over and over to one place, two and two, each pair led by a 1. Nothing
 * found calls it.
 * HOW: The numbers are first written into the loop's own load instructions. The place is on the direct page:
 * with the registers' page set it would be the work RAM port, and the result a line table of 224 single lines
 * and its end; as nothing calls it, page 0 is taken.
 * WAITS: no.
 * Entry: the four numbers in work RAM. Exit: nothing.
 */
void SceneWriteFourInTurn(void)
{
    wr8(number_row_operand_1, rd8(scene_scratch));
    wr8(number_row_operand_2, rd8(scene_scratch + 1));
    wr8(number_row_operand_3, rd8(scene_scratch + 2));
    wr8(number_row_operand_4, rd8(scene_scratch + 3));
    for (int left = LINE_PAIRS; left != 0; left--) {
        wr8(rival_width_or_number_port, 1);
        wr8(rival_width_or_number_port, rd8(number_row_operand_1));
        wr8(rival_width_or_number_port, rd8(number_row_operand_2));
        wr8(rival_width_or_number_port, 1);
        wr8(rival_width_or_number_port, rd8(number_row_operand_3));
        wr8(rival_width_or_number_port, rd8(number_row_operand_4));
    }
    wr8(rival_width_or_number_port, 0);
}
