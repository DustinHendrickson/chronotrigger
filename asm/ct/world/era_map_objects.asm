; The objects of the era map's screen: the one that turns and sizes the picture, and the marks on it.

; @routine C2:666C WorldEraTurnObject
; WHAT IT DOES: The object that makes the era's map turn in and out, once a frame.
; HOW: Its state picks one of four routines: start, turn in, wait, turn out.
; WAITS: no.
; Entry: X, the object. Exit: carry set when the object ends.
    %at($C2666C, $C265C0)
WorldEraTurnObject:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEraMapState,x)

; @routine C2:667D WorldEraTurnStart
; WHAT IT DOES: Sets the point the map turns about: where the leader stands.
; HOW: The leader's place on the world is shrunk to a dot of the picture, a 16th across and an
; 8th down, plus the picture's margin. The scroll follows from it. The angle and the step begin at 0.
; WAITS: no.
; Entry: nothing. Exit: carry as the next routine leaves it.
    %at($C2667D, $C265D1)
WorldEraTurnStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    rep #$20
    lda.w world_walker_places
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0010
    sta.b world_middle_x_or_object_goal
    eor.w #$FFFF
    inc a
    sta.b world_object_y_speed
    lda.w world_walker_places+2
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$0030
    sta.b world_middle_y
    stz.b world_object_foot_or_limit
    stz.w world_object_tiles_above,x
    stz.w world_object_way,x

; @routine C2:66AB WorldEraTurnIn
; WHAT IT DOES: Lets the map grow to its size; at the end it starts the marks on it.
; HOW: 32 steps. In the last one the angle for the mode 7 matrix is read from the object that was
; just started, because X still holds it. It began as a copy of this one, so the angle is the same.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C266AB, $C265FF)
WorldEraTurnIn:
    rep #$20
    ldy.b world_current_object
    ldx.w world_object_way,y
    lda.l era_map_sizes_across,x
    sta.w world_object_member_or_tiles,y
    lda.l era_map_sizes_down,x
    sta.w world_object_foot_or_limit,y
    tyx
    inc.w world_object_way,x
    inc.w world_object_way,x
    lda.w world_object_way,x
    cmp.w #$0040
    bcc .L1
    lda.w #$003E
    sta.w world_object_way,x
    sep #$20
    inc.w world_object_state,x
    lda.b #$C2
    ldx.w #ver($6A0A,$695E)
    jsr.w WorldStartScript
    rep #$20
.L1:
    jsr.w WorldSetTurnMatrix
    clc
    rts

; @routine C2:66E9 WorldEraTurnWait
; WHAT IT DOES: Shows the map until the player presses the button that goes back.
; HOW: Then a script takes the marks away and fades out, and the object's state moves on.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C266E9, $C2663D)
WorldEraTurnWait:
    rep #$20
    lda.w world_pad_new
    bit.w #$0008
    sep #$20
    beq .L1
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.b #$C2
    ldx.w #ver($69FF,$6953)
    jsr.w WorldStartScript
.L1:
    clc
    rts

; @routine C2:6704 WorldEraTurnOut
; WHAT IT DOES: Lets the map shrink again; when it is done the screen closes.
; HOW: The same tables, read backwards. At step 0 the engine's state is set to walking, which
; ends the screen's loop.
; WAITS: no.
; Entry: nothing. Exit: carry set at the end, the object is over.
    %at($C26704, $C26658)
WorldEraTurnOut:
    rep #$20
    ldy.b world_current_object
    ldx.w world_object_way,y
    lda.l era_map_sizes_across,x
    sta.w world_object_member_or_tiles,y
    lda.l era_map_sizes_down,x
    sta.w world_object_foot_or_limit,y
    tyx
    dec.w world_object_way,x
    dec.w world_object_way,x
    lda.w world_object_way,x
    bne .L1
    jsr.w WorldSetTurnMatrix
    sep #$20
    lda.b #$07
    sta.w world_main_state
    sec
    rts
.L1:
    jsr.w WorldSetTurnMatrix
    clc
    rts

; @routine C2:6736 WorldSetTurnMatrix
; WHAT IT DOES: Works out the mode 7 matrix for an angle, a width and a height.
; HOW: The sine and the cosine, eight times as large and without their signs, are divided by
; the two sizes. Two marks at $0010 and $0011 keep the signs, which are put back at the end.
; WAITS: no.
; Entry: X, the object the angle is taken from; the sizes always come from the one whose turn it is.
; Exit: nothing.
    %at($C26736, $C2668A)
WorldSetTurnMatrix:
    stz.b world_object_tiles
    lda.w world_object_tiles_above,x
    jsl WorldSineFine
    tax
    bpl .L1
    eor.w #$FFFF
    inc a
    inc.b world_object_tiles
.L1:
    asl a
    asl a
    asl a
    sta.b world_look_y_or_script_wait
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    jsl WorldCosineFine
    tax
    bpl .L2
    eor.w #$FFFF
    inc a
    inc.b world_object_tiles_high
.L2:
    asl a
    asl a
    asl a
    sta.b world_look_x
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    sta.b world_other_x
    lda.w world_object_foot_or_limit,x
    sta.b world_other_y_or_animation_wait
    sep #$20
    jsl WorldDivideMatrix
    sep #$10
    ldx.b world_object_tiles
    beq .L3
    lda.b world_object_state
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
.L3:
    ldx.b world_object_tiles_high
    beq .L4
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
    lda.b world_try_y
    eor.w #$FFFF
    inc a
    sta.b world_try_y
.L4:
    lda.b world_argument_1
    sta.b world_object_target_y
    lda.b world_object_state
    sta.b world_object_x_distance_or_tiles
    lda.b world_sprite_x_or_work_word
    sta.b world_object_y_distance
    lda.b world_try_y
    sta.b world_matrix_d_or_command_state
    rep #$10
    rts

