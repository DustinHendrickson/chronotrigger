; Screen effects: loading one, starting its scripts, waiting for it, and giving its tiles back when it is
; over.

; @routine CD:0453 BattleGfxRestoreLayers
; WHAT IT DOES: Brings the battle's own picture back after a screen effect that used the background's tiles.
; HOW: Sends the kept tiles back to video RAM. Unless the battle goes over to something special, the colours
; that were darkened for the effect come back with a fade, the screen's registers get the battle's values,
; and 15 frames pass. Then the effect's number is cleared and the kept colours return.
; WAITS: for the transfer, the fade and a frame.
; Entry: a, of which only the high byte counts. Exit: A's high byte and carry.
    %at($CD0453, $CD0453)
BattleGfxRestoreLayers:
    ldx.w #$0F80
    stx.b shake_setting
    ldx.w #$5080
    ldy.w #$5000
    lda.b #$7F
    jsr.w BattleGfxSendInParts
    stz.w background_tiles_used
    stz.w scroll_builder
    lda.w special_enemy_kind
    bmi .L3
    lda.w keep_effect_screen
    bne .L3
    jsr.w BattleGfxEffectUsesLayers
    bcc .L2
    lda.w battle_scene_marks
    and.b #$01
    bne .L1
    lda.w field_screen_layers
    ora.w field_screen_layers+1
    and.b #$04
    beq .L2
.L1:
    jsr.w BattleGfxFadeSceneBack
.L2:
    jsr.w BattleGfxWaitFrameWithMenus
    jsr.w BattleGfxSetLayerDefaults
    lda.b #$0F
    jsr.w BattleGfxWaitFrames
.L3:
    tdc
    tax
    stx.w effect_number
    stz.w layers_to_restore
    jsr.w BattleGfxRestoreEffectColours
    jsr.w BattleGfxWaitFrameWithMenus
    rts

; @routine CD:04A6 BattleGfxHoldForFullScreen
; WHAT IT DOES: Holds the battle while a full screen effect has the machine to itself.
; HOW: Calls the routine that waits for it.
; WAITS: until such an effect is over.
; Entry: nothing. Exit: nothing.
    %at($CD04A6, $CD04A6)
BattleGfxHoldForFullScreen:
    jsr.w BattleGfxHoldWhilePaused
    rtl

; @routine CD:04AA BattleGfxScreenWork
; WHAT IT DOES: The screen's work of each frame that need not be done in the vertical blank: orders a sound,
; brings the battle's picture back after an effect, loads tiles an effect has asked for, and prints
; explanations.
; HOW: Each part has its mark. While a transfer in several parts is under way only the text goes on.
; WAITS: while a full screen effect runs; also for the transfers it starts.
; Entry: a, of which only the high byte counts, and carry. Exit: A's high byte and carry.
    %at($CD04AA, $CD04AA)
BattleGfxScreenWork:
    lda.w battle_paused
    bne .L1
    jsr.w BattleGfxPlayAskedSound
.L1:
    jsr.w BattleGfxHoldWhilePaused
    lda.w transfer_busy
    bne .L3
    lda.w layers_to_restore
    beq .L2
    lda.w action_playing
    bne .L2
    jsr.w BattleGfxRestoreLayers
.L2:
    lda.w extra_tiles_wanted
    beq .L3
    lda.w extra_tiles_loading
    bne .L3
    lda.w extra_tiles_number
    jsl BattleGfxLoadScene
    stz.w extra_tiles_wanted
.L3:
    jsr.w BattleGfxPrintHelpLetter
    rtl

; @routine CD:0D28 BattleGfxStartScreenEffect
; WHAT IT DOES: Loads a screen effect and starts it, without waiting for its end.
; HOW: Loads its tiles, tile maps and colours, then starts its scripts.
; WAITS: for the loading's transfers.
; Entry: a the effect. Exit: A's high byte.
    %at($CD0D28, $CD0D28)
BattleGfxStartScreenEffect:
    stz.w effect_running
    tax
    jsr.w BattleGfxLoadScreenEffect
    jsr.w BattleGfxStartEffectScripts
    rtl

; @routine CD:0D33 BattleGfxStartEffectScripts
; WHAT IT DOES: Starts the one or two scripts of the loaded screen effect.
; HOW: Clears both script slots and what belongs to them, then starts each script whose number is not $FF.
; WAITS: no.
; Entry: the effect's record is loaded. Exit: A's high byte.
    %at($CD0D33, $CD0D33)
BattleGfxStartEffectScripts:
    rep #$20
    tdc
    tax
.L1:
    stz.w script_running,x
    stz.w script_swing_way,x
    stz.w script_loop_start,x
    inx
    inx
    cpx.w #$0020
    bne .L1
    sep #$20
    tdc
    tax
    tay
.L2:
    lda.w effect_script_numbers,y
    cmp.b #$FF
    beq .L3
    jsr.w BattleGfxStartScreenScript
.L3:
    iny
    txa
    clc
    adc.b #$10
    tax
    cpx.w #$0020
    bne .L2
    rts

