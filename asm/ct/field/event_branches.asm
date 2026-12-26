; Event commands that jump in the script, always or if a comparison does not hold. A jump's distance is one
; byte, counted from that byte itself. The variables are 256 words that scripts use as they like.

; @routine C0:62B5 EventJumpForward
; WHAT IT DOES: Event command $10: jumps ahead in the script.
; HOW: The distance is counted from the byte that holds it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C062B5, $C062B5)
EventJumpForward:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word

; @routine C0:62C6 EventGoOnAt
; WHAT IT DOES: Goes on with the script at a position worked out.
; HOW: Shared end of the two plain jumps.
; WAITS: no.
; Entry: a = the position. Exit: x = the same; c = true.
    %at($C062C6, $C062C6)
EventGoOnAt:
    tax
    sep #$20
    sec
    rts

; @routine C0:62CB EventJumpBack
; WHAT IT DOES: Event command $11: jumps back in the script.
; HOW: The distance is counted from the byte that holds it.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C062CB, $C062CB)
EventJumpBack:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    sec
    sbc.b field_scratch_word
    bra EventGoOnAt

; @routine C0:62DE EventIfByte
; WHAT IT DOES: Event command $12: goes on if a variable's low byte compares with a number in the way asked
; for; jumps if not.
; HOW: Variable, number, way of comparing, distance. Both values go to scratch memory for the comparison.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C062DE, $C062DE)
EventIfByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_count
    inx
    lda.l script_data,x
    inx
    stx.b field_scratch_c3
    asl a
    sep #$10
    tax
    jsr.w (EventCompareBytes,x)
    bcs EventJumpUnless
    rep #$10
    ldx.b field_scratch_c3
    inx
    sec
    rts

; @routine C0:6313 EventIfWord
; WHAT IT DOES: Event command $13: goes on if a variable compares with a 16-bit number in the way asked
; for; jumps if not.
; HOW: Variable, number, way of comparing, distance.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06313, $C06313)
EventIfWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_count
    inx
    inx
    sep #$20
    lda.l script_data,x
    inx
    stx.b field_scratch_c3
    asl a
    sep #$10
    tax
    jsr.w (EventCompareWords,x)
    bcs EventJumpUnless
    rep #$10
    ldx.b field_scratch_c3
    inx
    sec
    rts

; @routine C0:6349 EventJumpUnless
; WHAT IT DOES: Takes the jump of a comparison that does not hold.
; HOW: The distance is counted from the byte that holds it, whose position the comparison left in scratch
; memory.
; WAITS: no.
; Entry: nothing. Exit: x = the position to go on at; c = true.
    %at($C06349, $C06349)
EventJumpUnless:
    rep #$10
    ldx.b field_scratch_c3
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:6361 EventIfVariableByte
; WHAT IT DOES: Event command $14: goes on if the low bytes of two variables compare in the way asked for;
; jumps if not.
; HOW: Two variables, way of comparing, distance.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C06361, $C06361)
EventIfVariableByte:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b field_scratch_count
    iny
    tyx
    lda.l script_data,x
    inx
    stx.b field_scratch_c3
    asl a
    sep #$10
    tax
    jsr.w (EventCompareBytes,x)
    bcs EventJumpUnless
    rep #$10
    ldx.b field_scratch_c3
    inx
    sec
    rts

; @routine C0:63A4 EventIfVariableWord
; WHAT IT DOES: Event command $15: goes on if two variables compare in the way asked for; jumps if not.
; HOW: Two variables, way of comparing, distance.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte of
; the last position that register held; c = true.
    %at($C063A4, $C063A4)
EventIfVariableWord:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b field_scratch_count
    iny
    tyx
    sep #$20
    lda.l script_data,x
    inx
    stx.b field_scratch_c3
    asl a
    sep #$10
    tax
    jsr.w (EventCompareWords,x)
    bcc .L1
    brl EventJumpUnless
.L1:
    rep #$10
    ldx.b field_scratch_c3
    inx
    sec
    rts

; @routine C0:63E6 EventIfFlags
; WHAT IT DOES: Event command $16: goes on if a byte of the story's flags compares with a number in the way
; asked for; jumps if not.
; HOW: Number of the byte, number to compare with, way of comparing, distance. The way's top bit picks the
; second 256 bytes of flags. The byte's number is replaced in scratch memory by the byte.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C063E6, $C063E6)
EventIfFlags:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    inx
    lda.l script_data,x
    sta.b field_scratch_count
    inx
    lda.l script_data,x
    bpl .L1
    inx
    stx.b field_scratch_c3
    and.b #$7F
    sta.b field_scratch_row
    lda.b field_scratch_word
    rep #$20
    and.w #$00FF
    ora.w #$0100
    tax
    sep #$20
    lda.l story_progress,x
    sta.b field_scratch_word
    bra .L2
.L1:
    inx
    stx.b field_scratch_c3
    sta.b field_scratch_row
    lda.b field_scratch_word
    rep #$20
    and.w #$00FF
    tax
    sep #$20
    lda.l story_progress,x
    sta.b field_scratch_word
.L2:
    lda.b field_scratch_row
    asl a
    sep #$10
    tax
    jsr.w (EventCompareBytes,x)
    bcc .L3
    brl EventJumpUnless
.L3:
    rep #$10
    ldx.b field_scratch_c3
    inx
    sec
    rts

; @routine C0:6442 EventIfStoryBefore
; WHAT IT DOES: Event command $18: goes on if the story has not yet come to a point; jumps if it has.
; HOW: The story's progress is the first byte of the flags. Point, distance.
; WAITS: no.
; Entry: y = the script position of the command. Exit: x = the position to go on at; y = the low byte it
; was read with; c = true.
    %at($C06442, $C06442)
EventIfStoryBefore:
    iny
    tyx
    lda.l story_progress
    cmp.l script_data,x
    bcs .L1
    inx
    inx
    sec
    rts
.L1:
    inx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; The jump table of EventIfByte.
    %at($C06467, $C06467)
EventCompareBytes:
    dw lo16(EventCompareByteEqual)
    dw lo16(EventCompareByteNotEqual)
    dw lo16(EventCompareByteGreater)
    dw lo16(EventCompareByteLess)
    dw lo16(EventCompareByteAtLeast)
    dw lo16(EventCompareByteAtMost)
    dw lo16(EventCompareByteAnyBit)
    dw lo16(EventCompareByteEitherBit)

; The jump table of EventIfWord.
    %at($C06477, $C06477)
EventCompareWords:
    dw lo16(EventCompareWordEqual)
    dw lo16(EventCompareWordNotEqual)
    dw lo16(EventCompareWordGreater)
    dw lo16(EventCompareWordLess)
    dw lo16(EventCompareWordAtLeast)
    dw lo16(EventCompareWordAtMost)
    dw lo16(EventCompareWordAnyBit)
    dw lo16(EventCompareWordEitherBit)
