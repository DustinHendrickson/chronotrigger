; Areas on the battlefield: who stands in a row, a triangle, a line or a circle. What they find goes
; into the list of targets, from its second place on.

; @routine C1:2332 BattleGfxFindInRow
; WHAT IT DOES: Lists those who stand at about the same height as a certain fighter.
; HOW: From 32 dots above him to 32 below, held inside the picture. He himself goes to the front
; of the list.
; WAITS: no.
; Entry: the high byte of A; the fighter, and whether the party is meant, have places of their
; own. Exit: 0, and the carry, always true.
    %at($C12332, $C123B7)
BattleGfxFindInRow:
    lda.w search_area_figures+1
    tax
    stx.b gfx_work_5
    sec
    lda.w fighter_y,x
    sbc.b #$20
    bcs .L1
    tdc
.L1:
    sta.b gfx_work_3+1
    clc
    lda.w fighter_y,x
    adc.b #$20
    bcc .L2
    lda.b #$FF
.L2:
    sta.b gfx_work_4+1
    jsr.w BattleGfxEmptyTargets
    ldx.w #$000B
    stx.b gfx_work_7
    ldx.w #$0003
    stx.b gfx_work_11
    lda.w search_area_figures
    beq .L3
    stx.b gfx_work_7
    tdc
    tax
    stx.b gfx_work_11
.L3:
    tdc
    tay
.L4:
    ldx.b gfx_work_11
    cpx.b gfx_work_5
    beq .L6
    lda.w fighter_present,x
    beq .L6
    lda.w fighter_hidden,x
    bmi .L6
    lda.w fighter_is_out,x
    bne .L6
    lda.w fighter_sits_out,x
    bne .L6
    lda.w fighter_y,x
    cmp.b gfx_work_3+1
    bcc .L6
    cmp.b gfx_work_4+1
    beq .L5
    bcs .L6
.L5:
    lda.b gfx_work_11
    sta.w area_fighters_found+1,y
    iny
.L6:
    inc.b gfx_work_11
    lda.b gfx_work_11
    cmp.b gfx_work_7
    bne .L4
    lda.b gfx_work_5
    sta.w area_fighters_found
    rts

; @routine C1:23A4 BattleGfxFindInTriangle
; WHAT IT DOES: Lists the enemies who stand inside the triangle whose corners are the three
; members of the party.
; HOW: The corners are put in order by where they lie across the screen. From each corner the
; angles to the two others are worked out; an enemy is inside if its angle from every corner lies
; between those two. Where the pair goes over angle 0 a flag turns the test round.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and the carry.
    %at($C123A4, $C12429)
BattleGfxFindInTriangle:
    tdc
    tax
    stx.b gfx_work_8
    stx.b gfx_work_9
    lda.w fighter_x
    sta.b gfx_work_1
    lda.w fighter_y
    sta.b gfx_work_1+1
    lda.w fighter_x+1
    sta.b gfx_work_2
    lda.w fighter_y+1
    sta.b gfx_work_2+1
    lda.w fighter_x+2
    sta.b gfx_work_3
    lda.w fighter_y+2
    sta.b gfx_work_3+1
    lda.b gfx_work_3
    cmp.b gfx_work_1
    bcc .L1
    pha
    lda.b gfx_work_1
    sta.b gfx_work_3
    pla
    sta.b gfx_work_1
    lda.b gfx_work_3+1
    pha
    lda.b gfx_work_1+1
    sta.b gfx_work_3+1
    pla
    sta.b gfx_work_1+1
.L1:
    lda.b gfx_work_3
    cmp.b gfx_work_2
    bcc .L2
    pha
    lda.b gfx_work_2
    sta.b gfx_work_3
    pla
    sta.b gfx_work_2
    lda.b gfx_work_3+1
    pha
    lda.b gfx_work_2+1
    sta.b gfx_work_3+1
    pla
    sta.b gfx_work_2+1
.L2:
    lda.b gfx_work_1
    cmp.b gfx_work_2
    bcc .L3
    pha
    lda.b gfx_work_2
    sta.b gfx_work_1
    pla
    sta.b gfx_work_2
    lda.b gfx_work_1+1
    pha
    lda.b gfx_work_2+1
    sta.b gfx_work_1+1
    pla
    sta.b gfx_work_2+1
