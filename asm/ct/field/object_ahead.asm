; What stands in an object's way: the search for another solid object just ahead, and four small tests of
; where an object is on the map that the scrolling makes.

; @routine C0:5B63 ObjectReachedLowerEdge
; WHAT IT DOES: Tells whether an object stands below the row the scrolling has its lower limit at.
; HOW: The object's tile row is compared with the limit plus 1, which is left in a scratch byte.
; WAITS: no.
; Entry: x = the object. Exit: true if it is at that row or below it.
    %at($C05B63, $C05B63)
ObjectReachedLowerEdge:
    lda.w scroll_limit_bottom
    inc a
    sta.w field_scratch_word
    lda.w object_map_row,x
    cmp.w field_scratch_word
    rts

; @routine C0:5B71 ObjectReachedUpperEdge
; WHAT IT DOES: Tells whether an object stands at or above the row under the scrolling's upper limit.
; HOW: The limit plus 1 is compared with the object's tile row.
; WAITS: no.
; Entry: x = the object. Exit: true if it is at that row or above it.
    %at($C05B71, $C05B71)
ObjectReachedUpperEdge:
    lda.w scroll_limit_top
    inc a
    cmp.w object_map_row,x
    rts

; @routine C0:5B79 ObjectReachedRightEdge
; WHAT IT DOES: Tells whether an object stands at or beyond the column that is the scrolling's right limit.
; HOW: The limit goes through a scratch byte.
; WAITS: no.
; Entry: x = the object. Exit: true if it is at that column or to the right of it.
    %at($C05B79, $C05B79)
ObjectReachedRightEdge:
    lda.w scroll_limit_right
    sta.w field_scratch_word
    lda.w object_map_column,x
    cmp.w field_scratch_word
    rts

; @routine C0:5B86 ObjectReachedLeftEdge
; WHAT IT DOES: Tells whether an object stands at or before the column that is the scrolling's left limit.
; HOW: One compare.
; WAITS: no.
; Entry: x = the object. Exit: true if it is at that column or to the left of it.
    %at($C05B86, $C05B86)
ObjectReachedLeftEdge:
    lda.w scroll_limit_left
    cmp.w object_map_column,x
    rts

; @routine C0:5B8D ObjectIsOneTouched
; WHAT IT DOES: Tells whether the leading character has an object before him that he may touch.
; HOW: The number of that object has its top bit set when there is none.
; WAITS: no.
; Entry: nothing. Exit: true if there is one.
    %at($C05B8D, $C05B8D)
ObjectIsOneTouched:
    lda.b talk_object
    bpl .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C0:5B95 ObjectFindBlocker
; WHAT IT DOES: Tells whether another solid object stands within a tile ahead of the object at work, so
; that it must not walk on.
; HOW: Not for an object that does not show, nor for one whose movement switches let it walk through
; others. Its place goes to scratch memory; then every object that shows, is in play, is another and is
; solid is put to the test for the way the one at work faces. The search goes down from twice the number of
; objects, which is one past the last object, and leaves out object 0. The tests subtract with a borrow
; left over from the compare with the object's own number, so that a place counts 1/256 of a tile less for
; objects of a lower number.
; WAITS: no.
; Entry: a, whose high byte goes on; y = the script position. Exit: c = something is in the way, and its
; number is in scratch memory; y as it came; of a only the high byte means anything.
    %at($C05B95, $C05B95)
ObjectFindBlocker:
    stz.b other_object_high
    ldx.b current_object
    lda.w object_on_screen,x
    bne .L2
.L1:
    clc
    rts
.L2:
    lda.w object_move_switches,x
    bit.b #$02
    beq .L1
    sty.b script_position_kept
    lda.w object_facing,x
    asl a
    sta.b field_scratch_word
    rep #$20
    lda.w object_map_x,x
    sta.b field_scratch_count
    lda.w object_map_y,x
    sta.b field_scratch_row
    sep #$30
    lda.l script_object_count
    asl a
    tax
.L3:
    lda.w object_on_screen,x
    bne .L5
