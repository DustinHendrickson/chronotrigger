; object_sprite_place.c: putting an object's sprites where the object stands.
; 
; Every object of the map has a list of sprites in work RAM, eight bytes
; each: x and y on the screen, the distances from the object they come from
; (x a word, y a byte), the tile and the look. A second list, laid out alike,
; holds the pose being made ready. An object is made of 4, 8, 12 or 24
; sprites. Here the distances become places on the screen, and a new pose is
; taken over once all of it is there.

; @routine C0:B701 ObjectSpritesUpdate
; WHAT IT DOES: Brings the current object's sprites up to date for this frame: takes over
; its new pose if that is complete, or moves the sprites it has to where it is now.
; HOW: The object's size says how many sprites it has: 4, 8, 12 or 24. A pose is made in
; one, two or three parts, one more part than its size number, counted in the low bits of
; the object's sprite state. When all are there the new list is taken and the room its
; tiles had in work RAM is given back; the state becomes $80, a list and no parts. Objects
; of 24 sprites have one pose and are only moved.
; WAITS: no.
; Entry: Y, whose high byte is handed on. Exit: carry set when there is nothing to draw
; yet; for 24 sprites it is the carry of ObjectMoveSprites24. Y as it was, or with its
; high byte 0 after a new pose.
    %at($C0B701, $C0B701)
ObjectSpritesUpdate:
    ldx.b current_object
    lda.w object_size,x
    and.b #$03
    beq .L2
    cmp.b #$01
    bne .L1
    bra .L6
.L1:
    cmp.b #$02
    bne .L16
    bra .L11
.L2:
    lda.w object_sprite_state,x
    bne .L3
    sec
    rts
.L3:
    bmi .L5
.L4:
    jsr.w ObjectShowPose4
    jsr.w ObjectTileRoomFree1
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    clc
    rts
.L5:
    and.b #$7F
    bne .L4
    jsr.w ObjectMoveSprites4
    clc
    rts
.L6:
    lda.w object_sprite_state,x
    bne .L8
.L7:
    sec
    rts
.L8:
    bmi .L10
    cmp.b #$02
    bcc .L7
.L9:
    jsr.w ObjectShowPose8
    jsr.w ObjectTileRoomFree2
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    clc
    rts
.L10:
    and.b #$7F
    cmp.b #$02
    bcs .L9
    jsr.w ObjectMoveSprites8
    clc
    rts
.L11:
    lda.w object_sprite_state,x
    bne .L13
.L12:
    sec
    rts
.L13:
    bmi .L15
    cmp.b #$03
    bcc .L12
.L14:
    jsr.w ObjectShowPose12
    jsr.w ObjectTileRoomFree3
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    clc
    rts
.L15:
    and.b #$7F
    cmp.b #$03
    bcs .L14
    jsr.w ObjectMoveSprites12
    clc
    rts
.L16:
    brl ObjectMoveSprites24

; @routine C0:B788 ObjectMoveSprites4
; WHAT IT DOES: Moves the four sprites of a small object to where the object is now.
; HOW: x is the object's place plus the sprite's distance; the ninth bits go to the byte
; that is later copied into the sprite table's end. A line that falls outside the picture
; is set to 224. With the object's line at 256 or more only sums that wrap to the last 32
; lines are shown; there the original moves five sprites, one too many, so the first one
; of the next list gets its line changed as well.
; WAITS: no.
; Entry: X the object. Exit: nothing.
    %at($C0B788, $C0B788)
ObjectMoveSprites4:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L13
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L3
    cmp.b #$E0
    bcs .L4
.L3:
    lda.b #$E0
.L4:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L5
    cmp.b #$E0
    bcs .L6
.L5:
    lda.b #$E0
.L6:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L7
    cmp.b #$E0
    bcs .L8
.L7:
    lda.b #$E0
.L8:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L9
    cmp.b #$E0
    bcs .L10
.L9:
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcc .L11
    cmp.b #$E0
    bcs .L12
.L11:
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+33,x
    sep #$20
    plb
    rts
.L13:
    lda.b field_scratch_c5
    bpl .L18
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L14
    cmp.b #$E0
    bcc .L14
    lda.b #$E0
