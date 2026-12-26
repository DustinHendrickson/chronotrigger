; The battle's frame routine: what is done in each vertical blank for the screen, and the line tables'
; set-up.

; @routine CD:0340 BattleGfxRepeatButtons
; WHAT IT DOES: Makes held buttons repeat, and collects the presses for the battle menu.
; HOW: A button counts when it is newly held. When any button stays held a countdown runs, 15 frames at
; first, and from its end on all held buttons count again every frame. After a frame in which the button of
; bit 7 counted the countdown is 24. The presses are added to those not yet dealt with.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0340, $CD0340)
BattleGfxRepeatButtons:
    rep #$20
    lda.w buttons_held_now
    sta.w presses_now
    lda.b battle_buttons
    sta.w buttons_held_now
    ora.w presses_now
    bne .L1
    sta.w presses_now
    lda.w #$000F
    sta.w repeat_countdown
    bra .L4
.L1:
    lda.w presses_now
    and.w buttons_held_now
    bne .L3
.L2:
    lda.w presses_now
    eor.w #$FFFF
    and.w buttons_held_now
    sta.w presses_now
    bra .L4
.L3:
    dec.w repeat_countdown
    bne .L2
    lda.w #$0001
    sta.w repeat_countdown
    lda.w buttons_held_now
    sta.w presses_now
.L4:
    lda.w presses_now
    ora.b battle_presses
    sta.b battle_presses
    tdc
    sep #$20
    lda.w presses_now
    bpl .L5
    lda.b #$18
    sta.w repeat_countdown
.L5:
    rts

; @routine CD:0607 BattleGfxSendEffectMap
; WHAT IT DOES: Sends a screen effect's next tile map to video RAM, and half of the message band.
; HOW: The map goes to one of four places, by a number; the same map to the same place is not sent twice. The
; band has two halves of 512 bytes, one a frame. If no message is shown the half is filled with a single 0
; instead.
; WAITS: no. It writes video RAM, so it belongs in the vertical blank.
; Entry: a, of which only the high byte goes into the table's index, and y. Exit: y as the last transfer
; leaves it.
    %at($CD0607, $CD0607)
BattleGfxSendEffectMap:
    lda.w effect_map_ready
    beq .L3
    stz.w effect_map_ready
    lda.w effect_map_place
    asl a
    pha
    stz.w effect_map_place
    tax
    rep #$20
    lda.l effect_map_places,x
    sta.b screen_scratch
    tdc
    sep #$20
    pla
    cmp.w sent_map_place
    bne .L1
    ldx.w effect_map_source
    cpx.w sent_map_source
    beq .L3
    stx.w sent_map_source
    bra .L2
.L1:
    sta.w sent_map_place
    ldx.w effect_map_source
    stx.w sent_map_source
.L2:
    ldx.w effect_map_source
    lda.b #$7E
    jsl BattleGfxSendMapHalf
    inc.w effect_maps_sent
.L3:
    ldx.w #$0200
    stx.b screen_scratch
    inc.w message_half
    lda.w message_band_open
    cmp.b #$10
    beq .L6
    phb
    lda.b #$00
    pha
    plb
    lda.l message_half
    and.b #$01
    beq .L4
    ldx.w #$5800
    bra .L5
.L4:
    ldx.w #$5980
.L5:
    stx.w VMADDL
    lda.b #$09
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$06B2
    stx.w A1T7L
    lda.b #$CD
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    plb
    rts
.L6:
    lda.l message_half
    and.b #$01
    beq .L7
    ldx.w #$B400
    ldy.w #$5800
    lda.b #$7E
    jmp.w BattleGfxSendToVideoMemory
.L7:
    ldx.w #$B600
    ldy.w #$5980
    lda.b #$7E
    jmp.w BattleGfxSendToVideoMemory

