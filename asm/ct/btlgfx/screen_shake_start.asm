; The short orders that shake the screen or let its colours flash, taken apart into the tables that the
; frame's work runs from.

; @routine D1:F67A BattleGfxScreenOrder
; WHAT IT DOES: Begins a flash of colours, begins a shake of the screen, or stops the shake.
; HOW: The order's first byte has the kind in its high four bits: 0 to 3 a flash, 4 a shake, 5 stop.
; WAITS: no.
; Entry: a, high byte used (0 in use); the order in scratch. Exit: a, high byte as the routine leaves it.
    %at($D1F67A, $D1F67A)
BattleGfxScreenOrder:
    lda.b shake_setting
    and.b #$F0
    lsr a
    lsr a
    lsr a
    tax
    jsr.w (BattleGfxScreenOrderKind,x)
    rtl

; @routine D1:F692 BattleGfxStopShake
; WHAT IT DOES: Stops the screen's shake.
; HOW: Turns both directions off, and the layers that take part.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1F692, $D1F692)
BattleGfxStopShake:
    stz.w shake_x_on
    stz.w shake_y_on
    stz.w shake_layers
    rts

; @routine D1:F6B4 BattleGfxStartShake
; WHAT IT DOES: Begins a shake of the screen, sideways and up and down, each with its own speed and strength.
; HOW: The order has two bytes for each direction. In the first, two bits say which layers take part and also
; turn the direction on, three bits are the number of frames between new ways and three the number between
; changes of the strength, all through small tables. The second holds the strength at the end and at the
; beginning.
; WAITS: no.
; Entry: a, high byte used (0 in use); the order in scratch. Exit: nothing.
    %at($D1F6B4, $D1F6B4)
BattleGfxStartShake:
    jsr.w BattleGfxStopShake
    lda.b shake_setting+1
    and.b #$1C
    lsr a
    lsr a
    tax
    lda.l shake_way_frames,x
    sta.w shake_x_period
    stz.w shake_x_count
    lda.b shake_setting+1
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.l shake_strength_frames,x
    sta.w shake_x_fade_period
    stz.w shake_x_fade_count
    lda.b screen_scratch_offset
    and.b #$0F
    sta.w shake_x_goal
    lda.b screen_scratch_offset
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w shake_x_strength
    lda.b screen_scratch_offset+1
    and.b #$1C
    lsr a
    lsr a
    tax
    lda.l shake_way_frames,x
    sta.w shake_y_period
    stz.w shake_y_count
    lda.b screen_scratch_offset+1
    and.b #$E0
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda.l shake_strength_frames,x
    sta.w shake_y_fade_period
    stz.w shake_y_fade_count
    lda.b tile_unpack_pointer
    and.b #$0F
    sta.w shake_y_goal
    lda.b tile_unpack_pointer
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w shake_y_strength
    lda.b shake_setting+1
    and.b #$03
    tax
    lda.l shake_layers_across,x
    sta.b tiles_built
    lda.b screen_scratch_offset+1
    and.b #$03
    tax
    lda.l shake_layers_down,x
    ora.b tiles_built
    sta.w shake_layers
    lda.b shake_setting+1
    and.b #$03
    sta.w shake_x_on
    lda.b screen_scratch_offset+1
    and.b #$03
    sta.w shake_y_on
    rts

; @routine D1:F74D BattleGfxStartFlash
; WHAT IT DOES: Begins a flash of the battle's colours: fills in two records for the palettes' animations.
; HOW: The first byte picks the last bytes of each record from a table. The second byte gives the rest: bit 6
; the direction, three bits the range of colours, three bits the pace. With bit 7 set the two levels of each
; record are made full, or full only where they were none; and with bit 6 set they change places. A count
; tells the frame's work that the records are ready.
; WAITS: no.
; Entry: a, high byte used (0 in use); the order in scratch. Exit: a, high byte 0.
    %at($D1F74D, $D1F74D)
BattleGfxStartFlash:
    lda.b shake_setting
    and.b #$F0
    tax
    tdc
    tay
.L1:
    lda.l flash_background,x
    sta.w ordered_colour_changes+1,y
    lda.l flash_sprites,x
    sta.w ordered_colour_changes+13,y
    inx
    iny
    cpy.w #$0008
    bne .L1
    lda.b shake_setting+1
    and.b #$40
    beq .L2
    lda.b #$10
.L2:
    ora.b #$40
    sta.w ordered_colour_changes
    sta.w ordered_colour_changes+12
    lda.b shake_setting+1
    and.b #$07
    sta.w ordered_colour_changes+6
    sta.w ordered_colour_changes+18
    lda.b shake_setting+1
    and.b #$38
    lsr a
    tax
    lda.l flash_colour_ranges,x
    sta.w ordered_colour_changes+4
    lda.l flash_colour_ranges+1,x
    sta.w ordered_colour_changes+5
    lda.l flash_colour_ranges+2,x
    sta.w ordered_colour_changes+16
    lda.l flash_colour_ranges+3,x
    sta.w ordered_colour_changes+17
    lda.b shake_setting+1
    and.b #$38
    lsr a
    lsr a
    tax
    lda.l flash_paces,x
    sta.w ordered_colour_changes+3
    lda.l flash_paces+1,x
    sta.w ordered_colour_changes+15
    lda.b shake_setting+1
    bpl .L12
    lda.b shake_setting+1
    and.b #$40
    bne .L7
    lda.w ordered_colour_changes+7
    beq .L3
    lda.b #$80
.L3:
    sta.w ordered_colour_changes+7
    lda.w ordered_colour_changes+8
    beq .L4
    lda.b #$80
.L4:
    sta.w ordered_colour_changes+8
    lda.w ordered_colour_changes+19
    beq .L5
    lda.b #$80
.L5:
    sta.w ordered_colour_changes+19
    lda.w ordered_colour_changes+20
    beq .L6
    lda.b #$80
.L6:
    sta.w ordered_colour_changes+20
    jmp.w .L13
.L7:
    lda.w ordered_colour_changes+7
    bne .L8
    ora.b #$80
.L8:
    sta.w ordered_colour_changes+7
    lda.w ordered_colour_changes+8
    bne .L9
    ora.b #$80
.L9:
    sta.w ordered_colour_changes+8
    lda.w ordered_colour_changes+19
    bne .L10
    ora.b #$80
.L10:
    sta.w ordered_colour_changes+19
    lda.w ordered_colour_changes+20
    bne .L11
    ora.b #$80
.L11:
    sta.w ordered_colour_changes+20
.L12:
    lda.b shake_setting+1
    and.b #$40
    beq .L13
    lda.w ordered_colour_changes+7
    pha
    lda.w ordered_colour_changes+8
    sta.w ordered_colour_changes+7
    pla
    sta.w ordered_colour_changes+8
    lda.w ordered_colour_changes+19
    pha
    lda.w ordered_colour_changes+20
    sta.w ordered_colour_changes+19
    pla
    sta.w ordered_colour_changes+20
.L13:
    inc.w colour_order
    rts

; The jump table of BattleGfxScreenOrder.
    %at($D1F686, $D1F686)
BattleGfxScreenOrderKind:
    dw lo16(BattleGfxStartFlash)
    dw lo16(BattleGfxStartFlash)
    dw lo16(BattleGfxStartFlash)
    dw lo16(BattleGfxStartFlash)
    dw lo16(BattleGfxStartShake)
    dw lo16(BattleGfxStopShake)
