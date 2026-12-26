; The living background of the last battle: its pictures, and colours that run through it and change with how
; much life the first enemy has left.
; 
; A set is fourteen colours. The set in use is kept twice in a row, so that fourteen can be read from any
; start.

; @routine D1:EA01 BattleGfxFindSceneStep
; WHAT IT DOES: Finds how far the running colours have come at the battle's start.
; HOW: Looks for the first set's first colour among fourteen in the background's palette 5. If it is not
; there the step is 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1EA01, $D1EA01)
BattleGfxFindSceneStep:
    tdc
    tax
    tay
    rep #$20
.L1:
    lda.l scene_colour_sets
    cmp.w screen_palettes+162,x
    beq .L2
    iny
    inx
    inx
    cpx.w #$001C
    bne .L1
    tdc
    tay
.L2:
    tdc
    sep #$20
    tya
    sta.w scene_colour_count
    rts

; @routine D1:EA4B BattleGfxRunSceneColours
; WHAT IT DOES: Lets the last battle's background change its colours as the first enemy's life goes down.
; HOW: Nothing happens while one of five palette animations is busy. While a change is on, each colour goes a
; step nearer to the new set, for 32 steps, and the set is put into the background's palettes 5 to 7.
; Otherwise it looks in which eighth of its life the enemy is; if that is not the set shown, a change to the
; next set in that direction begins. A script can give the set itself, and then the change goes right to it.
; The set to begin from is laid out afresh from the table.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: a, high byte 0, or as it came when it did nothing.
    %at($D1EA4B, $D1EA4B)
BattleGfxRunSceneColours:
    lda.w effect_running
    ora.w colour_change_entries+36
    ora.w colour_change_entries+24
    ora.w colour_change_entries+12
    ora.w colour_change_entries
    beq .L1
    rtl
.L1:
    lda.w scene_colours_moving
    bne .L2
    jmp.w .L13
.L2:
    lda.w scene_colours_step
    asl a
    tax
    rep #$20
    lda.l scene_colour_set_places,x
    tax
    tdc
    tay
    sep #$20
.L3:
    lda.l scene_colour_sets,x
    and.b #$1F
    sta.b screen_scratch
    lda.w scene_colour_set,y
    and.b #$1F
    cmp.b screen_scratch
    beq .L5
    bcc .L4
    lda.w scene_colour_set,y
    dec a
    sta.w scene_colour_set,y
    bra .L5
.L4:
    lda.w scene_colour_set,y
    inc a
    sta.w scene_colour_set,y
.L5:
    rep #$20
    lda.l scene_colour_sets,x
    and.w #$03E0
    sta.b screen_scratch
    lda.w scene_colour_set,y
    and.w #$03E0
    cmp.b screen_scratch
    beq .L7
    bcc .L6
    lda.w scene_colour_set,y
    sec
    sbc.w #$0020
    sta.w scene_colour_set,y
    bra .L7
.L6:
    lda.w scene_colour_set,y
    clc
    adc.w #$0020
    sta.w scene_colour_set,y
.L7:
    tdc
    sep #$20
    lda.l scene_colour_sets+1,x
    and.b #$7C
    sta.b screen_scratch
    lda.w scene_colour_set+1,y
    and.b #$7C
    cmp.b screen_scratch
    beq .L9
    bcc .L8
    lda.w scene_colour_set+1,y
    sec
    sbc.b #$04
    sta.w scene_colour_set+1,y
    bra .L9
.L8:
    lda.w scene_colour_set+1,y
    clc
    adc.b #$04
    sta.w scene_colour_set+1,y
.L9:
    iny
    iny
    inx
    inx
    cpy.w #$001C
    beq .L10
    jmp.w .L3
.L10:
    tdc
    sep #$20
    dec.w scene_colours_frames
    bne .L11
    stz.w scene_colours_moving
.L11:
    tdc
    tax
    rep #$20
.L12:
    lda.w scene_colour_set,x
    sta.w scene_colour_set_again,x
    inx
    inx
    cpx.w #$001C
    bne .L12
    tdc
    sep #$20
    lda.w scene_colour_count
    tax
    lda.l scene_start_first,x
    sta.b screen_scratch
    ldy.w #$0000
    jsr.w BattleGfxSceneStart
    jsr.w BattleGfxPutSceneColours
    lda.l scene_start_second,x
    sta.b screen_scratch
    ldy.w #$0020
    jsr.w BattleGfxSceneStart
    jsr.w BattleGfxPutSceneColours
    lda.l scene_start_third,x
    sta.b screen_scratch
    ldy.w #$0040
    jsr.w BattleGfxSceneStart
    jsr.w BattleGfxPutSceneColours
    rtl
.L13:
    ldx.w #$0001
    rep #$20
    lda.w first_enemy_full_hit_points
    lsr a
    lsr a
    lsr a
    sta.b screen_scratch
    sta.b screen_scratch+2
.L14:
    lda.w first_enemy_hit_points
    cmp.b screen_scratch
    bcc .L15
    lda.b screen_scratch
    clc
    adc.b screen_scratch+2
    sta.b screen_scratch
    inx
    cpx.w #$0008
    bne .L14
.L15:
    tdc
    sep #$20
    lda.w scene_colours_order
    bpl .L16
    and.b #$7F
    tax
