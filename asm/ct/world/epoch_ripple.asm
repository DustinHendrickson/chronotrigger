; The background of the Epoch's dial: a mode 7 picture whose matrix changes from line to line and flows.

; @routine C2:6F85 WorldEpochRipple
; WHAT IT DOES: The object that lets the dial's background flow, once a frame.
; HOW: Its state picks one of two routines: start, and move on.
; WAITS: no.
; Entry: X, the object. Exit: carry as that routine leaves it, always clear.
    %at($C26F85, $C26ED9)
WorldEpochRipple:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEpochRippleState,x)

; @routine C2:6F92 WorldEpochRippleStart
; WHAT IT DOES: Fills the first lists for the flowing background and starts the four channels that send them.
; HOW: Channels 2 and 5 write the matrix's two scales, 3 and 4 its two shears, a word each a line. The
; angle grows by 4 a line; the scale is its cosine, the shear the sine an eighth of a turn
; further on. The angle reached is kept for the next lines.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C26F92, $C26EE6)
WorldEpochRippleStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    stz.w world_object_y,x
    stz.w world_trail_try,x
    lda.b #$F0
    sta.l world_channel_2_upper_lines
    sta.l world_channel_3_upper_lines
    sta.l world_channel_2_lower_lines
    sta.l world_channel_3_lower_lines
    tdc
    sta.l world_channel_2_end
    sta.l world_channel_3_end
    ldy.w #$1B42
    sty.w DMAP2
    ldy.w #$1E42
    sty.w DMAP5
if !JP == 0
    ldy.w #$8A42
else
    ldy.w #lo16(MenuOrderHandTask)
endif
    sty.w A1T2L
    sty.w A1T5L
    lda.b #$7E
    sta.w A1B2
    sta.w DASB2
    sta.w A1B5
    sta.w DASB5
    ldy.w #$1C42
    sty.w DMAP3
    ldy.w #$1D42
    sty.w DMAP4
    ldy.w #$8A4F
    sty.w A1T3L
    sty.w A1T4L
    lda.b #$7E
    sta.w A1B3
    sta.w DASB3
    sta.w A1B4
    sta.w DASB4
    lda.b #$3C
    tsb.b world_line_channels
    lda.b #$02
    trb.w world_line_lists_shown
    rep #$20
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$9256
    sta.l world_lines_lower_2
    sep #$20
    ldx.w #$9176
    stx.b world_object_tiles
    lda.b #$04
    trb.w world_line_lists_shown
    rep #$20
    lda.w #$9796
    sta.l world_lines_upper_3
    lda.w #$9876
    sta.l world_lines_lower_3
    sep #$20
    ldy.w #$9796
    sty.b world_tile_kinds_pointer
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.b world_current_object
    lda.w world_object_y,x
    sta.b world_look_x
    lda.w #$00E0
    sta.b world_argument_1
.L1:
    lda.b world_look_x
    jsl WorldCosineFine
    ldy.b world_object_tiles
    sta.w world_argument_1,y
    iny
    iny
    sty.b world_object_tiles
    lda.b world_look_x
    clc
    adc.w #$0080
    jsl WorldSineFine
    ldy.b world_tile_kinds_pointer
    sta.w world_argument_1,y
    iny
    iny
    sty.b world_tile_kinds_pointer
    lda.b world_look_x
    clc
    adc.w #$0004
    sta.b world_look_x
    dec.b world_argument_1
    bne .L1
    ldx.b world_current_object
    lda.b world_look_x
    sta.w world_object_y,x
    sep #$20
    plb
    clc
    rts

; @routine C2:7087 WorldEpochRippleFlow
; WHAT IT DOES: Moves the flowing background up by a line.
; HOW: The pair of lists that is not shown takes the other one a line further on and gets one
; new line at the bottom, for the next angle; the next vertical blank shows it.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C27087, $C26FDB)
WorldEpochRippleFlow:
    rep #$20
    phb
    lda.w world_line_lists_shown
    bit.w #$0002
    bne .L1
    lda.w #$0002
    tsb.w world_line_lists_shown
    lda.w #$9416
    sta.l world_lines_upper_2
    lda.w #$94F6
    sta.l world_lines_lower_2
    lda.w #$9A36
    sta.l world_lines_upper_3
    lda.w #$9B16
    sta.l world_lines_lower_3
    ldy.w #$9416
    ldx.w #$9178
    lda.w #$01BE
    mvn $7E,$7E
    ldy.w #$9A36
    ldx.w #$9798
    lda.w #$01BE
    mvn $7E,$7E
    ldx.w #$9416
    ldy.w #$9A36
    bra .L2
.L1:
    lda.w #$0002
    trb.w world_line_lists_shown
    lda.w #$9176
    sta.l world_lines_upper_2
    lda.w #$9256
    sta.l world_lines_lower_2
    lda.w #$9796
    sta.l world_lines_upper_3
    lda.w #$9876
    sta.l world_lines_lower_3
    ldy.w #$9176
    ldx.w #$9418
    lda.w #$01BE
    mvn $7E,$7E
    ldy.w #$9796
    ldx.w #$9A38
    lda.w #$01BE
    mvn $7E,$7E
    ldx.w #$9176
    ldy.w #$9796
.L2:
    stx.b world_object_tiles
    sty.b world_tile_kinds_pointer
    ldy.b world_current_object
    lda.w world_object_y,y
    jsl WorldCosineFine
    ldx.b world_object_tiles
    sta.w world_line_list_last,x
    lda.w world_object_y,y
    clc
    adc.w #$0080
    jsl WorldSineFine
    ldx.b world_tile_kinds_pointer
    sta.w world_line_list_last,x
    lda.w world_object_y,y
    clc
    adc.w #$0004
    sta.w world_object_y,y
    plb
    clc
    rts

; The jump table of WorldEpochRipple.
    %at($C26F8E, $C26EE2)
WorldEpochRippleState:
    dw lo16(WorldEpochRippleStart)
    dw lo16(WorldEpochRippleFlow)
