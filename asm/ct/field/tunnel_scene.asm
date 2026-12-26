; A flight through a tunnel of light. Event scripts call it with the scene commands $80 to $83, in place of
; a scene of the packed program: three lengths, and one that flickers. A floor and a ceiling of coloured
; waves rush by in mode 7 and a star of rays stands in the middle. At the start a round hole opens on it;
; at the end a dark disc grows from the middle until nothing is left.

; @routine FD:DA00 FieldTunnelLong
; WHAT IT DOES: Shows the flight through the tunnel at its full length, 768 frames, and goes on with the
; field.
; HOW: The round hole opens in the first 32 frames; the dark disc grows from frame 672 to 704. Each frame
; the ground moves, the star's colours turn, the window's edges are worked out and the waves' tint changes.
; The list of sizes has 31 entries, so the last of 32 frames takes the byte behind it, which is 0. At the
; end the work RAM that was put aside comes back and the field's program starts over where it goes on after
; a scene.
; WAITS: for each frame.
; Entry: nothing. Exit: never returns.
    %at($FDDA00, $FDDA00)
FieldTunnelLong:
    jsr.w FieldTunnelStart
.L1:
    jsr.w FieldTunnelNextFrame
    jsr.w FieldTunnelMove
    ldy.b tunnel_frame
    cpy.w #$0020
    bcs .L2
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$03
    bra .L5
.L2:
    cpy.w #$02A0
    bcs .L3
    stz.b palette_slot_step
    lda.b #$00
    bra .L5
.L3:
    cpy.w #$02C0
    bcs .L4
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$02
    bra .L5
.L4:
    stz.b palette_slot_step
    lda.b #$08
.L5:
    sta.w W12SEL
    jsr.w FieldTunnelRoundWindow
    jsr.w FieldTunnelTintGround
    ldy.b tunnel_frame
    cpy.w #$02FF
    beq .L6
    jmp.w .L1
.L6:
    jsr.w FieldTunnelScreenOff
    jsr.w FieldTunnelGiveBackRam
    jml FieldEnter

; @routine FD:DA5F FieldTunnelMiddle
; WHAT IT DOES: Shows a flight through the tunnel of 256 frames and goes on with the field.
; HOW: As the long one; the dark disc grows from frame 160 to 192.
; WAITS: for each frame.
; Entry: nothing. Exit: never returns.
    %at($FDDA5F, $FDDA5F)
FieldTunnelMiddle:
    jsr.w FieldTunnelStart
.L1:
    jsr.w FieldTunnelNextFrame
    jsr.w FieldTunnelMove
    ldy.b tunnel_frame
    cpy.w #$0020
    bcs .L2
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$03
    bra .L5
.L2:
    cpy.w #$00A0
    bcs .L3
    stz.b palette_slot_step
    lda.b #$00
    bra .L5
.L3:
    cpy.w #$00C0
    bcs .L4
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$02
    bra .L5
.L4:
    stz.b palette_slot_step
    lda.b #$08
.L5:
    sta.w W12SEL
    jsr.w FieldTunnelRoundWindow
    jsr.w FieldTunnelTintGround
    ldy.b tunnel_frame
    cpy.w #$00FF
    beq .L6
    jmp.w .L1
.L6:
    jsr.w FieldTunnelScreenOff
    jsr.w FieldTunnelGiveBackRam
    jml FieldEnter

; @routine FD:DABE FieldTunnelShort
; WHAT IT DOES: Shows a flight through the tunnel of 160 frames and goes on with the field.
; HOW: As the long one; the dark disc grows from frame 64 to 96.
; WAITS: for each frame.
; Entry: nothing. Exit: never returns.
    %at($FDDABE, $FDDABE)
FieldTunnelShort:
    jsr.w FieldTunnelStart
.L1:
    jsr.w FieldTunnelNextFrame
    jsr.w FieldTunnelMove
    ldy.b tunnel_frame
    cpy.w #$0020
    bcs .L2
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$03
    bra .L5
.L2:
    cpy.w #$0040
    bcs .L3
    stz.b palette_slot_step
    lda.b #$00
    bra .L5
.L3:
    cpy.w #$0060
    bcs .L4
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$02
    bra .L5
.L4:
    stz.b palette_slot_step
    lda.b #$08
.L5:
    sta.w W12SEL
    jsr.w FieldTunnelRoundWindow
    jsr.w FieldTunnelTintGround
    ldy.b tunnel_frame
    cpy.w #$009F
    beq .L6
    jmp.w .L1
.L6:
    jsr.w FieldTunnelScreenOff
    jsr.w FieldTunnelGiveBackRam
    jml FieldEnter

