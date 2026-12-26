; Questions about where fighters stand, asked by the battle's logic: who is nearest or furthest, is
; one near another, to its right, in the upper half, and can one step towards the other. The answer
; is a byte that is 0 or $FF, or the number of a fighter.

; @routine C1:2986 BattleGfxQuestion
; WHAT IT DOES: Service 5: answers a question about where fighters stand.
; HOW: The places of the two fighters are copied to those that a step is tried with, the answer
; is set to 0, and the routine for the question's number does the rest: nearest member, furthest
; member, nearest enemy, furthest enemy, near another, at another height, below another, to the
; right of another, the way to another, in the upper or lower half, in the left or right part,
; how differently far from two others, near another with a wider reach.
; WAITS: no.
; Entry: the high byte of A; the question and the fighters have places of their own. Exit: the
; high byte of A, and the carry.
    %at($C12986, $C12A0B)
BattleGfxQuestion:
    lda.w search_fighter
    tax
    lda.w search_other
    tay
    lda.w fighter_x,x
    sta.w box_middle_x,x
    lda.w fighter_y,x
    sta.w box_middle_y,x
    lda.w fighter_x,y
    sta.w box_middle_x,y
    lda.w fighter_y,y
    sta.w box_middle_y,y
    stz.w too_far_mark
    lda.w search_kind
    asl a
    tax
    jsr.w (BattleGfxPlaceQuestion,x)
    rts

; @routine C1:29B2 BattleGfxNearestMember
; WHAT IT DOES: Question 0: which member of the party is nearest to a fighter?
; HOW: Measures all three who can be seen and stand, and keeps the least distance; of two the same
; the later one.
; WAITS: no.
; Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
; true.
    %at($C129B2, $C12A37)
BattleGfxNearestMember:
    tdc
    tax
    stx.b gfx_work_3
    dex
    stx.b gfx_work_4
.L1:
    lda.b gfx_work_3
    sta.w search_other
    tax
    lda.w fighter_present,x
    beq .L3
    lda.w fighter_hidden,x
    bmi .L3
    txa
    asl a
    tax
    rep #$20
    lda.l battler_record_places,x
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bmi .L3
    jsr.w BattleGfxAskWithin32
    rep #$20
    lda.b gfx_work_4
    cmp.b byte_product
    bcc .L2
    lda.b byte_product
    sta.b gfx_work_4
    lda.b gfx_work_3
    sta.w found_fighter
.L2:
    tdc
    sep #$20
.L3:
    inc.b gfx_work_3
    lda.b gfx_work_3
    cmp.b #$03
    bne .L1
    rts

; @routine C1:29FB BattleGfxFurthestMember
; WHAT IT DOES: Question 1: which member of the party is furthest from a fighter?
; HOW: Measures all three who can be seen and stand, and keeps the greatest distance; of two the
; same the later one.
; WAITS: no.
; Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
; true.
    %at($C129FB, $C12A80)
BattleGfxFurthestMember:
    tdc
    tax
    stx.b gfx_work_3
    stx.b gfx_work_4
.L1:
    lda.b gfx_work_3
    sta.w search_other
    tax
    lda.w fighter_present,x
    beq .L3
    lda.w fighter_hidden,x
    bmi .L3
    txa
    asl a
    tax
    rep #$20
    lda.l battler_record_places,x
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bmi .L3
    jsr.w BattleGfxAskWithin32
    rep #$20
    lda.b byte_product
    cmp.b gfx_work_4
    bcc .L2
    lda.b byte_product
    sta.b gfx_work_4
    lda.b gfx_work_3
    sta.w found_fighter
.L2:
    tdc
    sep #$20
.L3:
    inc.b gfx_work_3
    lda.b gfx_work_3
    cmp.b #$03
    bne .L1
    rts

; @routine C1:2A43 BattleGfxNearestEnemy
; WHAT IT DOES: Question 2: which enemy is nearest to a fighter?
; HOW: Measures all eight who can be seen and stand, but not the fighter himself, and keeps the
; least distance; of two the same the later one.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A, and the
; carry, always true.
    %at($C12A43, $C12AC8)