.L3:
    lda.b gfx_work_3
    cmp.b gfx_work_1
    bne .L4
    lda.b gfx_work_3+1
    cmp.b gfx_work_1+1
    bcs .L8
    pha
    lda.b gfx_work_1+1
    sta.b gfx_work_3+1
    pla
    sta.b gfx_work_1+1
    lda.b gfx_work_3
    pha
    lda.b gfx_work_1
    sta.b gfx_work_3
    pla
    sta.b gfx_work_1
    bra .L8
.L4:
    lda.b gfx_work_1
    cmp.b gfx_work_2
    bne .L5
    lda.b gfx_work_2+1
    cmp.b gfx_work_1+1
    bcs .L8
    pha
    lda.b gfx_work_1+1
    sta.b gfx_work_2+1
    pla
    sta.b gfx_work_1+1
    lda.b gfx_work_2
    pha
    lda.b gfx_work_1
    sta.b gfx_work_2
    pla
    sta.b gfx_work_1
    bra .L8
.L5:
    lda.b gfx_work_1+1
    cmp.b gfx_work_2+1
    beq .L6
    bcs .L7
.L6:
    lda.b gfx_work_1+1
    cmp.b gfx_work_3+1
    beq .L8
    bcc .L8
.L7:
    lda.b gfx_work_3
    pha
    lda.b gfx_work_2
    sta.b gfx_work_3
    pla
    sta.b gfx_work_2
    lda.b gfx_work_3+1
    pha
    lda.b gfx_work_2+1
    sta.b gfx_work_3+1
    pla
    sta.b gfx_work_2+1
.L8:
    lda.b gfx_work_1
    sta.b way_start_x
    lda.b gfx_work_1+1
    sta.b way_start_y
    lda.b gfx_work_2
    sta.b way_end_x
    lda.b gfx_work_2+1
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_4
    lda.b gfx_work_3
    sta.b way_end_x
    lda.b gfx_work_3+1
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_4+1
    lda.b gfx_work_2
    sta.b way_start_x
    lda.b gfx_work_2+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_5
    lda.b gfx_work_1
    sta.b way_end_x
    lda.b gfx_work_1+1
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_5+1
    lda.b gfx_work_3
    sta.b way_start_x
    lda.b gfx_work_3+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_6
    lda.b gfx_work_2
    sta.b way_end_x
    lda.b gfx_work_2+1
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    sta.b gfx_work_6+1
    lda.b gfx_work_4+1
    cmp.b gfx_work_4
    bcs .L9
    inc.b gfx_work_8
.L9:
    lda.b gfx_work_5+1
    cmp.b gfx_work_5
    bcs .L10
    inc.b gfx_work_8+1
.L10:
    lda.b gfx_work_6+1
    cmp.b gfx_work_6
    bcs .L11
    inc.b gfx_work_9
.L11:
    jsr.w BattleGfxEmptyTargets
    ldx.w #$000B
    stx.b gfx_work_7
    ldx.w #$0003
    stx.b gfx_work_11
    tdc
    tay
.L12:
    ldx.b gfx_work_11
    lda.w fighter_present,x
    beq .L13
    lda.w fighter_hidden,x
    bmi .L13
    lda.w fighter_is_out,x
    bne .L13
    lda.w fighter_sits_out,x
    beq .L14
.L13:
    jmp.w .L21
.L14:
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    lda.b gfx_work_1
    sta.b way_start_x
    lda.b gfx_work_1+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_8
    bne .L15
    lda.b way_angle
    cmp.b gfx_work_4
    bcc .L21
    lda.b gfx_work_4+1
    cmp.b way_angle
    bcc .L21
    bra .L16
.L15:
    lda.b gfx_work_4+1
    cmp.b way_angle
    bcs .L16
    lda.b way_angle
    cmp.b gfx_work_4
    bcc .L21
.L16:
    lda.b gfx_work_2
    sta.b way_start_x
    lda.b gfx_work_2+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_8+1
    bne .L17
    lda.b way_angle
    cmp.b gfx_work_5
    bcc .L21
    lda.b gfx_work_5+1
    cmp.b way_angle
    bcc .L21
    bra .L18
.L17:
    lda.b gfx_work_5+1
    cmp.b way_angle
    bcs .L18
    lda.b way_angle
    cmp.b gfx_work_5
    bcc .L21
