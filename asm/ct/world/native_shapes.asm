; Far routines world scripts call to draw shapes into lists of window edges, and to put sparks on
; their rims. A line of a list is two bytes: the window's left edge and its right one.

; @routine C6:E101 WorldPlaceOnRim
; WHAT IT DOES: Puts the running object somewhere by chance on the left or right rim of a shape.
; HOW: A chance byte times the shape's height, the object's first own byte, picks a line below
; the screen's middle. The list of window edges the caller points at gives that line's two edges, and
; another chance byte says which of them is taken.
; WAITS: no.
; Entry: the list's place and bank at $10. Exit: X, the object; carry clear.
    %at($C6E101, $C6E101)
WorldPlaceOnRim:
    sep #$10
    ldx.w world_chance_place
    lda.l random_numbers_next,x
    sta.b world_argument_1
    lda.l random_numbers,x
    inx
    inx
    stx.w world_chance_place
    rep #$10
    sta.w WRMPYA
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYL
    bmi .L1
    lda.w RDMPYH
    bra .L2
.L1:
    lda.w RDMPYH
    inc a
.L2:
    cmp.w world_object_tiles_above,x
    bcc .L3
    dec a
.L3:
    rep #$20
    and.w #$00FF
    clc
    adc.w #$0088
    sta.w world_object_y,x
    sec
    sbc.w #$0008
    asl a
    sta.b world_look_x
    lda.b world_argument_1
    rep #$20
    bit.w #$0080
    bne .L4
    ldy.b world_look_x
    ldx.b world_current_object
    lda.b [world_object_tiles],y
    and.w #$00FF
    sta.w world_object_x,x
    rtl
.L4:
    ldy.b world_look_x
    ldx.b world_current_object
    lda.b [world_object_tiles],y
    xba
    and.w #$00FF
    sta.w world_object_x,x
    rtl

; @routine C6:E368 WorldFlatCircleWindow1
; WHAT IT DOES: Draws a flattened circle round the running object into the edges of the first window.
; HOW: Two lists take turns, by a count in the object. The common part draws.
; WAITS: no.
; Entry: nothing. Exit: X is 0; carry, the lowest bit of the radius.
    %at($C6E368, $C6E368)
WorldFlatCircleWindow1:
    rep #$20
    ldx.b world_current_object
    inc.w world_object_member_or_tiles,x
    lda.w world_object_member_or_tiles,x
    lsr a
    bcs .L1
    lda.w #$8B56
    ldy.w #$8C36
    bra .L2
.L1:
    lda.w #$8DF6
    ldy.w #$8ED6
.L2:
    sta.l world_lines_upper_1
    sta.w round_window_table
    tya
    sta.l world_lines_lower_1
    bra WorldDrawFlatCircle

; @routine C6:E391 WorldFlatCircleWindow2
; WHAT IT DOES: Draws a flattened circle round the running object into the edges of the second window.
; HOW: As for the first window, with lists of its own.
; WAITS: no.
; Entry: nothing. Exit: X is 0; carry, the lowest bit of the radius.
    %at($C6E391, $C6E391)
WorldFlatCircleWindow2:
    rep #$20
    ldx.b world_current_object
    inc.w world_object_member_or_tiles,x
    lda.w world_object_member_or_tiles,x
    lsr a
    bcs .L1
    lda.w #$9176
    ldy.w #$9256
    bra .L2
.L1:
    lda.w #$9416
    ldy.w #$94F6
.L2:
    sta.l world_lines_upper_2
    sta.w round_window_table
    tya
    sta.l world_lines_lower_2

; @routine C6:E3B8 WorldDrawFlatCircle
; WHAT IT DOES: Draws a circle round an object into the list that was chosen, and squashes it to
; half its height.
; HOW: The shared drawing makes the round shape; the object's first own byte is the radius. Then
; above and below the middle line every second line is moved up to the one before, and the lines left
; over are emptied. The game runs each loop once before it looks at its count, so a radius
; below 2 would go through the whole bank.
; WAITS: no.
; Entry: X, the object; the list's place at $0356. Exit: X is 0; carry, the lowest bit of the radius.
    %at($C6E3B8, $C6E3B8)
WorldDrawFlatCircle:
    sep #$20
    lda.w world_object_x,x
    sta.w window_shape_work_50
    lda.w world_object_y,x
    sta.w window_shape_work_52
    lda.w world_object_tiles_above,x
    sta.w window_shape_work_54
    lda.b #$7E
    sta.w round_window_bank
    tdc
    jsl SystemCircleWindowEntry
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b world_current_object
    lda.w world_object_y,x
    asl a
    adc.w round_window_table
    sta.b world_trail_try
    inc a
    inc a
    sta.b world_object_y_fraction
    clc
    adc.w #$FFFC
    sta.b world_tile_kinds_pointer
    dec a
    dec a
    sta.b world_object_tiles
    lda.w world_object_tiles_above,x
    lsr a
    sta.b world_argument_1
    sta.b world_object_state
    ldx.b world_object_tiles
    ldy.b world_tile_kinds_pointer
