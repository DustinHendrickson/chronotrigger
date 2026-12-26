; The ground seen in depth: a table of matrix numbers for every screen line, worked out by the hardware
; divider. The routines are one loop whose instructions are written over to fit the way the view faces.

; @routine 7E:357B SceneGroundBuild
; WHAT IT DOES: Works out the ground's line table anew for the way the view faces and its length.
; HOW: Cosine and sine times the length go, without their signs, into the loop's two load instructions; their
; signs go into it as a branch and as the choice which of two tables takes which sign. The scene's own part,
; whose address it has written into the call, sets the first line, the first divisor and the way from line to
; line. Then the first division is started and the loop runs.
; WAITS: no.
; Entry: angle and length on the first object's page. Exit: the place after the last line.
    %ram_at($7E357B, $7E357B)
SceneGroundBuild:
    phk
    plb
    lda.b view_angle
    jsr.w SceneCosine
    bpl .L1
    eor.w #$FFFF
    inc a
    sta.b object_a_scratch
    lda.b view_size
    and.w #$00FF
    sta.b object_a_scratch+2
    jsr.w SceneMultiply
    lda.b object_a_scratch+4
    sta.w ground_cosine_operand
    lda.w #$0080
    bra .L2
.L1:
    sta.b object_a_scratch
    lda.b view_size
    and.w #$00FF
    sta.b object_a_scratch+2
    jsr.w SceneMultiply
    lda.b object_a_scratch+4
    sta.w ground_cosine_operand
    lda.w #$0480
.L2:
    sta.w ground_sign_opcode
    lda.b view_angle
    jsr.w SceneSine
    bpl .L3
    eor.w #$FFFF
    inc a
    sta.b object_a_scratch
    lda.b view_size
    and.w #$00FF
    sta.b object_a_scratch+2
    jsr.w SceneMultiply
    lda.b object_a_scratch+4
    sta.w ground_sine_operand
    lda.w #$F484
    sta.w ground_sine_table_operand
    lda.w #$F0FE
    sta.w ground_negative_sine_operand
    bra .L4
.L3:
    sta.b object_a_scratch
    lda.b view_size
    and.w #$00FF
    sta.b object_a_scratch+2
    jsr.w SceneMultiply
    lda.b object_a_scratch+4
    sta.w ground_sine_operand
    lda.w #$F0FE
    sta.w ground_sine_table_operand
    lda.w #$F484
    sta.w ground_negative_sine_operand
.L4:
    jsr.w written_later
    lda.w #$4200
    tcd
    lda.w ground_cosine_operand
    sta.b WRDIVL

; @routine 7E:3608 SceneGroundLine
; WHAT IT DOES: Works out the matrix's numbers for one line of the ground.
; HOW: The two products are divided by the line's distance, the divisor. The divider works while the loop
; does other things: each quotient read is that of the division started a step earlier. The first quotient
; goes, with or without a turned sign, into the tables of the numbers A and D; the second, once as it is and
; once turned round, into those of B and C. The instruction that follows takes the divisor on to the next
; line, and the scenes write it over: by one, by two, back by two, or a branch to one of the ways below.
; WAITS: no; the divider's time is taken up by the instructions between.
; Entry: divisor the line's; line its place in the tables. Exit: the place after the last line.
    %ram_at($7E3608, $7E3608)
SceneGroundLine:
    stx.b WRDIVB
    lda.w #$0000
    sta.b WRDIVL
    iny
    iny
    iny
    lda.b RDDIVL
    stx.b WRDIVB
    bra .L1
.L1:
    eor.w #$FFFF
    inc a
    sta.w ground_matrix_ab_line_before+1,y
    sta.w ground_matrix_cd_line_before+3,y
    lda.w #$0000
    sta.b WRDIVL
    iny
    lda.b RDDIVL
    sta.w scene_over_or_bank_start,y
    eor.w #$FFFF
    inc a
    sta.w scene_over_or_bank_start,y
    inx
    nop

; @routine 7E:3636 SceneGroundLineEnd
; WHAT IT DOES: Ends the ground's loop at the last line.
; HOW: The scenes write the last line's place over the number compared with.
; WAITS: no.
; Entry: divisor the next line's; line its place in the tables. Exit: the place after the last line.
    %ram_at($7E3636, $7E3636)
