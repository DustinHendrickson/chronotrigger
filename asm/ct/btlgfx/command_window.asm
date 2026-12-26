; The small command windows over the panel, one for each member who may choose: attack, tech and
; item, their frames, the pointing hand, and the mark on the active member's name.

; @routine C1:0785 BattleGfxWriteCommands
; WHAT IT DOES: Writes the text of one command window: attack, tech and item, or attack, combo
; and item.
; HOW: The second line says combo when others may choose as well and this member is flagged for
; combined techs of two or of three. If one member is noted as standing apart, then with two
; windows open it says so only when his is the one that is closed. Two tables hold the text of six
; rows of seven cells.
; WAITS: no.
; Entry: a, the member. Exit: 0.
    %at($C10785, $C1077F)
BattleGfxWriteCommands:
    sta.b gfx_work_1
    asl a
    asl a
    sta.b gfx_work_2
    asl a
    clc
    adc.b gfx_work_2
    tax
    stx.b gfx_work_2
    lda.w open_windows_less_one
    beq .L1
    lda.b gfx_work_1
    tax
    lda.w has_double_techs,x
    ora.w has_triple_tech,x
    beq .L1
    lda.w magus_present
    beq .L4
    lda.w open_window_count
    cmp.b #$03
    beq .L4
    lda.b gfx_work_1
    cmp.w magus_place
    beq .L1
    ldx.w magus_place
    lda.w command_window_members,x
    bmi .L4
.L1:
    tdc
    tax
    lda.b #$06
    sta.b gfx_work_1
.L2:
    lda.b #$07
    sta.b gfx_work_1+1
    ldy.b gfx_work_2
.L3:
    lda.l command_window_text,x
    sta.w command_window_map,y
    lda.b #$29
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_1+1
    bne .L3
    rep #$21
    lda.b gfx_work_2
    adc.w #$0040
    sta.b gfx_work_2
    tdc
    sep #$20
    dec.b gfx_work_1
    bne .L2
    bra .L7
.L4:
    tdc
    tax
    lda.b #$06
    sta.b gfx_work_1
.L5:
    lda.b #$07
    sta.b gfx_work_1+1
    ldy.b gfx_work_2
.L6:
    lda.l command_window_combo_text,x
    sta.w command_window_map,y
    lda.b #$29
    sta.w command_window_map+1,y
    iny
    iny
    inx
    dec.b gfx_work_1+1
    bne .L6
    rep #$21
    lda.b gfx_work_2
    adc.w #$0040
    sta.b gfx_work_2
    tdc
    sep #$20
    dec.b gfx_work_1
    bne .L5
.L7:
    rts

; @routine C1:081E BattleGfxDrawCommandWindows
; WHAT IT DOES: Draws the frames of all open command windows, marks the active member's name and
; puts the hand at his command.
; HOW: A window whose left neighbour is open too is drawn without its left edge, so that the two
; share one. Runs on into the routine that places the hand.
; WAITS: no.
; Entry: the high byte of A. Exit: the carry as the hand's routine leaves it.
    %at($C1081E, $C10818)
BattleGfxDrawCommandWindows:
    stz.b gfx_work_3
    lda.w command_window_members
    bmi .L1
    ldx.w #$0000
    stx.b gfx_work_2
    jsr.w BattleGfxDrawWindowFrame
.L1:
    lda.w command_window_members+1
    bmi .L4
    lda.w command_window_members
    bmi .L2
    lda.b #$01
    sta.b gfx_work_3
    ldx.w #$000E
    bra .L3
.L2:
    ldx.w #$000C
.L3:
    stx.b gfx_work_2
    jsr.w BattleGfxDrawWindowFrame
    stz.b gfx_work_3
.L4:
    lda.w command_window_members+2
    bmi .L7
    lda.w command_window_members+1
    bmi .L5
    lda.b #$01
    sta.b gfx_work_3
    ldx.w #$001A
    bra .L6
.L5:
    ldx.w #$0018
.L6:
    stx.b gfx_work_2
    jsr.w BattleGfxDrawWindowFrame
.L7:
    lda.w active_window
    tax
    lda.w command_window_members,x
    jsr.w BattleGfxWhitenName
    inc.w command_hand_redraw

