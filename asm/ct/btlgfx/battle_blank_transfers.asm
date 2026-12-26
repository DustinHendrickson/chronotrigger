; What battle sends to the picture hardware in the vertical blank: sprites, palettes, the figures' tiles and
; one window tile map; and the small routines that say which window tile map goes next.

; @routine CF:E300 BattleGfxBlankTransfers
; WHAT IT DOES: Everything battle copies to the picture hardware in one vertical blank: the sprite list, a
; window tile map if one waits, the panel's tile map if it changed, all colours, and tiles of the figures.
; HOW: All on channel 7, in that order. While no action is being shown and the main program allows it, the
; figures' tiles go out in turn, one of four sets a frame, each in one or two pieces. While an action is
; shown, the figure that acts sends its own two pieces when its picture has changed. A countdown can ask for
; the first set once more.
; WAITS: no. It must run in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($CFE300, $CFE300)
BattleGfxBlankTransfers:
    tdc
    sta.l DMAP7
    lda.b #$04
    sta.l BBAD7
    lda.b #$00
    sta.l A1T7L
    lda.b #$07
    sta.l A1T7H
    lda.b #$00
    sta.l A1B7
    lda.b #$20
    sta.l DAS7L
    lda.b #$02
    sta.l DAS7H
    tdc
    sta.l OAMADDL
    lda.b #$80
    sta.l MDMAEN
    lda.b window_map_waits
    beq .L1
    lda.w map_transfer_kind
    sta.l DMAP7
    lda.w map_transfer_register
    sta.l BBAD7
    lda.w map_transfer_source_low
    sta.l A1T7L
    lda.w map_transfer_source_high
    sta.l A1T7H
    lda.w map_transfer_bank
    sta.l A1B7
    lda.w map_transfer_size_low
    sta.l DAS7L
    lda.w map_transfer_size_high
    sta.l DAS7H
    lda.w map_transfer_vram_low
    sta.l VMADDL
    lda.w map_transfer_vram_high
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    stz.b window_map_waits
.L1:
    lda.w panel_map_changed
    beq .L2
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$40
    sta.l A1T7L
    lda.b #$0B
    sta.l A1T7H
    lda.b #$00
    sta.l A1B7
    lda.b #$80
    sta.l DAS7L
    lda.b #$01
    sta.l DAS7H
    lda.b #$00
    sta.l VMADDL
    lda.b #$7A
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    stz.w panel_map_changed
.L2:
    lda.b #$00
    sta.l DMAP7
    lda.b #$22
    sta.l BBAD7
    lda.b #$00
    sta.l A1T7L
    lda.b #$22
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    lda.b #$00
    sta.l DAS7L
    lda.b #$02
    sta.l DAS7H
    tdc
    sta.l CGADD
    lda.b #$80
    sta.l MDMAEN
    lda.w action_playing
    bne .L3
    lda.b figure_tiles_allowed
    bne .L4
.L3:
    jmp.w .L7
.L4:
    lda.b figure_tile_turn
    asl a
    tax
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.l figure_set_first_source,x
    sta.l A1T7L
    lda.l figure_set_first_source+1,x
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    rep #$20
    lda.l figure_set_first_size,x
    sta.l DAS7L
    lda.l figure_set_first_vram,x
    sta.l VMADDL
    tdc
    sep #$20
    lda.b #$80
    sta.l MDMAEN
    lda.l figure_set_second_source,x
    sta.l A1T7L
    lda.l figure_set_second_source+1,x
    sta.l A1T7H
    rep #$20
    lda.l figure_set_second_size,x
    bne .L5
    tdc
    sep #$20
    bra .L6
.L5:
    sta.l DAS7L
    lda.l figure_set_second_vram,x
    sta.l VMADDL
    tdc
    sep #$20
    lda.b #$80
    sta.l MDMAEN
.L6:
    inc.b figure_tile_turn
    lda.b figure_tile_turn
    cmp.b #$04
    bne .L7
    stz.b figure_tile_turn
.L7:
    lda.w picture_send_state
    beq .L8
    cmp.b #$01
    beq .L9
.L8:
    jmp.w .L10
