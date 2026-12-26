; Far routines world scripts call to move and place their objects, and the test for places where the
; Epoch may not come down.

; @routine C6:E2B5 WorldLayer3DriftFaster
; WHAT IT DOES: Scrolls layer 3 by the running object's speed, along with the party's steps, and makes the
; object faster.
; HOW: The object's places across and down only lend their fractions; the whole dots go into the layer's
; scroll. The dots the map moved are added and taken as used. Then the speed grows by $0DDB
; parts of 65536 across and by $0800 down.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, set if the speed down ran over.
    %at($C6E2B5, $C6E2B5)
WorldLayer3DriftFaster:
    rep #$20
    ldx.b world_current_object
    clc
    lda.w world_object_x_fraction,x
    adc.w world_object_x_speed_fraction,x
    sta.w world_object_x_fraction,x
    lda.b world_object_member_or_tiles
    adc.w world_object_x_speed,x
    sta.b world_object_member_or_tiles
    clc
    lda.w world_object_y_fraction,x
    adc.w world_object_y_speed_fraction,x
    sta.w world_object_y_fraction,x
    lda.b world_object_target_x
    adc.w world_object_y_speed,x
    sta.b world_object_target_x
    lda.b world_object_member_or_tiles
    clc
    adc.w world_moved_x
    sta.b world_object_member_or_tiles
    lda.b world_object_target_x
    clc
    adc.w world_moved_y
    sta.b world_object_target_x
    stz.w world_moved_x
    stz.w world_moved_y
    clc
    lda.w world_object_x_speed_fraction,x
    adc.w #$0DDB
    sta.w world_object_x_speed_fraction,x
    lda.w world_object_x_speed,x
    adc.w #$0000
    sta.w world_object_x_speed,x
    clc
    lda.w world_object_y_speed_fraction,x
    adc.w #$0800
    sta.w world_object_y_speed_fraction,x
    lda.w world_object_y_speed,x
    adc.w #$0000
    sta.w world_object_y_speed,x
    rtl

; @routine C6:E583 WorldShakeLayer2
; WHAT IT DOES: Moves layer 2 up or down by two dots, by whether the running object's first own byte is
; even or odd. Nothing is known to call it.
; HOW: The low byte of the layer's downward scroll is counted twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E583, $C6E583)
WorldShakeLayer2:
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    lsr a
    bcs .L1
    inc.b world_object_way
    inc.b world_object_way
    rtl
.L1:
    dec.b world_object_way
    dec.b world_object_way
    rtl

; @routine C6:E694 WorldPlaceByChanceInView
; WHAT IT DOES: Puts the running object somewhere by chance in a middle part of the screen's width.
; HOW: Two chance bytes give 0 to 127 dots to the right of a line 64 dots from the screen's left edge,
; and 0 to 63 dots below line 96 of the world.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry clear.
    %at($C6E694, $C6E694)
WorldPlaceByChanceInView:
    sep #$30
    ldx.w world_chance_place
    lda.l random_numbers,x
    and.b #$7F
    sta.b world_look_x
    inx
    lda.l random_numbers,x
    and.b #$3F
    sta.b world_look_y_or_script_wait
    inx
    stx.w world_chance_place
    rep #$10
    stz.b world_object_script_bank
    stz.b world_object_animation
    ldx.b world_current_object
    rep #$20
    lda.b world_layer2_column
    asl a
    asl a
    asl a
    adc.b world_look_x
    clc
    adc.w #$0040
    sta.w world_object_x,x
    lda.w #$0060
    clc
    adc.b world_look_y_or_script_wait
    sta.w world_object_y,x
    rtl