; @routine C1:0872 BattleGfxPlaceCommandHand
; WHAT IT DOES: Puts the pointing hand beside the command chosen in the active window.
; HOW: The two cells at the left of all six rows are cleared. If a redraw was asked for and no
; target is being picked, the hand's four characters go to the row of the member's command.
; WAITS: no.
; Entry: the high byte of A. Exit: the carry of the last sum that placed something.
    %at($C10872, $C1086C)
BattleGfxPlaceCommandHand:
    lda.w active_menu_member
    asl a
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tax
    stz.w command_window_map,x
    stz.w command_window_map+64,x
    stz.w command_window_map+128,x
    stz.w command_window_map+192,x
    stz.w command_window_map+256,x
    stz.w command_window_map+320,x
    stz.w command_window_map+2,x
    stz.w command_window_map+66,x
    stz.w command_window_map+130,x
    stz.w command_window_map+194,x
    stz.w command_window_map+258,x
    stz.w command_window_map+322,x
    lda.w command_hand_redraw
    beq .L1
    lda.w active_window
    tax
    asl a
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tay
    sty.b gfx_work_1
    lda.w command_window_members,x
    tax
    lda.w command_hands,x
    asl a
    tax
    rep #$21
    lda.l command_hand_cells,x
    adc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.w picking_target
    bne .L1
    lda.b #$60
    sta.w command_window_map,x
    lda.b #$61
    sta.w command_window_map+2,x
    lda.b #$62
    sta.w command_window_map+64,x
    lda.b #$63
    sta.w command_window_map+66,x
.L1:
    stz.w command_hand_redraw
    rts

; @routine C1:08E8 BattleGfxWhitenName
; WHAT IT DOES: Turns one member's name in the panel white: he is the active one, or the target
; pointed at. The other names are yellow.
; HOW: Where the name stands depends on the way the gauges are shown. Five cells in each of its
; two rows get the colour.
; WAITS: no.
; Entry: a, the member. Exit: 0, and the top bit of the member's number as the carry.
    %at($C108E8, $C108E2)
BattleGfxWhitenName:
    asl a
    tax
    rep #$20
    lda.w gauge_style
    bne .L1
    lda.l name_cells,x
    bra .L3
.L1:
    dec a
    bne .L2
    lda.l name_cells_with_gauge,x
    bra .L3
.L2:
    lda.l name_cells,x
.L3:
    tax
    tdc
    sep #$20
    lda.b #$29
    sta.w command_window_map,x
    sta.w command_window_map+2,x
    sta.w command_window_map+4,x
    sta.w command_window_map+6,x
    sta.w command_window_map+8,x
    sta.w command_window_map+64,x
    sta.w command_window_map+66,x
    sta.w command_window_map+68,x
    sta.w command_window_map+70,x
    sta.w command_window_map+72,x
    rts

; @routine C1:0929 BattleGfxDrawWindowFrame
; WHAT IT DOES: Draws the frame of one command window.
; HOW: Six rows of 14 bytes from a table. With the flag for a shared edge up, the first cell of
; each row is left out.
; WAITS: no.
; Entry: where to draw, and the flag, have places of their own. Exit: 0.
    %at($C10929, $C10923)
BattleGfxDrawWindowFrame:
    tdc
    tax
    lda.b #$06
    sta.b gfx_work_1+1
.L1:
    lda.b gfx_work_3
    bne .L2
    lda.b #$0E
    bra .L3
.L2:
    inx
    inx
    lda.b #$0C
.L3:
    sta.b gfx_work_1
    ldy.b gfx_work_2
.L4:
    lda.l command_window_frame,x
    sta.w lower_window_map,y
    inx
    iny
    dec.b gfx_work_1
    bne .L4
    rep #$21
    lda.b gfx_work_2
    adc.w #$0040
    sta.b gfx_work_2
    tdc
    sep #$20
    dec.b gfx_work_1+1
    bne .L1
    rts

; @routine C1:1C3A BattleGfxClearWindowLayer
; WHAT IT DOES: Puts the panel's frame back to how it is without any window.
; HOW: Copies the panel's six rows of frame cells from a table.
; WAITS: no.
; Entry: nothing. Exit: 0, and the carry, always true.
    %at($C11C3A, $C11CBF)
BattleGfxClearWindowLayer:
    tdc
    tax
.L1:
    lda.l lower_window_map_source,x
    sta.w lower_window_map,x
    inx
    cpx.w #$0180
    bne .L1
    rts