.L14:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L15
    cmp.b #$E0
    bcc .L15
    lda.b #$E0
.L15:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L16
    cmp.b #$E0
    bcc .L16
    lda.b #$E0
.L16:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L17
    cmp.b #$E0
    bcc .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+25,x
    sep #$20
    plb
    rts
.L18:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L19
    cmp.b #$E0
    bcs .L19
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bpl .L21
    cmp.b #$E0
    bcs .L21
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bpl .L22
    cmp.b #$E0
    bcs .L22
    lda.b #$E0
.L22:
    sta.w shown_sprite_list+25,x
    sep #$20
    plb
    rts

; @routine C0:B8CA ObjectShowPose4
; WHAT IT DOES: Takes over the new pose of a small object, four sprites, at the place
; where the object is now.
; HOW: Like ObjectMoveSprites4, but the distances come from the pose made ready and are
; kept in the shown list; tiles and looks follow. With the object's line at 256 or more a
; fifth sprite, not part of the pose, has its line set too.
; WAITS: no.
; Entry: X the object. Exit: nothing.
    %at($C0B8CA, $C0B8CA)
ObjectShowPose4:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L13
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L3
    cmp.b #$E0
    bcs .L4
.L3:
    lda.b #$E0
.L4:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L5
    cmp.b #$E0
    bcs .L6
.L5:
    lda.b #$E0
.L6:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L7
    cmp.b #$E0
    bcs .L8
.L7:
    lda.b #$E0
.L8:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L9
    cmp.b #$E0
    bcs .L10
.L9:
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcc .L11
    cmp.b #$E0
    bcs .L12
.L11:
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+33,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    sep #$20
    plb
    rts
.L13:
    lda.b field_scratch_c5
    bpl .L18
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L14
    cmp.b #$E0
    bcc .L14
    lda.b #$E0
.L14:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L15
    cmp.b #$E0
    bcc .L15
    lda.b #$E0
.L15:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L16
    cmp.b #$E0
    bcc .L16
    lda.b #$E0
.L16:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L17
    cmp.b #$E0
    bcc .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+25,x
    bra .L23
.L18:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L19
    cmp.b #$E0
    bcs .L19
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bpl .L21
    cmp.b #$E0
    bcs .L21
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bpl .L22
    cmp.b #$E0
    bcs .L22
    lda.b #$E0
.L22:
    sta.w shown_sprite_list+25,x
.L23:
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    sep #$20
    plb
    rts

; @routine C0:BA65 ObjectMoveSprites8
; WHAT IT DOES: Moves the eight sprites of a middle sized object to where the object is.
; HOW: Two rows of four for x and the ninth bits, then all eight lines. With the object in
; the upper half of the screen only sprites above its own line can be taken for ones that
; left the picture at the top; those below it are always shown.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0BA65, $C0BA65)
ObjectMoveSprites8:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.b current_object
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0020
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L3:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L4
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L3
.L4:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2+1,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L5
    brl .L39
.L5:
    lda.b field_scratch_c5
    bpl .L14
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L6
    lda.b #$E0
.L6:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L7
    lda.b #$E0
.L7:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L8
    lda.b #$E0
.L8:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L9
    lda.b #$E0
.L9:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L10
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L11
    lda.b #$E0
.L11:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L12
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L13
    lda.b #$E0
.L13:
    sta.w shown_sprite_list+57,x
    sep #$20
    plb
    rts
.L14:
    lda.w shown_sprite_list+4,x
    bmi .L15
    clc
    adc.b field_scratch_c5
    bcc .L17
    bra .L16
.L15:
    clc
    adc.b field_scratch_c5
.L16:
    bpl .L17
    cmp.b #$E0
    bcs .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    bmi .L18
    clc
    adc.b field_scratch_c5
    bcc .L20
    bra .L19
.L18:
    clc
    adc.b field_scratch_c5
.L19:
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    bmi .L21
    clc
    adc.b field_scratch_c5
    bcc .L23
    bra .L22
.L21:
    clc
    adc.b field_scratch_c5
.L22:
    bpl .L23
    cmp.b #$E0
    bcs .L23
    lda.b #$E0