; @routine CD:088D BattleGfxScreenFrame
; WHAT IT DOES: The battle's work in each vertical blank: colours, tiles, sprites and tile maps go to the
; picture unit, the windows move, the line tables start, and then the battle's picture is prepared for the
; next frame: scroll tables, shaking, sprites, and the scripts of the screen effect.
; HOW: When only a large transfer is wanted the sprites and tile maps wait. While a full screen effect has
; the machine, only half the brightness is set (a byte in the ROM says so) and only sound and buttons are
; looked after. A mark can make it wait for line 64 of the picture. The battle with the darkened scene has
; its own wave table and colour cycles.
; WAITS: for a line of the picture, if asked to.
; Entry: a and y, of which nothing counts but y for a transfer that does not take place. Exit: nothing.
    %at($CD088D, $CD088D)
BattleGfxScreenFrame:
    lda.l long_transfer
    beq .L1
    jsl BattleGfxSendColours
    lda.b #$7E
    pha
    plb
    jsr.w BattleGfxSendAskedPart
    bra .L3
.L1:
    lda.b #$7E
    pha
    plb
    lda.w window_move
    bne .L2
    jsr.w BattleGfxSendEffectMap
.L2:
    jsr.w BattleGfxSendAskedPart
    lda.w battle_paused
    bne .L3
    jsl BattleGfxFrameTransferEntry
.L3:
    lda.w window_choice_bg12
    sta.l W12SEL
    lda.w window_choice_bg34
    sta.l W34SEL
    lda.w window_choice_sprites
    sta.l WOBJSEL
    lda.w window_logic_layers
    sta.l WBGLOG
    lda.w window_logic_sprites
    sta.l WOBJLOG
    lda.w fixed_colour_wanted
    sta.w fixed_colour_now
    ldx.w window_edges_one_wanted
    stx.w whole_window_edges_one
    ldx.w window_edges_two_wanted
    stx.w whole_window_edges_two
    phb
    tdc
    pha
    plb
    jsr.w BattleGfxSetWindowChannel
    plb
    jsr.w BattleGfxMoveWindows
    jsr.w BattleGfxMoveWindows
    lda.w line_channels_on
    sta.l HDMAEN
    lda.w battle_paused
    beq .L6
    lda.l full_brightness_in_effects
    beq .L4
    lda.w battle_brightness
    bra .L5
.L4:
    lda.w battle_brightness
    lsr a
.L5:
    sta.l INIDISP
    jsl MenuReadPadEntry
    jsr.w BattleGfxRepeatButtons
    rts
.L6:
    lda.w battle_brightness
    sta.l INIDISP
    jsr.w BattleGfxBuildScrollTables
    jsr.w BattleGfxShakeScreen
    lda.b battle_frame_count
    and.b #$01
    bne .L9
    lda.w window_move
    bne .L9
    lda.b window_layout_wanted
    cmp.w window_layout
    beq .L7
    lda.w window_layout
    inc a
    and.b #$01
    sta.w window_layout
    sta.b window_layout_wanted
.L7:
    lda.w kept_battle_setup_flags
    and.b #$20
    bne .L8
    lda.b battle_buttons
    and.b #$01
    beq .L8
    lda.w layout_button_held
    bne .L9
    lda.w window_layout
    inc a
    and.b #$01
    sta.w window_layout
    sta.b window_layout_wanted
    lda.b #$01
    sta.w layout_button_held
    bra .L9
.L8:
    stz.w layout_button_held
.L9:
    lda.w battle_scene_marks
    and.b #$01
    beq .L10
    jsl BattleGfxSceneWaves
    lda.b battle_frame_count
    and.w scene_colours_pace
    bne .L10
    jsl BattleGfxRunSceneColours
.L10:
    lda.w effect_keeps_sprites
    bne .L11
    lda.w sprites_held
    bne .L11
    jsl BattleGfxClearSprites