BattleGfxNearestEnemy:
    ldx.w #$FFFF
    stx.b gfx_work_4
    ldx.w #$0003
    stx.b gfx_work_3
    lda.w search_fighter
    sta.b gfx_work_6
.L1:
    lda.b gfx_work_3
    cmp.b gfx_work_6
    beq .L3
    sta.w search_other
    tax
    lda.w fighter_present,x
    beq .L3
    lda.w fighter_hidden,x
    bmi .L3
    txa
    asl a
    tax
    rep #$20
    lda.l battler_record_places,x
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bmi .L3
    jsr.w BattleGfxAskWithin32
    rep #$20
    lda.b gfx_work_4
    cmp.b byte_product
    bcc .L2
    lda.b byte_product
    sta.b gfx_work_4
    lda.b gfx_work_3
    sta.w found_fighter
.L2:
    tdc
    sep #$20
.L3:
    inc.b gfx_work_3
    lda.b gfx_work_3
    cmp.b #$0B
    bne .L1
    rts

; @routine C1:2A98 BattleGfxFurthestEnemy
; WHAT IT DOES: Question 3: which enemy is furthest from a fighter?
; HOW: Measures all eight who can be seen and stand, and keeps the greatest distance; of two the
; same the later one.
; WAITS: no.
; Entry: the fighter has a place of its own. Exit: the high byte of A, 0, and the carry, always
; true.
    %at($C12A98, $C12B1D)
BattleGfxFurthestEnemy:
    tdc
    tax
    stx.b gfx_work_4
    ldx.w #$0003
    stx.b gfx_work_3
.L1:
    lda.b gfx_work_3
    sta.w search_other
    tax
    lda.w fighter_present,x
    beq .L3
    lda.w fighter_hidden,x
    bmi .L3
    txa
    asl a
    tax
    rep #$20
    lda.l battler_record_places,x
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bmi .L3
    jsr.w BattleGfxAskWithin32
    rep #$20
    lda.b byte_product
    cmp.b gfx_work_4
    bcc .L2
    lda.b byte_product
    sta.b gfx_work_4
    lda.b gfx_work_3
    sta.w found_fighter
.L2:
    tdc
    sep #$20
.L3:
    inc.b gfx_work_3
    lda.b gfx_work_3
    cmp.b #$0B
    bne .L1
    rts

; @routine C1:2AE3 BattleGfxIsWithin40
; WHAT IT DOES: Are two fighters no more than 40 dots apart?
; HOW: Runs on into the measuring with 1,600, the square of 40.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12AE3, $C12B68)
BattleGfxIsWithin40:
    lda.b #$40
    sta.w reach_squared
    lda.b #$06
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2AEF BattleGfxIsWithin32
; WHAT IT DOES: Are two fighters no more than 32 dots apart?
; HOW: Runs on into the measuring with 1,024, the square of 32.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12AEF, $C12B74)
BattleGfxIsWithin32:
    lda.b #$00
    sta.w reach_squared
    lda.b #$04
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2AFB BattleGfxIsWithin64
; WHAT IT DOES: Are two fighters no more than 64 dots apart?
; HOW: Runs on into the measuring with 4,096, the square of 64.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12AFB, $C12B80)
BattleGfxIsWithin64:
    lda.b #$00
    sta.w reach_squared
    lda.b #$10
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2B07 BattleGfxIsWithin4
; WHAT IT DOES: Are two fighters no more than 4 dots apart?
; HOW: Runs on into the measuring with 16, the square of 4.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12B07, $C12B8C)
BattleGfxIsWithin4:
    lda.b #$10
    sta.w reach_squared
    lda.b #$00
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2B13 BattleGfxIsWithin4Again
; WHAT IT DOES: Are two fighters no more than 4 dots apart? The same as the routine before it, for
; another caller.
; HOW: Runs on into the measuring with 16, the square of 4.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12B13, $C12B98)
BattleGfxIsWithin4Again:
    lda.b #$10
    sta.w reach_squared
    lda.b #$00
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2B1F BattleGfxIsWithin16
; WHAT IT DOES: Are two fighters no more than 16 dots apart?
; HOW: Runs on into the measuring with 256, the square of 16.
; WAITS: no.
; Entry: x and y, the fighters. Exit: the high byte of A.
    %at($C12B1F, $C12BA4)