.L23:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    bmi .L24
    clc
    adc.b field_scratch_c5
    bcc .L26
    bra .L25
.L24:
    clc
    adc.b field_scratch_c5
.L25:
    bpl .L26
    cmp.b #$E0
    bcs .L26
    lda.b #$E0
.L26:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    bmi .L27
    clc
    adc.b field_scratch_c5
    bcc .L29
    bra .L28
.L27:
    clc
    adc.b field_scratch_c5
.L28:
    bpl .L29
    cmp.b #$E0
    bcs .L29
    lda.b #$E0
.L29:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    bmi .L30
    clc
    adc.b field_scratch_c5
    bcc .L32
    bra .L31
.L30:
    clc
    adc.b field_scratch_c5
.L31:
    bpl .L32
    cmp.b #$E0
    bcs .L32
    lda.b #$E0
.L32:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    bmi .L33
    clc
    adc.b field_scratch_c5
    bcc .L35
    bra .L34
.L33:
    clc
    adc.b field_scratch_c5
.L34:
    bpl .L35
    cmp.b #$E0
    bcs .L35
    lda.b #$E0
.L35:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    bmi .L36
    clc
    adc.b field_scratch_c5
    bcc .L38
    bra .L37
.L36:
    clc
    adc.b field_scratch_c5
.L37:
    bpl .L38
    cmp.b #$E0
    bcs .L38
    lda.b #$E0
.L38:
    sta.w shown_sprite_list+57,x
    sep #$20
    plb
    rts
.L39:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L40
    cmp.b #$E0
    bcs .L41
.L40:
    lda.b #$E0
.L41:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L42
    cmp.b #$E0
    bcs .L43
.L42:
    lda.b #$E0
.L43:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L44
    cmp.b #$E0
    bcs .L45
.L44:
    lda.b #$E0
.L45:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L46
    cmp.b #$E0
    bcs .L47
.L46:
    lda.b #$E0
.L47:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcc .L48
    cmp.b #$E0
    bcs .L49
.L48:
    lda.b #$E0
.L49:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bcc .L50
    cmp.b #$E0
    bcs .L51
.L50:
    lda.b #$E0
.L51:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bcc .L52
    cmp.b #$E0
    bcs .L53
.L52:
    lda.b #$E0
.L53:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bcc .L54
    cmp.b #$E0
    bcs .L55
.L54:
    lda.b #$E0
.L55:
    sta.w shown_sprite_list+57,x
    sep #$20
    plb
    rts

; @routine C0:BCDC ObjectShowPose8
; WHAT IT DOES: Takes over the new pose of a middle sized object, eight sprites, at the
; place where the object is now.
; HOW: Two rows of four for x and the ninth bits, then the lines, then tiles and looks,
; all from the pose made ready. The rule for the upper half of the screen is the one of
; the small objects, not that of ObjectMoveSprites8.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0BCDC, $C0BCDC)
ObjectShowPose8:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.b current_object
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0020
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L3:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L4
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L3
.L4:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2+1,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L5
    brl .L24
.L5:
    lda.b field_scratch_c5
    bmi .L6
    brl .L15
.L6:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L7
    lda.b #$E0
.L7:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L8
    lda.b #$E0
.L8:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L9
    lda.b #$E0
.L9:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L10
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L11
    lda.b #$E0
.L11:
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L12
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L13
    lda.b #$E0
.L13:
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    cmp.b #$E0
    bcc .L14
    lda.b #$E0
.L14:
    sta.w shown_sprite_list+57,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    sep #$20
    plb
    rts
.L15:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L16
    cmp.b #$E0
    bcs .L16
    lda.b #$E0
.L16:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bpl .L17
    cmp.b #$E0
    bcs .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bpl .L18
    cmp.b #$E0
    bcs .L18
    lda.b #$E0
.L18:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bpl .L19
    cmp.b #$E0
    bcs .L19
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bpl .L21
    cmp.b #$E0
    bcs .L21
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bpl .L22
    cmp.b #$E0
    bcs .L22
    lda.b #$E0
.L22:
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bpl .L23
    cmp.b #$E0
    bcs .L23
    lda.b #$E0
.L23:
    sta.w shown_sprite_list+57,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    sep #$20
    plb
    rts