.L1:
    lda.w world_argument_1,x
    sta.w world_argument_1,y
    dex
    dex
    dex
    dex
    dey
    dey
    dec.b world_argument_1
    bne .L1
    ldx.b world_object_state
    stx.b world_argument_1
    inx
    lda.w #$0001
.L2:
    sta.w world_argument_1,y
    dey
    dey
    dex
    bne .L2
    ldx.b world_object_y_fraction
    ldy.b world_trail_try
.L3:
    lda.w world_argument_1,x
    sta.w world_argument_1,y
    inx
    inx
    inx
    inx
    iny
    iny
    dec.b world_argument_1
    bne .L3
    ldx.b world_object_state
    inx
    lda.w #$0001
.L4:
    sta.w world_argument_1,y
    iny
    iny
    dex
    bne .L4
    plb
    rtl

; @routine C6:E498 WorldLongCircleWindow1
; WHAT IT DOES: Draws a circle pulled long downwards into the edges of the first window.
; HOW: Two lists take turns, by a count in the object. The common part draws.
; WAITS: no.
; Entry: nothing. Exit: X and carry as the common part leaves them.
    %at($C6E498, $C6E498)
WorldLongCircleWindow1:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    lsr a
    bcs .L1
    lda.w #$8B56
    bra .L2
.L1:
    lda.w #$8DF6
.L2:
    sta.l world_lines_upper_1
    sta.w round_window_table
    clc
    adc.w #$00E0
    sta.l world_lines_lower_1
    inc.w world_object_foot_or_limit,x
    bra WorldDrawLongCircle

; @routine C6:E4BE WorldLongCircleWindow2
; WHAT IT DOES: Draws a circle pulled long downwards into the edges of the second window.
; HOW: As for the first window, with lists of its own.
; WAITS: no.
; Entry: nothing. Exit: as for the first window.
    %at($C6E4BE, $C6E4BE)
WorldLongCircleWindow2:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_foot_or_limit,x
    lsr a
    bcs .L1
    lda.w #$9176
    bra .L2
.L1:
    lda.w #$9416
.L2:
    sta.l world_lines_upper_2
    sta.w round_window_table
    clc
    adc.w #$00E0
    sta.l world_lines_lower_2
    inc.w world_object_foot_or_limit,x

; @routine C6:E4E2 WorldDrawLongCircle
; WHAT IT DOES: Draws a circle round an object into the list that was chosen, and pulls it apart at
; the middle: a round top, straight sides and a round bottom.
; HOW: The object's first own word is the radius, the second how many lines the shape is made longer.
; The shared drawing makes the circle. Its upper half is copied, turned over, to below the
; straight part, and the line above the middle is repeated in between. With radius 0 only an upright
; line is drawn.
; WAITS: no.
; Entry: X, the object; the list's place at $0356. Exit: X, where the last filling stopped; carry, what
; the last sum left.
    %at($C6E4E2, $C6E4E2)
WorldDrawLongCircle:
    lda.w world_object_x,x
    sta.w window_shape_work_50
    lda.w world_object_y,x
    sta.w window_shape_work_52
    lda.w world_object_tiles_above,x
    sta.w window_shape_work_54
    lda.w #$007E
    sta.w round_window_bank
    tdc
    jsl SystemCircleWindowEntry
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    bne .L1
    lda.w world_object_member_or_tiles,x
    sta.b world_look_x
    lda.w world_object_y,x
    asl a
    adc.w round_window_table
    tay
    lda.w world_object_x,x
    sta.w world_argument_1,y
    tyx
    iny
    lda.b world_look_x
    asl a
    dec a
    dec a
    mvn $7E,$7E
    plb
    rtl
.L1:
    lda.w window_shape_work_52
    dec a
    asl a
    adc.w round_window_table
    sta.b world_look_x
    tay
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    asl a
    adc.b world_look_x
    tax
    lda.w window_shape_work_54
    sta.b world_argument_1
.L2:
    lda.w world_argument_1,y
    sta.w world_argument_1,x
    dey
    dey
    inx
    inx
    dec.b world_argument_1
    bne .L2
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    asl a
    adc.w #$FFFD
    ldx.b world_look_x
    txy
    iny
    iny
    mvn $7E,$7E
    plb
    rtl
