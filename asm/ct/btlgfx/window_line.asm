; A window whose edge is a slanting line through the middle of the screen, and the direction from one point
; to another. Directions are 256ths of a circle: 0 to the right, $40 down, $80 to the left, $C0 up.
; 
; The line turns about the middle like the hand of a clock. It cuts the picture in two; one of the two
; windows covers one side of it. The two window tables that take turns have four bytes a line of the screen:
; left and right edge of the first window, then of the second. A line with the left edge at 255 and the right
; one at 0 is not covered at all.

; @routine CE:E7CF BattleGfxScreenDirection
; WHAT IT DOES: Works out the direction from one point of the screen to another.
; HOW: The distances across and down, in steps of 8 dots, pick an angle of the first quarter from a table of
; 32 by 32. The signs of the distances then turn it into the right quarter. The points themselves are moved
; in work RAM so that the first lies on a multiple of 8.
; WAITS: no.
; Entry: the two points in work RAM. Exit: 0; the direction is in work RAM.
    %at($CEE7CF, $CEE7CF)
BattleGfxScreenDirection:
    lda.b factor_or_from_point_x
    and.b #$07
    sta.b screen_scratch
    lda.b factor_or_from_point_x
    sec
    sbc.b screen_scratch
    sta.b factor_or_from_point_x
    lda.b factor_or_to_point_x
    sec
    sbc.b screen_scratch
    sta.b factor_or_to_point_x
    lda.b from_point_y
    and.b #$07
    sta.b screen_scratch
    lda.b from_point_y
    sec
    sbc.b screen_scratch
    sta.b from_point_y
    lda.b to_point_y
    sec
    sbc.b screen_scratch
    sta.b to_point_y
    lda.b factor_or_from_point_x
    sec
    sbc.b factor_or_to_point_x
    sta.b result_or_point_distance_x
    lda.b #$00
    sbc.b #$00
    sta.b result_or_point_distance_x+1
    lda.b from_point_y
    sec
    sbc.b to_point_y
    sta.b remainder_or_point_distance_y
    lda.b #$00
    sbc.b #$00
    sta.b remainder_or_point_distance_y+1
    lda.b result_or_point_distance_x
    eor.b result_or_point_distance_x+1
    sec
    sbc.b result_or_point_distance_x+1
    sta.b screen_scratch+3
    stz.b screen_scratch+4
    lda.b remainder_or_point_distance_y
    eor.b remainder_or_point_distance_y+1
    sec
    sbc.b remainder_or_point_distance_y+1
    sta.b screen_scratch+5
    stz.b screen_scratch+6
    rep #$20
    lda.b screen_scratch+3
    bit.w #$0004
    beq .L1
    clc
    adc.w #$0008
    sta.b screen_scratch+3
.L1:
    lda.b screen_scratch+5
    bit.w #$0004
    beq .L2
    clc
    adc.w #$0008
    sta.b screen_scratch+5
.L2:
    lda.b screen_scratch+3
    lsr a
    lsr a
    lsr a
    sta.b screen_scratch+1
    lda.b screen_scratch+5
    and.w #$FFF8
    asl a
    asl a
    clc
    adc.b screen_scratch+1
    sta.b screen_scratch+7
    tdc
    sep #$20
    ldx.b screen_scratch+7
    lda.l quarter_directions,x
    sta.b screen_scratch
    lda.b result_or_point_distance_x+1
    bmi .L4
    lda.b remainder_or_point_distance_y+1
    bmi .L3
    lda.b #$80
    clc
    adc.b screen_scratch
    sta.b screen_scratch
    rtl
.L3:
    lda.b #$80
    sec
    sbc.b screen_scratch
    sta.b screen_scratch
    rtl
.L4:
    lda.b remainder_or_point_distance_y+1
    bmi .L5
    lda.b #$00
    sec
    sbc.b screen_scratch
    sta.b screen_scratch
.L5:
    rtl

; @routine CE:E885 BattleGfxOpenLineWindow
; WHAT IT DOES: Prepares the edge of a window that a slanting line will not draw: the right one at 255 while
; the line points into the lower half of the screen, the left one at 0 while it points into the upper half.
; HOW: The table of this frame, the window, and bit 7 of the line's direction pick the byte that is filled in
; every line. For the upper half the noted offset of the window goes up by one, so that the drawing meets the
; right edges.
; WAITS: no.
; Entry: the window's flags noted in work RAM; a, of which only the high byte counts. Exit: A's high byte.
    %at($CEE885, $CEE885)
