; Effects that shift the picture's layer line by line, and the script's own moves of that layer.
; 
; Two tables, one for even and one for odd frames, hold four bytes for each line. Here they are two words:
; how far the layer is scrolled across and down on that line. The first of the two is the one written.

; @routine D1:EEA5 BattleGfxSmearLines
; WHAT IT DOES: Smears the picture's layer upwards from a line that rises by one each frame: every line above
; shows the row of that line.
; HOW: The scroll places down count up from 0, from that line to the top.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0.
    %at($D1EEA5, $D1EEA5)
BattleGfxSmearLines:
    lda.b #$C0
    sec
    sbc.w window_wave_count
    rep #$20
    asl a
    asl a
    tay
    bmi .L2
    tdc
.L1:
    sta.w line_table_one_lead+2,y
    inc a
    dey
    dey
    dey
    dey
    bpl .L1
.L2:
    inc.w window_wave_count
    tdc
    sep #$20
    rtl

; @routine D1:EEC4 BattleGfxWaveOverLines
; WHAT IT DOES: Waves the picture's layer about places across that each line has for itself, the wave getting
; smaller.
; HOW: The angles begin at four times and twice the frame's number. The way down is half as big as the way
; across.
; WAITS: no.
; Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
    %at($D1EEC4, $D1EEC4)
BattleGfxWaveOverLines:
    lda.w window_wave_count
    clc
    adc.b [screen_script_pointer]
    sta.w window_wave_count
    lda.b #$60
    sec
    sbc.w window_wave_count
    sta.b screen_scratch+6
    lsr a
    sta.b screen_scratch+8
    lda.b battle_frame_count
    asl a
    asl a
    tax
    stx.b screen_scratch
    lda.b battle_frame_count
    asl a
    tax
    stx.b screen_scratch+2
    rep #$20
    lda.w script_layer_x
    clc
    adc.w script_moved_x
    sta.b screen_scratch+10
    lda.w script_layer_y
    clc
    adc.w script_moved_y
    sta.b screen_scratch+12
    tdc
    sep #$20
    tdc
    tay
.L1:
    lda.b screen_scratch+2
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+6
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxPutLineOver
    bcc .L4
.L2:
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxPutLineDown
    bra .L5
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+6
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    jsr.w BattleGfxPutLineOver
    bcs .L2
.L4:
    lda.l RDMPYH
    jsr.w BattleGfxPutLineDown
.L5:
    inc.b screen_scratch
    inc.b screen_scratch+2
    rep #$20
    tya
    clc
    adc.w #$0008
    tay
    tdc
    sep #$20
    cpy.w #$0350
    bne .L1
    rtl

; @routine D1:EF63 BattleGfxPutLineOver
; WHAT IT DOES: Stores a line's way across, added to the line's own place, and begins the sum for the way
; down.
; HOW: The place goes to this line and the one after it.
; WAITS: no.
; Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: a, high byte 0; c, whether
; the second sine is negative.
    %at($D1EF63, $D1EF63)
BattleGfxPutLineOver:
    bpl .L2
    rep #$21
    ora.w #$FF00
    adc.w line_drifts,y
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    tdc
    sep #$20
    lda.b screen_scratch
    bpl .L1
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    sec
    rts
.L1:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    clc
    rts
.L2:
    rep #$21
    adc.w line_drifts,y
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    tdc
    sep #$20
    lda.b screen_scratch
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    sec
    rts
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    clc
    rts

; @routine D1:EFD0 BattleGfxWaveOwnClock
; WHAT IT DOES: Waves the picture's layer, from a fixed angle at the effect's first frame on, the wave
; getting smaller.
; HOW: The angles are twice and four times a count of the effect's own, which begins 168 on. Then the common
; wave.
; WAITS: no.
; Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
    %at($D1EFD0, $D1EFD0)
BattleGfxWaveOwnClock:
    lda.w window_wave_count+1
    clc
    adc.b #$A8
    asl a
    tax
    stx.b screen_scratch+2
    asl a
    tax
    stx.b screen_scratch
    inc.w window_wave_count+1
    bra BattleGfxWaveWhole

; @routine D1:EFE3 BattleGfxWaveByFrame
; WHAT IT DOES: Waves the picture's layer, the wave getting smaller.
; HOW: The angles are twice and four times the frame's number. Then the common wave.
; WAITS: no.
; Entry: a, high byte used (0 in use); the script's operand, how much smaller. Exit: a, high byte 0.
    %at($D1EFE3, $D1EFE3)
BattleGfxWaveByFrame:
    lda.b battle_frame_count
    asl a
    tax
    stx.b screen_scratch+2
    asl a
    tax
    stx.b screen_scratch

; @routine D1:EFED BattleGfxWaveWhole
; WHAT IT DOES: Waves the picture's layer about its own place, across and down by the same size.
; HOW: The size is what is left of 96 after the script's operand was taken away once more.
; WAITS: no.
; Entry: the two angles in scratch; the script's operand. Exit: a, high byte 0.
    %at($D1EFED, $D1EFED)