; @routine FD:DB1D FieldTunnelFlickering
; WHAT IT DOES: Shows the flight through the tunnel at its full length with a flickering picture, and goes
; on with the field.
; HOW: As the long one. The brightness goes round a list of 32, by a little more than half an entry a
; frame.
; WAITS: for each frame.
; Entry: nothing. Exit: never returns.
    %at($FDDB1D, $FDDB1D)
FieldTunnelFlickering:
    jsr.w FieldTunnelStart
    stz.b palette_slots_rest+9
    stz.b palette_slots_rest+10
.L1:
    jsr.w FieldTunnelNextFrame
    lda.b palette_slots_rest+9
    clc
    adc.b #$98
    sta.b palette_slots_rest+9
    lda.b palette_slots_rest+10
    adc.b #$00
    and.b #$1F
    sta.b palette_slots_rest+10
    tax
    lda.l tunnel_flicker_levels,x
    sta.w INIDISP
    jsr.w FieldTunnelMove
    ldy.b tunnel_frame
    cpy.w #$0020
    bcs .L2
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$03
    bra .L5
.L2:
    cpy.w #$02A0
    bcs .L3
    stz.b palette_slot_step
    lda.b #$00
    bra .L5
.L3:
    cpy.w #$02C0
    bcs .L4
    lda.b tunnel_frame
    and.b #$1F
    tax
    lda.l tunnel_window_sizes,x
    sta.b palette_slot_step
    lda.b #$02
    bra .L5
.L4:
    stz.b palette_slot_step
    lda.b #$08
.L5:
    sta.w W12SEL
    jsr.w FieldTunnelRoundWindow
    jsr.w FieldTunnelTintGround
    ldy.b tunnel_frame
    cpy.w #$02FF
    beq .L6
    jmp.w .L1
.L6:
    jsr.w FieldTunnelScreenOff
    jsr.w FieldTunnelGiveBackRam
    jml FieldEnter

; @routine FD:DB97 FieldTunnelStart
; WHAT IT DOES: Makes everything ready for the flight through the tunnel and switches the picture on.
; HOW: Dark picture, interrupts of its own, registers, then the first 512 bytes of the field's work RAM are
; put aside. Each of the 256 tiles is filled with one colour, so that the map of the ground is a picture of
; colour numbers. The star is drawn once, a quarter of it, as 65 rays in work RAM, and shown by sixteen
; sprites turned four ways. Last come the window's edges for both frames and the line tables.
; WAITS: for the vertical blank before the picture comes on.
; Entry: nothing. Exit: the accumulator, of which only the high byte means anything.
    %at($FDDB97, $FDDB97)
FieldTunnelStart:
    sei
    sep #$20
    rep #$10
    ldx.w #$0500
    phx
    pld
    lda.b #$00
    pha
    plb
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$8F
    sta.w INIDISP
    stz.w NMITIMEN
    ldx.w #$0000
    stx.b effect_zero
    jsr.w FieldTunnelSetInterrupts
    jsr.w FieldTunnelSetRegisters
    jsr.w FieldTunnelKeepRam
    ldx.b effect_zero
.L1:
    lda.l tunnel_dot_bits,x
    sta.w palette_slot_frames,x
    lda.l tunnel_dot_masks,x
    sta.w palette_slots_rest+1,x
    inx
    cpx.w #$0008
    bne .L1
    lda.b #$80
    sta.w VMAIN
    ldy.w #$0000
    sty.w VMADDL
.L2:
    ldx.w #$0040
.L3:
    tya
    sta.w VMDATAH
    dex
    bne .L3
    iny
    cpy.w #$0100
    bne .L2
    jsr.w FieldTunnelMakeGround
    jsr.w FieldTunnelMakeColours
    jsr.w FieldTunnelHideSprites
    ldx.b effect_zero
.L4:
    lda.l tunnel_star_sprites,x
    sta.w sprite_table,x
    inx
    cpx.w #$0040
    bne .L4
    lda.b #$AA
    sta.w sprite_high_table
    sta.w sprite_high_table+1
    sta.w sprite_high_table+2
    sta.w sprite_high_table+3
    jsr.w FieldTunnelSendGround
    jsr.w FieldTunnelClearStar
    ldx.w #$0000