.L18:
    lda.b gfx_work_3
    sta.b way_start_x
    lda.b gfx_work_3+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_9
    bne .L19
    lda.b way_angle
    cmp.b gfx_work_6
    bcc .L21
    lda.b gfx_work_6+1
    cmp.b way_angle
    bcc .L21
    bra .L20
.L19:
    lda.b gfx_work_6+1
    cmp.b way_angle
    bcs .L20
    lda.b way_angle
    cmp.b gfx_work_6
    bcc .L21
.L20:
    lda.b gfx_work_11
    sta.w area_fighters_found+1,y
    iny
.L21:
    inc.b gfx_work_11
    lda.b gfx_work_11
    cmp.b gfx_work_7
    beq .L22
    jmp.w .L12
.L22:
    jmp.w BattleGfxCloseListGap

; @routine C1:25A3 BattleGfxFindInLine
; WHAT IT DOES: Lists those who stand on a line from one fighter through another, or between the
; two.
; HOW: Two points are set out to either side of the line at half its width, 8 dots for each step
; of the size: both beside the first fighter for a line that goes on for ever, one beside each for
; an area that ends at the second. From each point there is a quarter turn within which a fighter
; must be seen; he must be in both. The fighter aimed at is left out and goes to the front of the
; list.
; WAITS: no.
; Entry: the high byte of A; the two fighters, the size and the kind have places of their own.
; Exit: the high byte of A, and the carry.
    %at($C125A3, $C12628)
BattleGfxFindInLine:
    lda.w search_area_figures+3
    asl a
    asl a
    asl a
    sta.b byte_factor_2
    lda.w search_area_figures+1
    tax
    lda.w search_area_figures+2
    tay
    lda.w fighter_x,x
    sta.b way_start_x
    lda.w fighter_y,x
    sta.b way_start_y
    lda.w fighter_x,y
    sta.b way_end_x
    lda.w fighter_y,y
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_1
    clc
    lda.b way_angle
    adc.b #$C0
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_1+1
    clc
    lda.b way_angle
    adc.b #$80
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    clc
    lda.b way_start_x
    adc.b gfx_work_1
    sta.b gfx_work_1
    clc
    lda.b way_start_y
    adc.b gfx_work_1+1
    sta.b gfx_work_1+1
    lda.b way_angle
    sta.b gfx_work_3
    clc
    lda.b way_angle
    adc.b #$40
    sta.b gfx_work_4
    lda.w search_area_figures+4
    bne .L1
    clc
    lda.b way_start_x
    adc.b gfx_work_2
    sta.b gfx_work_2
    clc
    lda.b way_start_y
    adc.b gfx_work_2+1
    sta.b gfx_work_2+1
    clc
    lda.b way_angle
    adc.b #$C0
    sta.b gfx_work_5
    clc
    lda.b way_angle
    sta.b gfx_work_6
    bra .L2
.L1:
    clc
    lda.b way_end_x
    adc.b gfx_work_2
    sta.b gfx_work_2
    clc
    lda.b way_end_y
    adc.b gfx_work_2+1
    sta.b gfx_work_2+1
    clc
    lda.b way_angle
    adc.b #$80
    sta.b gfx_work_5
    clc
    lda.b way_angle
    adc.b #$C0
    sta.b gfx_work_6
.L2:
    stz.b gfx_work_10
    stz.b gfx_work_10+1
    lda.b gfx_work_3
    cmp.b #$C0
    bcc .L3
    inc.b gfx_work_10
.L3:
    lda.b gfx_work_5
    cmp.b #$C0
    bcc .L4
    inc.b gfx_work_10+1
.L4:
    jsr.w BattleGfxEmptyTargets
    ldx.w #$000B
    stx.b gfx_work_7
    ldx.w #$0003
    stx.b gfx_work_11
    lda.w search_area_figures
    beq .L5
    stx.b gfx_work_7
    tdc
    tax
    stx.b gfx_work_11
.L5:
    lda.w search_area_figures+2
    tax
    stx.b gfx_work_8
    tdc
    tay
