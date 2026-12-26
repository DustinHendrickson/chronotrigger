; Far routines world scripts call to start and fill tables that change the picture line by line:
; window edges, the fixed colour, and one layer's scroll.

; @routine C6:E000 WorldStartWindow1
; WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
; HOW: The channel writes the window's left and right edge in every line. The same code stands
; in the game three times, for scripts of their own each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E000, $C6E000)
WorldStartWindow1:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$2641
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rtl

; @routine C6:E072 WorldLightListStart
; WHAT IT DOES: Starts channel 1 for a fixed colour that differs from line to line, with a list
; longer than the screen to move through.
; HOW: The list has 224 lines of full light, 240 in which the light goes down a step every
; eight lines, and 224 lines without light. The screen begins at the first.
; WAITS: no.
; Entry: nothing. Exit: X, the list's last byte; carry clear.
    %at($C6E072, $C6E072)
WorldLightListStart:
    sep #$20
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$3240
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rep #$20
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8BC6
    sta.l world_lines_lower_1
    phb
    lda.w #$00FF
    sta.l world_line_list_1a
    ldx.w #$8B56
    ldy.w #$8B57
    lda.w #$00DE
    mvn $7E,$7E
    lda.w #$00FE
    sta.b world_argument_1
    lda.w #$8C36
    sta.b world_look_x
    lda.w #$001E
    sta.b world_object_state
.L1:
    ldx.b world_look_x
    lda.b world_argument_1
    sta.l world_argument_1,x
    txy
    iny
    lda.w #$0006
    mvn $7E,$7E
    lda.b world_look_x
    clc
    adc.w #$0008
    sta.b world_look_x
    dec.b world_argument_1
    dec.b world_object_state
    bne .L1
    lda.w #$00E0
    sta.l world_light_list_dark
    ldx.w #$8D26
    ldy.w #$8D27
    lda.w #$00DE
    mvn $7E,$7E
    plb
    rtl

; @routine C6:E170 WorldGroundLightStart
; WHAT IT DOES: Starts channel 2 for a fixed colour that is full in the screen's upper half and
; fades out below its middle.
; HOW: The upper 112 lines have full light. The lower ones have none, but for the first 48,
; in which it goes down in 16 steps from the middle one.
; WAITS: no.
; Entry: nothing. Exit: X, where the lower half's list lies.
    %at($C6E170, $C6E170)
WorldGroundLightStart:
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$3240
    sty.w DMAP2
    ldy.w #$8A42
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    rep #$20
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$91E6
    sta.l world_lines_lower_2
    phb
    lda.w #$00FF
    sta.l world_line_lists_2
    ldx.w #$9176
    ldy.w #$9177
    lda.w #$006F
    mvn $7E,$7E
    lda.w #$00E0
    sta.l world_ground_light_lower
    ldx.w #$91E6
    ldy.w #$91E7
    lda.w #$006F
    mvn $7E,$7E
    plb
    sep #$20
    ldx.w #$91E6
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0008
    lda.b #$F0
.L1:
    sta.w WMDATA
    sta.w WMDATA
    dec a
    dey
    bne .L1
    ldy.w #$0008
.L2:
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    dec a
    dey
    bne .L2
    rtl

; @routine C6:E1FF WorldGroundLightMove
; WHAT IT DOES: Writes the falling light again from the line the running object names.
; HOW: The object's first own word is the line. What stood there before is not cleared: a script
; that counts the line down leaves the darkness behind it.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, set if the place ran over.
    %at($C6E1FF, $C6E1FF)
WorldGroundLightMove:
    rep #$20
    ldx.b world_current_object
    clc
    lda.w world_object_tiles_above,x
    adc.w #$9176
    sta.w WMADDL
    sep #$20
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0008
    lda.b #$F0
.L1:
    sta.w WMDATA
    sta.w WMDATA
    dec a
    dey
    bne .L1
    ldy.w #$0008
.L2:
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    sta.w WMDATA
    dec a
    dey
    bne .L2
    rtl

; @routine C6:E241 WorldLineWipeStart
; WHAT IT DOES: Starts channel 2 for the first window's right edge and begins the change of the
; window that a shared routine draws step by step.
; HOW: The object's first own byte tells that routine which change it is, its second own word where
; its tables lie. The first step is made at once by the next routine.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, set if the lower half's place ran over.
    %at($C6E241, $C6E241)
WorldLineWipeStart:
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$2740
    sty.w DMAP2
    ldy.w #$8A42
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    sta.w window_shape_work_50
    stz.w window_shape_work_51
    ldy.w world_object_member_or_tiles,x
    sty.w window_shape_work_52
    lda.b #$7E
    sta.w window_shape_work_54

; @routine C6:E27E WorldLineWipeStep
; WHAT IT DOES: Makes one step of the window's change and shows the table it was drawn into.
; HOW: Two tables of 224 bytes take turns, by the lowest bit of the step's number.
; WAITS: no.
; Entry: X, handed on to the shared routine. Exit: X, the object; carry, set if the lower half's
; place ran over.
    %at($C6E27E, $C6E27E)
