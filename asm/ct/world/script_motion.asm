; World script commands about the object itself: its place, speed, picture and look, moving,
; waiting, and scrolling the map.

; @routine C2:1037 WorldScriptResetObject
; WHAT IT DOES: World script command 0: clears the object's slot, which starts as a copy of its
; maker's: place, speed, picture, look and everything of its own.
; HOW: All from the return place on, but not the script's own address and wait count.
; WAITS: no.
; Entry: the slot at $4E. Exit: a, 1 byte on; x, the slot; zero clear.
    %at($C21037, $C21037)
WorldScriptResetObject:
    ldx.b world_current_object
    stz.w world_try_x,x
    stz.w world_object_animation,x
    stz.w world_object_animation_bank,x
    stz.w world_other_y_or_animation_wait,x
    stz.w world_object_tiles,x
    stz.w world_object_x_fraction,x
    stz.w world_object_x,x
    stz.w world_object_y_fraction,x
    stz.w world_object_y,x
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_tiles_above,x
    stz.w world_object_member_or_tiles,x
    stz.w world_object_foot_or_limit,x
    stz.w world_object_way,x
    stz.w world_object_target_x,x
    stz.w world_object_target_y,x
    stz.w world_object_x_distance_or_tiles,x
    stz.w world_object_y_distance,x
    stz.w world_matrix_d_or_command_state,x
    stz.w world_middle_x_or_object_goal,x
    stz.w world_middle_y,x
    stz.w world_window_layers_1_2,x
    stz.w world_window_sprites_colour,x
    stz.w world_window_1_right,x
    stz.w world_window_2_right,x
    lda.w #$0001
    rts

; @routine C2:1091 WorldScriptSetColours
; WHAT IT DOES: World script command 1: picks the object's colours.
; HOW: The command's byte replaces bits 1 to 3 of the look flags, the hardware's palette number.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; zero clear.
    %at($C21091, $C21091)
WorldScriptSetColours:
    sep #$20
    ldx.b world_current_object
    ldy.w #$0001
    lda.w world_object_look,x
    and.b #$F1
    ora.b [world_script],y
    sta.w world_object_look,x
    rep #$20
    lda.w #$0002
    rts

; @routine C2:10A8 WorldScriptSetLayer
; WHAT IT DOES: World script command 2: says in front of which layers the object is, and
; whether its place is one on the map or one in the picture.
; HOW: The command's byte replaces bits 4, 5 and 7 of the look flags; bit 7 is for the map.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; zero clear.
    %at($C210A8, $C210A8)
WorldScriptSetLayer:
    sep #$20
    ldx.b world_current_object
    ldy.w #$0001
    lda.w world_object_look,x
    and.b #$4F
    ora.b [world_script],y
    sta.w world_object_look,x
    rep #$20
    lda.w #$0002
    rts

; @routine C2:15C3 WorldScriptSetPlace
; WHAT IT DOES: World script command 44: puts the object at a place.
; HOW: The command holds x and y in pixels; the parts of a pixel become 0.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
    %at($C215C3, $C215C3)
WorldScriptSetPlace:
    ldx.b world_current_object
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_object_x,x
    stz.w world_object_x_fraction,x
    ldy.w #$0003
    lda.b [world_script],y
    sta.w world_object_y,x
    stz.w world_object_y_fraction,x
    lda.w #$0005
    rts

; @routine C2:15DF WorldScriptSkipByte
; WHAT IT DOES: World script command 45: nothing; it steps over the byte after it.
; HOW: Hands back its length.
; WAITS: no.
; Entry: nothing. Exit: a, 2 bytes on; zero clear.
    %at($C215DF, $C215DF)
WorldScriptSkipByte:
    lda.w #$0002
    rts

; @routine C2:15E3 WorldScriptSetSpeedAcross
; WHAT IT DOES: World script command 46: sets the object's sideways speed.
; HOW: The command holds 32 bits: the parts of a pixel, then the pixels a frame.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
    %at($C215E3, $C215E3)
WorldScriptSetSpeedAcross:
    ldx.b world_current_object
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_object_x_speed_fraction,x
    ldy.w #$0003
    lda.b [world_script],y
    sta.w world_object_x_speed,x
    lda.w #$0005
    rts

