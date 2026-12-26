; The panel at the bottom of the battle screen: the party's names, hit points, magic points and
; gauges, and the names of the enemies. A panel cell is two bytes, the character and its colour.

; @routine C1:0299 BattleGfxDrawPanel
; WHAT IT DOES: Draws the whole panel of the battle: the headings, every member's name, hit
; points, magic points and gauge, the names of the enemies, and the command windows that are open.
; HOW: The panel is cleared to zeros in white. Where the columns stand depends on which of the
; three ways of showing the gauges is chosen; without gauges the most hit points are shown too.
; Numbers are yellow while a member is in danger. A name lies in two rows, the marks of its kana
; above it. When nobody may choose a command it ends there. When a window was left to pick a target
; only its member's name is marked, if the target has changed. Else the first open window becomes
; the active one if the old one is closed, and all open windows are drawn.
; WAITS: no.
; Entry: nothing. Exit: the carry as the last thing done leaves it.
    %at($C10299, $C10299)
BattleGfxDrawPanel:
    tdc
    tax
    tay
.L1:
    tdc
    sta.w command_window_map,y
    lda.b #$29
    sta.w command_window_map+1,y
    iny
    iny
    inx
    cpx.w #$00C0
    bne .L1
    lda.w gauge_style
    bne .L2
    lda.b #$64
    sta.w command_window_map+40
    lda.b #$66
    sta.w command_window_map+42
    sta.w command_window_map+60
    lda.b #$65
    sta.w command_window_map+58
    bra .L4
.L2:
    dec a
    bne .L3
    lda.b #$64
    sta.w command_window_map+26
    lda.b #$66
    sta.w command_window_map+28
    sta.w command_window_map+36
    lda.b #$65
    sta.w command_window_map+34
    bra .L4
.L3:
    lda.b #$64
    sta.w command_window_map+38
    lda.b #$66
    sta.w command_window_map+40
    sta.w command_window_map+48
    lda.b #$65
    sta.w command_window_map+46
.L4:
    lda.w gauge_style
    beq .L5
    dec a
    bne .L5
    ldx.w #$0068
    bra .L6
.L5:
    ldx.w #$005A
.L6:
    stx.b gfx_work_3
    tdc
    tax
    stx.b gfx_work_1
.L7:
    ldy.b gfx_work_3
    ldx.b gfx_work_1
    lda.w fighter_present,x
    bne .L8
    jmp.w .L32
.L8:
    lda.l name_row_offsets,x
    tax
    lda.b #$05
    sta.b gfx_work_11
.L9:
    lda.w party_name_rows,x
    sta.w command_window_map,y
    lda.b #$2D
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_11
    bne .L9
    rep #$20
    sec
    lda.b gfx_work_3
    sbc.w #$0040
    tay
    tdc
    sep #$20
    lda.b #$05
    sta.b gfx_work_11
.L10:
    lda.w party_name_rows,x
    sta.w command_window_map,y
    lda.b #$2D
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_11
    bne .L10
    stz.w hit_points_lit
    rep #$20
    lda.b gfx_work_1
    asl a
    tax
    lda.l battler_record_places,x
    sta.b battle_record_offset
    tax
    lda.w fighter_hp,x
    sta.w number_to_print
    beq .L12
    lda.w fighter_max_hp,x
    jsr.w BattleGfxOver8
    cmp.w number_to_print
    beq .L11
    bcc .L13
.L11:
    lda.w low_life_blink
    beq .L13
.L12:
    inc.w hit_points_lit
.L13:
    lda.w gauge_style
    bne .L14
    clc
    lda.b gfx_work_3
    adc.w #$000E
    bra .L16
.L14:
    dec a
    bne .L15
    sec
    lda.b gfx_work_3
    sbc.w #$000E
    bra .L16
.L15:
    clc
    lda.b gfx_work_3
    adc.w #$000C
