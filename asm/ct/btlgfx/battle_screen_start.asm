; The battle's screen at its start: the interrupts' handlers, every variable of the screen's effects, and the
; tables that the picture lines read.

; @routine D1:E8D9 BattleGfxSendMapHalf
; WHAT IT DOES: Sends half a tile map, sixteen tiles wide and sixteen rows high, to video RAM.
; HOW: Sixteen copies of 32 bytes on channel 7, each a row of 32 tiles further on in video RAM. The source
; runs on by itself.
; WAITS: no. It must run while video RAM can be written.
; Entry: a and x, the source's bank and place; the video RAM address in scratch. Exit: y, the bytes of a row.
    %at($D1E8D9, $D1E8D9)
BattleGfxSendMapHalf:
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    stx.w A1T7L
    sta.w A1B7
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    stz.w DAS7H
    rep #$20
    sep #$10
    ldy.b #$20
    ldx.b #$80
    lda.w #$0010
    sta.b screen_scratch+2
    lda.b screen_scratch
.L1:
    sta.w VMADDL
    sty.w DAS7L
    stx.w MDMAEN
    clc
    adc.w #$0020
    dec.b screen_scratch+2
    bne .L1
    tdc
    sep #$20
    rep #$10
    plb
    rtl

; @routine D1:F1B0 BattleGfxStartScreen
; WHAT IT DOES: Sets the battle's screen up: the interrupts' handlers, all variables of the screen's effects,
; the tables of scroll places and window edges, the layout, and the colours to go back to.
; HOW: The window edges of both frames' tables, 224 lines of two windows, begin closed. The backdrop's row of
; colours is put aside. Last come the first layout, the shaded colour lines, the messages, and the sound.
; WAITS: only in the routines it calls.
; Entry: nothing. Exit: nothing.
    %at($D1F1B0, $D1F1B0)
BattleGfxStartScreen:
    lda.b #$7E
    pha
    plb
    ldx.w #$0000
    phx
    pld
    lda.b #$D1
    sta.w nmi_routine+2
    lda.b #$D1
    sta.w irq_routine+2
    ldx.w #$E77C
    stx.w nmi_routine
    ldx.w #$FE97
    stx.w irq_routine
    lda.b #$5C
    sta.w blank_interrupt_jump
    sta.w line_interrupt_jump
    jsl BattleGfxFieldColours
    jsl BattleGfxSetScreenDefaultsFar
    lda.b window_layout_wanted
    and.b #$01
    sta.w window_layout_at_start
    sta.w window_layout
    sta.w window_layout_shown
    tdc
    tax
    stz.w effect_map_place
    stz.w effect_map_ready
    stz.w battle_interrupt_busy
    stz.w layout_button_held
    stz.w effect_sound_wait
    stz.w shake_x_on
    stz.w effect_holds_sprites
    stz.w effect_keeps_sprites
    stz.w shake_y_on
    stz.w shake_layers
    stx.w shake_bg1_x
    stx.w shake_bg1_y
    stx.w shake_bg2_x
    stx.w shake_bg2_y
    stx.w shake_bg3_x
    stx.w shake_bg3_y
    stz.w effect_no_line_wait
    stz.w colour_order
    stz.w layers_to_restore
    stz.w message_countdown
    stx.w message_band_open
    stx.w battle_paused
    stz.w help_printing
    stz.w keep_effect_screen
    stx.w special_enemy_kind
    stx.w cleared_word_at_start
    stx.w scene_drift_x
    stx.w scene_drift_y
    stz.w background_tiles_used
    stz.w transfer_busy
    stx.w speech_shown
    stz.b battle_frame_kind
    stz.w first_tiles_wait
    stz.w scroll_builder
    stx.w battle_frame_count
    stx.w extra_tiles_wanted
    stx.w scene_wave_step
    stz.w effect_colour_count
    stz.w extra_tiles_loading
    stx.w scene_colours_moving
    stx.w scene_colours_shown
    stx.w slow_motion_count
    stz.w scene_colours_order
    stz.w long_transfer
    stz.w script_signal
    stz.w cleared_byte_at_start
    stz.w palette_animations_held
    lda.b #$08
    sta.w scene_colours_shown
    lda.w battle_setup_flags
    sta.w kept_battle_setup_flags
    lda.b #$FF
    sta.w help_subject
    sta.w pause_locked
    sta.w speech_line
    lda.b #$08
    sta.w screen_layout
    stz.w hold_colour_cycles
    lda.b #$D3
    sta.l VTIMEL
    lda.b #$00
    sta.l VTIMEH
    lda.b #$FF
    sta.w line_channels_on
    sta.w layers_allowed
    stz.w window_move
    stz.w frame_wait_mark
    stz.w transfer_part_waits
    stz.w effect_running
    stz.w script_running
    lda.b #$01
    sta.w load_line_tables
    ldx.w #$7878
    stx.w menu_maps
    ldx.w #$7878
    stx.w menu_maps+2
    stz.w window_choice_sprites
    stz.w window_logic_layers
    stz.w window_logic_sprites
    jsr.w BattleGfxFindSceneStep
    lda.b #$07
    sta.w scene_colours_pace
    lda.w battle_scene_marks
    and.b #$02
    bne .L3
    tdc
    tax
.L1:
    lda.w palette_animations+1,x
    bpl .L2
    stz.w palette_animations,x
.L2:
    txa
    clc
    adc.b #$0C
    tax
    cpx.w #$0060
    bne .L1