BattleGfxWaveWhole:
    lda.w window_wave_count
    clc
    adc.b [screen_script_pointer]
    sta.w window_wave_count
    lda.b #$60
    sec
    sbc.w window_wave_count
    sta.b screen_scratch+6
    sta.b screen_scratch+8
    rep #$20
    lda.w script_layer_x
    clc
    adc.w script_moved_x
    sta.b screen_scratch+10
    lda.w script_layer_y
    clc
    adc.w script_moved_y
    sta.b screen_scratch+12
    tdc
    sep #$20
    tdc
    tay
.L1:
    lda.b screen_scratch+2
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+6
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxPutLineAcross
    bcc .L4
.L2:
    lda.l RDMPYH
    eor.b #$FF
    inc a
    jsr.w BattleGfxPutLineDown
    bra .L5
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+6
    sta.l WRMPYB
    nop
    nop
    nop
    lda.l RDMPYH
    jsr.w BattleGfxPutLineAcross
    bcs .L2
.L4:
    lda.l RDMPYH
    jsr.w BattleGfxPutLineDown
.L5:
    inc.b screen_scratch
    inc.b screen_scratch+2
    rep #$20
    tya
    clc
    adc.w #$0008
    tay
    tdc
    sep #$20
    cpy.w #$0350
    bne .L1
    rtl

; @routine D1:F07E BattleGfxPutLineAcross
; WHAT IT DOES: Stores a line's way across, added to the layer's place, and begins the sum for the way down.
; HOW: The place goes to this line and the one after it.
; WAITS: no.
; Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: a, high byte 0; c, whether
; the second sine is negative.
    %at($D1F07E, $D1F07E)
BattleGfxPutLineAcross:
    bpl .L2
    rep #$21
    ora.w #$FF00
    adc.b screen_scratch+10
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    tdc
    sep #$20
    lda.b screen_scratch
    bpl .L1
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    sec
    rts
.L1:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    clc
    rts
.L2:
    rep #$21
    adc.b screen_scratch+10
    sta.w line_table_one_lead,y
    sta.w line_table_one,y
    tdc
    sep #$20
    lda.b screen_scratch
    bpl .L3
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    sec
    rts
.L3:
    tax
    lda.l sine_sizes,x
    sta.l WRMPYA
    lda.b screen_scratch+8
    sta.l WRMPYB
    clc
    rts

; @routine D1:F0E9 BattleGfxPutLineDown
; WHAT IT DOES: Stores a line's way down, added to the layer's place.
; HOW: The place goes to this line and the one after it.
; WAITS: no.
; Entry: a, the way; y, the line's offset; n, whether the way is negative. Exit: nothing.
    %at($D1F0E9, $D1F0E9)
BattleGfxPutLineDown:
    bpl .L1
    rep #$21
    ora.w #$FF00
    adc.b screen_scratch+12
    sta.w line_table_one_lead+2,y
    sta.w line_table_one+2,y
    sep #$20
    rts
.L1:
    rep #$21
    adc.b screen_scratch+12
    sta.w line_table_one_lead+2,y
    sta.w line_table_one+2,y
    sep #$20
    rts

; @routine D1:F108 BattleGfxBendWindows
; WHAT IT DOES: Bends the edges of both windows in the middle of the picture, lines 48 to 175, with a wave.
; HOW: Both halves of the stretch get the same 64 values. The frame's number says which of the two tables.
; The second window's wave is 64 bytes on for one table and 32 for the other. The carry is never cleared, so
; an edge can be one further on after a sum that ran over.
; WAITS: no.
; Entry: c, the first carry. Exit: nothing.
    %at($D1F108, $D1F108)
BattleGfxBendWindows:
    phd
    ldx.w #$0A00
    phx
    pld
    sep #$10
    ldy.b #$00
    tyx
    lda.w battle_frame_count
    and.b #$01
    beq .L2
.L1:
    lda.w line_table_two+192,y
    adc.b wave_offsets,x
    sta.w line_table_two+192,y
    lda.w line_table_two+193,y
    adc.b wave_offsets,x
    sta.w line_table_two+193,y
    lda.w line_table_two+194,y
    adc.b wave_offsets+64,x
    sta.w line_table_two+194,y
    lda.w line_table_two+195,y
    adc.b wave_offsets+64,x
    sta.w line_table_two+195,y
    lda.w line_table_two+448,y
    adc.b wave_offsets,x
    sta.w line_table_two+448,y
    lda.w line_table_two+449,y
    adc.b wave_offsets,x
    sta.w line_table_two+449,y
    lda.w line_table_two+450,y
    adc.b wave_offsets+64,x
    sta.w line_table_two+450,y
    lda.w line_table_two+451,y
    adc.b wave_offsets+64,x
    sta.w line_table_two+451,y
    inx
    iny
    iny
    iny
    iny
    bne .L1
    pld
    rep #$10
    rtl