.L9:
    stz.w picture_send_state
    lda.w picture_fighter
    tax
    lda.w battler_sizes,x
    cmp.b #$03
    bcs .L10
    txa
    asl a
    tax
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.w picture_upper_buffers,x
    sta.l A1T7L
    lda.w picture_upper_buffers+1,x
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    lda.w picture_upper_sizes,x
    sta.l DAS7L
    lda.w picture_upper_sizes+1,x
    sta.l DAS7H
    lda.w picture_upper_vram,x
    sta.l VMADDL
    lda.w picture_upper_vram+1,x
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.w picture_lower_buffers,x
    sta.l A1T7L
    lda.w picture_lower_buffers+1,x
    sta.l A1T7H
    lda.w picture_lower_sizes,x
    sta.l DAS7L
    lda.w picture_lower_sizes+1,x
    sta.l DAS7H
    lda.w picture_lower_vram,x
    sta.l VMADDL
    lda.w picture_lower_vram+1,x
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
.L10:
    lda.w tiles_resend_countdown
    beq .L12
    dec.w tiles_resend_countdown
    bne .L12
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.l figure_set_first_source
    sta.l A1T7L
    lda.l figure_set_first_source+1
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    rep #$20
    lda.l figure_set_first_size
    sta.l DAS7L
    lda.l figure_set_first_vram
    sta.l VMADDL
    tdc
    sep #$20
    lda.b #$80
    sta.l MDMAEN
    lda.l figure_set_second_source
    sta.l A1T7L
    lda.l figure_set_second_source+1
    sta.l A1T7H
    rep #$20
    lda.l figure_set_second_size
    bne .L11
    tdc
    sep #$20
    bra .L12
.L11:
    sta.l DAS7L
    lda.l figure_set_second_vram
    sta.l VMADDL
    tdc
    sep #$20
    lda.b #$80
    sta.l MDMAEN
.L12:
    rtl

; @routine CF:FD02 BattleGfxAskPanelMap
; WHAT IT DOES: Has the lower window's own tile map, the one with the party's figures, sent in the next
; vertical blank.
; HOW: Fills in the first of the waiting transfers and marks it.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($CFFD02, $CFFD02)
BattleGfxAskPanelMap:
    tdc
    tax
    lda.b #$01
    sta.w map_transfer_kind,x
    lda.b #$18
    sta.w map_transfer_register,x
    lda.b #$C0
    sta.w map_transfer_source_low,x
    lda.b #$0C
    sta.w map_transfer_source_high,x
    lda.b #$00
    sta.w map_transfer_bank,x
    lda.b #$80
    sta.w map_transfer_size_low,x
    lda.b #$01
    sta.w map_transfer_size_high,x
    lda.b #$20
    sta.w map_transfer_vram_low,x
    lda.b #$78
    sta.w map_transfer_vram_high,x
    lda.b #$80
    sta.b window_map_waits
    rtl

; @routine CF:FD36 BattleGfxAskSpareMap
; WHAT IT DOES: Has the second tile map for the lower window sent in the next vertical blank.
; HOW: Fills in the first of the waiting transfers and marks it.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($CFFD36, $CFFD36)
BattleGfxAskSpareMap:
    tdc
    tax
    lda.b #$01
    sta.w map_transfer_kind,x
    lda.b #$18
    sta.w map_transfer_register,x
    lda.b #$E1
    sta.w map_transfer_source_low,x
    lda.b #$A6
    sta.w map_transfer_source_high,x
    lda.b #$7E
    sta.w map_transfer_bank,x
    lda.b #$80
    sta.w map_transfer_size_low,x
    lda.b #$01
    sta.w map_transfer_size_high,x
    lda.b #$20
    sta.w map_transfer_vram_low,x
    lda.b #$78
    sta.w map_transfer_vram_high,x
    lda.b #$80
    sta.b window_map_waits
    rtl

; @routine CF:FD6A BattleGfxAskCommandMap
; WHAT IT DOES: Has the third tile map for the lower window, the one the command menus draw in, sent in the
; next vertical blank.
; HOW: Fills in the first of the waiting transfers and marks it.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($CFFD6A, $CFFD6A)
BattleGfxAskCommandMap:
    tdc
    tax
    lda.b #$01
    sta.w map_transfer_kind,x
    lda.b #$18
    sta.w map_transfer_register,x
    lda.b #$80
    sta.w map_transfer_source_low,x
    lda.b #$0E
    sta.w map_transfer_source_high,x
    lda.b #$00
    sta.w map_transfer_bank,x
    lda.b #$80
    sta.w map_transfer_size_low,x
    lda.b #$01
    sta.w map_transfer_size_high,x
    lda.b #$20
    sta.w map_transfer_vram_low,x
    lda.b #$78
    sta.w map_transfer_vram_high,x
    lda.b #$80
    sta.b window_map_waits
    rtl