.L24:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcc .L25
    cmp.b #$E0
    bcs .L26
.L25:
    lda.b #$E0
.L26:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcc .L27
    cmp.b #$E0
    bcs .L28
.L27:
    lda.b #$E0
.L28:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcc .L29
    cmp.b #$E0
    bcs .L30
.L29:
    lda.b #$E0
.L30:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcc .L31
    cmp.b #$E0
    bcs .L32
.L31:
    lda.b #$E0
.L32:
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcc .L33
    cmp.b #$E0
    bcs .L34
.L33:
    lda.b #$E0
.L34:
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bcc .L35
    cmp.b #$E0
    bcs .L36
.L35:
    lda.b #$E0
.L36:
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bcc .L37
    cmp.b #$E0
    bcs .L38
.L37:
    lda.b #$E0
.L38:
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bcc .L39
    cmp.b #$E0
    bcs .L40
.L39:
    lda.b #$E0
.L40:
    sta.w shown_sprite_list+57,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    sep #$20
    plb
    rts

; @routine C0:BFF2 ObjectMoveSprites12
; WHAT IT DOES: Moves the twelve sprites of a large object to where the object is now.
; HOW: Three rows of four for x and the ninth bits, then the lines. With the object in
; the lower half of the screen no line is changed; at line 256 or more only sums below
; 128 that did not wrap are shown.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0BFF2, $C0BFF2)
ObjectMoveSprites12:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.b current_object
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0020
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L3:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L4
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L3
.L4:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2+1,x
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0040
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L5:
    tax
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L6
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L5
.L6:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_3_4,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L7
    brl .L22
.L7:
    lda.b field_scratch_c5
    bmi .L8
    brl .L9
.L8:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+57,x
    lda.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+65,x
    lda.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+73,x
    lda.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+81,x
    lda.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+89,x
    plb
    rts
.L9:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L10
    cmp.b #$E0
    bcs .L10
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bpl .L11
    cmp.b #$E0
    bcs .L11
    lda.b #$E0
.L11:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bpl .L12
    cmp.b #$E0
    bcs .L12
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bpl .L13
    cmp.b #$E0
    bcs .L13
    lda.b #$E0
.L13:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bpl .L14
    cmp.b #$E0
    bcs .L14
    lda.b #$E0
.L14:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bpl .L15
    cmp.b #$E0
    bcs .L15
    lda.b #$E0
.L15:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bpl .L16
    cmp.b #$E0
    bcs .L16
    lda.b #$E0
.L16:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bpl .L17
    cmp.b #$E0
    bcs .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+57,x
    lda.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    bpl .L18
    cmp.b #$E0
    bcs .L18
    lda.b #$E0
.L18:
    sta.w shown_sprite_list+65,x
    lda.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    bpl .L19
    cmp.b #$E0
    bcs .L19
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+73,x
    lda.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+81,x
    lda.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    bpl .L21
    cmp.b #$E0
    bcs .L21
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+89,x
    plb
    rts
.L22:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcs .L23
    bpl .L24
.L23:
    lda.b #$E0
.L24:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcs .L25
    bpl .L26
.L25:
    lda.b #$E0
.L26:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcs .L27
    bpl .L28
.L27:
    lda.b #$E0
.L28:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcs .L29
    bpl .L30
.L29:
    lda.b #$E0
.L30:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcs .L31
    bpl .L32
.L31:
    lda.b #$E0
.L32:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bcs .L33
    bpl .L34
.L33:
    lda.b #$E0
.L34:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bcs .L35
    bpl .L36
.L35:
    lda.b #$E0
.L36:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bcs .L37
    bpl .L38
.L37:
    lda.b #$E0
.L38:
    sta.w shown_sprite_list+57,x
    lda.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    bcs .L39
    bpl .L40
.L39:
    lda.b #$E0
.L40:
    sta.w shown_sprite_list+65,x
    lda.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    bcs .L41
    bpl .L42
.L41:
    lda.b #$E0
.L42:
    sta.w shown_sprite_list+73,x
    lda.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    bcs .L43
    bpl .L44
.L43:
    lda.b #$E0