.L16:
    txa
    sta.w scene_colours_step
    cmp.w scene_colours_shown
    beq .L22
    inc.w scene_colours_moving
    lda.b #$20
    sta.w scene_colours_frames
    lda.w scene_colours_shown
    asl a
    tax
    lda.w scene_colours_order
    bpl .L17
    lda.w scene_colours_step
    sta.w scene_colours_shown
    bra .L20
.L17:
    lda.w scene_colours_step
    cmp.w scene_colours_shown
    bcc .L18
    inc.w scene_colours_shown
    bra .L19
.L18:
    dec.w scene_colours_shown
.L19:
    lda.w scene_colours_shown
    sta.w scene_colours_step
.L20:
    tdc
    tay
    rep #$20
    lda.l scene_colour_set_places,x
    tax
.L21:
    lda.l scene_colour_sets,x
    sta.w scene_colour_set,y
    inx
    inx
    iny
    iny
    cpy.w #$001C
    bne .L21
    tdc
    sep #$20
.L22:
    rtl

; @routine D1:EBD0 BattleGfxSceneStart
; WHAT IT DOES: Where in the set a palette begins, for colours that run forwards or backwards.
; HOW: The table's number, or 14 less that number.
; WAITS: no.
; Entry: the number in scratch. Exit: the start.
    %at($D1EBD0, $D1EBD0)
BattleGfxSceneStart:
    lda.w script_signal
    beq .L1
    lda.b screen_scratch
    bra .L2
.L1:
    lda.b #$0E
    sec
    sbc.b screen_scratch
.L2:
    rts

; @routine D1:EBDF BattleGfxPutSceneColours
; WHAT IT DOES: Puts the set's fourteen colours into one of the background's palettes from 5 on.
; HOW: Colours 1 to 14 of both copies.
; WAITS: no.
; Entry: a, the colour of the set to begin with; y, the palette's offset. Exit: a, high byte 0.
    %at($D1EBDF, $D1EBDF)
BattleGfxPutSceneColours:
    phx
    rep #$20
    asl a
    tax
    lda.w #$000E
    sta.b screen_scratch
.L1:
    lda.w scene_colour_set,x
    sta.w screen_palettes+162,y
    sta.w shown_palettes+162,y
    inx
    inx
    iny
    iny
    dec.b screen_scratch
    bne .L1
    tdc
    sep #$20
    plx
    rts

; @routine D1:ECF3 BattleGfxLoadScene
; WHAT IT DOES: Loads one of the last battle's background pictures: up to four sheets of tiles, three
; palettes and the tile map.
; HOW: A list has four sheet numbers for each picture, $FF for none. Each sheet is unpacked to a buffer and
; handed over for video RAM, 4 KB each from $2000 on. The colours go only to the copy that is kept back, to
; be faded in. The tile map comes last. A mark is set meanwhile so that it is not begun twice.
; WAITS: in the hand-over, for the vertical blanks that send the data.
; Entry: a, the picture, high byte used (0 in use). Exit: a, high byte 0; c, from the last hand-over.
    %at($D1ECF3, $D1ECF3)
BattleGfxLoadScene:
    inc.w extra_tiles_loading
    sta.w scene_picture
    asl a
    asl a
    tax
    stx.w scene_sheet_entry
    ldx.w #$2000
    stx.w scene_sheet_vram
    stz.w scene_sheet_count
.L1:
    ldx.w scene_sheet_entry
    lda.l scene_sheets,x
    cmp.b #$FF
    beq .L2
    rep #$20
    sta.b shake_setting
    asl a
    clc
    adc.b shake_setting
    tax
    lda.l packed_sheet_addresses,x
    sta.w unpack_source
    lda.w #$D000
    sta.w unpack_target
    tdc
    sep #$20
    lda.l packed_sheet_banks,x
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    ldx.w #$1000
    stx.b shake_setting
    ldy.w scene_sheet_vram
    ldx.w #$D000
    lda.b #$7E
    jsl BattleGfxSendInPartsFar
.L2:
    rep #$20
    lda.w scene_sheet_vram
    clc
    adc.w #$0800
    sta.w scene_sheet_vram
    inc.w scene_sheet_entry
    tdc
    sep #$20
    inc.w scene_sheet_count
    lda.w scene_sheet_count
    cmp.b #$04
    bne .L1
    lda.w scene_picture
    asl a
    tax
    tdc
    tay
    rep #$20
    lda.l scene_palette_places,x
    tax
.L3:
    lda.l scene_palettes,x
    sta.w screen_palettes+64,y
    inx
    inx
    iny
    iny
    cpy.w #$0060
    bne .L3
    tdc
    sep #$20
    lda.w scene_picture
    sta.b shake_setting
    asl a
    clc
    adc.b shake_setting
    tax
    lda.l scene_maps,x
    sta.w unpack_source
    lda.l scene_maps+1,x
    sta.w unpack_source+1
    lda.l scene_maps+2,x
    sta.w unpack_source_bank
    ldx.w #$D000
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    ldx.w #$0800
    stx.b shake_setting
    ldy.w #$6800
    ldx.w #$D000
    lda.b #$7E
    jsl BattleGfxSendInPartsFar
    stz.w extra_tiles_loading
    rtl
