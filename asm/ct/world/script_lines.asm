; Routines world scripts call for effects that differ from line to line:
; circles, swaying layers and noise.

; @routine C2:78E3 WorldCircleStart
; WHAT IT DOES: Starts channel 1 for a circle cut out by the first window and draws it once. Nothing is
; known to call it.
; HOW: The channel writes the window's left and right edge in every line; the drawing is the
; next routine's.
; WAITS: no.
; Entry: nothing. Exit: nothing anybody reads.
    %at($C278E3, $C27837)
WorldCircleStart:
    sep #$20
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
    ldx.b world_current_object
    stz.w world_object_member_or_tiles,x

; @routine C2:7911 WorldCircleDraw
; WHAT IT DOES: Draws a circle round the running object into the edges of the first window.
; HOW: Two lists take turns, by a count in the object; the one drawn now is shown from the next
; vertical blank on. The middle is the object's place and the radius its first own byte.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, the lowest bit of the count before this frame.
    %at($C27911, $C27865)
WorldCircleDraw:
    ldx.b world_current_object
    lda.w world_object_member_or_tiles,x
    lsr a
    rep #$20
    bcc .L1
    lda.w #$8DF6
    ldy.w #$8ED6
    bra .L2
.L1:
    lda.w #$8B56
    ldy.w #$8C36
.L2:
    sta.l world_lines_upper_1
    sta.w round_window_table
    tya
    sta.l world_lines_lower_1
    sep #$20
    inc.w world_object_member_or_tiles,x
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
    rts

; @routine C2:7957 WorldSecondCircleStart
; WHAT IT DOES: Starts channel 2 for a shape cut out by the second window.
; HOW: The channel writes that window's left and right edge in every line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27957, $C278AB)
WorldSecondCircleStart:
    sep #$20
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$2841
    sty.w DMAP2
if !JP == 0
    ldy.w #$8A42
else
    ldy.w #lo16(MenuOrderHandTask)
endif
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    rts

; @routine C2:7981 WorldSecondCircleDraw
; WHAT IT DOES: Draws a flattened circle round the running object into the edges of the second window.
; HOW: As the first window's, with lists of its own and the drawing's other shape, half as high.
; The list is shown only after it has been drawn.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry clear.
    %at($C27981, $C278D5)
WorldSecondCircleDraw:
    ldx.b world_current_object
    inc.w world_object_member_or_tiles,x
    lda.w world_object_member_or_tiles,x
    lsr a
    bcs .L1
    ldy.w #$9176
    bra .L2
.L1:
    ldy.w #$9416
.L2:
    sty.w round_window_table
    lda.b #$7E
    sta.w round_window_bank
    lda.w world_object_x,x
    sta.w window_shape_work_50
    lda.w world_object_y,x
    sta.w window_shape_work_52
    lda.w world_object_tiles_above,x
    sta.w window_shape_work_54
    lda.b #$01
    jsl SystemCircleWindowEntry
    rep #$20
    ldx.b world_current_object
    lda.w round_window_table
    sta.l world_lines_upper_2
    clc
    adc.w #$00E0
    sta.l world_lines_lower_2
    rts

; @routine C2:7A56 WorldNoiseStart
; WHAT IT DOES: Makes layers 1 and 2 jump sideways line by line, as if the picture were torn.
; HOW: Channels 1 and 2 write the two layers' scrolls from the same table. The first list is
; 448 bytes of the game's own program, taken as noise; the second is the plain scroll of layer 1.
; WAITS: no.
; Entry: nothing. Exit: X, the end of the second list.
    %at($C27A56, $C279AA)
WorldNoiseStart:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$0D42
    sty.w DMAP1
    ldy.w #$0F42
    sty.w DMAP2
    ldy.w #$8A35
    sty.w A1T1L
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    sta.w A1B2
    sta.w DASB2
    lda.b #$06
    tsb.b world_line_channels
    rep #$20
    phb
    ldx.w #$0000
    ldy.w #$8B56
    lda.w #$01BF
    mvn $7E,$C0
    lda.b world_object_y_speed
    sta.l world_line_list_1b
    ldx.w #$8DF6
    ldy.w #$8DF8
    lda.w #$01BE
    mvn $7E,$7E
    plb
    rts

; @routine C2:7AAF WorldNoiseMove
; WHAT IT DOES: Makes the torn picture flicker: each half of the screen takes the noise 32 lines further on.
; HOW: Both places in the list move by 64 bytes and go back to its start at the end.
; WAITS: no.
; Entry: nothing. Exit: carry set if the lower half went back to the start.
    %at($C27AAF, $C27A03)
WorldNoiseMove:
    rep #$20
    lda.l world_lines_upper_1
    clc
    adc.w #$0040
    cmp.w #$8D16
    bcc .L1
    lda.w #$8B56
.L1:
    sta.l world_lines_upper_1
    lda.l world_lines_lower_1
    clc
    adc.w #$0040
    cmp.w #$8D16
    bcc .L2
    lda.w #$8B56
.L2:
    sta.l world_lines_lower_1
    rts

; @routine C2:7ADA WorldLinesShowFirst
; WHAT IT DOES: Shows channel 1's first list: with the torn picture, the noise.
; HOW: Notes both halves for the next vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27ADA, $C27A2E)
WorldLinesShowFirst:
    rep #$20
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8C36
    sta.l world_lines_lower_1
    rts

; @routine C2:7AEB WorldLinesShowSecond
; WHAT IT DOES: Shows channel 1's second list: with the torn picture, the plain scroll.
; HOW: Notes both halves for the next vertical blank.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27AEB, $C27A3F)
WorldLinesShowSecond:
    rep #$20
    lda.w #$8DF6
    sta.l world_lines_upper_1
    lda.w #$8ED6
    sta.l world_lines_lower_1
    rts