BattleGfxOpenLineWindow:
    ldy.b #$38
    lda.b battle_frame_count
    and.b #$01
    bne .L1
    jmp.w .L9
.L1:
    lda.w line_angle
    bmi .L5
    lda.b screen_scratch
    and.b #$02
    beq .L3
    lda.b #$FF
.L2:
    sta.w line_table_two_lead+3,y
    sta.w line_table_two+55,y
    sta.w line_table_two+111,y
    sta.w line_table_two+167,y
    sta.w line_table_two+223,y
    sta.w line_table_two+279,y
    sta.w line_table_two+335,y
    sta.w line_table_two+391,y
    sta.w line_table_two+447,y
    sta.w line_table_two+503,y
    sta.w line_table_two+559,y
    sta.w line_table_two+615,y
    sta.w line_table_two+671,y
    sta.w line_table_two+727,y
    sta.w line_table_two+783,y
    sta.w line_table_two+839,y
    dey
    dey
    dey
    dey
    bne .L2
    rts
.L3:
    lda.b #$FF
.L4:
    sta.w line_table_two_lead+1,y
    sta.w line_table_two+53,y
    sta.w line_table_two+109,y
    sta.w line_table_two+165,y
    sta.w line_table_two+221,y
    sta.w line_table_two+277,y
    sta.w line_table_two+333,y
    sta.w line_table_two+389,y
    sta.w line_table_two+445,y
    sta.w line_table_two+501,y
    sta.w line_table_two+557,y
    sta.w line_table_two+613,y
    sta.w line_table_two+669,y
    sta.w line_table_two+725,y
    sta.w line_table_two+781,y
    sta.w line_table_two+837,y
    dey
    dey
    dey
    dey
    bne .L4
    rts
.L5:
    lda.b screen_scratch
    and.b #$02
    beq .L7
    tdc
.L6:
    sta.w line_table_two_lead+2,y
    sta.w line_table_two+54,y
    sta.w line_table_two+110,y
    sta.w line_table_two+166,y
    sta.w line_table_two+222,y
    sta.w line_table_two+278,y
    sta.w line_table_two+334,y
    sta.w line_table_two+390,y
    sta.w line_table_two+446,y
    sta.w line_table_two+502,y
    sta.w line_table_two+558,y
    sta.w line_table_two+614,y
    sta.w line_table_two+670,y
    sta.w line_table_two+726,y
    sta.w line_table_two+782,y
    sta.w line_table_two+838,y
    dey
    dey
    dey
    dey
    bne .L6
    inc.b screen_scratch
    rts
.L7:
    tdc
.L8:
    sta.w line_table_two_lead,y
    sta.w line_table_two+52,y
    sta.w line_table_two+108,y
    sta.w line_table_two+164,y
    sta.w line_table_two+220,y
    sta.w line_table_two+276,y
    sta.w line_table_two+332,y
    sta.w line_table_two+388,y
    sta.w line_table_two+444,y
    sta.w line_table_two+500,y
    sta.w line_table_two+556,y
    sta.w line_table_two+612,y
    sta.w line_table_two+668,y
    sta.w line_table_two+724,y
    sta.w line_table_two+780,y
    sta.w line_table_two+836,y
    dey
    dey
    dey
    dey
    bne .L8
    inc.b screen_scratch
    rts
.L9:
    lda.w line_angle
    bmi .L13
    lda.b screen_scratch
    and.b #$02
    beq .L11
    lda.b #$FF
.L10:
    sta.w line_table_one_lead+3,y
    sta.w line_table_one+55,y
    sta.w line_table_one+111,y
    sta.w line_table_one+167,y
    sta.w line_table_one+223,y
    sta.w line_table_one+279,y
    sta.w line_table_one+335,y
    sta.w line_table_one+391,y
    sta.w line_table_one+447,y
    sta.w line_table_one+503,y
    sta.w line_table_one+559,y
    sta.w line_table_one+615,y
    sta.w line_table_one+671,y
    sta.w line_table_one+727,y
    sta.w line_table_one+783,y
    sta.w line_table_one+839,y
    dey
    dey
    dey
    dey
    bne .L10
    rts