; @routine C2:67B3 WorldDivideMatrix
; WHAT IT DOES: Four divisions for the mode 7 matrix: the cosine and the sine by the width and by the height.
; HOW: While the processor's divider works, the next number is already written, and the
; finished answer is read just before the next divisor starts it again. The third answer is made negative.
; WAITS: no; the instructions between are as long as a division takes.
; Entry: the numbers and the sizes are noted. Exit: nothing.
    %at($C267B3, $C26707)
WorldDivideMatrix:
    ldx.b world_look_x
    stx.w WRDIVL
    lda.b world_other_x
    sta.w WRDIVB
    ldx.b world_look_y_or_script_wait
    stx.w WRDIVL
    lda.b world_other_x
    nop
    ldy.w RDDIVL
    sty.b world_argument_1
    sta.w WRDIVB
    stx.w WRDIVL
    lda.b world_other_y_or_animation_wait
    nop
    nop
    nop
    ldy.w RDDIVL
    sty.b world_object_state
    sta.w WRDIVB
    ldx.b world_look_x
    stx.w WRDIVL
    lda.b world_other_y_or_animation_wait
    nop
    ldy.w RDDIVL
    sta.w WRDIVB
    rep #$20
    tya
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
    ldy.w RDDIVL
    sty.b world_try_y
    rtl

; @routine C2:67FA WorldEraMarkParty
; WHAT IT DOES: The mark that shows where the party is on the era's map.
; HOW: The first time it takes the leader's place, shrunk to the picture's scale; after that
; it only runs its picture.
; WAITS: no.
; Entry: nothing. Exit: carry set when the object ends.
    %at($C267FA, $C2674E)
WorldEraMarkParty:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_state,x
    bne .L1
    inc.w world_object_state,x
    lda.b #$30
    sta.w world_object_look,x
    rep #$20
    stz.w world_object_tiles,x
    lda.w world_walker_places
    sta.w world_object_x,x
    lda.w world_walker_places+2
    sta.w world_object_y,x
    jsr.w WorldEraScalePlace
    lda.w #ver($6A18,$696C)
    sta.w world_object_animation,x
    sep #$20
    lda.b #$C2
    sta.w world_object_animation_bank,x
    stz.w world_other_y_or_animation_wait,x
.L1:
    lda.w world_era_map_closing
    bne .L2
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    sec
    rts

; @routine C2:683B WorldEraMarkCraft
; WHAT IT DOES: The mark that shows where the Epoch stands on the era's map.
; HOW: Ends at once if it is in another world. Otherwise as the party's mark, from the
; Epoch's place.
; WAITS: no.
; Entry: nothing. Exit: carry set when the object ends.
    %at($C2683B, $C2678F)
WorldEraMarkCraft:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_state,x
    bne .L1
    rep #$20
    lda.w place_number
    and.w #$01FF
    cmp.w world_of_epoch
    bne .L2
    inc.w world_object_state,x
    lda.w #$0030
    sta.w world_object_look,x
    rep #$20
    stz.w world_object_tiles,x
    lda.w world_epoch_x
    sta.w world_object_x,x
    lda.w world_epoch_y
    sta.w world_object_y,x
    jsr.w WorldEraScalePlace
    lda.w #ver($6A20,$6974)
    sta.w world_object_animation,x
    sep #$20
    lda.b #$C2
    sta.w world_object_animation_bank,x
    stz.w world_other_y_or_animation_wait,x
.L1:
    lda.w world_era_map_closing
    bne .L2
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    sec
    rts

; @routine C2:688A WorldEraScalePlace
; WHAT IT DOES: Turns a place on the world into one on the era's map.
; HOW: An eighth of it, rounded, plus the picture's margin: 32 across and 48 down.
; WAITS: no.
; Entry: X, the object. Exit: nothing.
    %at($C2688A, $C267DE)
WorldEraScalePlace:
    lda.w world_object_x,x
    lsr a
    lsr a
    lsr a
    adc.w #$0020
    sta.w world_object_x,x
    lda.w world_object_y,x
    lsr a
    lsr a
    lsr a
    adc.w #$0030
    sta.w world_object_y,x
    rts

; @routine C2:68A3 WorldEraNameSprite
; WHAT IT DOES: The sprite that stands with the era's name near the bottom of the screen.
; HOW: A table has its place across for each world, as the names differ in length. Then it runs
; picture 71 until the screen is closed.
; WAITS: no.
; Entry: X, the object. Exit: carry set when the object ends.
    %at($C268A3, $C267F7)
WorldEraNameSprite:
    lda.w world_object_state,x
    bne .L1
    inc.w world_object_state,x
    lda.b #$30
    sta.w world_object_look,x
    txy
    rep #$20
    lda.w place_number
    and.w #$01FF
    sec
    sbc.w #$01F0
    asl a
    tax
    lda.l era_map_name_places,x
    sta.w world_object_x,y
    lda.w #$00C0
    sta.w world_object_y,y
    tyx
    stz.w world_object_tiles,x
    lda.w #$0047
    jsr.w WorldSetPicture
    sep #$20
.L1:
    lda.w world_era_map_closing
    bne .L2
    jsr.w WorldPictureScript
    clc
    rts
.L2:
    sec
    rts

; The jump table of WorldEraTurnObject.
    %at($C26675, $C265C9)
WorldEraMapState:
    dw lo16(WorldEraTurnStart)
    dw lo16(WorldEraTurnIn)
    dw lo16(WorldEraTurnWait)
    dw lo16(WorldEraTurnOut)
