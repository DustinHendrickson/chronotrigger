; The drawing order of the objects: a list for each row of the screen, so that who stands lower is drawn over
; who stands higher. An object knows the one before and the one after it in its row's list.

; @routine C0:A98A ObjectRowLeave
; WHAT IT DOES: Takes an object out of the list of its row.
; HOW: The one before it, or the head of the row if it is the first, is joined to the one after it. An object
; that is in no list is left as it is.
;   The one before is stored for the one after even where there is none. That falls on the state of the map's
; first object, which then counts as not on the screen.
; WAITS: no.
; Entry: the object handled; the high byte of a is only handed through. Exit: the high byte is the caller's,
; or the one after the object.
    %at($C0A98A, $C0A98A)
ObjectRowLeave:
    sep #$30
    ldx.b current_object
    lda.w object_row_state,x
    bmi .L3
    lda.w object_before_in_row,x
    bpl .L2
    lda.w object_screen_y,x
    lsr a
    and.b #$FE
    tay
    lda.w object_after_in_row,x
    sta.w row_first_object,y
    bmi .L1
    tay
    lda.b #$80
    sta.w object_before_in_row,y
.L1:
    sta.w object_after_in_row,x
    sta.w object_row_state,x
    rts
.L2:
    tay
    xba
    lda.w object_after_in_row,x
    sta.w object_after_in_row,y
    tay
    xba
    sta.w object_before_in_row,y
    lda.b #$80
    sta.w object_before_in_row,x
    sta.w object_after_in_row,x
    sta.w object_row_state,x
.L3:
    rts

; @routine C0:A9CD ObjectRowEnter
; WHAT IT DOES: Puts an object at the head of the list of the row it stands in.
; HOW: The one that was the head comes after it. An object that is in a list already is left as it is.
; WAITS: no.
; Entry: the object handled, with its place on the screen worked out. Exit: nothing.
    %at($C0A9CD, $C0A9CD)
ObjectRowEnter:
    sep #$30
    ldx.b current_object
    lda.w object_row_state,x
    bpl .L2
    lda.w object_screen_y,x
    lsr a
    and.b #$FE
    tay
    lda.w row_first_object,y
    bpl .L1
    txa
    sta.w row_first_object,y
    stz.w object_row_state,x
    lda.b #$80
    sta.w object_before_in_row,x
    sta.w object_after_in_row,x
    rts
.L1:
    sty.b field_scratch_c5
    tay
    txa
    sta.w object_before_in_row,y
    tya
    sta.w object_after_in_row,x
    ldy.b field_scratch_c5
    txa
    sta.w row_first_object,y
    stz.w object_row_state,x
.L2:
    rts

; @routine C0:B204 ObjectListsClear
; WHAT IT DOES: Empties the drawing lists: no row has an object and no object has a neighbour. It means to
; clear the objects' states as well.
; HOW: 32 bytes of $80 go through the work RAM port and are copied over the rest of the page in three steps.
; For the objects' states, two words are written to the port for each object. The port takes one byte only;
; the other falls on the register of the port's address and sets it back to the beginning of the page. So $FF
; goes to the second byte of the first object, and all that follows to its first byte, $FF and 0 in turn,
; which leaves 0 there.
; WAITS: no.
; Entry: the number of objects is known. Exit: nothing.
    %at($C0B204, $C0B204)
ObjectListsClear:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$0E00
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    ldx.w #$0010
    lda.b #$80
.L1:
    sta.b WMDATA
    sta.b WMDATA
    dex
    bne .L1
    ldy.w #$0E20
    ldx.w #$0E00
    rep #$20
    lda.w #$001F
    phb
    mvn $00,$00
    lda.w #$003F
    ldx.w #$0E00
    mvn $00,$00
    lda.w #$007F
    ldx.w #$0E00
    mvn $00,$00
    sep #$20
    plb
    ldx.w #$0F01
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    ldx.w #$00FF
    ldy.w #$0000
    lda.l script_object_count
.L2:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L2
    pld
    rts