.L16:
    tay
    jsr.w BattleGfxThreeDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+1
    sta.w command_window_map,y
    lda.w printed_digits+2
    sta.w command_window_map+2,y
    lda.w printed_digits+3
    sta.w command_window_map+4,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L17
    ldx.w #$002D
.L17:
    txa
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
    sta.w command_window_map+7,y
    lda.w gauge_style
    bne .L18
if !JP == 0
    lda.b #$E0
else
    lda.b #$ED
endif
    sta.w command_window_map+6,y
    bra .L19
.L18:
    lda.b #$5F
    sta.w command_window_map+6,y
    bra .L21
.L19:
    rep #$20
    ldx.b battle_record_offset
    lda.w fighter_max_hp,x
    sta.w number_to_print
    clc
    lda.b gfx_work_3
    adc.w #$0016
    tay
    jsr.w BattleGfxThreeDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+1
    sta.w command_window_map,y
    lda.w printed_digits+2
    sta.w command_window_map+2,y
    lda.w printed_digits+3
    sta.w command_window_map+4,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L20
    ldx.w #$002D
.L20:
    txa
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
.L21:
    rep #$20
    ldx.b battle_record_offset
    lda.w fighter_mp,x
    sta.w number_to_print
    lda.w gauge_style
    bne .L22
    clc
    lda.b gfx_work_3
    adc.w #$001E
    bra .L24
.L22:
    dec a
    bne .L23
    sec
    lda.b gfx_work_3
    sbc.w #$0006
    bra .L24
.L23:
    clc
    lda.b gfx_work_3
    adc.w #$0014
.L24:
    tay
    jsr.w BattleGfxTwoDigits
    lda.w gauge_style
    bne .L25
    jsr.w BattleGfxBlankZeros
    bra .L27
.L25:
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+2
    sta.w command_window_map,y
    lda.w printed_digits+3
    sta.w command_window_map+2,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L26
    ldx.w #$002D
.L26:
    txa
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    bra .L29
.L27:
    lda.w printed_digits+2
    sta.w command_window_map+2,y
    lda.w printed_digits+3
    sta.w command_window_map+4,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L28
    ldx.w #$002D
.L28:
    txa
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
.L29:
    lda.w gauge_style
    beq .L32
    rep #$20
    dec a
    bne .L30
    clc
    lda.b gfx_work_3
    adc.w #$000A
    bra .L31
.L30:
    clc
    lda.b gfx_work_3
    adc.w #$0018
.L31:
    tay
    tdc
    sep #$20
    lda.b #$5D
    sta.w command_window_map,y
    lda.b #$5E
    sta.w command_window_map+10,y
    lda.b #$29
    sta.w command_window_map+1,y
    sta.w command_window_map+11,y
    jsr.w BattleGfxDrawGauge
    bra .L32
.L32:
    rep #$21
    lda.b gfx_work_3
    adc.w #$0080
    sta.b gfx_work_3
    tdc
    sep #$20
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    beq .L33
    jmp.w .L7
.L33:
    ldx.w #$0042
    stx.b gfx_work_3
    tdc
    tax
    stx.b gfx_work_1
.L34:
    ldx.b gfx_work_1
    lda.w enemy_kind_counts,x
    beq .L37
    lda.b gfx_work_1
    asl a
    asl a
    asl a
if !JP == 0
    sta.b gfx_work_11
endif
    asl a
if !JP == 0
    clc
    adc.b gfx_work_11
endif
    tax
if !JP == 0
    lda.b #$0B
else
    lda.b #$08
endif
    sta.b gfx_work_11
    ldy.b gfx_work_3
.L35:
    lda.w enemy_name_rows,x
    sta.w command_window_map,y
    lda.b #$29
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_11
    bne .L35
    rep #$20
    sec
    lda.b gfx_work_3
    sbc.w #$0040
    tay
    tdc
    sep #$20
if !JP == 0
    inx
    lda.b #$0B
else
    lda.b #$08
endif
    sta.b gfx_work_11