; @routine C6:E6D0 WorldScatterByChance
; WHAT IT DOES: Moves the running object by chance in any direction, up to 31 dots far. Nothing is known to
; call it.
; HOW: One chance byte is the angle, 256 to the circle, the other the distance of 0 to 63. Cosine and sine
; reach 128, so half the distance is what comes out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E6D0, $C6E6D0)
WorldScatterByChance:
    sep #$30
    ldx.w world_chance_place
    lda.l random_numbers,x
    sta.b world_look_x
    stz.b world_object_script_bank
    inx
    lda.l random_numbers,x
    and.b #$3F
    sta.b world_look_y_or_script_wait
    inx
    stx.w world_chance_place
    rep #$30
    lda.b world_look_x
    jsl WorldCosine
    tax
    php
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sep #$20
    sta.w WRMPYA
    lda.b world_look_y_or_script_wait
    sta.w WRMPYB
    rep #$20
    ldx.b world_current_object
    lda.w RDMPYL
    xba
    and.w #$00FF
    plp
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    clc
    adc.w world_object_x,x
    sta.w world_object_x,x
    lda.b world_look_x
    jsl WorldSine
    tax
    php
    sep #$20
    bpl .L3
    eor.b #$FF
    inc a
.L3:
    sta.w WRMPYA
    lda.b world_look_y_or_script_wait
    sta.w WRMPYB
    rep #$20
    ldx.b world_current_object
    lda.w RDMPYL
    xba
    and.w #$00FF
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    clc
    adc.w world_object_y,x
    sta.w world_object_y,x
    rtl

; @routine C6:E74E WorldWhereToBox
; WHAT IT DOES: Says on which sides of a box a tile of the map lies.
; HOW: The column is compared with the box's left and right end, the row with its top and
; bottom. The left and the top end belong to the box, the right and the bottom one do not.
; WAITS: no.
; Entry: column and row at $00 and $01; the box's top, bottom, left and right at $02 to $05. Exit: $06 has
; bit 0 set left of the box, bit 1 right of it, bit 2 above and bit 3 below; 0 inside.
    %at($C6E74E, $C6E74E)
WorldWhereToBox:
    sep #$20
    stz.b world_try_y
    lda.b world_argument_1
    cmp.b world_sprite_x_or_work_word
    bcs .L1
    lda.b #$01
    sta.b world_try_y
    bra .L2
.L1:
    cmp.b world_try_x
    bcc .L2
    lda.b #$02
    sta.b world_try_y
.L2:
    lda.b world_argument_2
    cmp.b world_object_state
    bcs .L3
    lda.b world_try_y
    ora.b #$04
    sta.b world_try_y
    bra .L4
.L3:
    cmp.b world_object_frames
    bcc .L4
    lda.b world_try_y
    ora.b #$08
    sta.b world_try_y
.L4:
    rtl

; @routine C6:E77F WorldSpeedUpBySlot
; WHAT IT DOES: Makes the running object faster downwards by what it carries itself.
; HOW: Its own bytes 0 to 3 are a fraction and a whole number that are added to its speed.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, set if the speed ran over.
    %at($C6E77F, $C6E77F)
WorldSpeedUpBySlot:
    rep #$20
    ldx.b world_current_object
    clc
    lda.w world_object_y_speed_fraction,x
    adc.w world_object_tiles_above,x
    sta.w world_object_y_speed_fraction,x
    lda.w world_object_y_speed,x
    adc.w world_object_member_or_tiles,x
    sta.w world_object_y_speed,x
    rtl

; @routine C6:E797 WorldEpochMayNotLand
; WHAT IT DOES: Tells whether the Epoch is over a part of the world where it may not come down.
; HOW: Its place is turned into tiles; the world's number picks the test for the one box the world has.
; WAITS: no.
; Entry: the running object is the Epoch. Exit: carry set in the box.
    %at($C6E797, $C6E797)
WorldEpochMayNotLand:
    rep #$20
    ldy.b world_current_object
    lda.w world_object_x,y
    lsr a
    lsr a
    lsr a
    sta.b world_argument_1
    lda.w world_object_y,y
    lsr a
    lsr a
    lsr a
    sta.b world_argument_2
    lda.w place_number
    sec
    sbc.w #$01F0
    asl a
    tax
    tdc
    sep #$20
    jmp.w (WorldNoLandingTest,x)

