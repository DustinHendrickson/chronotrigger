; The world map's sprites: the list of pictures to show in a frame, sorted, and laid out for the hardware.

; @routine C2:0B53 WorldShowPicture
; WHAT IT DOES: Adds the current object's picture to those shown in this frame, at its
; place in the order from front to back.
; HOW: Takes the first record from the free list and fills it from the object. What stands
; lower on the map comes first, so it covers what stands behind it. An object with the
; "in front" flag goes before all those without it, one with the "unsorted" bit in its tile
; word goes to the very end. If more than 64 are asked for, the free list's own head is
; taken for a record.
; WAITS: no.
; Entry: the object's slot at $4E, the picture's address at $55 (24 bits). Exit: nothing.
    %at($C20B53, $C20B53)
WorldShowPicture:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldy.w #$B504
    ldx.w world_object_state,y
    ldy.w world_argument_1,x
    lda.w world_object_state,x
    sta.w world_object_state,y
    tay
    lda.w world_argument_1,x
    sta.w world_argument_1,y
    ldy.b world_current_object
    lda.w world_object_x,y
    sta.w world_sprite_x_or_work_word,x
    lda.w world_object_y,y
    sta.w world_try_y,x
    lda.b world_picture
    sta.w world_object_animation,x
    lda.w world_object_tiles,y
    sta.w world_object_script_bank,x
    sep #$20
    lda.b world_picture+2
    sta.w world_object_animation_bank,x
    lda.w world_object_look,y
    sta.w world_look_x,x
    ldy.w #$B500
    lda.w world_look_x,x
    bit.b #$01
    beq .L2
    rep #$20
.L1:
    lda.w world_object_state,y
    tay
    cpy.w #$B500
    beq .L4
    lda.w world_look_x,y
    bit.w #$0001
    bne .L1
    bra .L4
.L2:
    lda.w world_look_y_or_script_wait,x
    rep #$20
    bmi .L4
.L3:
    lda.w world_object_state,y
    tay
    cpy.w #$B500
    beq .L4
    lda.w world_look_x,y
    bit.w #$0001
    bne .L3
    lda.w world_try_y,x
    cmp.w world_try_y,y
    beq .L3
    bcc .L3
.L4:
    lda.w world_argument_1,y
    tay
    lda.w world_object_state,y
    sta.w world_object_state,x
    txa
    sta.w world_object_state,y
    ldy.w world_object_state,x
    lda.w world_argument_1,y
    sta.w world_argument_1,x
    txa
    sta.w world_argument_1,y
    plb
    rts

; @routine C2:0BF6 WorldPrepareSpriteLinks
; WHAT IT DOES: Writes the table of links that makes 64 sprite records one free ring.
; HOW: Four bytes a record: the one before it and the one after it, the ends being the
; free list's head. It is done once; every frame copies the table into the records.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20BF6, $C20BF6)
WorldPrepareSpriteLinks:
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$B400
    lda.w #$B504
    sta.w world_argument_1,x
    inx
    inx
    inx
    inx
    lda.w #$B000
    sta.b world_look_x
    ldy.w #$003F
.L1:
    lda.b world_look_x
    sta.w world_argument_1,x
    inx
    inx
    inx
    inx
    clc
    lda.b world_look_x
    adc.w #$0010
    sta.b world_look_x
    dey
    bne .L1
    ldx.w #$B402
    lda.w #$B010
    sta.b world_look_x
    ldy.w #$003F
.L2:
    lda.b world_look_x
    sta.w world_argument_1,x
    inx
    inx
    inx
    inx
    clc
    lda.b world_look_x
    adc.w #$0010
    sta.b world_look_x
    dey
    bne .L2
    lda.w #$B504
    sta.w world_argument_1,x
    plb
    rts

; @routine C2:0C4D WorldFreeSprites
; WHAT IT DOES: Empties the list of pictures to show, at the start of a frame.
; HOW: The list's head points to itself, and all 64 records get their fresh links and with
; them are one free ring again. The original does eight records a turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20C4D, $C20C4D)
WorldFreeSprites:
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$B500
    txa
    sta.w world_argument_1,x
    sta.w world_object_state,x
    ldx.w #$B504
    lda.w #$B3F0
    sta.w world_argument_1,x
    lda.w #$B000
    sta.w world_object_state,x
    ldx.w #$B400
    ldy.w #$B000
    lda.w #$0008
    sta.b world_look_x
.L1:
    lda.w world_argument_1,x
    sta.w world_argument_1,y
    lda.w world_object_state,x
    sta.w world_object_state,y
    lda.w world_sprite_x_or_work_word,x
    sta.w world_object_tiles,y
    lda.w world_try_y,x
    sta.w world_object_x_fraction,y
    lda.w world_look_x,x
    sta.w world_object_y_speed,y
    lda.w world_look_y_or_script_wait,x
    sta.w world_object_tiles_above,y
    lda.w world_other_x,x
    sta.w world_object_y_distance,y
    lda.w world_other_y_or_animation_wait,x
    sta.w world_matrix_d_or_command_state,y
    lda.w world_object_tiles,x
    sta.w world_window_logic_sprites,y
    lda.w world_object_x_fraction,x
    sta.w world_sub_screen,y
    lda.w world_object_x,x
    sta.w world_object_routine,y
    lda.w world_object_y_fraction,x
    sta.w world_picture_step,y
    lda.w world_object_y,x
    sta.w world_transfers,y
    lda.w world_object_x_speed_fraction,x
    sta.w world_transfers+2,y
    lda.w world_object_x_speed,x
    sta.w world_transfers+16,y
    lda.w world_object_y_speed_fraction,x
    sta.w world_transfers+18,y
    txa
    clc
    adc.w #$0020
    tax
    tya
    clc
    adc.w #$0080
    tay
    dec.b world_look_x
    bne .L1
    plb
    rts