.L36:
    lda.w enemy_name_rows,x
    sta.w command_window_map,y
    lda.b #$29
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_11
    bne .L36
    rep #$21
    lda.b gfx_work_3
    adc.w #$0080
    sta.b gfx_work_3
    tdc
    sep #$20
.L37:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    bne .L34
    lda.w open_window_count
    beq .L45
    lda.w menu_to_return_to
    beq .L38
    lda.w targets_shown
    cmp.w framed_target
    beq .L45
    lda.b #$FE
    sta.w drawn_window
    lda.w targets_shown
    jmp.w BattleGfxWhitenName
.L38:
    lda.w open_window_kind
    beq .L39
    rts
.L39:
    lda.w open_window_count
    dec a
    sta.w open_windows_less_one
    lda.w active_window
    tax
    lda.w command_window_members,x
    bpl .L42
    tdc
    tax
.L40:
    lda.w command_window_members,x
    bpl .L41
    inx
    bra .L40
.L41:
    pha
    txa
    sta.w active_window
    pla
.L42:
    sta.w active_menu_member
    tdc
    tax
    stx.b gfx_work_4
.L43:
    ldx.b gfx_work_4
    lda.w command_window_members,x
    bmi .L44
    jsr.w BattleGfxWriteCommands
.L44:
    inc.b gfx_work_4
    lda.b gfx_work_4
    cmp.b #$03
    bne .L43
    jsr.w BattleGfxDrawCommandWindows
.L45:
    rts

; @routine C1:05A7 BattleGfxRefreshPanel
; WHAT IT DOES: Brings the numbers of one member and all the gauges in the panel up to date.
; HOW: Each call takes the next of the three members. His hit and magic points are printed over
; the old ones, in yellow while he is in danger. Then, when gauges are shown, the gauge of every
; member present is drawn. When the third window is open, nothing is pending and the first way of
; showing gauges is chosen, only the gauges are drawn: the window lies over the numbers.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the same two as the last thing done leaves them.
    %at($C105A7, $C105A1)
BattleGfxRefreshPanel:
    lda.w command_window_members+2
    bmi .L1
    lda.w panel_held
    bne .L1
    lda.w gauge_style
    beq .L1
    dec a
    bne .L1
    jmp.w .L18
.L1:
    inc.w panel_member_turn
    lda.w panel_member_turn
    cmp.b #$03
    bcc .L2
    stz.w panel_member_turn
.L2:
    lda.w panel_member_turn
    tax
    stx.b gfx_work_1
    lda.w fighter_present,x
    bne .L3
    jmp.w .L21
.L3:
    rep #$21
    lda.b gfx_work_1
    asl a
    tax
    lda.w gauge_style
    bne .L4
    lda.l hit_point_cells,x
    bra .L6
.L4:
    dec a
    bne .L5
    lda.l hit_point_cells_with_gauge,x
    bra .L6
.L5:
    lda.l hit_point_cells_with_frame,x
.L6:
    tay
    sty.b gfx_work_4
    tdc
    sep #$20
    stz.w hit_points_lit
    rep #$20
    lda.b gfx_work_1
    asl a
    tax
    lda.l battler_record_places,x
    sta.b battle_record_offset
    tax
    lda.w fighter_hp,x
    sta.w number_to_print
    beq .L8
    lda.w fighter_max_hp,x
    jsr.w BattleGfxOver8
    cmp.w number_to_print
    beq .L7
    bcc .L9
.L7:
    lda.w low_life_blink
    beq .L9
.L8:
    inc.w hit_points_lit
.L9:
    jsr.w BattleGfxThreeDigits
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+1
    sta.w command_window_map,y
    lda.w printed_digits+2
    sta.w command_window_map+2,y
    lda.w printed_digits+3
    sta.w command_window_map+4,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L10
    ldx.w #$002D
.L10:
    txa
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
    sta.w command_window_map+7,y
    lda.w gauge_style
    bne .L11
    txa
    sta.w command_window_map+9,y
    sta.w command_window_map+11,y
    sta.w command_window_map+13,y
