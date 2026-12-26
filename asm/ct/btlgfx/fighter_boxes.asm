; The boxes fighters take up on the field, and whether they touch each other or something in the
; way.

; @routine C1:283D BattleGfxFindAllBoxes
; WHAT IT DOES: Notes where every fighter stands and works out his box.
; HOW: Goes through all eleven. The places are copied to those that a step is tried with.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and the carry, always true.
    %at($C1283D, $C128C2)
BattleGfxFindAllBoxes:
    tdc
    tax
.L1:
    lda.w fighter_present,x
    beq .L2
    lda.w fighter_x,x
    sta.w box_middle_x,x
    lda.w fighter_y,x
    sta.w box_middle_y,x
    jsr.w BattleGfxFindBox
.L2:
    inx
    cpx.w #$000B
    bne .L1
    rts

; @routine C1:285A BattleGfxFindBox
; WHAT IT DOES: Works out one fighter's box from the place he is tried at.
; HOW: Left and right are half his width to either side, held at the picture's edges; the top is
; his height up. The bottom is 8 dots below his place, or at his place with a certain setting of
; the battle.
; WAITS: no.
; Entry: the high byte of A; x, the fighter. Exit: the high byte of A, 0 if an edge was held; and
; the carry of the last sum.
    %at($C1285A, $C128DF)
BattleGfxFindBox:
    sec
    lda.w box_middle_x,x
    bmi .L1
    sbc.w fighter_half_widths,x
    bpl .L2
    tdc
    bra .L2
.L1:
    sbc.w fighter_half_widths,x
.L2:
    sta.w box_lefts,x
    clc
    lda.w box_middle_x,x
    bpl .L3
    adc.w fighter_half_widths,x
    bmi .L4
    lda.b #$FF
    bra .L4
.L3:
    adc.w fighter_half_widths,x
.L4:
    sta.w box_rights,x
    sec
    lda.w box_middle_y,x
    bmi .L5
    sbc.w fighter_box_heights,x
    bpl .L6
    tdc
    bra .L6
.L5:
    sbc.w fighter_box_heights,x
.L6:
    sta.w box_tops,x
    lda.w battle_setup_flags
    and.b #$04
    beq .L7
    lda.w box_middle_y,x
    sta.w box_bottoms,x
    bra .L8
.L7:
    clc
    lda.w box_middle_y,x
    adc.b #$08
    sta.w box_bottoms,x
.L8:
    rts

; @routine C1:28B0 BattleGfxTouchesFighter
; WHAT IT DOES: Tells whether a fighter's box touches that of another one.
; HOW: Goes through all others who are there, not hidden and not out of the way for now, and stops
; at the first that touches.
; WAITS: no.
; Entry: the fighter has a place of its own. Exit: 0 if he touches nobody, $80 for one of the
; party, $81 for an enemy; the fighter; and true if he touches somebody.
    %at($C128B0, $C12935)
BattleGfxTouchesFighter:
    tdc
    tay
    ldx.b gfx_work_1
.L1:
    cpy.b gfx_work_1
    beq .L6
    lda.w fighter_present,y
    beq .L6
    lda.w fighter_hidden,y
    bmi .L6
    lda.w fighter_in_front,y
    bmi .L6
    lda.w box_lefts,x
    cmp.w box_lefts,y
    bcc .L4
    cmp.w box_rights,y
    beq .L2
    bcs .L6
.L2:
    lda.w box_tops,x
    cmp.w box_tops,y
    bcc .L3
    cmp.w box_bottoms,y
    beq .L7
    bcc .L7
    bcs .L6
.L3:
    lda.w box_bottoms,x
    cmp.w box_tops,y
    bcc .L6
    bcs .L7
.L4:
    lda.w box_rights,x
    cmp.w box_lefts,y
    bcc .L6
    lda.w box_tops,x
    cmp.w box_tops,y
    bcc .L5
    cmp.w box_bottoms,y
    beq .L7
    bcc .L7
    bcs .L6
.L5:
    lda.w box_bottoms,x
    cmp.w box_tops,y
    bcc .L6
    bcs .L7
.L6:
    iny
    cpy.w #$000B
    bne .L1
    tdc
    bra .L8
.L7:
    lda.b #$80
    cpy.w #$0003
    bcc .L8
    inc a
.L8:
    rts

; @routine C1:2926 BattleGfxTouchesObstacle
; WHAT IT DOES: Tells whether a fighter's box lies over a part of the field he cannot stand on.
; HOW: The box is taken in squares of 16 dots and each is looked up in the field's map of 16 by 16
; squares: bit 6 always stops him, bit 7 unless he may pass such squares.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: 0, or $FF and true if
; something is in the way.
    %at($C12926, $C129AB)
BattleGfxTouchesObstacle:
    ldx.b gfx_work_1
    lda.w box_tops,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b gfx_work_2
    lda.w box_lefts,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b gfx_work_2+1
    lda.w box_bottoms,x
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.b gfx_work_3
    lda.w box_rights,x
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    sta.b gfx_work_3+1
.L1:
    stz.b gfx_work_4
.L2:
    lda.b gfx_work_2
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b gfx_work_4
    adc.b gfx_work_2+1
    tay
    lda.w ground_map,y
    and.b #$40
    bne .L4
    lda.w ground_free_mark
    bne .L3
    lda.w ground_map,y
    bmi .L4
.L3:
    inc.b gfx_work_4
    clc
    lda.b gfx_work_4
    adc.b gfx_work_2+1
    cmp.b gfx_work_3+1
    bcc .L2
    inc.b gfx_work_2
    lda.b gfx_work_2
    cmp.b gfx_work_3
    bcc .L1
    tdc
    bra .L5
.L4:
    tdc
    dec a
.L5:
    rts