WorldLineWipeStep:
    jsl SystemWindowWipeEntry
    ldx.b world_current_object
    lda.w window_shape_work_51
    lsr a
    rep #$20
    bcc .L1
    lda.w world_object_member_or_tiles,x
    sta.l world_lines_upper_2
    clc
    adc.w #$0070
    sta.l world_lines_lower_2
    rtl
.L1:
    lda.w world_object_member_or_tiles,x
    adc.w #$00E0
    sta.l world_lines_upper_2
    clc
    adc.w #$0070
    sta.l world_lines_lower_2
    rtl

; @routine C6:E318 WorldStartWindow1Again
; WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
; HOW: The second copy of the same code.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E318, $C6E318)
WorldStartWindow1Again:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$2641
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rtl

; @routine C6:E340 WorldStartWindow2
; WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
; HOW: The channel writes that window's left and right edge in every line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E340, $C6E340)
WorldStartWindow2:
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$2841
    sty.w DMAP2
    ldy.w #$8A42
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    rtl

; @routine C6:E448 WorldStartWindow1ForPill
; WHAT IT DOES: Starts channel 1 for a shape cut out by the first window.
; HOW: The third copy of the same code, next to the routines that draw a circle pulled long.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E448, $C6E448)
WorldStartWindow1ForPill:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$2641
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    rtl

; @routine C6:E470 WorldStartWindow2ForPill
; WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
; HOW: The second copy of the same code, next to the routines that draw a circle pulled long.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C6E470, $C6E470)
WorldStartWindow2ForPill:
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$2841
    sty.w DMAP2
    ldy.w #$8A42
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    rtl

; @routine C6:E568 WorldLightListMove
; WHAT IT DOES: Moves the screen eight lines further through channel 1's list.
; HOW: The places of both halves go up by eight bytes; with a list of light, a byte is a line.
; WAITS: no.
; Entry: nothing. Exit: carry, set if the lower half's place ran over.
    %at($C6E568, $C6E568)
WorldLightListMove:
    rep #$20
    lda.l world_lines_upper_1
    clc
    adc.w #$0008
    sta.l world_lines_upper_1
    lda.l world_lines_lower_1
    clc
    adc.w #$0008
    sta.l world_lines_lower_1
    rtl

; @routine C6:E595 WorldLayer1HeaveStart
; WHAT IT DOES: Starts channel 3 for moving layer 1 up and down line by line.
; HOW: The channel writes the layer's downward scroll in every line. The wave's angle, in the
; running object, begins at 0.
; WAITS: no.
; Entry: nothing. Exit: X, the object.
    %at($C6E595, $C6E595)
WorldLayer1HeaveStart:
    lda.b #$F0
    sta.l world_channel_3_upper_lines
    sta.l world_channel_3_lower_lines
    tdc
    sta.l world_channel_3_end
    ldy.w #$0E42
    sty.w DMAP3
    ldy.w #$8A4F
    sty.w A1T3L
    lda.b #$7E
    sta.w A1B3
    sta.w DASB3
    lda.b #$08
    tsb.b world_line_channels
    ldx.b world_current_object
    stz.w world_object_tiles_above,x
    stz.w world_layer_2_x_high,x
    rtl

; @routine C6:E5C5 WorldLayer1HeaveMove
; WHAT IT DOES: Draws the wave through layer 1 for this frame, a little further on than last time.
; HOW: Two lists take turns, by a count in the object. Each of the 224 lines gets the layer's own
; scroll and a sine; the angle goes on by 8 a line, and by 8 a frame for the first line. In the one line
; whose angle is just half a circle the original adds -256 instead of 0.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, set if the angle ran over.
    %at($C6E5C5, $C6E5C5)
WorldLayer1HeaveMove:
    lda.b #$7E
    sta.w WMADDH
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    lsr a
    rep #$20
    bcs .L1
    lda.w #$9A36
    bra .L2
.L1:
    lda.w #$9796
.L2:
    sta.w WMADDL
    sta.l world_lines_upper_3
    clc
    adc.w #$00E0
    sta.l world_lines_lower_3
    inc.w world_object_member_or_tiles,x
    lda.w world_object_tiles_above,x
    sta.b world_look_x
    ldy.w #$00E0
.L3:
    lda.b world_look_x
    and.w #$03FF
    tax
    lda.w fine_sine_table,x
    and.w #$00FF
    asl a
    asl a
    cpx.w #$0200
    bcc .L4
    eor.w #$FFFF
    inc a
    xba
    ora.w #$FF00
    bra .L5
.L4:
    xba
    and.w #$00FF
.L5:
    clc
    adc.b world_object_foot_or_limit
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rep #$20
    clc
    lda.b world_look_x
    adc.w #$0008
    sta.b world_look_x
    dey
    bne .L3
    clc
    ldx.b world_current_object
    lda.w world_object_tiles_above,x
    adc.w #$0008
    sta.w world_object_tiles_above,x
    rtl