.L44:
    sta.w shown_sprite_list+81,x
    lda.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    bcs .L45
    bpl .L46
.L45:
    lda.b #$E0
.L46:
    sta.w shown_sprite_list+89,x
    plb
    rts

; @routine C0:C2BF ObjectShowPose12
; WHAT IT DOES: Takes over the new pose of a large object, twelve sprites, at the place
; where the object is now.
; HOW: Like ObjectMoveSprites12 with the distances of the pose made ready, then its tiles
; and looks.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0C2BF, $C0C2BF)
ObjectShowPose12:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.b current_object
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    stz.b field_scratch_e5
    lda.l bank0(object_sprite_list),x
    sta.b field_scratch_word
    clc
    adc.w #$0018
.L1:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b field_scratch_word
    beq .L2
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L1
.L2:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0020
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L3:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L4
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L3
.L4:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_1_2+1,x
    ldx.b field_scratch_word
    stz.b field_scratch_e5
    rep #$20
    lda.b field_scratch_word
    clc
    adc.w #$0040
    sta.b sprite_row_first
    clc
    adc.w #$0018
.L5:
    tax
    lda.w next_sprite_list+2,x
    sta.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    lda.b field_scratch_e5
    asl a
    asl a
    ora.b ninth_bit_now
    cpx.b sprite_row_first
    beq .L6
    sta.b field_scratch_e5
    rep #$20
    txa
    sec
    sbc.w #$0008
    bra .L5
.L6:
    ora.b #$AA
    ldx.b current_object
    sta.w sprite_bits_rows_3_4,x
    ldx.b field_scratch_word
    lda.b shown_lower_edge
    beq .L7
    brl .L22
.L7:
    lda.b field_scratch_c5
    bmi .L8
    brl .L9
.L8:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+57,x
    lda.w next_sprite_list+68,x
    sta.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+65,x
    lda.w next_sprite_list+76,x
    sta.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+73,x
    lda.w next_sprite_list+84,x
    sta.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+81,x
    lda.w next_sprite_list+92,x
    sta.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+89,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    lda.w next_sprite_list+70,x
    sta.w shown_sprite_list+70,x
    lda.w next_sprite_list+78,x
    sta.w shown_sprite_list+78,x
    lda.w next_sprite_list+86,x
    sta.w shown_sprite_list+86,x
    lda.w next_sprite_list+94,x
    sta.w shown_sprite_list+94,x
    sep #$20
    plb
    rts
.L9:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L10
    cmp.b #$E0
    bcs .L10
    lda.b #$E0
.L10:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bpl .L11
    cmp.b #$E0
    bcs .L11
    lda.b #$E0
.L11:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bpl .L12
    cmp.b #$E0
    bcs .L12
    lda.b #$E0
.L12:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bpl .L13
    cmp.b #$E0
    bcs .L13
    lda.b #$E0
.L13:
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bpl .L14
    cmp.b #$E0
    bcs .L14
    lda.b #$E0
.L14:
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bpl .L15
    cmp.b #$E0
    bcs .L15
    lda.b #$E0
.L15:
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bpl .L16
    cmp.b #$E0
    bcs .L16
    lda.b #$E0
.L16:
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bpl .L17
    cmp.b #$E0
    bcs .L17
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+57,x
    lda.w next_sprite_list+68,x
    sta.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    bpl .L18
    cmp.b #$E0
    bcs .L18
    lda.b #$E0
.L18:
    sta.w shown_sprite_list+65,x
    lda.w next_sprite_list+76,x
    sta.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    bpl .L19
    cmp.b #$E0
    bcs .L19
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+73,x
    lda.w next_sprite_list+84,x
    sta.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    bpl .L20
    cmp.b #$E0
    bcs .L20
    lda.b #$E0
.L20:
    sta.w shown_sprite_list+81,x
    lda.w next_sprite_list+92,x
    sta.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    bpl .L21
    cmp.b #$E0
    bcs .L21
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+89,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    lda.w next_sprite_list+70,x
    sta.w shown_sprite_list+70,x
    lda.w next_sprite_list+78,x
    sta.w shown_sprite_list+78,x
    lda.w next_sprite_list+86,x
    sta.w shown_sprite_list+86,x
    lda.w next_sprite_list+94,x
    sta.w shown_sprite_list+94,x
    sep #$20
    plb
    rts