; @routine CD:0DFA BattleGfxWaitEffectEnd
; WHAT IT DOES: Waits until the running screen effect is over.
; HOW: Lets frames pass while the effect's mark is set.
; WAITS: for the effect's script to clear its mark.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD0DFA, $CD0DFA)
BattleGfxWaitEffectEnd:
    lda.w effect_running
    beq .L1
    jsr.w BattleGfxWaitFrameWithMenus
    bra BattleGfxWaitEffectEnd
.L1:
    rts

; @routine CD:0E05 BattleGfxPlayScreenEffect
; WHAT IT DOES: Plays a screen effect from beginning to end.
; HOW: Waits for one that still runs, loads and starts the new one, and does the screen's work until its
; script clears the mark.
; WAITS: for the effect.
; Entry: a the effect. Exit: A's high byte.
    %at($CD0E05, $CD0E05)
BattleGfxPlayScreenEffect:
    pha
    jsr.w BattleGfxWaitEffectEnd
    pla
    tax
    jsr.w BattleGfxLoadScreenEffect
    jsr.w BattleGfxStartEffectScripts
    inc.w effect_running
.L1:
    lda.w effect_running
    beq .L2
    jsr.w BattleGfxWaitFrameWithMenus
    jsl BattleGfxScreenWork
    bra .L1
.L2:
    rtl

; @routine CD:0E23 BattleGfxRestoreEffectColours
; WHAT IT DOES: Puts back the eight colours that a screen effect borrows.
; HOW: Copies 16 bytes into the colours as they should be and as they are shown.
; WAITS: no.
; Entry: nothing. Exit: a the last byte, high byte 0; c set.
    %at($CD0E23, $CD0E23)
BattleGfxRestoreEffectColours:
    tdc
    tax
.L1:
    lda.w kept_effect_colours,x
    sta.w effect_colours,x
    sta.w effect_colours_shown,x
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine CD:0E35 BattleGfxFindSceneFade
; WHAT IT DOES: Finds which fade of the scenery's colours a screen effect needs.
; HOW: Bit 6 of the battle's colour mixing picks a kind of its own, for which no fade is made; a scratch
; place says so. Otherwise the table entry begins at 0, or 32 further on in a battle with the darkened scene.
; WAITS: no.
; Entry: nothing. Exit: a 0, x the offset in the fade tables, y 0.
    %at($CD0E35, $CD0E35)
BattleGfxFindSceneFade:
    jsr.w BattleGfxRestoreEffectColours
    stz.b screen_scratch_offset
    lda.w field_colour_math+1
    and.b #$40
    beq .L1
    lda.b #$01
    sta.b screen_scratch_offset
.L1:
    tax
    lda.l scene_fade_kinds,x
    sta.b shake_setting
    txa
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w battle_scene_marks
    and.b #$01
    beq .L2
    txa
    clc
    adc.b #$20
    tax
.L2:
    tdc
    tay
    rts

; @routine CD:0E61 BattleGfxFadeSceneBack
; WHAT IT DOES: Starts the fade that brings the scenery's colours back after a screen effect.
; HOW: Copies the second fade of the pair and orders it; nothing happens where the colours mix in their own
; way.
; WAITS: no.
; Entry: nothing. Exit: A's high byte 0.
    %at($CD0E61, $CD0E61)
BattleGfxFadeSceneBack:
    jsr.w BattleGfxFindSceneFade
    lda.b screen_scratch_offset
    beq .L1
    rts
.L1:
    lda.l scene_fades_back,x
    sta.w ordered_fade+2,y
    inx
    iny
    cpy.w #$0008
    bne .L1
    bra BattleGfxOrderFade

; @routine CD:0E79 BattleGfxFadeSceneOut
; WHAT IT DOES: Starts the fade that darkens the scenery for a screen effect.
; HOW: Copies the first fade of the pair and orders it; nothing happens where the colours mix in their own
; way.
; WAITS: no.
; Entry: nothing. Exit: A's high byte 0.
    %at($CD0E79, $CD0E79)
BattleGfxFadeSceneOut:
    jsr.w BattleGfxFindSceneFade
    lda.b screen_scratch_offset
    beq .L1
    rts
.L1:
    lda.l scene_fades_out,x
    sta.w ordered_fade+2,y
    inx
    iny
    cpy.w #$0008
    bne .L1

; @routine CD:0E8F BattleGfxOrderFade
; WHAT IT DOES: Orders the prepared fade: the frame routine hands it to the field's colour routine.
; HOW: Writes the fade's kind and sets bit 7 of the order.
; WAITS: no.
; Entry: the kind in a scratch place. Exit: nothing.
    %at($CD0E8F, $CD0E8F)
BattleGfxOrderFade:
    lda.b shake_setting
    sta.w ordered_fade+1
    lda.w colour_order
    ora.b #$80
    sta.w colour_order
    rts

; @routine CD:0E9D BattleGfxEffectUsesLayers
; WHAT IT DOES: Tells whether a screen effect draws on the backgrounds; six of them do not.
; HOW: Compares the effect's number with $86 and $7B to $7F.
; WAITS: no.
; Entry: a, of which only the high byte counts. Exit: c set if it does, a the number then, else 0.
    %at($CD0E9D, $CD0E9D)