; @routine C2:15F9 WorldScriptSetSpeedDown
; WHAT IT DOES: World script command 47: sets the object's speed up or down.
; HOW: The command holds 32 bits: the parts of a pixel, then the pixels a frame.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 5 bytes on; x, the slot; zero clear.
    %at($C215F9, $C215F9)
WorldScriptSetSpeedDown:
    ldx.b world_current_object
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_object_y_speed_fraction,x
    ldy.w #$0003
    lda.b [world_script],y
    sta.w world_object_y_speed,x
    lda.w #$0005
    rts

; @routine C2:160F WorldScriptSetPicture
; WHAT IT DOES: World script command 48: gives the object another picture script.
; HOW: The command's byte is its number.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 2 bytes on; x, the slot; carry clear.
    %at($C2160F, $C2160F)
WorldScriptSetPicture:
    ldy.w #$0001
    lda.b [world_script],y
    jsr.w WorldSetPicture
    rep #$20
    lda.w #$0002
    rts

; @routine C2:161D WorldScriptMoveFrames
; WHAT IT DOES: World script command 49: the object moves at its speed for a number of
; frames, with its picture running.
; HOW: The number goes into the slot and counts down there; the frame it reaches 0 the
; script goes on without moving. The place wraps around the map.
; WAITS: no.
; Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
; Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
    %at($C2161D, $C2161D)
WorldScriptMoveFrames:
    sep #$20
    ldx.b world_current_object
    lda.w world_look_y_or_script_wait,x
    bne .L1
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_look_y_or_script_wait,x
    bra .L2
.L1:
    dec.w world_look_y_or_script_wait,x
    bne .L2
    rep #$20
    lda.w #$0002
    rts
.L2:
    rep #$20
    jsr.w WorldMoveObject
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    rep #$20
    tdc
    clc
    rts

; @routine C2:164B WorldScriptScrollMap
; WHAT IT DOES: World script command 50: scrolls the whole picture at the object's speed for a
; number of frames.
; HOW: The object's place collects the speed; what makes whole pixels is scrolled and only the
; rest is kept. Layers 1 and 2 scroll as the map does, layer 3 just moves with them,
; unless an event flag forbids it.
; WAITS: no.
; Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
; Exit: a, 2 when the time is over, otherwise 0 with zero set; x as the scrolling leaves it.
    %at($C2164B, $C2164B)
WorldScriptScrollMap:
    sep #$20
    ldx.b world_current_object
    lda.w world_look_y_or_script_wait,x
    bne .L1
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_look_y_or_script_wait,x
    rep #$20
    stz.w world_object_x_fraction,x
    stz.w world_object_x,x
    stz.w world_object_y_fraction,x
    stz.w world_object_y,x
    bra .L2
.L1:
    dec.w world_look_y_or_script_wait,x
    bne .L2
    rep #$20
    lda.w #$0002
    rts
.L2:
    rep #$20
    jsr.w WorldScrollKeepFractions
    jsr.w WorldMoveObject
    jsr.w WorldScrollPixelsAcross
    bcc .L4
    sep #$20
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldScrollAcross
    lda.w world_event_flags
    bit.b #$10
    bne .L4
    lda.w world_event_flags+3
    bit.b #$20
    bne .L4
    lda.w world_event_flags+8
    bit.b #$02
    bne .L4
    tdc
    lda.b world_argument_2
    rep #$20
    bpl .L3
    ora.w #$FF00
.L3:
    clc
    adc.b world_object_member_or_tiles
    sta.b world_object_member_or_tiles
.L4:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldScrollPixelsDown
    bcc .L6
    sep #$20
    lda.b #$01
    sta.b world_argument_1
    jsr.w WorldScrollUpOrDown
    lda.b #$02
    sta.b world_argument_1
    jsr.w WorldScrollUpOrDown
    lda.w world_event_flags
    bit.b #$10
    bne .L6
    lda.w world_event_flags+3
    bit.b #$20
    bne .L6
    lda.w world_event_flags+8
    bit.b #$02
    bne .L6
    tdc
    lda.b world_argument_2
    rep #$20
    bpl .L5
    ora.w #$FF00