.L22:
    lda.w next_sprite_list+4,x
    sta.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcs .L23
    bpl .L24
.L23:
    lda.b #$E0
.L24:
    sta.w shown_sprite_list+1,x
    lda.w next_sprite_list+12,x
    sta.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcs .L25
    bpl .L26
.L25:
    lda.b #$E0
.L26:
    sta.w shown_sprite_list+9,x
    lda.w next_sprite_list+20,x
    sta.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcs .L27
    bpl .L28
.L27:
    lda.b #$E0
.L28:
    sta.w shown_sprite_list+17,x
    lda.w next_sprite_list+28,x
    sta.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcs .L29
    bpl .L30
.L29:
    lda.b #$E0
.L30:
    sta.w shown_sprite_list+25,x
    lda.w next_sprite_list+36,x
    sta.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcs .L31
    bpl .L32
.L31:
    lda.b #$E0
.L32:
    sta.w shown_sprite_list+33,x
    lda.w next_sprite_list+44,x
    sta.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bcs .L33
    bpl .L34
.L33:
    lda.b #$E0
.L34:
    sta.w shown_sprite_list+41,x
    lda.w next_sprite_list+52,x
    sta.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bcs .L35
    bpl .L36
.L35:
    lda.b #$E0
.L36:
    sta.w shown_sprite_list+49,x
    lda.w next_sprite_list+60,x
    sta.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bcs .L37
    bpl .L38
.L37:
    lda.b #$E0
.L38:
    sta.w shown_sprite_list+57,x
    lda.w next_sprite_list+68,x
    sta.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    bcs .L39
    bpl .L40
.L39:
    lda.b #$E0
.L40:
    sta.w shown_sprite_list+65,x
    lda.w next_sprite_list+76,x
    sta.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    bcs .L41
    bpl .L42
.L41:
    lda.b #$E0
.L42:
    sta.w shown_sprite_list+73,x
    lda.w next_sprite_list+84,x
    sta.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    bcs .L43
    bpl .L44
.L43:
    lda.b #$E0
.L44:
    sta.w shown_sprite_list+81,x
    lda.w next_sprite_list+92,x
    sta.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    bcs .L45
    bpl .L46
.L45:
    lda.b #$E0
.L46:
    sta.w shown_sprite_list+89,x
    rep #$20
    lda.w next_sprite_list+6,x
    sta.w shown_sprite_list+6,x
    lda.w next_sprite_list+14,x
    sta.w shown_sprite_list+14,x
    lda.w next_sprite_list+22,x
    sta.w shown_sprite_list+22,x
    lda.w next_sprite_list+30,x
    sta.w shown_sprite_list+30,x
    lda.w next_sprite_list+38,x
    sta.w shown_sprite_list+38,x
    lda.w next_sprite_list+46,x
    sta.w shown_sprite_list+46,x
    lda.w next_sprite_list+54,x
    sta.w shown_sprite_list+54,x
    lda.w next_sprite_list+62,x
    sta.w shown_sprite_list+62,x
    lda.w next_sprite_list+70,x
    sta.w shown_sprite_list+70,x
    lda.w next_sprite_list+78,x
    sta.w shown_sprite_list+78,x
    lda.w next_sprite_list+86,x
    sta.w shown_sprite_list+86,x
    lda.w next_sprite_list+94,x
    sta.w shown_sprite_list+94,x
    sep #$20
    plb
    rts

; @routine C0:C6E7 ObjectPlaceFourAcross
; WHAT IT DOES: Sets x of four sprites of a very large object and gathers their ninth bits.
; HOW: From the first to the last; the first three ninth bits wait in work bytes, and all
; four are put together at the end, two bits a sprite, with the size bits set.
; WAITS: no.
; Entry: X the first sprite's offset in the list, the object's x in work RAM.
; Exit: A the byte for the end of the sprite table.
    %at($C0C6E7, $C0C6E7)