.L11:
    jsl BattleGfxFrameSpritesEntry
    lda.w effect_no_line_wait
    bne .L12
    lda.w action_playing
    beq .L12
    lda.w sprites_held
    bne .L12
    lda.b #$40
    jsr.w BattleGfxWaitRasterLine
.L12:
    jsr.w BattleGfxRunScreenScripts
    lda.w effect_holds_sprites
    sta.w sprites_held
    jsr.w BattleGfxLimitColourChanges
    jsl BattleGfxHoldPaletteAnimations
    jsl FieldMoveColoursEntry
    jsr.w BattleGfxStepSceneCount
    jsl MenuReadPadEntry
    jsr.w BattleGfxRepeatButtons
    rts

; @routine CD:09CE BattleGfxSendColours
; WHAT IT DOES: Sends all 256 colours to the picture unit.
; HOW: One transfer of 512 bytes from the colours as effects have changed them.
; WAITS: no. It belongs in the vertical blank.
; Entry: the caller's data bank. The registers are reached through it: only with bank 0 does anything happen.
; Exit: nothing.
    %at($CD09CE, $CD09CE)
BattleGfxSendColours:
    stz.w DASB7
    stz.w CGADD
    ldx.w #$2202
    stx.w DMAP7
    ldx.w #$2200
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rtl

; @routine CD:09F1 BattleGfxFirstFrame
; WHAT IT DOES: The frame routine of the battle's first frames: sets up all line channels and lets the
; battle's first tiles be sent.
; HOW: Seven channels: the map places, the three backgrounds' scroll positions, the layers, the colour
; mixing, and the picture mode; the eighth has two tables that take turns. Then the plain scroll tables are
; built.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD09F1, $CD09F1)
BattleGfxFirstFrame:
    jsl BattleGfxSendColours
    lda.b #$44
    sta.w DMAP0
    lda.b #$07
    sta.w BBAD0
    ldx.w #$C867
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    lda.b #$7E
    sta.w DASB0
    lda.b #$43
    sta.w DMAP1
    lda.b #$0D
    sta.w BBAD1
    ldx.w #$C894
    stx.w A1T1L
    lda.b #$7E
    sta.w A1B1
    lda.b #$7E
    sta.w DASB1
    lda.b #$43
    sta.w DMAP2
    lda.b #$0F
    sta.w BBAD2
    ldx.w #$C8C1
    stx.w A1T2L
    lda.b #$7E
    sta.w A1B2
    lda.b #$7E
    sta.w DASB2
    lda.b #$43
    sta.w DMAP3
    lda.b #$11
    sta.w BBAD3
    ldx.w #$C8EE
    stx.w A1T3L
    lda.b #$7E
    sta.w A1B3
    lda.b #$7E
    sta.w DASB3
    lda.b #$44
    sta.w DMAP4
    lda.b #$2C
    sta.w BBAD4
    ldx.w #$C91B
    stx.w A1T4L
    lda.b #$7E
    sta.w A1B4
    lda.b #$7E
    sta.w DASB4
    lda.b #$44
    sta.w DMAP5
    lda.b #$30
    sta.w BBAD5
    ldx.w #$C948
    stx.w A1T5L
    lda.b #$7E
    sta.w A1B5
    lda.b #$7E
    sta.w DASB5
    lda.b #$41
    sta.w DMAP6
    lda.b #$05
    sta.w BBAD6
    ldx.w #$C975
    stx.w A1T6L
    lda.b #$7E
    sta.w A1B6
    lda.b #$7E
    sta.w DASB6
    lda.b #$7E
    pha
    plb
    lda.w first_tiles_wait
    beq .L1
    jsl BattleGfxStartStepEntry
.L1:
    phb
    tdc
    pha
    plb
    jsr.w BattleGfxSetWindowChannel
    lda.b #$FF
    sta.w HDMAEN
    lda.l battle_brightness
    sta.w INIDISP
    plb
    jsr.w BattleGfxScrollPlain
    jsr.w BattleGfxLimitColourChanges
    jsl BattleGfxHoldPaletteAnimations
    jsl FieldMoveColoursEntry
    jsr.w BattleGfxStepSceneCount
    rts

