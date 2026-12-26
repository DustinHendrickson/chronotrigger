; Effects made with the two windows' edges, line by line.
; 
; Two tables, one for even and one for odd frames, hold four bytes for each line: left and right edge of the
; first window, then of the second. A left edge past the right one closes the window on that line. A routine
; writes the table of the frame that comes, while the other one is shown.

; @routine D1:EBFF BattleGfxScreenSwingBeam
; WHAT IT DOES: Draws a beam from above that swings from side to side and ends on the target.
; HOW: The top's left end swings by up to 40 points about 176, by the sine of the frame's number; the beam is
; 32 wide at the top and at the target. The four corners go into the record that the operand names, and the
; common routine draws them.
; WAITS: no.
; Entry: a, high byte used (0 in use); the operand, which record. Exit: a, high byte 0.
    %at($D1EBFF, $D1EBFF)
BattleGfxScreenSwingBeam:
    lda.b #$28
    sta.l WRMPYA
    lda.b battle_frame_count
    bmi .L1
    tax
    lda.l sine_sizes,x
    sta.l WRMPYB
    nop
    lda.b [screen_script_pointer]
    tax
    lda.l RDMPYH
    bra .L2
.L1:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYB
    nop
    lda.b [screen_script_pointer]
    tax
    lda.l RDMPYH
    eor.b #$FF
    inc a
.L2:
    clc
    adc.b #$B0
    sta.w beam_corners,x
    stz.w beam_corners+2,x
    clc
    adc.b #$20
    sta.w beam_corners+4,x
    stz.w beam_corners+6,x
    lda.w action_points
    sec
    sbc.b #$10
    sta.w beam_corners+8,x
    clc
    adc.b #$20
    sta.w beam_corners+12,x
    lda.w action_points+1
    sta.w beam_corners+10,x
    sta.w beam_corners+14,x
    jsl BattleGfxDrawShape
    rtl

; @routine D1:EDCD BattleGfxScreenCrossBar
; WHAT IT DOES: Draws one of the two bars of a cross that opens over the target: the upright one, or the one
; across.
; HOW: Each frame the bar is a point wider to both sides, up to 8 or 9. The upright bar is the first window,
; the same on all 212 lines; the other is the second window, whole lines about the target's height.
; WAITS: no.
; Entry: the operand, 0 for upright. Exit: a, high byte 0.
    %at($D1EDCD, $D1EDCD)
BattleGfxScreenCrossBar:
    lda.b [screen_script_pointer]
    bne .L8
    lda.w action_points
    sec
    sbc.w window_wave_count
    bcs .L1
    tdc
.L1:
    sta.b screen_scratch
    lda.w action_points
    clc
    adc.w window_wave_count
    bcc .L2
    lda.b #$FF
.L2:
    sta.b screen_scratch+1
    lda.w window_wave_count
    cmp.b #$08
    bcs .L3
    inc.w window_wave_count
.L3:
    tdc
    tax
    rep #$20
    lda.b battle_frame_count
    and.w #$0001
    beq .L5
    lda.b screen_scratch
.L4:
    sta.w line_table_two,x
    sta.w line_table_two+212,x
    sta.w line_table_two+424,x
    sta.w line_table_two+636,x
    inx
    inx
    inx
    inx
    cpx.w #$00D4
    bne .L4
    bra .L7
.L5:
    lda.b screen_scratch
.L6:
    sta.w line_table_one,x
    sta.w line_table_one+212,x
    sta.w line_table_one+424,x
    sta.w line_table_one+636,x
    inx
    inx
    inx
    inx
    cpx.w #$00D4
    bne .L6
.L7:
    tdc
    sep #$20
    rtl
.L8:
    lda.w action_points+1
    sec
    sbc.w window_wave_count+1
    bcs .L9
    tdc
.L9:
    sta.b screen_scratch
    lda.w action_points+1
    clc
    adc.w window_wave_count+1
    bcs .L10
    cmp.b #$D4
    bcc .L11
.L10:
    lda.b #$D4
.L11:
    sta.b screen_scratch+1
    lda.w window_wave_count+1
    cmp.b #$09
    bcs .L12
    inc.w window_wave_count+1
.L12:
    tdc
    tax
    lda.b screen_scratch
    rep #$20
    asl a
    asl a
    tax
    lda.b screen_scratch+1
    and.w #$00FF
    asl a
    asl a
    sta.b screen_scratch
    cpx.b screen_scratch
    beq .L16
    lda.b battle_frame_count
    and.w #$0001
    beq .L14
    lda.w #$FF00