.L3:
    ldx.w #$0000
    stx.w menu_scroll_bg1
    stx.w menu_scroll_bg1+4
    stx.w menu_scroll_bg2
    stx.w menu_text_lines_upper
    stx.w fixed_scroll_places
    stx.w fixed_scroll_places+4
    stx.w fixed_scroll_places+8
    stx.w fixed_scroll_places+12
    stx.w fixed_scroll_places+16
    ldx.w #$FF00
    stx.w whole_window_edges_one
    stx.w whole_window_edges_two
    stx.w window_edges_one_wanted
    stx.w window_edges_two_wanted
    stx.w menu_edges_spare_one
    stx.w menu_edges_spare_two
    stx.w line_table_one_lead
    stx.w line_table_one_lead+2
    stz.w window_choice_bg12
    stz.w window_choice_bg34
    lda.w battle_scene_marks
    and.b #$01
    beq .L4
    lda.b #$FD
    sta.w layers_allowed
.L4:
    lda.b #$09
    sta.w menu_picture_mode
    stz.w menu_picture_mode+1
    lda.b #$09
    sta.w menu_picture_mode
    ldx.w #$0077
    stx.w menu_scroll_bg1+2
    stx.w menu_scroll_bg2+2
    ldx.w #$FFDF
    stx.w menu_scroll_bg1+6
    ldx.w #$FF27
    stx.w fixed_scroll_places+2
    ldx.w #$00D7
    stx.w fixed_scroll_places+6
    stx.w fixed_scroll_places+10
    ldx.w #$000D
    stx.w fixed_scroll_places+14
    ldx.w #$00BD
    stx.w fixed_scroll_places+18
    ldx.w #$0505
    stx.w menu_layers
    stx.w menu_layers+2
    jsr.w BattleGfxNotePaletteStates
    rep #$20
    lda.w #$0013
    sta.b shake_setting
    lda.w #$FFFC
    sta.b screen_scratch_offset
    tdc
    tax
    bra .L6
.L5:
    lda.w #$000C
    sta.b shake_setting
.L6:
    stz.w menu_text_lines_upper,x
    stz.w menu_text_lines_lower,x
    lda.b screen_scratch_offset
    sta.w menu_text_lines_upper+2,x
    sec
    sbc.w #$0098
    sta.w menu_text_lines_lower+2,x
    inx
    inx
    inx
    inx
    cpx.w #$00C0
    beq .L7
    dec.b shake_setting
    bne .L6
    lda.b screen_scratch_offset
    clc
    adc.w #$0004
    sta.b screen_scratch_offset
    bra .L5
.L7:
    tdc
    tax
    lda.w #$00FF
.L8:
    sta.w line_table_one,x
    sta.w line_table_two,x
    inx
    inx
    cpx.w #$0380
    bne .L8
    tdc
    tax
.L9:
    stz.w cleared_line_block,x
    inx
    inx
    cpx.w #$0180
    bne .L9
    tdc
    tax
.L10:
    lda.w effect_colours,x
    sta.w kept_effect_colours,x
    inx
    inx
    cpx.w #$0010
    bne .L10
    tdc
    sep #$20
    lda.b #$08
    jsl BattleGfxLoadLineTables
    jsl BattleGfxMakeShading
    jsl BattleGfxClearMessageFar
    phb
    phd
    php
    jsl FieldEnterBattleMusic
    plp
    pld
    plb
    tdc
    inc.w first_tiles_wait
    rtl

; @routine D1:F83D BattleGfxMakeShading
; WHAT IT DOES: Makes the two tables that shade the windows from light above to dark below, one for a high
; window and one for a low one.
; HOW: Each entry holds the four colour registers of a line: whether the fixed colour is added or taken away,
; and its level. The high window has 24 entries for each half and the low one 12, with steps twice as big.
; Each table ends with an entry that does nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1F83D, $D1F83D)
BattleGfxMakeShading:
    lda.b #$E8
    sta.b shake_setting+1
    lda.b #$E0
    sta.b screen_scratch_offset+1
    lda.b #$AB
    sta.b shake_setting
    lda.b #$55
    sta.b screen_scratch_offset
    tdc
    tax
.L1:
    stz.w menu_shading,x
    inx
    cpx.w #$0120
    bne .L1
    tdc
    tax
.L2:
    lda.b shake_setting+1
    sta.w menu_shading+2,x
    lda.b screen_scratch_offset+1
    sta.w menu_shading+98,x
    lda.b #$81
    sta.w menu_shading+97,x
    lda.b #$01
    sta.w menu_shading+1,x
    rep #$20
    lda.b shake_setting
    sec
    sbc.w #$0055
    sta.b shake_setting
    lda.b screen_scratch_offset
    clc
    adc.w #$0055
    sta.b screen_scratch_offset
    tdc
    sep #$20
    inx
    inx
    inx
    inx
    cpx.w #$0060
    bne .L2
    lda.b #$E8
    sta.b shake_setting+1
    lda.b #$E0
    sta.b screen_scratch_offset+1
    lda.b #$56
    sta.b shake_setting
    lda.b #$AA
    sta.b screen_scratch_offset
    tdc
    tax
.L3:
    lda.b shake_setting+1
    sta.w menu_shading+194,x
    lda.b screen_scratch_offset+1
    sta.w menu_shading+242,x
    lda.b #$81
    sta.w menu_shading+241,x
    lda.b #$01
    sta.w menu_shading+193,x
    rep #$20
    lda.b shake_setting
    sec
    sbc.w #$00AA
    sta.b shake_setting
    lda.b screen_scratch_offset
    clc
    adc.w #$00AA
    sta.b screen_scratch_offset
    tdc
    sep #$20
    inx
    inx
    inx
    inx
    cpx.w #$0030
    bne .L3
    lda.b #$E0
    sta.w menu_shading+190
    sta.w menu_shading+286
    stz.w menu_shading+188
    stz.w menu_shading+189
    stz.w menu_shading+191
    stz.w menu_shading+284
    stz.w menu_shading+285
    stz.w menu_shading+287
    rtl