; @routine CD:0ADE BattleGfxStepSceneCount
; WHAT IT DOES: Counts from 13 down to 0 and round again, a step a frame.
; HOW: Stands still while the field's colour routine is told to rest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0ADE, $CD0ADE)
BattleGfxStepSceneCount:
    lda.w field_colours_rest
    bne .L1
    dec.w scene_colour_count
    bpl .L1
    lda.b #$0D
    sta.w scene_colour_count
.L1:
    rts

; @routine CD:0AEE BattleGfxSetWindowChannel
; WHAT IT DOES: Points the line channel for the windows' edges to this frame's table.
; HOW: Two tables take turns, so that one can be made while the other is shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0AEE, $CD0AEE)
BattleGfxSetWindowChannel:
    lda.b #$44
    sta.w DMAP7
    lda.b #$26
    sta.w BBAD7
    lda.b #$7E
    sta.w DASB7
    lda.b #$7E
    sta.w A1B7
    lda.b battle_frame_count
    and.b #$01
    beq .L1
    ldx.w #$C9CF
    stx.w A1T7L
    rts
.L1:
    ldx.w #$C9A2
    stx.w A1T7L
    rts

; @routine CD:0B1E BattleGfxLimitColourChanges
; WHAT IT DOES: In a battle with a special enemy, keeps the field's running colour changes below a certain
; colour.
; HOW: Four entries of 12 bytes: on, first colour, number of colours. An entry that would reach past the
; limit gets fewer colours; one with bit 7 set is left alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0B1E, $CD0B1E)
BattleGfxLimitColourChanges:
    lda.w special_enemy_kind
    bmi .L3
    beq .L3
    tdc
    tax
.L1:
    lda.w colour_change_entries,x
    beq .L2
    lda.w colour_change_entries+1,x
    bmi .L2
    clc
    adc.w colour_change_entries+2,x
    cmp.w special_enemy_colours
    beq .L2
    bcc .L2
    lda.w special_enemy_colours
    sec
    sbc.w colour_change_entries+1,x
    sta.w colour_change_entries+2,x
.L2:
    txa
    clc
    adc.b #$0C
    tax
    cpx.w #$0030
    bne .L1
.L3:
    rts

; @routine CD:0C89 BattleGfxFieldColours
; WHAT IT DOES: Lets the field's own colour changes go on during the battle.
; HOW: Calls the field's routine and keeps the registers from it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0C89, $CD0C89)
BattleGfxFieldColours:
    phb
    phd
    php
    jsl FieldEnterBattlePicture
    plp
    pld
    plb
    tdc
    rtl

; @routine CD:0C95 BattleGfxFrameByKind
; WHAT IT DOES: Does the frame's work of the battle as far as it is wanted now.
; HOW: A number picks the routine: the set-up at first, then the whole work.
; WAITS: as that routine does.
; Entry: a, of which only the high byte counts, and y. Exit: nothing.
    %at($CD0C95, $CD0C95)
BattleGfxFrameByKind:
    lda.b battle_frame_kind
    asl a
    tax
    jsr.w (BattleGfxFrameKind,x)
    rtl

; @routine CD:0C9D BattleGfxSetScreenDefaultsFar
; WHAT IT DOES: Gives the battle's screen the layout the field left, for callers in other banks.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0C9D, $CD0C9D)
BattleGfxSetScreenDefaultsFar:
    jsr.w BattleGfxSetScreenDefaults
    rtl

; The jump table of BattleGfxFrameByKind.
    %at($CD0C83, $CD0C83)
BattleGfxFrameKind:
    dw lo16(BattleGfxFirstFrame)
    dw lo16(BattleGfxScreenFrame)
    dw lo16(BattleGfxScreenFrame)