.L11:
    lda.b #$FF
.L12:
    sta.w line_table_one_lead+1,y
    sta.w line_table_one+53,y
    sta.w line_table_one+109,y
    sta.w line_table_one+165,y
    sta.w line_table_one+221,y
    sta.w line_table_one+277,y
    sta.w line_table_one+333,y
    sta.w line_table_one+389,y
    sta.w line_table_one+445,y
    sta.w line_table_one+501,y
    sta.w line_table_one+557,y
    sta.w line_table_one+613,y
    sta.w line_table_one+669,y
    sta.w line_table_one+725,y
    sta.w line_table_one+781,y
    sta.w line_table_one+837,y
    dey
    dey
    dey
    dey
    bne .L12
    rts
.L13:
    lda.b screen_scratch
    and.b #$02
    beq .L15
    tdc
.L14:
    sta.w line_table_one_lead+2,y
    sta.w line_table_one+54,y
    sta.w line_table_one+110,y
    sta.w line_table_one+166,y
    sta.w line_table_one+222,y
    sta.w line_table_one+278,y
    sta.w line_table_one+334,y
    sta.w line_table_one+390,y
    sta.w line_table_one+446,y
    sta.w line_table_one+502,y
    sta.w line_table_one+558,y
    sta.w line_table_one+614,y
    sta.w line_table_one+670,y
    sta.w line_table_one+726,y
    sta.w line_table_one+782,y
    sta.w line_table_one+838,y
    dey
    dey
    dey
    dey
    bne .L14
    inc.b screen_scratch
    rts
.L15:
    tdc
.L16:
    sta.w line_table_one_lead,y
    sta.w line_table_one+52,y
    sta.w line_table_one+108,y
    sta.w line_table_one+164,y
    sta.w line_table_one+220,y
    sta.w line_table_one+276,y
    sta.w line_table_one+332,y
    sta.w line_table_one+388,y
    sta.w line_table_one+444,y
    sta.w line_table_one+500,y
    sta.w line_table_one+556,y
    sta.w line_table_one+612,y
    sta.w line_table_one+668,y
    sta.w line_table_one+724,y
    sta.w line_table_one+780,y
    sta.w line_table_one+836,y
    dey
    dey
    dey
    dey
    bne .L16
    inc.b screen_scratch
    rts

; @routine CE:EA7E BattleGfxDrawLineWindowFar
; WHAT IT DOES: Draws the window with a slanting edge, for callers in other banks.
; HOW: Calls the routine behind it.
; WAITS: no.
; Entry: a, the flags: bit 1 for the second window; the line in work RAM. Exit: A's high byte.
    %at($CEEA7E, $CEEA7E)
BattleGfxDrawLineWindowFar:
    jsr.w BattleGfxDrawLineWindow
    rtl

; @routine CE:EA82 BattleGfxDrawLineWindow
; WHAT IT DOES: Makes one window cover the part of the screen on one side of a slanting line through its
; middle.
; HOW: The line is worked out from the middle to the border of the screen: the slant dot by dot, then the
; lines beyond its end. The other half of the screen is the same turned by half a circle, so its edges are
; the first half's from the other end, taken from 255. In the lower half the left edges are drawn, in the
; upper half the right ones. For a line that points straight to the right only the lower half is written, as
; not covered; the upper half's left edges stay as they were in this table.
; WAITS: no.
; Entry: a, the flags: bit 1 for the second window; in work RAM the first line and edge, the way and
; direction of the slant, and the line's direction. Exit: 0.
    %at($CEEA82, $CEEA82)
BattleGfxDrawLineWindow:
    pha
    tay
    sty.b screen_scratch
    sep #$10
    jsr.w BattleGfxOpenLineWindow
    rep #$10
    lda.b screen_scratch+12
    rep #$20
    asl a
    asl a
    clc
    adc.b screen_scratch
    sta.b screen_scratch+2
    tdc
    sep #$20
    lda.b battle_frame_count
    and.b #$01
    beq .L1
    jmp.w .L37