; @routine C2:0CEA WorldLayOutSprites
; WHAT IT DOES: Turns the frame's sorted pictures into the list the sprite hardware reads.
; HOW: Goes along the ring of pictures, front first; the record worked on is kept at $10.
; WAITS: no.
; Entry: the next free hardware sprite at $4D. Exit: nothing.
    %at($C20CEA, $C20CEA)
WorldLayOutSprites:
    phb
    lda.b #$7E
    pha
    plb
    ldy.w #$B500
    ldx.w world_object_state,y
.L1:
    cpx.w #$B500
    beq .L2
    stx.b world_object_tiles
    jsr.w WorldLayOutPicture
    ldy.b world_object_tiles
    ldx.w world_object_state,y
    bra .L1
.L2:
    plb
    rts

; @routine C2:0D08 WorldLayOutPicture
; WHAT IT DOES: Writes the hardware sprites of one picture: all its parts that can be seen.
; HOW: A picture is a count and, for each part, four bytes: x and y from the object's place
; (signed), and the tile word. The object's own tile word is added to that and its colours
; and layer set. If the object stands on the map, the scroll is taken off its place first,
; the short way round the map. Parts more than a sprite's width outside the picture are left
; out. The y word is written over the high byte of x, so the two bytes the hardware wants
; stand side by side; the ninth bit of x is kept apart at $05. There is no check for more
; than 128 sprites: the numbers start again at 0, but the size bits then go on past the
; table's end.
; WAITS: no.
; Entry: x, the picture's record; the next free hardware sprite at $4D. Exit: nothing.
    %at($C20D08, $C20D08)
WorldLayOutPicture:
    ldy.w world_object_animation,x
    sty.b world_picture
    lda.w world_object_animation_bank,x
    sta.b world_picture+2
    lda.b [world_picture]
    sta.b world_argument_1
    stz.b world_argument_2
    ldy.w #$0000
    lda.w world_look_y_or_script_wait,x
    bit.b #$40
    beq .L1
    iny
.L1:
    sty.b world_tile_kinds_pointer
    rep #$20
    inc.b world_picture
    lda.w world_look_x,x
    xba
    and.w #$3E00
    sta.b world_object_state
    lda.w world_object_script_bank,x
    and.w #$3FFF
    sta.b world_try_y
    lda.w world_sprite_x_or_work_word,x
    sta.b world_other_x
    lda.w world_try_y,x
    sta.b world_other_y_or_animation_wait
    lda.w world_look_x,x
    bit.w #$0080
    beq .L6
    sec
    lda.b world_other_x
    sbc.b world_object_tiles_above
    bpl .L2
    cmp.w #$FD00
    bcs .L3
    adc.w #$0600
    bra .L3
.L2:
    cmp.w #$0300
    bcc .L3
    sbc.w #$0600
.L3:
    sta.b world_other_x
    sec
    lda.b world_other_y_or_animation_wait
    sbc.b world_object_way
    bpl .L4
    cmp.w #$FE00
    bcs .L5
    adc.w #$0400
    bra .L5
.L4:
    cmp.w #$0200
    bcc .L5
    sbc.w #$0400
.L5:
    sta.b world_other_y_or_animation_wait
.L6:
    lda.b [world_picture]
    and.w #$00FF
    bit.w #$0080
    beq .L7
    ora.w #$FF00
.L7:
    clc
    adc.b world_other_x
    sta.b world_look_x
    sta.b world_sprite_x_or_work_word
    clc
    adc.w #$000F
    cmp.w #$010F
    bcs .L9
    ldy.w #$0001
    lda.b [world_picture],y
    and.w #$00FF
    bit.w #$0080
    beq .L8
    ora.w #$FF00
.L8:
    clc
    adc.b world_other_y_or_animation_wait
    sta.b world_object_script_bank
    clc
    adc.w #$000F
    cmp.w #$00EF
    bcs .L9
    iny
    lda.b [world_picture],y
    clc
    adc.b world_try_y
    ora.b world_object_state
    tay
    lda.b world_sprites_used
    and.w #$007F
    asl a
    asl a
    tax
    lda.b world_look_x
    sta.w sprite_table,x
    tya
    sta.w sprite_table+2,x
    sep #$30
    lda.b world_tile_kinds_pointer
    sta.b world_object_y_fraction
    lda.b world_sprites_used
    and.b #$03
    lsr.b world_object_y_fraction
    rol a
    lsr.b world_try_x
    rol a
    tax
    lda.b world_sprites_used
    lsr a
    lsr a
    tay
    lda.l world_sprite_high_bits,x
    ora.w sprite_high_table,y
    sta.w sprite_high_table,y
    rep #$30
    inc.b world_sprites_used
.L9:
    clc
    lda.b world_picture
    adc.w #$0004
    sta.b world_picture
    dec.b world_argument_1
    beq .L10
    jmp.w .L6
.L10:
    sep #$20
    rts