.L5:
    clc
    adc.b world_object_target_x
    sta.b world_object_target_x
.L6:
    rep #$20
    tdc
    clc
    rts

; @routine C2:16FA WorldScriptScrollLayer
; WHAT IT DOES: World script command 81: scrolls one layer at the object's speed for a number
; of frames.
; HOW: As for the whole picture. The command holds the layer and the frames.
; WAITS: no.
; Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
; Exit: a, 3 when the time is over, otherwise 0 with zero set; x as the scrolling leaves it.
    %at($C216FA, $C216FA)
WorldScriptScrollLayer:
    sep #$20
    ldx.b world_current_object
    lda.w world_look_y_or_script_wait,x
    bne .L1
    ldy.w #$0002
    lda.b [world_script],y
    sta.w world_look_y_or_script_wait,x
    rep #$20
    stz.w world_object_x_fraction,x
    stz.w world_object_x,x
    stz.w world_object_y_fraction,x
    stz.w world_object_y,x
    bra .L2
.L1:
    dec.w world_look_y_or_script_wait,x
    bne .L2
    rep #$20
    lda.w #$0003
    rts
.L2:
    rep #$20
    jsr.w WorldScrollKeepFractions
    jsr.w WorldMoveObject
    jsr.w WorldScrollPixelsAcross
    bcc .L3
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_argument_1
    jsr.w WorldScrollAcross
.L3:
    rep #$20
    ldx.b world_current_object
    jsr.w WorldScrollPixelsDown
    bcc .L4
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.b world_argument_1
    jsr.w WorldScrollUpOrDown
.L4:
    rep #$20
    tdc
    clc
    rts

; @routine C2:1759 WorldScrollKeepFractions
; WHAT IT DOES: Leaves only the parts of a pixel in the distances a scrolling object collects,
; as the whole pixels were scrolled the frame before.
; HOW: x and then y; a negative distance with parts left becomes -1 and those parts.
; WAITS: no.
; Entry: x, the object's slot. Exit: nothing.
    %at($C21759, $C21759)
WorldScrollKeepFractions:
    lda.w world_object_x,x
    bpl .L1
    lda.w world_object_x_fraction,x
    beq .L1
    lda.w #$FFFF
    sta.w world_object_x,x
    bra .L2
.L1:
    stz.w world_object_x,x
.L2:
    lda.w world_object_y,x
    bpl .L3
    lda.w world_object_y_fraction,x
    beq .L3
    lda.w #$FFFF
    sta.w world_object_y,x
    bra .L4
.L3:
    stz.w world_object_y,x
.L4:
    rts

; @routine C2:1784 WorldScrollPixelsAcross
; WHAT IT DOES: Says whether a scrolling object has collected at least a whole pixel sideways.
; HOW: A negative distance is made positive to look. The number given for scrolling is the
; high word itself, so to the left it is one pixel more than whole when parts are left.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set if so, with the pixels at $01.
    %at($C21784, $C21784)
WorldScrollPixelsAcross:
    lda.w world_object_x,x
    bpl .L1
    clc
    lda.w world_object_x_fraction,x
    eor.w #$FFFF
    adc.w #$0001
    lda.w world_object_x,x
    eor.w #$FFFF
    adc.w #$0000
.L1:
    beq .L2
    sep #$20
    lda.w world_object_x,x
    sta.b world_argument_2
    rep #$20
    sec
    rts
.L2:
    clc
    rts

; @routine C2:17AB WorldScrollPixelsDown
; WHAT IT DOES: Says whether a scrolling object has collected at least a whole pixel up or down.
; HOW: As sideways, with the object's y.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set if so, with the pixels at $01.
    %at($C217AB, $C217AB)
WorldScrollPixelsDown:
    lda.w world_object_y,x
    bpl .L1
    clc
    lda.w world_object_y_fraction,x
    eor.w #$FFFF
    adc.w #$0001
    lda.w world_object_y,x
    eor.w #$FFFF
    adc.w #$0000
.L1:
    beq .L2
    sep #$20
    lda.w world_object_y,x
    sta.b world_argument_2
    rep #$20
    sec
    rts
.L2:
    clc
    rts