.L4:
    dex
    dex
    bne .L3
    rep #$10
    ldy.b script_position_kept
    clc
    rts
.L5:
    lda.w object_type,x
    bmi .L4
    cpx.b current_object
    beq .L4
    lda.w object_solidity,x
    bit.b #$01
    beq .L4
    stx.b other_object
    ldx.b field_scratch_word
    jsr.w (ObjectAheadTest,x)
    ldx.b other_object
    bcc .L4
    rep #$10
    ldy.b script_position_kept
    rts

; @routine C0:5BFA ObjectAheadUp
; WHAT IT DOES: The test for an object that faces up: is the other one less than a tile above it, and less
; than a tile to either side?
; HOW: Differences of the places in 256ths of a tile. A negative one is turned round without adding 1.
; WAITS: no.
; Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
; only the high byte means anything.
    %at($C05BFA, $C05BFA)
ObjectAheadUp:
    rep #$20
    ldx.b other_object
    lda.w object_map_y,x
    sbc.b field_scratch_row
    bpl ObjectNotAhead
    eor.w #$FFFF
    cmp.w #$0100
    bcs ObjectNotAhead
    lda.w object_map_x,x
    sbc.b field_scratch_count
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$0100
    bcs ObjectNotAhead
    sep #$20
    sec
    rts

; @routine C0:5C20 ObjectAheadDown
; WHAT IT DOES: The test for an object that faces down: is the other one less than a tile below it, and
; less than a tile to either side?
; HOW: As for facing up, with the difference the other way round.
; WAITS: no.
; Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
; only the high byte means anything.
    %at($C05C20, $C05C20)
ObjectAheadDown:
    rep #$20
    ldx.b other_object
    lda.w object_map_y,x
    sbc.b field_scratch_row
    bmi ObjectNotAhead
    cmp.w #$0100
    bcs ObjectNotAhead
    lda.w object_map_x,x
    sbc.b field_scratch_count
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$0100
    bcs ObjectNotAhead
    sep #$20
    sec
    rts

; @routine C0:5C43 ObjectNotAhead
; WHAT IT DOES: The answer "no" that the four tests share.
; HOW: Only sets the answer.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C05C43, $C05C43)
ObjectNotAhead:
    sep #$20
    clc
    rts

; @routine C0:5C47 ObjectAheadLeft
; WHAT IT DOES: The test for an object that faces left: is the other one less than a tile to the left of
; it, and less than a tile above or below?
; HOW: As for facing up, with columns and rows changed about.
; WAITS: no.
; Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
; only the high byte means anything.
    %at($C05C47, $C05C47)
ObjectAheadLeft:
    rep #$20
    ldx.b other_object
    lda.w object_map_x,x
    sbc.b field_scratch_count
    bpl ObjectNotAhead
    eor.w #$FFFF
    cmp.w #$0100
    bcs ObjectNotAhead
    lda.w object_map_y,x
    sbc.b field_scratch_row
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$0100
    bcs ObjectNotAhead
    sep #$20
    sec
    rts

; @routine C0:5C6D ObjectAheadRight
; WHAT IT DOES: The test for an object that faces right: is the other one less than a tile to the right of
; it, and less than a tile above or below?
; HOW: As for facing down, with columns and rows changed about.
; WAITS: no.
; Entry: c = the carry the subtraction starts with; both objects are in scratch memory. Exit: c = yes; of a
; only the high byte means anything.
    %at($C05C6D, $C05C6D)
ObjectAheadRight:
    rep #$20
    ldx.b other_object
    lda.w object_map_x,x
    sbc.b field_scratch_count
    bmi ObjectNotAhead
    cmp.w #$0100
    bcs ObjectNotAhead
    lda.w object_map_y,x
    sbc.b field_scratch_row
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$0100
    bcs ObjectNotAhead
    sep #$20
    sec
    rts

; The jump table of ObjectFindBlocker.
    %at($C05BF2, $C05BF2)
ObjectAheadTest:
    dw lo16(ObjectAheadUp)
    dw lo16(ObjectAheadDown)
    dw lo16(ObjectAheadLeft)
    dw lo16(ObjectAheadRight)