BattleGfxIsWithin16:
    lda.b #$00
    sta.w reach_squared
    lda.b #$01
    sta.w reach_squared+1
    bra BattleGfxMeasure

; @routine C1:2B2B BattleGfxAskWithin48
; WHAT IT DOES: Question 14: are the two fighters more than 48 dots apart?
; HOW: Runs on into the measuring with 2,304, the square of 48.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
; the carry.
    %at($C12B2B, $C12BB0)
BattleGfxAskWithin48:
    lda.b #$00
    sta.w reach_squared
    lda.b #$09
    sta.w reach_squared+1
    bra BattleGfxMeasureAsked

; @routine C1:2B37 BattleGfxAskWithin32
; WHAT IT DOES: Question 4: are the two fighters more than 32 dots apart?
; HOW: Runs on into the measuring with 1,024, the square of 32. The questions for the nearest and
; the furthest use it for the distance alone.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
; the carry.
    %at($C12B37, $C12BBC)
BattleGfxAskWithin32:
    lda.b #$00
    sta.w reach_squared
    lda.b #$04
    sta.w reach_squared+1

; @routine C1:2B41 BattleGfxMeasureAsked
; WHAT IT DOES: Measures the distance between the two fighters a question is about.
; HOW: Picks them up and runs on into the measuring.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
; the carry.
    %at($C12B41, $C12BC6)
BattleGfxMeasureAsked:
    lda.w search_fighter
    tax
    lda.w search_other
    tay

; @routine C1:2B49 BattleGfxMeasure
; WHAT IT DOES: Works out the square of the distance between two fighters. The answer is $FF if it
; is more than was allowed, else 0.
; HOW: The squares of both differences are added. They come from the places a step is tried with.
; WAITS: no.
; Entry: x and y, the fighters; the greatest square has a place of its own. Exit: the high byte
; of A, 0; and the carry of the last compare.
    %at($C12B49, $C12BCE)
BattleGfxMeasure:
    lda.w box_middle_x,x
    sta.b gfx_work_1
    stz.b gfx_work_1+1
    lda.w box_middle_x,y
    sta.b gfx_work_2
    stz.b gfx_work_2+1
    rep #$20
    sec
    lda.b gfx_work_1
    sbc.b gfx_work_2
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b byte_factor_1
    tdc
    sep #$20
    lda.b byte_factor_1
    sta.b byte_factor_2
    lda.w box_middle_y,x
    sta.b gfx_work_1
    stz.b gfx_work_1+1
    lda.w box_middle_y,y
    sta.b gfx_work_2
    stz.b gfx_work_2+1
    rep #$20
    sec
    lda.b gfx_work_1
    sbc.b gfx_work_2
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b gfx_work_1
    tdc
    sep #$20
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    lda.b gfx_work_1
    sta.b byte_factor_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b gfx_work_2
    adc.b byte_product
    sta.b byte_product
    cmp.w reach_squared
    beq .L3
    bcc .L3
    tdc
    sep #$20
    lda.b #$FF
    sta.w too_far_mark
    rts
.L3:
    tdc
    sep #$20
    sta.w too_far_mark
    rts

; @routine C1:2BBC BattleGfxAskOtherHeight
; WHAT IT DOES: Question 5: do the two fighters stand more than 32 dots apart in height?
; HOW: The difference of a byte is made positive by its top bit; more than 32 gives the answer
; $FF.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: the carry of the compare.
    %at($C12BBC, $C12C41)