; @routine C2:186B WorldScriptWait
; WHAT IT DOES: World script command 56: waits a number of frames and shows nothing.
; HOW: The number goes into the slot and counts down there.
; WAITS: no.
; Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
; Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
    %at($C2186B, $C2186B)
WorldScriptWait:
    sep #$20
    ldx.b world_current_object
    lda.w world_look_y_or_script_wait,x
    bne .L1
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_look_y_or_script_wait,x
    bra .L2
.L1:
    dec.w world_look_y_or_script_wait,x
    bne .L2
    rep #$20
    lda.w #$0002
    rts
.L2:
    rep #$20
    tdc
    clc
    rts

; @routine C2:188E WorldScriptShowFrames
; WHAT IT DOES: World script command 57: waits a number of frames with the object's picture
; running.
; HOW: The number goes into the slot and counts down there.
; WAITS: no.
; Entry: the script at $58, the slot at $4E; c, handed on when the time is over.
; Exit: a, 2 when the time is over, otherwise 0 with zero set; x, the slot.
    %at($C2188E, $C2188E)
WorldScriptShowFrames:
    sep #$20
    ldx.b world_current_object
    lda.w world_look_y_or_script_wait,x
    bne .L1
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_look_y_or_script_wait,x
    bra .L2
.L1:
    dec.w world_look_y_or_script_wait,x
    bne .L2
    rep #$20
    lda.w #$0002
    rts
.L2:
    jsr.w WorldPictureScript
    rep #$20
    tdc
    clc
    rts

; @routine C2:18B4 WorldScriptStopIfOlder
; WHAT IT DOES: World script command 58: goes on only while the object is no older than a number
; of frames.
; HOW: Compares the number, a word, with the slot's frame counter. Once that is larger the
; script stays here, so this is not a wait for a time; it may be the wrong way round.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 3 with carry set, or 0 with zero set;
; x, the slot.
    %at($C218B4, $C218B4)
WorldScriptStopIfOlder:
    ldx.b world_current_object
    ldy.w #$0001
    lda.b [world_script],y
    cmp.w world_object_frames,x
    bcc .L1
    lda.w #$0003
    rts
.L1:
    tdc
    clc
    rts

; @routine C2:1959 WorldScriptGoToAcross
; WHAT IT DOES: World script command 63: the object goes sideways until its x is a given one.
; HOW: The first time the speed is turned the right way, and one of two pictures is taken: the
; command holds the goal, the picture for going left and the one for going right. Only the
; sideways place moves. It stops when the pixels are equal, so the speed has to meet the goal.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 5 with carry set when it is there,
; otherwise 0 with zero set; x, the slot.
    %at($C21959, $C21959)
WorldScriptGoToAcross:
    sep #$20
    ldx.b world_current_object
    lda.w world_matrix_d_or_command_state,x
    bne .L4
    inc.w world_matrix_d_or_command_state,x
    rep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_middle_x_or_object_goal,x
    cmp.w world_object_x,x
    bcs .L2
    lda.w world_object_x_speed,x
    bmi .L1
    jsr.w WorldTurnSpeedAcross
.L1:
    ldy.w #$0003
    lda.b [world_script],y
    jsr.w WorldSetPicture
    bra .L4
.L2:
    lda.w world_object_x_speed,x
    bpl .L3
    jsr.w WorldTurnSpeedAcross
.L3:
    ldy.w #$0004
    lda.b [world_script],y
    jsr.w WorldSetPicture
.L4:
    rep #$20
    lda.w world_object_x,x
    cmp.w world_middle_x_or_object_goal,x
    beq .L5
    clc
    lda.w world_object_x_fraction,x
    adc.w world_object_x_speed_fraction,x
    sta.w world_object_x_fraction,x
    lda.w world_object_x,x
    adc.w world_object_x_speed,x
    sta.w world_object_x,x
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    rep #$20
    tdc
    clc
    rts
.L5:
    lda.w #$0005
    rts

; @routine C2:19C2 WorldScriptGoToDown
; WHAT IT DOES: World script command 64: the object goes up or down until its y is a given one.
; HOW: As sideways: the command holds the goal, the picture for going up and the one for down.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 5 with carry set when it is there,
; otherwise 0 with zero set; x, the slot.
    %at($C219C2, $C219C2)