.L5:
    phx
    lda.w sine_table,x
    sta.b effect_scratch_end
    stz.b effect_scratch_end+1
    txa
    clc
    adc.b #$40
    tax
    lda.w sine_table,x
    sta.b effect_scratch_size
    stz.b effect_scratch_size+1
    txa
    asl a
    asl a
    asl a
    asl a
    tax
    lda.w sine_table,x
    clc
    adc.b #$80
    lsr a
    lsr a
    lsr a
    sta.b effect_scratch_word
    lda.b #$01
    sta.b effect_scratch_word+1
    ldx.w #$0000
    stx.b tunnel_dot_across
    stx.b tunnel_dot_down
    ldx.w #$0100
    stx.b effect_scratch_colour
.L6:
    lda.b effect_scratch_colour+1
    and.b #$0F
    eor.b #$FF
    inc a
    jsr.w FieldTunnelStarDot
    rep #$21
    lda.b effect_scratch_colour
    adc.b effect_scratch_word
    sta.b effect_scratch_colour
    dec.b effect_scratch_word
    lda.w #$0000
    sep #$20
    lda.b effect_scratch_colour+1
    and.b #$0F
    bne .L7
    inc.b effect_scratch_colour+1
.L7:
    rep #$21
    lda.b tunnel_dot_across
    adc.b effect_scratch_end
    sta.b tunnel_dot_across
    lda.w #$0000
    sep #$20
    lda.b tunnel_dot_across+1
    bmi .L8
    rep #$21
    lda.b tunnel_dot_down
    adc.b effect_scratch_size
    sta.b tunnel_dot_down
    lda.w #$0000
    sep #$20
    lda.b tunnel_dot_down+1
    bpl .L6
.L8:
    plx
    inx
    cpx.w #$0041
    beq .L9
    jmp.w .L5
.L9:
    jsr.w FieldTunnelSendStar
    stz.b palette_slot_clock
    stz.b palette_slot_step
    jsr.w FieldTunnelRoundWindow
    inc.b palette_slot_clock
    jsr.w FieldTunnelRoundWindow
    jsr.w FieldTunnelMakeLines
    jsr.w FieldTunnelScreenOn
    stz.b tunnel_frame
    stz.b tunnel_frame+1
    rts

; @routine FD:DCBD FieldTunnelMove
; WHAT IT DOES: Moves the ground of the tunnel for the present frame, and turns the star's colours.
; HOW: The number of the frame, times four, is how far the ceiling has come; the floor gets the same turned
; round. Each half has a centre in the middle of the picture and a scroll position, which the line tables
; hand to the registers.
; WAITS: no.
; Entry: the accumulator, not used. Exit: 0.
    %at($FDDCBD, $FDDCBD)
FieldTunnelMove:
    lda.b #$80
    sta.l tunnel_centre_upper
    sta.l tunnel_centre_lower
    lda.b #$00
    sta.l tunnel_centre_upper+1
    sta.l tunnel_centre_lower+1
    sta.l tunnel_scroll_upper
    sta.l tunnel_scroll_upper+1
    sta.l tunnel_scroll_lower
    sta.l tunnel_scroll_lower+1
    lda.b tunnel_frame
    rep #$20
    asl a
    asl a
    and.w #$01FF
    sta.l tunnel_scroll_upper+2
    clc
    adc.w #$0070
    sta.l tunnel_centre_upper+2
    lda.w #$0000
    sep #$20
    lda.b tunnel_frame
    eor.b #$FF
    rep #$20
    asl a
    asl a
    sec
    sbc.w #$0070
    and.w #$01FF
    sta.l tunnel_scroll_lower+2
    clc
    adc.w #$0070
    sta.l tunnel_centre_lower+2
    lda.w #$0000
    sep #$20
    bra FieldTunnelTurnStar

; @routine FD:DD1D FieldTunnelTurnGround
; WHAT IT DOES: Turns the 64 colours of the tunnel's ground on by four, and then the star's. Nothing is
; known to call it: the ground moves by its scroll position instead.
; HOW: The first four colours after colour 0 are kept, the others move down, and the four go to the end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDDD1D, $FDDD1D)
FieldTunnelTurnGround:
    ldx.b effect_zero
    rep #$20
    lda.l window_colours
    sta.b effect_scratch_colour
    lda.l window_colours+2
    sta.b effect_scratch_word
    lda.l window_colours+4
    sta.b effect_scratch_end
    lda.l window_colours+6
    sta.b effect_scratch_size
.L1:
    lda.l window_colours+8,x
    sta.l window_colours,x
    inx
    inx
    cpx.w #$007A
    bne .L1
    lda.b effect_scratch_colour
    sta.l place_colours+88
    lda.b effect_scratch_word
    sta.l place_colours+90
    lda.b effect_scratch_end
    sta.l place_colours+92
    lda.b effect_scratch_size
    sta.l place_colours+94
    lda.w #$0000
    sep #$20