.L13:
    sta.w line_table_two+2,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L13
    bra .L16
.L14:
    lda.w #$FF00
.L15:
    sta.w line_table_one+2,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L15
.L16:
    tdc
    sep #$20
    rtl

; @routine D1:F5CD BattleGfxScreenKeepPoints
; WHAT IT DOES: Notes where the action's first three points are, in one of two sets of corners.
; HOW: The operand picks the set: the ways across and down of each point go to the triangle's own tables.
; WAITS: no.
; Entry: a, high byte used (0 in use); the operand. Exit: nothing.
    %at($D1F5CD, $D1F5CD)
BattleGfxScreenKeepPoints:
    lda.b [screen_script_pointer]
    tax
    lda.w action_points
    sta.w triangle_corners,x
    lda.w action_points+2
    sta.w triangle_corners+4,x
    lda.w action_points+4
    sta.w triangle_corners+8,x
    lda.w action_points+1
    sta.w triangle_corners+2,x
    lda.w action_points+3
    sta.w triangle_corners+6,x
    lda.w action_points+5
    sta.w triangle_corners+10,x
    rtl

; @routine D1:F5F5 BattleGfxEchoWindow
; WHAT IT DOES: Gives the second window the shape that the first one had a frame ago.
; HOW: Copies the first window's edges from the other frame's table, 224 lines, eight lines 28 apart at a
; time.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1F5F5, $D1F5F5)
BattleGfxEchoWindow:
    tdc
    tax
    rep #$20
    sep #$10
    lda.b battle_frame_count
    and.w #$0001
    beq .L2
.L1:
    lda.w line_table_one,x
    sta.w line_table_two+2,x
    lda.w line_table_one+112,x
    sta.w line_table_two+114,x
    lda.w line_table_one+224,x
    sta.w line_table_two+226,x
    lda.w line_table_one+336,x
    sta.w line_table_two+338,x
    lda.w line_table_one+448,x
    sta.w line_table_two+450,x
    lda.w line_table_one+560,x
    sta.w line_table_two+562,x
    lda.w line_table_one+672,x
    sta.w line_table_two+674,x
    lda.w line_table_one+784,x
    sta.w line_table_two+786,x
    inx
    inx
    inx
    inx
    cpx.b #$70
    bne .L1
    bra .L3
.L2:
    lda.w line_table_two,x
    sta.w line_table_one+2,x
    lda.w line_table_two+112,x
    sta.w line_table_one+114,x
    lda.w line_table_two+224,x
    sta.w line_table_one+226,x
    lda.w line_table_two+336,x
    sta.w line_table_one+338,x
    lda.w line_table_two+448,x
    sta.w line_table_one+450,x
    lda.w line_table_two+560,x
    sta.w line_table_one+562,x
    lda.w line_table_two+672,x
    sta.w line_table_one+674,x
    lda.w line_table_two+784,x
    sta.w line_table_one+786,x
    inx
    inx
    inx
    inx
    cpx.b #$70
    bne .L2
.L3:
    tdc
    sep #$20
    rep #$10
    rtl

; @routine D1:FB68 BattleGfxScreenNarrowBand
; WHAT IT DOES: The script's command that makes the band in the middle of the picture narrower.
; HOW: Adds the operand to the band's distance from both sides.
; WAITS: no.
; Entry: the operand. Exit: nothing.
    %at($D1FB68, $D1FB68)
BattleGfxScreenNarrowBand:
    lda.w window_fill_count+1
    clc
    adc.b [screen_script_pointer]
    sta.w window_fill_count+1
    rtl

; @routine D1:FB72 BattleGfxScreenMiddleBand
; WHAT IT DOES: Draws a band across the middle of the picture that opens up and down.
; HOW: The operand is added to the band's half height. From line 106 up and down by that much, the first
; window is open between the band's two sides.
; WAITS: no.
; Entry: a, high byte used (0 in use); the operand. Exit: a, high byte 0.
    %at($D1FB72, $D1FB72)
BattleGfxScreenMiddleBand:
    lda.w window_fill_count
    clc
    adc.b [screen_script_pointer]
    sta.w window_fill_count
    lda.w window_fill_count+1
    sta.b screen_scratch+4
    eor.b #$FF
    sta.b screen_scratch+5
    lda.w window_fill_count
    clc
    adc.b #$6A
    sta.b screen_scratch
    lda.b #$6A
    sec
    sbc.w window_fill_count
    rep #$20
    asl a
    asl a
    tax
    lda.b screen_scratch
    and.w #$00FF
    asl a
    asl a
    sta.b screen_scratch
    cpx.b screen_scratch
    beq .L4
    lda.b battle_frame_count
    and.w #$0001
    beq .L2
    lda.b screen_scratch+4