.L2:
    lda.w line_table_one+192,y
    adc.b wave_offsets,x
    sta.w line_table_one+192,y
    lda.w line_table_one+193,y
    adc.b wave_offsets,x
    sta.w line_table_one+193,y
    lda.w line_table_one+194,y
    adc.b wave_offsets+32,x
    sta.w line_table_one+194,y
    lda.w line_table_one+195,y
    adc.b wave_offsets+32,x
    sta.w line_table_one+195,y
    lda.w line_table_one+448,y
    adc.b wave_offsets,x
    sta.w line_table_one+448,y
    lda.w line_table_one+449,y
    adc.b wave_offsets,x
    sta.w line_table_one+449,y
    lda.w line_table_one+450,y
    adc.b wave_offsets+32,x
    sta.w line_table_one+450,y
    lda.w line_table_one+451,y
    adc.b wave_offsets+32,x
    sta.w line_table_one+451,y
    inx
    iny
    iny
    iny
    iny
    bne .L2
    pld
    rep #$10
    rtl

; @routine D1:F474 BattleGfxChance
; WHAT IT DOES: A number by chance that differs from frame to frame.
; HOW: A table entry by the given number and the frame's.
; WAITS: no.
; Entry: a, any number, high byte used (0 in use); c, one more. Exit: the number.
    %at($D1F474, $D1F474)
BattleGfxChance:
    adc.b battle_frame_count
    tax
    lda.l random_numbers,x
    rts

; @routine D1:F47C BattleGfxScreenJitter
; WHAT IT DOES: The script's command that puts the layer at a place near a given one, by chance, across and
; down.
; HOW: Three operands: the place across, the place down, and which bits of the chance numbers count. The
; layer is scrolled the other way, so the numbers are made negative.
; WAITS: no.
; Entry: a, high byte used (0 in use); c, goes into the first chance number. Exit: a, high byte 0; the
; script's pointer two operands on.
    %at($D1F47C, $D1F47C)
BattleGfxScreenJitter:
    ldy.w #$0002
    lda.b [screen_script_pointer],y
    sta.b screen_scratch+4
    jsr.w BattleGfxChance
    and.b screen_scratch+4
    clc
    adc.b [screen_script_pointer]
    sta.b screen_scratch
    ldy.w #$0001
    jsr.w BattleGfxChance
    and.b screen_scratch+4
    clc
    adc.b [screen_script_pointer],y
    sta.b screen_scratch+2
    ldx.b screen_script_record
    rep #$20
    lda.b screen_scratch
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_x,x
    lda.b screen_scratch+2
    and.w #$00FF
    eor.w #$FFFF
    inc a
    sta.w script_layer_y,x
    tdc
    sep #$20
    ldy.b screen_script_pointer
    iny
    iny
    sty.b screen_script_pointer
    rtl

; @routine D1:F559 BattleGfxScreenSwayDown
; WHAT IT DOES: One frame of the layer's swaying up and down: its speed goes up and down by turns.
; HOW: The speed is a fraction of a point; while it grows its way is taken from the place, while it shrinks
; the way is added. When it would run over, or below 0, it turns round. The second script's layer goes the
; other way.
; WAITS: no.
; Entry: the script's record in scratch. Exit: a, high byte 0.
    %at($D1F559, $D1F559)
BattleGfxScreenSwayDown:
    ldx.b screen_script_record
    lda.w script_swing_way,x
    beq .L3
    rep #$20
    lda.w script_variables_kept,x
    clc
    adc.w script_variables_kept+2,x
    bcc .L1
    stz.w script_swing_way,x
    bra .L2
.L1:
    sta.w script_variables_kept,x
.L2:
    lda.w script_variables_kept+4,x
    sec
    sbc.w script_variables_kept,x
    sta.w script_variables_kept+4,x
    lda.w script_variables_kept+6,x
    sbc.w #$0000
    sta.w script_variables_kept+6,x
    bra .L6
.L3:
    rep #$20
    lda.w script_variables_kept,x
    sec
    sbc.w script_variables_kept+2,x
    bcs .L4
    inc.w script_swing_way,x
    bra .L5
.L4:
    sta.w script_variables_kept,x
.L5:
    lda.w script_variables_kept+4,x
    clc
    adc.w script_variables_kept,x
    sta.w script_variables_kept+4,x
    lda.w script_variables_kept+6,x
    adc.w #$0000
    sta.w script_variables_kept+6,x
.L6:
    cpx.w #$0010
    bne .L7
    lda.w script_swing_middle,x
    sec
    sbc.w script_variables_kept+6,x
    sta.w script_moved_y,x
    bra .L8
.L7:
    lda.w script_swing_middle,x
    clc
    adc.w script_variables_kept+6,x
    sta.w script_moved_y,x
.L8:
    tdc
    sep #$20
    rtl