.L11:
    rep #$20
    ldx.b battle_record_offset
    lda.w fighter_mp,x
    sta.w number_to_print
    lda.w gauge_style
    bne .L12
    clc
    lda.b gfx_work_4
    adc.w #$0010
    tay
    bra .L13
.L12:
    clc
    lda.b gfx_work_4
    adc.w #$0008
.L13:
    tay
    jsr.w BattleGfxTwoDigits
    lda.w gauge_style
    bne .L14
    jsr.w BattleGfxBlankZeros
    bra .L16
.L14:
    jsr.w BattleGfxBlankZeros
    lda.w printed_digits+2
    sta.w command_window_map,y
    lda.w printed_digits+3
    sta.w command_window_map+2,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L15
    ldx.w #$002D
.L15:
    txa
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    bra .L18
.L16:
    lda.w printed_digits+2
    sta.w command_window_map+2,y
    lda.w printed_digits+3
    sta.w command_window_map+4,y
    ldx.w #$0029
    lda.w hit_points_lit
    beq .L17
    ldx.w #$002D
.L17:
    txa
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
.L18:
    lda.w gauge_style
    beq .L21
    tdc
    tax
    stx.b gfx_work_1
.L19:
    ldx.b gfx_work_1
    lda.w fighter_present,x
    beq .L20
    jsr.w BattleGfxDrawGauge
.L20:
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$03
    bne .L19
.L21:
    rts

; @routine C1:06F0 BattleGfxDrawGauge
; WHAT IT DOES: Draws one member's gauge: four cells that fill as his turn comes nearer.
; HOW: What he has still to wait, over the whole wait, gives the part that is empty, in 32 steps;
; a full cell is eight of them and one cell shows what is left over. The gauge is yellow while he
; waits and white when it is full. All four cells are drawn empty first.
; WAITS: no.
; Entry: the member has a place of its own. Exit: 0.
    %at($C106F0, $C106EA)
BattleGfxDrawGauge:
    rep #$21
    lda.b gfx_work_1
    asl a
    tax
    lda.l hit_point_cells_with_gauge,x
    adc.w #$001A
    tay
    tdc
    sep #$20
    ldx.b gfx_work_1
    lda.w gauge_wait_shown,x
    sta.b byte_factor_1
    stz.b byte_factor_2
    lda.w gauge_length_shown,x
    sta.b division_divisor
    stz.b division_divisor+1
    rep #$20
    lda.b byte_factor_1
    jsr.w BattleGfxTimes256
    sta.b dividend
    tdc
    sep #$20
    jsr.w BattleGfxDivide
    rep #$20
    lda.b division_quotient
    jsr.w BattleGfxOver8
    sta.b division_quotient
    tdc
    sep #$20
    sec
    lda.b #$20
    sbc.b division_quotient
    sta.b gfx_work_2
    lsr a
    lsr a
    lsr a
    sta.b gfx_work_2+1
    asl a
    asl a
    asl a
    sta.b gfx_work_4
    sec
    lda.b gfx_work_2
    sbc.b gfx_work_4
    sta.b gfx_work_2
    lda.b #$67
    sta.w command_window_map,y
    sta.w command_window_map+2,y
    sta.w command_window_map+4,y
    sta.w command_window_map+6,y
    ldx.b gfx_work_1
    lda.w gauge_wait_shown,x
    bne .L1
    lda.b #$29
    bra .L2
.L1:
    lda.b #$2D
.L2:
    sta.w command_window_map+1,y
    sta.w command_window_map+3,y
    sta.w command_window_map+5,y
    sta.w command_window_map+7,y
.L3:
    lda.b gfx_work_2+1
    beq .L4
    lda.b #$6F
    sta.w command_window_map,y
    iny
    iny
    dec.b gfx_work_2+1
    bra .L3
.L4:
    clc
    lda.b gfx_work_2
    beq .L5
    adc.b #$67
    sta.w command_window_map,y
.L5:
    rts