.L1:
    lda.w line_angle
    bpl .L6
    ldy.b screen_scratch
    cpy.b screen_scratch+2
    beq .L6
    lda.b screen_scratch+10
    beq .L3
    cmp.b #$FF
    bne .L5
    rep #$20
    lda.w #$037C
    clc
    adc.b screen_scratch
    tax
    tdc
    sep #$20
    lda.b #$FF
.L2:
    sta.w line_table_one,y
    sta.w line_table_one_lead+3,x
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L2
    bra .L6
.L3:
    rep #$20
    lda.w #$00FF
.L4:
    sta.w line_table_one_lead+3,y
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L4
    tdc
    sep #$20
    bra .L6
.L5:
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L5
.L6:
    ldy.b screen_scratch+2
    lda.w line_length_x
    tax
    stx.b screen_scratch
    stx.b screen_scratch+2
    lda.w line_length_y
    tax
    stx.b screen_scratch+4
    stx.b screen_scratch+6
    bne .L7
    bra .L14
.L7:
    lda.b screen_scratch+10
    tax
    lda.w line_directions
    bmi .L11
.L8:
    lda.b screen_scratch
.L9:
    cmp.b screen_scratch+4
    bcc .L10
    sbc.b screen_scratch+4
    inx
    bra .L9
.L10:
    adc.b screen_scratch+2
    sta.b screen_scratch
    txa
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    dec.b screen_scratch+6
    bne .L8
    bra .L14
.L11:
    lda.b screen_scratch
.L12:
    cmp.b screen_scratch+4
    bcc .L13
    sbc.b screen_scratch+4
    dex
    bra .L12
.L13:
    adc.b screen_scratch+2
    sta.b screen_scratch
    txa
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    dec.b screen_scratch+6
    bne .L11
.L14:
    pla
    and.b #$02
    beq .L15
    jmp.w .L26
.L15:
    lda.w line_angle
    bmi .L24
    bne .L17
    tdc
    tay
    rep #$20
    lda.w #$00FF
.L16:
    sta.w line_table_one+448,y
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L16
    tdc
    sep #$20
    rts
.L17:
    cpy.w #$0380
    beq .L22
    txa
    cmp.b #$FF
    bne .L19
    rep #$20
    lda.w #$00FF
.L18:
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L18
    tdc
    sep #$20
    bra .L22
.L19:
    cmp.b #$00
    bne .L21
.L20:
    sta.w line_table_one,y
    stz.w line_table_one+1,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L20
    bra .L22
.L21:
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L21
.L22:
    tdc
    tay
    ldx.w #$037C
.L23:
    lda.w line_table_one,x
    eor.b #$FF
    sta.w line_table_one,y
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L23
    rts
.L24:
    tdc
    tax
    ldy.w #$037C
.L25:
    lda.w line_table_one+1,x
    eor.b #$FF
    sta.w line_table_one+1,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.w #$01C0
    bne .L25
    rts
.L26:
    lda.w line_angle
    bmi .L35
    bne .L28
    tdc
    tay
    rep #$20
    lda.w #$00FF
.L27:
    sta.w line_table_one+450,y
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L27
    tdc
    sep #$20
    rts
.L28:
    cpy.w #$0382
    beq .L33
    txa
    cmp.b #$FF
    bne .L30
    rep #$20
    lda.w #$00FF
.L29:
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L29
    tdc
    sep #$20
    bra .L33
.L30:
    cmp.b #$00
    bne .L32
.L31:
    sta.w line_table_one,y
    stz.w line_table_one+3,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L31
    bra .L33
.L32:
    sta.w line_table_one,y
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L32
.L33:
    tdc
    tay
    ldx.w #$037C
.L34:
    lda.w line_table_one+2,x
    eor.b #$FF
    sta.w line_table_one+2,y
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L34
    rts
.L35:
    tdc
    tax
    ldy.w #$037C
.L36:
    lda.w line_table_one+3,x
    eor.b #$FF
    sta.w line_table_one+3,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.w #$01C0
    bne .L36
    rts
