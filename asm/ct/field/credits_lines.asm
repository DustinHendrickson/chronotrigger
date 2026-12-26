; Lines of large letters over the map, as the ending uses them for its credits, and the wipe of the third
; layer they are written on.

; @routine C0:274D FieldRunLetterLines
; WHAT IT DOES: One frame of the credits' work: wipes the letters' layer when a script asks for it, or
; writes one line of the text. Without either it watches that a chest's text is not left open when the
; chest has gone out of view.
; HOW: A wipe clears the tile map in work RAM and lets the vertical blank send it to one or both halves
; of the layer. A line is turned into tiles: the letters are 64 less than their codes, and blank and full
; stop have tiles of their own. A slash ends the line; at the end of the text the request is taken back
; and one row more is left free. If a chest's window is open and the chest is no longer inside the view,
; the window is made to roll up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0274D, $C0274D)
FieldRunLetterLines:
    lda.b field_state_switches
    bit.b #$1C
    bne .L3
    bit.b #$20
    bne .L1
    rts
.L1:
    lda.w view_left
    lsr a
    cmp.b chest_x
    bcs .L2
    lda.w view_right
    lsr a
    cmp.b chest_x
    bcc .L2
    lda.w view_top
    lsr a
    cmp.b chest_y
    bcs .L2
    lda.w view_bottom
    lsr a
    cmp.b chest_y
    bcc .L2
    rts
.L2:
    lda.b #$0D
    sta.b dialogue_step
    rts
.L3:
    bit.b #$10
    bne .L4
    and.b #$0C
    asl a
    tsb.b map_uploads_wanted
    jsr.w MapClearLayerBuffer
    lda.b #$0C
    trb.b field_state_switches
    rts
.L4:
    rep #$20
    phb
    ldx.w #$0000
    ldy.w #$D800
    lda.w #$001F
    mvn $7E,$D2
    ldx.w #$0000
    lda.w #$001F
    mvn $7E,$D2
    plb
    sep #$20
    ldx.w #$D800
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    ldx.w credits_text_at
.L5:
    lda.l staff_names,x
    bmi .L9
    cmp.b #$2F
    beq FieldPlaceLetterLine
    cmp.b #$2E
    beq .L6
    cmp.b #$20
    bne .L7
    lda.b #$00
    bra .L8
.L6:
    lda.b #$1B
    bra .L8
.L7:
    sec
    sbc.b #$40
.L8:
    sta.w WMDATA
    lda.b #$2C
    sta.w WMDATA
    inx
    bra .L5
.L9:
    lda.b #$10
    trb.b field_state_switches
    jsr.w FieldPlaceLetterLine
    inc.w credits_row
    rts

; @routine C0:27EB FieldPlaceLetterLine
; WHAT IT DOES: Works out where the line of letters goes on the screen and has the vertical blank send
; it.
; HOW: The column and row a script has set give the place in the layer's tile map. The size sent is 64
; bytes less twice the column, up to the right edge. The row goes on by one for the next line.
; WAITS: no.
; Entry: x: the offset of the character that ended the line; the text goes on behind it. Exit: nothing.
    %at($C027EB, $C027EB)
FieldPlaceLetterLine:
    inx
    stx.w credits_text_at
    lda.w credits_column
    rep #$20
    and.w #$001F
    sta.b field_scratch_word
    lda.w credits_row
    and.w #$003F
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_word
    clc
    adc.w #$7000
    sta.w credits_line_place
    lda.w #$0040
    sec
    sbc.b field_scratch_word
    sec
    sbc.b field_scratch_word
    sta.w credits_line_size
    sep #$20
    inc.w credits_row
    lda.b #$20
    tsb.b map_uploads_wanted
    rts