ObjectPlaceFourAcross:
    lda.w shown_sprite_list+2,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list,x
    xba
    and.b #$01
    sta.b field_scratch_e5
    rep #$20
    lda.w shown_sprite_list+10,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list+8,x
    xba
    and.b #$01
    sta.b ninth_bit_now
    rep #$20
    lda.w shown_sprite_list+18,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list+16,x
    xba
    and.b #$01
    sta.b sprite_row_first
    rep #$20
    lda.w shown_sprite_list+26,x
    clc
    adc.b field_scratch_c3
    sep #$20
    sta.w shown_sprite_list+24,x
    xba
    and.b #$01
    asl a
    asl a
    ora.b sprite_row_first
    asl a
    asl a
    ora.b ninth_bit_now
    asl a
    asl a
    ora.b field_scratch_e5
    ora.b #$AA
    rts

; @routine C0:C73A ObjectMoveSprites24
; WHAT IT DOES: Moves the twenty-four sprites of a very large object to where it is now.
; HOW: Six rows of four for x and the ninth bits, then the lines, by the rules of
; ObjectMoveSprites12.
; WAITS: no.
; Entry: the current object. Exit: carry, which the caller takes for "nothing to draw". It
; is what the last sum left: for an object at line 256 or more that of the last sprite's
; line, else that of the step past the last sprite, which is 0 for every real list.
    %at($C0C73A, $C0C73A)
ObjectMoveSprites24:
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.b current_object
    lda.l bank0(object_screen_y),x
    and.w #$01FF
    sta.b field_scratch_c5
    lda.l bank0(object_screen_x),x
    sta.b field_scratch_c3
    lda.l bank0(object_sprite_list),x
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_1_2,x
    ldx.b field_scratch_word
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_1_2+1,x
    ldx.b field_scratch_word
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_3_4,x
    ldx.b field_scratch_word
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_3_4+1,x
    ldx.b field_scratch_word
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_5_6,x
    ldx.b field_scratch_word
    rep #$20
    txa
    clc
    adc.w #$0020
    tax
    jsr.w ObjectPlaceFourAcross
    stx.b field_scratch_word
    ldx.b current_object
    sta.w sprite_bits_rows_5_6+1,x
    ldx.b current_object
    rep #$20
    lda.l bank0(object_sprite_list),x
    tax
    sep #$20
    lda.b shown_lower_edge
    beq .L1
    brl .L7
.L1:
    lda.b field_scratch_c5
    bmi .L2
    brl .L4
.L2:
    lda.b #$18
    sta.b field_scratch_counter
.L3:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    sta.w shown_sprite_list+1,x
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.b field_scratch_counter
    bne .L3
    plb
    rts
.L4:
    lda.b #$18
    sta.b field_scratch_counter
.L5:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bpl .L6
    cmp.b #$E0
    bcs .L6
    lda.b #$E0
.L6:
    sta.w shown_sprite_list+1,x
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    dec.b field_scratch_counter
    bne .L5
    plb
    rts
.L7:
    lda.w shown_sprite_list+4,x
    clc
    adc.b field_scratch_c5
    bcs .L8
    bpl .L9
.L8:
    lda.b #$E0
.L9:
    sta.w shown_sprite_list+1,x
    lda.w shown_sprite_list+12,x
    clc
    adc.b field_scratch_c5
    bcs .L10
    bpl .L11
.L10:
    lda.b #$E0
.L11:
    sta.w shown_sprite_list+9,x
    lda.w shown_sprite_list+20,x
    clc
    adc.b field_scratch_c5
    bcs .L12
    bpl .L13
.L12:
    lda.b #$E0
.L13:
    sta.w shown_sprite_list+17,x
    lda.w shown_sprite_list+28,x
    clc
    adc.b field_scratch_c5
    bcs .L14
    bpl .L15
.L14:
    lda.b #$E0
.L15:
    sta.w shown_sprite_list+25,x
    lda.w shown_sprite_list+36,x
    clc
    adc.b field_scratch_c5
    bcs .L16
    bpl .L17
.L16:
    lda.b #$E0
.L17:
    sta.w shown_sprite_list+33,x
    lda.w shown_sprite_list+44,x
    clc
    adc.b field_scratch_c5
    bcs .L18
    bpl .L19
.L18:
    lda.b #$E0