.L37:
    lda.w line_angle
    bpl .L42
    ldy.b screen_scratch
    cpy.b screen_scratch+2
    beq .L42
    lda.b screen_scratch+10
    beq .L39
    cmp.b #$FF
    bne .L41
    rep #$20
    lda.w #$037C
    clc
    adc.b screen_scratch
    tax
    tdc
    sep #$20
    lda.b #$FF
.L38:
    sta.w line_table_two,y
    sta.w line_table_two_lead+3,x
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L38
    bra .L42
.L39:
    rep #$20
    lda.w #$00FF
.L40:
    sta.w line_table_two_lead+3,y
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L40
    tdc
    sep #$20
    bra .L42
.L41:
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    cpy.b screen_scratch+2
    bne .L41
.L42:
    ldy.b screen_scratch+2
    lda.w line_length_x
    tax
    stx.b screen_scratch
    stx.b screen_scratch+2
    lda.w line_length_y
    tax
    stx.b screen_scratch+4
    stx.b screen_scratch+6
    bne .L43
    bra .L50
.L43:
    lda.b screen_scratch+10
    tax
    lda.w line_directions
    bmi .L47
.L44:
    lda.b screen_scratch
.L45:
    cmp.b screen_scratch+4
    bcc .L46
    sbc.b screen_scratch+4
    inx
    bra .L45
.L46:
    adc.b screen_scratch+2
    sta.b screen_scratch
    txa
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    dec.b screen_scratch+6
    bne .L44
    bra .L50
.L47:
    lda.b screen_scratch
.L48:
    cmp.b screen_scratch+4
    bcc .L49
    sbc.b screen_scratch+4
    dex
    bra .L48
.L49:
    adc.b screen_scratch+2
    sta.b screen_scratch
    txa
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    dec.b screen_scratch+6
    bne .L47
.L50:
    pla
    and.b #$02
    beq .L51
    jmp.w .L62
.L51:
    lda.w line_angle
    bmi .L60
    bne .L53
    tdc
    tay
    rep #$20
    lda.w #$00FF
.L52:
    sta.w line_table_two+448,y
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L52
    tdc
    sep #$20
    rts
.L53:
    cpy.w #$0380
    beq .L58
    txa
    cmp.b #$FF
    bne .L55
    rep #$20
    lda.w #$00FF
.L54:
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L54
    tdc
    sep #$20
    bra .L58
.L55:
    cmp.b #$00
    bne .L57
.L56:
    sta.w line_table_two,y
    stz.w line_table_two+1,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L56
    bra .L58
.L57:
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    cpy.w #$0380
    bcc .L57
.L58:
    tdc
    tay
    ldx.w #$037C
.L59:
    lda.w line_table_two,x
    eor.b #$FF
    sta.w line_table_two,y
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L59
    rts
.L60:
    tdc
    tax
    ldy.w #$037C
.L61:
    lda.w line_table_two+1,x
    eor.b #$FF
    sta.w line_table_two+1,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.w #$01C0
    bne .L61
    rts
.L62:
    lda.w line_angle
    bmi .L71
    bne .L64
    tdc
    tay
    rep #$20
    lda.w #$00FF
.L63:
    sta.w line_table_two+450,y
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L63
    tdc
    sep #$20
    rts
.L64:
    cpy.w #$0382
    beq .L69
    txa
    cmp.b #$FF
    bne .L66
    rep #$20
    lda.w #$00FF
.L65:
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L65
    tdc
    sep #$20
    bra .L69
.L66:
    cmp.b #$00
    bne .L68
.L67:
    sta.w line_table_two,y
    stz.w line_table_two+3,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L67
    bra .L69
.L68:
    sta.w line_table_two,y
    iny
    iny
    iny
    iny
    cpy.w #$0382
    bcc .L68
.L69:
    tdc
    tay
    ldx.w #$037C
.L70:
    lda.w line_table_two+2,x
    eor.b #$FF
    sta.w line_table_two+2,y
    dex
    dex
    dex
    dex
    iny
    iny
    iny
    iny
    cpy.w #$01C0
    bne .L70
    rts
.L71:
    tdc
    tax
    ldy.w #$037C
.L72:
    lda.w line_table_two+3,x
    eor.b #$FF
    sta.w line_table_two+3,y
    inx
    inx
    inx
    inx
    dey
    dey
    dey
    dey
    cpx.w #$01C0
    bne .L72
    rts