; @routine C2:7C56 WorldSwayStart
; WHAT IT DOES: Starts channel 1 for swaying layer 2 from side to side line by line.
; HOW: The channel writes the layer's sideways scroll in every line. Both lists are cleared, which
; sets the lines still, and the running object's count too.
; WAITS: no.
; Entry: nothing. Exit: X, the end of what was cleared.
    %at($C27C56, $C27BAA)
WorldSwayStart:
    lda.b #$F0
    sta.l world_channel_1_upper_lines
    sta.l world_channel_1_lower_lines
    tdc
    sta.l world_channel_1_end
    ldy.w #$0F42
    sty.w DMAP1
    ldy.w #$8A35
    sty.w A1T1L
    lda.b #$7E
    sta.w A1B1
    sta.w DASB1
    lda.b #$02
    tsb.b world_line_channels
    ldx.b world_current_object
    stz.w world_object_foot_or_limit,x
    rep #$20
    phb
    tdc
    sta.l world_line_list_1a
    ldx.w #$8B56
    txy
    iny
    lda.w #$045E
    mvn $7E,$7E
    plb
    rts

; @routine C2:7C97 WorldHeaveStart
; WHAT IT DOES: Starts channel 2 for moving layer 2 up and down line by line.
; HOW: As for the swaying, with the layer's other scroll and lists of its own.
; WAITS: no.
; Entry: nothing. Exit: X, the end of what was cleared.
    %at($C27C97, $C27BEB)
WorldHeaveStart:
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_2_lower_lines
    tdc
    sta.l world_channel_2_end
    ldy.w #$1042
    sty.w DMAP2
if !JP == 0
    ldy.w #$8A42
else
    ldy.w #lo16(MenuOrderHandTask)
endif
    sty.w A1T2L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    lda.b #$04
    tsb.b world_line_channels
    ldx.b world_current_object
    stz.w world_object_foot_or_limit,x
    rep #$20
    phb
    tdc
    sta.l world_line_lists_2
    ldx.w #$9176
    txy
    iny
    lda.w #$045E
    mvn $7E,$7E
    plb
    rts

; @routine C2:7CD8 WorldSwayMove
; WHAT IT DOES: Lets the sideways wave through layer 2 run up the screen by a line.
; HOW: Two lists take turns, by a count in the object. The one not shown takes the other a line further
; on and gets a new last line: the next step of a sine, as wide as the object says.
; WAITS: no.
; Entry: nothing. Exit: X, the sine; carry set in the half circle where it is negative.
    %at($C27CD8, $C27C2C)
WorldSwayMove:
    sep #$20
    phb
    ldx.b world_current_object
    inc.w world_object_foot_or_limit,x
    lda.w world_object_foot_or_limit,x
    lsr a
    rep #$20
    bcs .L1
    lda.w #$8B56
    sta.l world_lines_upper_1
    lda.w #$8C36
    sta.l world_lines_lower_1
    ldx.w #$8DF8
    ldy.w #$8B56
    lda.w #$01BD
    mvn $7E,$7E
    ldy.w #$8D14
    bra .L2
.L1:
    lda.w #$8DF6
    sta.l world_lines_upper_1
    lda.w #$8ED6
    sta.l world_lines_lower_1
    ldx.w #$8B58
    ldy.w #$8DF6
    lda.w #$01BD
    mvn $7E,$7E
    ldy.w #$8FB4
.L2:
    sty.b world_object_tiles
    plb
    ldy.b world_current_object
    clc
    lda.w world_object_member_or_tiles,y
    adc.w #$0010
    sta.w world_object_member_or_tiles,y
    jsl WorldSineFine
    tax
    php
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sep #$20
    sta.w WRMPYA
    lda.w world_object_tiles_above,y
    sta.w WRMPYB
    lda.b #$7E
    sta.b world_object_x_fraction
    tdc
    lda.w RDMPYH
    rep #$20
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b [world_object_tiles]
    rts

; @routine C2:7D5E WorldHeaveMove
; WHAT IT DOES: Lets the up and down wave through layer 2 run up the screen by a line.
; HOW: The same with channel 2's lists.
; WAITS: no.
; Entry: nothing. Exit: X, the sine; carry set in the half circle where it is negative.
    %at($C27D5E, $C27CB2)
WorldHeaveMove:
    sep #$20
    phb
    ldx.b world_current_object
    inc.w world_object_foot_or_limit,x
    lda.w world_object_foot_or_limit,x
    lsr a
    rep #$20
    bcs .L1
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$9256
    sta.l world_lines_lower_2
    ldx.w #$9418
    ldy.w #$9176
    lda.w #$01BD
    mvn $7E,$7E
    ldy.w #$9334
    bra .L2
.L1:
    lda.w #$9416
    sta.l world_lines_upper_2
    lda.w #$94F6
    sta.l world_lines_lower_2
    ldx.w #$9178
    ldy.w #$9416
    lda.w #$01BD
    mvn $7E,$7E
    ldy.w #$95D4
.L2:
    sty.b world_object_tiles
    plb
    ldy.b world_current_object
    clc
    lda.w world_object_member_or_tiles,y
    adc.w #$0010
    sta.w world_object_member_or_tiles,y
    jsl WorldSineFine
    tax
    php
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sep #$20
    sta.w WRMPYA
    lda.w world_object_tiles_above,y
    sta.w WRMPYB
    lda.b #$7E
    sta.b world_object_x_fraction
    tdc
    lda.w RDMPYH
    rep #$20
    plp
    bpl .L4
    eor.w #$FFFF
    inc a
.L4:
    sta.b [world_object_tiles]
    rts