.L19:
    sta.w shown_sprite_list+41,x
    lda.w shown_sprite_list+52,x
    clc
    adc.b field_scratch_c5
    bcs .L20
    bpl .L21
.L20:
    lda.b #$E0
.L21:
    sta.w shown_sprite_list+49,x
    lda.w shown_sprite_list+60,x
    clc
    adc.b field_scratch_c5
    bcs .L22
    bpl .L23
.L22:
    lda.b #$E0
.L23:
    sta.w shown_sprite_list+57,x
    lda.w shown_sprite_list+68,x
    clc
    adc.b field_scratch_c5
    bcs .L24
    bpl .L25
.L24:
    lda.b #$E0
.L25:
    sta.w shown_sprite_list+65,x
    lda.w shown_sprite_list+76,x
    clc
    adc.b field_scratch_c5
    bcs .L26
    bpl .L27
.L26:
    lda.b #$E0
.L27:
    sta.w shown_sprite_list+73,x
    lda.w shown_sprite_list+84,x
    clc
    adc.b field_scratch_c5
    bcs .L28
    bpl .L29
.L28:
    lda.b #$E0
.L29:
    sta.w shown_sprite_list+81,x
    lda.w shown_sprite_list+92,x
    clc
    adc.b field_scratch_c5
    bcs .L30
    bpl .L31
.L30:
    lda.b #$E0
.L31:
    sta.w shown_sprite_list+89,x
    lda.w shown_sprite_list+100,x
    clc
    adc.b field_scratch_c5
    bcs .L32
    bpl .L33
.L32:
    lda.b #$E0
.L33:
    sta.w shown_sprite_list+97,x
    lda.w shown_sprite_list+108,x
    clc
    adc.b field_scratch_c5
    bcs .L34
    bpl .L35
.L34:
    lda.b #$E0
.L35:
    sta.w shown_sprite_list+105,x
    lda.w shown_sprite_list+116,x
    clc
    adc.b field_scratch_c5
    bcs .L36
    bpl .L37
.L36:
    lda.b #$E0
.L37:
    sta.w shown_sprite_list+113,x
    lda.w shown_sprite_list+124,x
    clc
    adc.b field_scratch_c5
    bcs .L38
    bpl .L39
.L38:
    lda.b #$E0
.L39:
    sta.w shown_sprite_list+121,x
    lda.w shown_sprite_list+132,x
    clc
    adc.b field_scratch_c5
    bcs .L40
    bpl .L41
.L40:
    lda.b #$E0
.L41:
    sta.w shown_sprite_list+129,x
    lda.w shown_sprite_list+140,x
    clc
    adc.b field_scratch_c5
    bcs .L42
    bpl .L43
.L42:
    lda.b #$E0
.L43:
    sta.w shown_sprite_list+137,x
    lda.w shown_sprite_list+148,x
    clc
    adc.b field_scratch_c5
    bcs .L44
    bpl .L45
.L44:
    lda.b #$E0
.L45:
    sta.w shown_sprite_list+145,x
    lda.w shown_sprite_list+156,x
    clc
    adc.b field_scratch_c5
    bcs .L46
    bpl .L47
.L46:
    lda.b #$E0
.L47:
    sta.w shown_sprite_list+153,x
    lda.w shown_sprite_list+164,x
    clc
    adc.b field_scratch_c5
    bcs .L48
    bpl .L49
.L48:
    lda.b #$E0
.L49:
    sta.w shown_sprite_list+161,x
    lda.w shown_sprite_list+172,x
    clc
    adc.b field_scratch_c5
    bcs .L50
    bpl .L51
.L50:
    lda.b #$E0
.L51:
    sta.w shown_sprite_list+169,x
    lda.w shown_sprite_list+180,x
    clc
    adc.b field_scratch_c5
    bcs .L52
    bpl .L53
.L52:
    lda.b #$E0
.L53:
    sta.w shown_sprite_list+177,x
    lda.w shown_sprite_list+188,x
    clc
    adc.b field_scratch_c5
    bcs .L54
    bpl .L55
.L54:
    lda.b #$E0
.L55:
    sta.w shown_sprite_list+185,x
    plb
    rts