.L1:
    sta.w line_table_two,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L1
    bra .L4
.L2:
    lda.w #$FF00
    lda.b screen_scratch+4
.L3:
    sta.w line_table_one,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L3
.L4:
    tdc
    sep #$20
    rtl

; @routine D1:FBCE BattleGfxFillWindows
; WHAT IT DOES: Closes or opens the windows on the whole picture, one of four ways.
; HOW: By a table of routines.
; WAITS: no.
; Entry: x, twice the way: both closed, the first closed, the second closed, the first open. Exit: a, high
; byte as the routine leaves it.
    %at($D1FBCE, $D1FBCE)
BattleGfxFillWindows:
    jsr.w (BattleGfxWindowFillWay,x)
    rtl

; @routine D1:FBDA BattleGfxOpenFirstWindow
; WHAT IT DOES: Opens the first window on the whole picture.
; HOW: Edges 0 and 255 on every line of the coming frame's table.
; WAITS: no.
; Entry: nothing. Exit: a, high byte $FF.
    %at($D1FBDA, $D1FBDA)
BattleGfxOpenFirstWindow:
    lda.b battle_frame_count
    and.b #$01
    beq .L2
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$FF00
.L1:
    sta.w line_table_two_lead,x
    sta.w line_table_two+108,x
    sta.w line_table_two+220,x
    sta.w line_table_two+332,x
    sta.w line_table_two+444,x
    sta.w line_table_two+556,x
    sta.w line_table_two+668,x
    sta.w line_table_two+780,x
    dex
    dex
    dex
    dex
    bne .L1
    rep #$10
    sep #$20
    rts
.L2:
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$FF00
.L3:
    sta.w line_table_one_lead,x
    sta.w line_table_one+108,x
    sta.w line_table_one+220,x
    sta.w line_table_one+332,x
    sta.w line_table_one+444,x
    sta.w line_table_one+556,x
    sta.w line_table_one+668,x
    sta.w line_table_one+780,x
    dex
    dex
    dex
    dex
    bne .L3
    rep #$10
    sep #$20
    rts

; @routine D1:FC38 BattleGfxCloseFirstWindow
; WHAT IT DOES: Closes the first window on the whole picture.
; HOW: Edges 255 and 0 on every line of the coming frame's table.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1FC38, $D1FC38)
BattleGfxCloseFirstWindow:
    lda.b battle_frame_count
    and.b #$01
    beq .L2
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$00FF
.L1:
    sta.w line_table_two_lead,x
    sta.w line_table_two+108,x
    sta.w line_table_two+220,x
    sta.w line_table_two+332,x
    sta.w line_table_two+444,x
    sta.w line_table_two+556,x
    sta.w line_table_two+668,x
    sta.w line_table_two+780,x
    dex
    dex
    dex
    dex
    bne .L1
    rep #$10
    sep #$20
    rts
.L2:
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$00FF
.L3:
    sta.w line_table_one_lead,x
    sta.w line_table_one+108,x
    sta.w line_table_one+220,x
    sta.w line_table_one+332,x
    sta.w line_table_one+444,x
    sta.w line_table_one+556,x
    sta.w line_table_one+668,x
    sta.w line_table_one+780,x
    dex
    dex
    dex
    dex
    bne .L3
    rep #$10
    sep #$20
    rts

; @routine D1:FC96 BattleGfxCloseSecondWindow
; WHAT IT DOES: Closes the second window on the whole picture.
; HOW: Edges 255 and 0 on every line of the coming frame's table.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1FC96, $D1FC96)
BattleGfxCloseSecondWindow:
    lda.b battle_frame_count
    and.b #$01
    beq .L2
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$00FF
.L1:
    sta.w line_table_two_lead+2,x
    sta.w line_table_two+110,x
    sta.w line_table_two+222,x
    sta.w line_table_two+334,x
    sta.w line_table_two+446,x
    sta.w line_table_two+558,x
    sta.w line_table_two+670,x
    sta.w line_table_two+782,x
    dex
    dex
    dex
    dex
    bne .L1
    rep #$10
    sep #$20
    rts
.L2:
    rep #$20
    sep #$10
    ldx.b #$70
    lda.w #$00FF