BattleGfxEffectUsesLayers:
    lda.w effect_number
    cmp.b #$86
    beq .L1
    cmp.b #$7B
    beq .L1
    cmp.b #$7C
    beq .L1
    cmp.b #$7D
    beq .L1
    cmp.b #$7E
    beq .L1
    cmp.b #$7F
    beq .L1
    sec
    rts
.L1:
    tdc
    clc
    rts

; @routine CD:0EBD BattleGfxLoadScreenEffect
; WHAT IT DOES: Loads a screen effect: its record, tiles, tile maps and colours.
; HOW: The scripts' and colours' numbers come from a table of 4 bytes an effect, the rest from its record.
; Effects that do not use the backgrounds stop there. For the others the scenery is darkened, four sets of 32
; tiles are built and sent to video RAM one after the other, the three stretches of tile map room are filled
; with empty tiles, and the effect's tile maps and colours are unpacked. Two tiles of the fourth set are made
; empty.
; WAITS: for the fade and the transfers.
; Entry: x the effect. Exit: nothing.
    %at($CD0EBD, $CD0EBD)
BattleGfxLoadScreenEffect:
    cpx.w #$0088
    bne .L3
    lda.w action_targets
    cmp.b #$07
    beq .L2
    lda.w first_two_targets
    cmp.b #$07
    beq .L1
    ldx.w #$008A
    bra .L3
.L1:
    ldx.w #$0089
    bra .L3
.L2:
    ldx.w #$0088
.L3:
    phx
    stx.w effect_number
    stz.w spiral_count
    stz.w effect_colour_count
    tdc
    tax
    stx.w battle_bg1_waves
    stx.w battle_bg2_waves
    stx.w battle_bg3_waves
    stx.w window_fill_count
    stx.w window_wave_count
    jsr.w BattleGfxEffectUsesLayers
    bcc .L7
    lda.w battle_scene_marks
    and.b #$01
    beq .L4
    jsr.w BattleGfxFadeSceneOut
    lda.b #$1F
    jsr.w BattleGfxWaitFrames
    lda.w screen_layers
    and.b #$FD
    sta.w screen_layers
    bra .L6
.L4:
    lda.w field_screen_layers
    ora.w field_screen_layers+1
    and.b #$04
    beq .L5
    jsr.w BattleGfxFadeSceneOut
    lda.b #$0F
    jsr.w BattleGfxWaitFrames
.L5:
    lda.b #$13
    sta.w screen_layers
.L6:
    ldx.w #$0000
    stx.w window_layers
    jsr.w BattleGfxWaitFrameWithMenus
    ldx.w #$0000
    stx.w fixed_colour_now
    stx.w colour_math
    jsr.w BattleGfxWaitFrameWithMenus
.L7:
    plx
    stx.w effect_number
    phx
    rep #$20
    txa
    asl a
    asl a
    tax
    tdc
    tay
.L8:
    lda.l effect_table,x
    sta.w effect_script_numbers,y
    inx
    inx
    iny
    iny
    cpy.w #$0004
    bne .L8
    tdc
    sep #$20
    ldx.w #$FFFF
    stx.w sent_map_place
    stx.w sent_map_source+1
    plx
    jsr.w BattleGfxLoadEffectRecord
    ldx.w effect_map_base
    stx.w effect_map_base_kept
    lda.w effect_tile_set
    sta.b shake_setting
    lda.w effect_map_count
    rol a
    rol a
    rol a
    and.b #$01
    sta.b shake_setting+1
    lda.b #$1F
    sta.w colour_band_dimming
    jsr.w BattleGfxEffectUsesLayers
    bcs .L9
    rts
.L9:
    lda.b #$7C
    sta.w line_bg3_map
    lda.b #$49
    sta.w screen_mode
    ldx.w #$1717
    stx.w window_layers
    stz.w tile_set_count
    ldx.b shake_setting
    phx
.L10:
    phx
    jsr.w BattleGfxBuildTileSet
    lda.w tile_set_count
    asl a
    tax
    cpx.w #$0006
    bne .L12
    phx
    tdc
    tax
    rep #$20
.L11:
    stz.w effect_first_tiles+224,x
    stz.w effect_first_tiles+480,x
    inx
    inx
    cpx.w #$0020
    bne .L11
    plx
.L12:
    rep #$20
    lda.l effect_tile_places,x
    tay
    tdc
    sep #$20
    ldx.w #$0400
    stx.b shake_setting
    ldx.w #$2D00
    lda.b #$7E
    jsr.w BattleGfxSendInParts
    inc.w background_tiles_used
    plx
    inx
    inx
    inc.w tile_set_count
    lda.w tile_set_count
    cmp.b #$04
    bne .L10
    jsr.w BattleGfxClearEffectMaps
    ldx.w #$0800
    stx.b shake_setting
    ldx.w #$D000
    lda.b #$7E
    ldy.w #$7C00
    jsr.w BattleGfxSendInParts
    plx
    jsr.w BattleGfxUnpackEffectMaps