WorldScriptGoToDown:
    sep #$20
    ldx.b world_current_object
    lda.w world_matrix_d_or_command_state,x
    bne .L4
    inc.w world_matrix_d_or_command_state,x
    rep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_middle_x_or_object_goal,x
    cmp.w world_object_y,x
    bcs .L2
    lda.w world_object_y_speed,x
    bmi .L1
    jsr.w WorldTurnSpeedDown
.L1:
    ldy.w #$0003
    lda.b [world_script],y
    jsr.w WorldSetPicture
    bra .L4
.L2:
    lda.w world_object_y_speed,x
    bpl .L3
    jsr.w WorldTurnSpeedDown
.L3:
    ldy.w #$0004
    lda.b [world_script],y
    jsr.w WorldSetPicture
.L4:
    rep #$20
    lda.w world_object_y,x
    cmp.w world_middle_x_or_object_goal,x
    beq .L5
    clc
    lda.w world_object_y_fraction,x
    adc.w world_object_y_speed_fraction,x
    sta.w world_object_y_fraction,x
    lda.w world_object_y,x
    adc.w world_object_y_speed,x
    sta.w world_object_y,x
    jsr.w WorldWrapPlace
    jsr.w WorldPictureScript
    rep #$20
    tdc
    clc
    rts
.L5:
    lda.w #$0005
    rts

; @routine C2:1C84 WorldTurnSpeedAcross
; WHAT IT DOES: Makes an object that goes left go right, and the other way round.
; HOW: Negates the 32-bit speed.
; WAITS: no.
; Entry: x, the object's slot. Exit: nothing.
    %at($C21C84, $C21C84)
WorldTurnSpeedAcross:
    lda.w world_object_x_speed_fraction,x
    eor.w #$FFFF
    clc
    adc.w #$0001
    sta.w world_object_x_speed_fraction,x
    lda.w world_object_x_speed,x
    eor.w #$FFFF
    adc.w #$0000
    sta.w world_object_x_speed,x
    rts

; @routine C2:1C9E WorldTurnSpeedDown
; WHAT IT DOES: Makes an object that goes up go down, and the other way round.
; HOW: Negates the 32-bit speed.
; WAITS: no.
; Entry: x, the object's slot. Exit: nothing.
    %at($C21C9E, $C21C9E)
WorldTurnSpeedDown:
    lda.w world_object_y_speed_fraction,x
    eor.w #$FFFF
    clc
    adc.w #$0001
    sta.w world_object_y_speed_fraction,x
    lda.w world_object_y_speed,x
    eor.w #$FFFF
    adc.w #$0000
    sta.w world_object_y_speed,x
    rts

; @routine C2:1CB8 WorldWrapPlace
; WHAT IT DOES: Keeps the current object on the map: past an edge it comes in at the other.
; HOW: The map is 1536 pixels wide, so x is brought back by a sum; it is 1024 high, so for y
; the bits above are cut off.
; WAITS: no.
; Entry: the slot at $4E. Exit: x, the slot; the carry of what was done to x: set if it was
; past the right edge.
    %at($C21CB8, $C21CB8)
WorldWrapPlace:
    ldx.b world_current_object
    lda.w world_object_x,x
    bpl .L1
    clc
    adc.w #$0600
    bra .L2
.L1:
    cmp.w #$0600
    bcc .L2
    sbc.w #$0600
.L2:
    sta.w world_object_x,x
    lda.w world_object_y,x
    and.w #$03FF
    sta.w world_object_y,x
    rts

; @routine C2:1CDA WorldSetPicture
; WHAT IT DOES: Gives the current object a picture script by its number, from the start.
; HOW: A table of addresses, all in one bank.
; WAITS: no.
; Entry: a, the script's number; the slot at $4E. Exit: x, the slot; carry clear.
    %at($C21CDA, $C21CDA)
WorldSetPicture:
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l world_picture_scripts,x
    ldx.b world_current_object
    sta.w world_object_animation,x
    sep #$20
    lda.b #$C3
    sta.w world_object_animation_bank,x
    stz.w world_other_y_or_animation_wait,x
    rts