SceneGroundLineEnd:
    cpy.w #$0380
    bne SceneGroundLine
    rts

; @routine 7E:363C SceneGroundLineFlat
; WHAT IT DOES: A way to the next line that no scene uses: the line after gets all its matrix numbers 0.
; HOW: Writes one line of the four tables, goes on by one and back to the loop.
; WAITS: no.
; Entry: divisor the line's; line its place in the tables. Exit: nothing.
    %ram_at($7E363C, $7E363C)
SceneGroundLineFlat:
    lda.w #$0000
    sta.w ground_matrix_ab,y
    sta.w ground_matrix_cd+2,y
    lda.w #$0000
    sta.w ground_matrix_ab+2,y
    lda.w #$0000
    sta.w ground_matrix_cd,y
    iny
    iny
    iny
    iny
    inx
    bra SceneGroundLineEnd

; @routine 7E:3658 SceneGroundLineTwice
; WHAT IT DOES: A way to the next line that no scene uses: it doubles one matrix number of the line just
; done.
; HOW: Reads it back from its table, writes it doubled, goes on by one and back to the loop.
; WAITS: no.
; Entry: divisor the line's; line its place in the tables. Exit: nothing.
    %ram_at($7E3658, $7E3658)
SceneGroundLineTwice:
    lda.w ground_matrix_cd_line_before+2,y
    asl a
    sta.w ground_matrix_cd_line_before+2,y
    inx
    bra SceneGroundLineEnd

; @routine 7E:3662 SceneGroundLineByTable
; WHAT IT DOES: A way to the next line: its divisor comes from a table, for ground that is not flat.
; HOW: The next byte from the work RAM port, which the scene has set to its table. It is read as a word, so
; the register behind the port is read as well.
; WAITS: no.
; Entry: line the next line's place in the tables. Exit: the place after the last line.
    %ram_at($7E3662, $7E3662)
SceneGroundLineByTable:
    lda.l WMDATA
    and.w #$00FF
    tax
    bra SceneGroundLineEnd

; @routine 7E:366C SceneGroundLineDouble
; WHAT IT DOES: A way to the next line: every line is used twice, which takes half the time.
; HOW: Copies the four numbers just worked out to the next line and goes on by two.
; WAITS: no.
; Entry: divisor the line's; line the next line's place in the tables. Exit: the place after the last line.
    %ram_at($7E366C, $7E366C)
SceneGroundLineDouble:
    lda.w ground_matrix_ab_line_before,y
    sta.w ground_matrix_ab,y
    sta.w ground_matrix_cd+2,y
    lda.w ground_matrix_ab_line_before+2,y
    sta.w ground_matrix_ab+2,y
    lda.w ground_matrix_cd_line_before,y
    sta.w ground_matrix_cd,y
    inx
    inx
    iny
    iny
    iny
    iny
    bra SceneGroundLineEnd

; @routine 7E:3709 SceneWriteFourInTurn
; WHAT IT DOES: Writes four numbers over and over to one place, two and two, each pair led by a 1. Nothing
; found calls it.
; HOW: The numbers are first written into the loop's own load instructions. The place is on the direct page:
; with the registers' page set it would be the work RAM port, and the result a line table of 224 single lines
; and its end; as nothing calls it, page 0 is taken.
; WAITS: no.
; Entry: the four numbers in work RAM. Exit: nothing.
    %ram_at($7E3709, $7E3709)
SceneWriteFourInTurn:
    lda.w scene_scratch
    sta.l number_row_operand_1
    lda.w scene_scratch+1
    sta.l number_row_operand_2
    lda.w scene_scratch+2
    sta.l number_row_operand_3
    lda.w scene_scratch+3
    sta.l number_row_operand_4
    ldx.w #$0070
    ldy.w #$0001
    php
    sep #$30
.L1:
    sty.b rival_width_or_number_port
    lda.b #$00
    sta.b rival_width_or_number_port
    lda.b #$00
    sta.b rival_width_or_number_port
    sty.b rival_width_or_number_port
    lda.b #$00
    sta.b rival_width_or_number_port
    lda.b #$00
    sta.b rival_width_or_number_port
    dex
    bne .L1
    stz.b rival_width_or_number_port
    plp
    rts