; @routine FD:DD65 FieldTunnelTurnStar
; WHAT IT DOES: Turns the star's 15 colours on by two, so that light runs along its rays.
; HOW: The first two are kept, the others move down, and the two go to the end.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($FDDD65, $FDDD65)
FieldTunnelTurnStar:
    ldx.b effect_zero
    rep #$20
    lda.l object_colours
    sta.b effect_scratch_colour
    lda.l object_colours+2
    sta.b effect_scratch_word
.L1:
    lda.l object_colours+4,x
    sta.l object_colours,x
    inx
    inx
    cpx.w #$001A
    bne .L1
    lda.b effect_scratch_colour
    sta.l object_colours+26
    lda.b effect_scratch_word
    sta.l object_colours+28
    lda.w #$0000
    sep #$20
    rts

; @routine FD:DE15 FieldTunnelVblank
; WHAT IT DOES: The tunnel's work in the vertical blank: colours and sprites go to the picture, and the
; frame counts.
; HOW: The jump that every vertical blank takes through work RAM leads here during the flight. There are
; two lists of the round window's edges; while one is worked out the line table points at the other.
; Channels 1 to 5 then write the matrix, its centre, the scroll position and the window line by line.
; WAITS: no.
; Entry: from the interrupt; the original keeps all registers. Exit: nothing.
    %at($FDDE15, $FDDE15)
FieldTunnelVblank:
    rep #$30
    pha
    phx
    phy
    phb
    phd
    rep #$10
    sep #$20
    ldx.w #$0500
    phx
    pld
    tdc
    pha
    plb
    lda.w RDNMI
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$80
    sta.w INIDISP
    jsr.w FieldTunnelSendColours
    jsr.w FieldTunnelSendSprites
    lda.w palette_slot_clock
    lsr a
    bcs .L1
    rep #$20
    lda.w #$70CC
    sta.l tunnel_window_upper
    lda.w #$71AC
    sta.l tunnel_window_lower
    lda.w #$0000
    sep #$20
    bra .L2
.L1:
    rep #$20
    lda.w #$72CC
    sta.l tunnel_window_upper
    lda.w #$73AC
    sta.l tunnel_window_lower
    lda.w #$0000
    sep #$20
.L2:
    ldx.b tunnel_frame
    inx
    stx.b tunnel_frame
    inc.b tunnel_frame_passed
    lda.b #$3E
    sta.w HDMAEN
    lda.b #$0F
    sta.w INIDISP
    rep #$30
    pld
    plb
    ply
    plx
    pla
    rti

; @routine FD:DE87 FieldTunnelIrq
; WHAT IT DOES: The tunnel's timer interrupt: nothing. The tunnel does not switch the timer on.
; HOW: The original keeps all registers and takes them back.
; WAITS: no.
; Entry: from the interrupt. Exit: nothing.
    %at($FDDE87, $FDDE87)
FieldTunnelIrq:
    rep #$30
    pha
    phx
    phy
    phb
    phd
    sep #$20
    rep #$30
    pld
    plb
    ply
    plx
    pla
    rti

; @routine FD:FFE5 FieldTunnelFlickeringEntry
; WHAT IT DOES: The bank's entry for the event scripts to the long flight with a flickering picture.
; HOW: Goes straight on to it.
; WAITS: as the flight does.
; Entry: nothing. Exit: never returns.
    %at($FDFFE5, $FDFFE5)
FieldTunnelFlickeringEntry:
    jmp.w FieldTunnelFlickering

; @routine FD:FFE8 FieldTunnelShortEntry
; WHAT IT DOES: The bank's entry for the event scripts to the short flight.
; HOW: Goes straight on to it.
; WAITS: as the flight does.
; Entry: nothing. Exit: never returns.
    %at($FDFFE8, $FDFFE8)
FieldTunnelShortEntry:
    jmp.w FieldTunnelShort

; @routine FD:FFEB FieldTunnelMiddleEntry
; WHAT IT DOES: The bank's entry for the event scripts to the flight of middle length.
; HOW: Goes straight on to it.
; WAITS: as the flight does.
; Entry: nothing. Exit: never returns.
    %at($FDFFEB, $FDFFEB)
FieldTunnelMiddleEntry:
    jmp.w FieldTunnelMiddle

; @routine FD:FFF1 FieldTunnelLongEntry
; WHAT IT DOES: The bank's entry for the event scripts to the long flight.
; HOW: Goes straight on to it.
; WAITS: as the flight does.
; Entry: nothing. Exit: never returns.
    %at($FDFFF1, $FDFFF1)
FieldTunnelLongEntry:
    jmp.w FieldTunnelLong