.L6:
    ldx.b gfx_work_11
    lda.w fighter_present,x
    beq .L11
    lda.w fighter_hidden,x
    bmi .L11
    lda.w fighter_is_out,x
    bne .L11
    lda.w fighter_sits_out,x
    bne .L11
    cpx.b gfx_work_8
    beq .L11
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    lda.b gfx_work_1
    sta.b way_start_x
    lda.b gfx_work_1+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_10
    bne .L7
    lda.b way_angle
    cmp.b gfx_work_3
    bcc .L11
    lda.b gfx_work_4
    cmp.b way_angle
    bcc .L11
    bra .L8
.L7:
    lda.b gfx_work_4
    cmp.b way_angle
    bcs .L8
    lda.b way_angle
    cmp.b gfx_work_3
    bcc .L11
.L8:
    lda.b gfx_work_2
    sta.b way_start_x
    lda.b gfx_work_2+1
    sta.b way_start_y
    jsr.w BattleGfxAngleBetween
    lda.b gfx_work_10+1
    bne .L9
    lda.b way_angle
    cmp.b gfx_work_5
    bcc .L11
    lda.b gfx_work_6
    cmp.b way_angle
    bcc .L11
    bra .L10
.L9:
    lda.b gfx_work_6
    cmp.b way_angle
    bcs .L10
    lda.b way_angle
    cmp.b gfx_work_5
    bcc .L11
.L10:
    lda.b gfx_work_11
    sta.w area_fighters_found+1,y
    iny
.L11:
    inc.b gfx_work_11
    lda.b gfx_work_11
    cmp.b gfx_work_7
    beq .L12
    jmp.w .L6
.L12:
    jmp.w BattleGfxPutMiddleFirst

; @routine C1:2701 BattleGfxFindInCircle
; WHAT IT DOES: Lists those who stand near a certain fighter.
; HOW: Both places are taken in steps of 16 dots. The two differences are squared by a table and
; added; the sum must not be above the size, which is the square of the circle's radius. He
; himself is left out of the search. Runs on into the routine that puts him at the front of the
; list if he is one of those looked for.
; WAITS: no.
; Entry: the high byte of A; the fighter, the size, and whether the party is meant, have places of
; their own. Exit: the high byte of A, and the carry.
    %at($C12701, $C12786)
BattleGfxFindInCircle:
    lda.w search_area_figures+1
    tax
    lda.w fighter_x,x
    jsr.w BattleGfxOver16
    tay
    sty.b gfx_work_1
    lda.w fighter_y,x
    jsr.w BattleGfxOver16
    tay
    sty.b gfx_work_2
    jsr.w BattleGfxEmptyTargets
    ldx.w #$000B
    stx.b gfx_work_7
    ldx.w #$0003
    stx.b gfx_work_11
    lda.w search_area_figures
    beq .L1
    stx.b gfx_work_7
    tdc
    tax
    stx.b gfx_work_11
.L1:
    lda.w search_area_figures+1
    tax
    stx.b gfx_work_8
    tdc
    tay
.L2:
    ldx.b gfx_work_11
    lda.w fighter_present,x
    beq .L6
    lda.w fighter_hidden,x
    bmi .L6
    lda.w fighter_is_out,x
    bne .L6
    lda.w fighter_sits_out,x
    bne .L6
    cpx.b gfx_work_8
    beq .L6
    lda.w fighter_x,x
    jsr.w BattleGfxOver16
    sta.b gfx_work_3
    stz.b gfx_work_3+1
    lda.w fighter_y,x
    jsr.w BattleGfxOver16
    sta.b gfx_work_4
    stz.b gfx_work_4+1
    rep #$20
    sec
    lda.b gfx_work_3
    sbc.b gfx_work_1
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b gfx_work_3
    sec
    lda.b gfx_work_4
    sbc.b gfx_work_2
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b gfx_work_4
    tdc
    sep #$20
    lda.b gfx_work_3
    tax
    lda.l small_squares,x
    sta.b gfx_work_3
    lda.b gfx_work_4
    tax
    lda.l small_squares,x
    clc
    adc.b gfx_work_3
    cmp.w search_area_figures+3
    beq .L5
    bcs .L6
.L5:
    clc
    lda.b gfx_work_11
    sta.w area_fighters_found+1,y
    iny
.L6:
    inc.b gfx_work_11
    lda.b gfx_work_11
    cmp.b gfx_work_7
    bne .L2