BattleGfxAskOtherHeight:
    lda.w search_fighter
    tax
    lda.w search_other
    tay
    sec
    lda.w fighter_y,x
    sbc.w fighter_y,y
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    cmp.b #$20
    beq .L2
    bcc .L2
    dec.w too_far_mark
.L2:
    rts

; @routine C1:2BDA BattleGfxAskBelow
; WHAT IT DOES: Question 6: does the one fighter stand as low on the field as the other, or lower?
; HOW: Compares their heights; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: true for yes.
    %at($C12BDA, $C12C5F)
BattleGfxAskBelow:
    lda.w search_fighter
    tax
    lda.w search_other
    tay
    lda.w fighter_y,x
    cmp.w fighter_y,y
    bcc .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2BEE BattleGfxAskToTheRight
; WHAT IT DOES: Question 7: does the one fighter stand as far to the right as the other, or
; further?
; HOW: Compares their places across the field; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: true for yes.
    %at($C12BEE, $C12C73)
BattleGfxAskToTheRight:
    lda.w search_fighter
    tax
    lda.w search_other
    tay
    lda.w fighter_x,x
    cmp.w fighter_x,y
    bcc .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2C02 BattleGfxAskWayTo
; WHAT IT DOES: Question 8: can the one fighter get to the other by a straight way? The answer is 0
; if the measuring says he is there, $FF if he runs into something first.
; HOW: The angle to the other is worked out, and places along it are tried. A place is bad if his
; box lies over an obstacle, or, if that was asked for, touches another fighter. Two things go
; wrong in the original: the length of the way shares its place with a factor of the measuring, so
; from the second try on it begins with what that left there; and the measuring is given what the
; last multiplication left in X, not the number of the other fighter.
; WAITS: no.
; Entry: the high byte of A; the fighters have places of their own. Exit: the high byte of A, and
; the carry, as the working out of his box leaves them.
    %at($C12C02, $C12C87)
BattleGfxAskWayTo:
    stz.w too_far_mark
    stz.b byte_factor_2
    lda.w search_fighter
    tay
    lda.w search_other
    tax
    lda.w fighter_x,y
    sta.b gfx_work_6
    sta.b way_start_x
    lda.w fighter_y,y
    sta.b gfx_work_6+1
    sta.b way_start_y
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
.L1:
    lda.w search_fighter
    tax
    clc
    lda.w fighter_step_sizes,x
    adc.b byte_factor_2
    sta.b byte_factor_2
    lda.b way_angle
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_10
    clc
    lda.b way_angle
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_11
    lda.w search_fighter
    tay
    clc
    lda.w fighter_y,y
    adc.b gfx_work_10
    sta.w box_middle_y,y
    clc
    lda.w fighter_x,y
    adc.b gfx_work_11
    sta.w box_middle_x,y
    jsr.w BattleGfxIsWithin32
    lda.w too_far_mark
    bpl .L4
    lda.w search_fighter
    tax
    stx.b gfx_work_1
    jsr.w BattleGfxFindBox
    stz.w ground_free_mark
    jsr.w BattleGfxTouchesObstacle
    bmi .L3
    lda.w search_third
    beq .L2
    jsr.w BattleGfxTouchesFighter
    bmi .L3
.L2:
    lda.w search_fighter
    tax
    lda.b gfx_work_6
    sta.w fighter_x,x
    lda.b gfx_work_6+1
    sta.w fighter_y,x
    jmp.w .L1
.L3:
    lda.b #$FF
    sta.w too_far_mark
.L4:
    lda.w search_fighter
    tax
    lda.b gfx_work_6
    sta.w fighter_x,x
    lda.b gfx_work_6+1
    sta.w fighter_y,x
    jmp.w BattleGfxFindBox

; @routine C1:2CA7 BattleGfxAskUpperHalf
; WHAT IT DOES: Question 9: does a fighter stand in the upper half of the field?
; HOW: Less than 8 squares of 16 dots down; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: false for yes.
    %at($C12CA7, $C12D2C)