.L3:
    sta.w line_table_one_lead+2,x
    sta.w line_table_one+110,x
    sta.w line_table_one+222,x
    sta.w line_table_one+334,x
    sta.w line_table_one+446,x
    sta.w line_table_one+558,x
    sta.w line_table_one+670,x
    sta.w line_table_one+782,x
    dex
    dex
    dex
    dex
    bne .L3
    rep #$10
    sep #$20
    rts

; @routine D1:FCF4 BattleGfxCloseBothWindows
; WHAT IT DOES: Closes both windows on the whole picture.
; HOW: Edges 255 and 0 in every word of the coming frame's table, sixteen blocks of 14 lines side by side.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1FCF4, $D1FCF4)
BattleGfxCloseBothWindows:
    lda.b battle_frame_count
    and.b #$01
    beq .L2
    rep #$20
    sep #$10
    ldx.b #$38
    lda.w #$00FF
.L1:
    sta.w line_table_two_lead+2,x
    sta.w line_table_two+54,x
    sta.w line_table_two+110,x
    sta.w line_table_two+166,x
    sta.w line_table_two+222,x
    sta.w line_table_two+278,x
    sta.w line_table_two+334,x
    sta.w line_table_two+390,x
    sta.w line_table_two+446,x
    sta.w line_table_two+502,x
    sta.w line_table_two+558,x
    sta.w line_table_two+614,x
    sta.w line_table_two+670,x
    sta.w line_table_two+726,x
    sta.w line_table_two+782,x
    sta.w line_table_two+838,x
    dex
    dex
    bne .L1
    rep #$10
    sep #$20
    rts
.L2:
    rep #$20
    sep #$10
    ldx.b #$38
    lda.w #$00FF
.L3:
    sta.w line_table_one_lead+2,x
    sta.w line_table_one+54,x
    sta.w line_table_one+110,x
    sta.w line_table_one+166,x
    sta.w line_table_one+222,x
    sta.w line_table_one+278,x
    sta.w line_table_one+334,x
    sta.w line_table_one+390,x
    sta.w line_table_one+446,x
    sta.w line_table_one+502,x
    sta.w line_table_one+558,x
    sta.w line_table_one+614,x
    sta.w line_table_one+670,x
    sta.w line_table_one+726,x
    sta.w line_table_one+782,x
    sta.w line_table_one+838,x
    dex
    dex
    bne .L3
    rep #$10
    sep #$20
    rts

; @routine D1:FD7E BattleGfxScreenMirrorWindow
; WHAT IT DOES: Gives the second window the shape that the first one had a frame ago, turned left for right.
; HOW: Both edges are counted from the other side and change places. The operand says how many half lines
; down it begins; 224 lines are done from there, past the table's end if it is not 0.
; WAITS: no.
; Entry: the operand. Exit: a, high byte 0.
    %at($D1FD7E, $D1FD7E)
BattleGfxScreenMirrorWindow:
    lda.b [screen_script_pointer]
    asl a
    tax
    rep #$20
    sep #$10
    txa
    clc
    adc.w #$0070
    sta.b screen_scratch
    lda.b battle_frame_count
    and.w #$0001
    beq .L2
.L1:
    lda.w line_table_one,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+2,x
    lda.w line_table_one+112,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+114,x
    lda.w line_table_one+224,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+226,x
    lda.w line_table_one+336,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+338,x
    lda.w line_table_one+448,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+450,x
    lda.w line_table_one+560,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+562,x
    lda.w line_table_one+672,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+674,x
    lda.w line_table_one+784,x
    eor.w #$FFFF
    xba
    sta.w line_table_two+786,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L1
    bra .L3
.L2:
    lda.w line_table_two,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+2,x
    lda.w line_table_two+112,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+114,x
    lda.w line_table_two+224,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+226,x
    lda.w line_table_two+336,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+338,x
    lda.w line_table_two+448,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+450,x
    lda.w line_table_two+560,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+562,x
    lda.w line_table_two+672,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+674,x
    lda.w line_table_two+784,x
    eor.w #$FFFF
    xba
    sta.w line_table_one+786,x
    inx
    inx
    inx
    inx
    cpx.b screen_scratch
    bne .L2
.L3:
    tdc
    sep #$20
    rep #$10
    rtl

; The jump table of BattleGfxFillWindows.
    %at($D1FBD2, $D1FBD2)
BattleGfxWindowFillWay:
    dw lo16(BattleGfxCloseBothWindows)
    dw lo16(BattleGfxCloseFirstWindow)
    dw lo16(BattleGfxCloseSecondWindow)
    dw lo16(BattleGfxOpenFirstWindow)