; @routine C6:E7CA WorldNoLandingWorld0
; WHAT IT DOES: The test for the world numbered $01F0.
; HOW: The box takes the columns $41 to $71 and the rows $64 to $7E.
; WAITS: no.
; Entry: the tile at $00 and $01. Exit: carry set in the box.
    %at($C6E7CA, $C6E7CA)
WorldNoLandingWorld0:
    ldx.w #$7F64
    ldy.w #$7241
    bra WorldIsInBox

; @routine C6:E7D2 WorldNoLandingWorld1
; WHAT IT DOES: The test for the world numbered $01F1.
; HOW: The box takes the columns $60 to $6D and the rows $76 to $7E.
; WAITS: no.
; Entry: the tile at $00 and $01. Exit: carry set in the box.
    %at($C6E7D2, $C6E7D2)
WorldNoLandingWorld1:
    ldx.w #$7F76
    ldy.w #$6E60
    bra WorldIsInBox

; @routine C6:E7DA WorldNoLandingNowhere
; WHAT IT DOES: The test for the worlds without such a box: $01F2 and $01F5 to $01F7.
; HOW: It answers no.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C6E7DA, $C6E7DA)
WorldNoLandingNowhere:
    clc
    rtl

; @routine C6:E7DC WorldNoLandingWorld3
; WHAT IT DOES: The test for the world numbered $01F3.
; HOW: The box takes the columns 0 to $0D and the rows 0 to $33.
; WAITS: no.
; Entry: the tile at $00 and $01. Exit: carry set in the box.
    %at($C6E7DC, $C6E7DC)
WorldNoLandingWorld3:
    ldx.w #$3400
    ldy.w #$0E00
    bra WorldIsInBox

; @routine C6:E7E4 WorldNoLandingWorld4
; WHAT IT DOES: The test for the world numbered $01F4.
; HOW: The box takes the columns 0 to $1F and the rows $60 to $7E.
; WAITS: no.
; Entry: the tile at $00 and $01. Exit: carry set in the box.
    %at($C6E7E4, $C6E7E4)
WorldNoLandingWorld4:
    ldx.w #$7F60
    ldy.w #$2000

; @routine C6:E7EA WorldIsInBox
; WHAT IT DOES: Tells whether a tile of the map lies in a box.
; HOW: The box is noted for the general test, and no side may be set in what that says.
; WAITS: no.
; Entry: the tile at $00 and $01; X, the box's bottom and top; Y, its right and left end. Exit: carry
; set in the box.
    %at($C6E7EA, $C6E7EA)
WorldIsInBox:
    stx.b world_object_state
    sty.b world_sprite_x_or_work_word
    jsl WorldWhereToBox
    lda.b world_try_y
    bne .L1
    sec
    rtl
.L1:
    clc
    rtl

; @routine C6:EE23 WorldAddToOwnWord
; WHAT IT DOES: Adds a number to the running object's first own word.
; HOW: The number is the word at $08.
; WAITS: no.
; Entry: the number at $08. Exit: X, the object; carry, set if the sum ran over.
    %at($C6EE23, $C6EE23)
WorldAddToOwnWord:
    rep #$20
    ldx.b world_current_object
    clc
    lda.b world_look_x
    adc.w world_object_tiles_above,x
    sta.w world_object_tiles_above,x
    rtl

; The jump table of WorldEpochMayNotLand.
    %at($C6E7BA, $C6E7BA)
WorldNoLandingTest:
    dw lo16(WorldNoLandingWorld0)
    dw lo16(WorldNoLandingWorld1)
    dw lo16(WorldNoLandingNowhere)
    dw lo16(WorldNoLandingWorld3)
    dw lo16(WorldNoLandingWorld4)
    dw lo16(WorldNoLandingNowhere)
    dw lo16(WorldNoLandingNowhere)
    dw lo16(WorldNoLandingNowhere)