BattleGfxAskUpperHalf:
    lda.w search_fighter
    tax
    lda.w fighter_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcs .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2CBA BattleGfxAskLowerHalf
; WHAT IT DOES: Question 10: does a fighter stand in the lower half of the field?
; HOW: 8 squares of 16 dots down or more; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: true for yes.
    %at($C12CBA, $C12D3F)
BattleGfxAskLowerHalf:
    lda.w search_fighter
    tax
    lda.w fighter_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$08
    bcc .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2CCD BattleGfxAskLeftPart
; WHAT IT DOES: Question 11: does a fighter stand in the left two thirds of the field?
; HOW: Less than 11 squares of 16 dots across; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: false for yes.
    %at($C12CCD, $C12D52)
BattleGfxAskLeftPart:
    lda.w search_fighter
    tax
    lda.w fighter_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$0B
    bcs .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2CE0 BattleGfxAskRightPart
; WHAT IT DOES: Question 12: does a fighter stand in the right two thirds of the field?
; HOW: 5 squares of 16 dots across or more; yes is the answer $FF.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: true for yes.
    %at($C12CE0, $C12D65)
BattleGfxAskRightPart:
    lda.w search_fighter
    tax
    lda.w fighter_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$05
    bcc .L1
    dec.w too_far_mark
.L1:
    rts

; @routine C1:2CF3 BattleGfxAskDifference
; WHAT IT DOES: Question 13: how differently far is a fighter from two others?
; HOW: The squares of both distances are taken from each other, and the high byte of the
; difference, without its sign, is the answer.
; WAITS: no.
; Entry: the high byte of A; the three fighters have places of their own. Exit: the high byte of
; A, 0; and the last bit that was shifted out as the carry.
    %at($C12CF3, $C12D78)
BattleGfxAskDifference:
    lda.w search_other
    tax
    lda.w fighter_x,x
    sta.b gfx_work_1
    lda.w fighter_y,x
    sta.b gfx_work_1+1
    lda.w search_fighter
    tay
    sec
    lda.b gfx_work_1
    sbc.w fighter_x,y
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    sta.b byte_factor_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    sec
    lda.b gfx_work_1+1
    sbc.w fighter_y,y
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    sta.b byte_factor_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_2
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.w search_third
    tay
    sec
    lda.b gfx_work_1
    sbc.w fighter_x,y
    bpl .L3
    eor.b #$FF
    inc a
.L3:
    sta.b byte_factor_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_3
    sec
    lda.b gfx_work_1+1
    sbc.w fighter_y,y
    bpl .L4
    eor.b #$FF
    inc a
.L4:
    sta.b byte_factor_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_3
    sec
    sbc.b gfx_work_2
    bpl .L5
    eor.w #$FFFF
    inc a
.L5:
    jsr.w BattleGfxHighByte
    sta.b gfx_work_1
    tdc
    sep #$20
    lda.b gfx_work_1
    sta.w found_fighter
    rts

; The jump table of BattleGfxQuestion.
    %at($C12D81, $C12E06)
BattleGfxPlaceQuestion:
    dw lo16(BattleGfxNearestMember)
    dw lo16(BattleGfxFurthestMember)
    dw lo16(BattleGfxNearestEnemy)
    dw lo16(BattleGfxFurthestEnemy)
    dw lo16(BattleGfxAskWithin32)
    dw lo16(BattleGfxAskOtherHeight)
    dw lo16(BattleGfxAskBelow)
    dw lo16(BattleGfxAskToTheRight)
    dw lo16(BattleGfxAskWayTo)
    dw lo16(BattleGfxAskUpperHalf)
    dw lo16(BattleGfxAskLowerHalf)
    dw lo16(BattleGfxAskLeftPart)
    dw lo16(BattleGfxAskRightPart)
    dw lo16(BattleGfxAskDifference)
    dw lo16(BattleGfxAskWithin48)
