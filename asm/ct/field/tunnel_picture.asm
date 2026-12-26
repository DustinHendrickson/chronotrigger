; What the flight through the tunnel of light is made of: its registers and interrupts, the ground, the
; star, the colours, the round window's edges and the lists that the line tables read.

; @routine FD:EAA6 FieldTunnelKeepRam
; WHAT IT DOES: Puts aside the first 512 bytes of the second bank of work RAM, where the events keep their
; memory, before the tunnel's ground is built there.
; HOW: A byte at a time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEAA6, $FDEAA6)
FieldTunnelKeepRam:
    ldx.b effect_zero
.L1:
    lda.l story_progress,x
    sta.l event_memory_kept,x
    inx
    cpx.w #$0200
    bne .L1
    rts

; @routine FD:EAB7 FieldTunnelGiveBackRam
; WHAT IT DOES: Puts the events' memory back after the flight.
; HOW: A byte at a time.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEAB7, $FDEAB7)
FieldTunnelGiveBackRam:
    ldx.b effect_zero
.L1:
    lda.l event_memory_kept,x
    sta.l story_progress,x
    inx
    cpx.w #$0200
    bne .L1
    rts

; @routine FD:EAC8 FieldTunnelScreenOff
; WHAT IT DOES: Ends the flight's picture: no copies, a dark picture, no interrupts.
; HOW: The registers one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEAC8, $FDEAC8)
FieldTunnelScreenOff:
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sei
    rts

; @routine FD:EADA FieldTunnelScreenOn
; WHAT IT DOES: Switches the vertical blank's interrupt and the reading of the pads on.
; HOW: Waits for a blank first. The picture stays black until the interrupt sets the brightness.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($FDEADA, $FDEADA)
FieldTunnelScreenOn:
    lda.w RDNMI
    bpl FieldTunnelScreenOn
    lda.b #$81
    sta.w NMITIMEN
    lda.b #$00
    sta.w INIDISP
    cli
    rts

; @routine FD:EAEB FieldTunnelNextFrame
; WHAT IT DOES: Waits for the next frame of the flight.
; HOW: Clears a mark that the interrupt of the vertical blank sets.
; WAITS: for the interrupt of the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($FDEAEB, $FDEAEB)
FieldTunnelNextFrame:
    stz.b tunnel_frame_passed
.L1:
    lda.b tunnel_frame_passed
    beq .L1
    stz.b tunnel_frame_passed
    rts

; @routine FD:EAF4 FieldTunnelSetInterrupts
; WHAT IT DOES: Leads both interrupts to the tunnel's own routines.
; HOW: Writes two long jumps into the places in work RAM that every interrupt passes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEAF4, $FDEAF4)
FieldTunnelSetInterrupts:
    lda.b #$5C
    sta.w blank_interrupt_jump
    sta.w line_interrupt_jump
    ldx.w #$DE15
    stx.w blank_interrupt_jump+1
    lda.b #$FD
    sta.w blank_interrupt_jump+3
    ldx.w #$DE87
    stx.w line_interrupt_jump+1
    lda.b #$FD
    sta.w line_interrupt_jump+3
    rts

; @routine FD:EB13 FieldTunnelSetRegisters
; WHAT IT DOES: Sets up the picture for the tunnel: mode 7 with sprites mixed in.
; HOW: The ground is on the main screen and the sprites with the star on the sub screen, which is added at
; half strength where both are. The second window is as wide as the line.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEB13, $FDEB13)
FieldTunnelSetRegisters:
    stz.w MDMAEN
    stz.w HDMAEN
    lda.b #$82
    sta.w OBSEL
    stz.w OAMADDL
    stz.w OAMADDH
    lda.b #$07
    sta.w BGMODE
    stz.w MOSAIC
    lda.b #$48
    sta.w BG1SC
    stz.w BG12NBA
    stz.w BG34NBA
    lda.b #$03
    sta.w W12SEL
    stz.w W34SEL
    stz.w WOBJSEL
    stz.w WH0
    lda.b #$FF
    sta.w WH1
    stz.w WH2
    sta.w WH3
    stz.w WBGLOG
    stz.w WOBJLOG
    lda.b #$01
    sta.w TM
    lda.b #$10
    sta.w TS
    lda.b #$01
    sta.w TMW
    lda.b #$10
    sta.w TSW
    lda.b #$22
    sta.w CGWSEL
    lda.b #$41
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    stz.w SETINI
    lda.b #$FF
    sta.w WRIO
    stz.w HTIMEL
    stz.w HTIMEH
    stz.w VTIMEL
    rts

; @routine FD:EB8B FieldTunnelRoundWindow
; WHAT IT DOES: Works out the round window's left and right edge for every line of the next frame.
; HOW: Goes to the list that is not shown. A radius of 0 gives lines without a window all the way down.
; Else the widths of a quarter of a circle are made with the divider and the multiplier; the lines above
; the circle get no window, then the widths are taken from the top to the middle and back down, and the
; rest gets none again.
; WAITS: no.
; Entry: the accumulator, whose high byte only matters for a radius of 0 (it is 0). Exit: the accumulator,
; of which only the high byte means anything: 5 when a left edge had to stop at the border in the upper
; half, else 0.
    %at($FDEB8B, $FDEB8B)
FieldTunnelRoundWindow:
    lda.b #$80
    sta.b round_window_middle_across
    sta.b palette_slot_first
    inc.b palette_slot_clock
    lda.b palette_slot_clock
    lsr a
    bcs .L1
    ldx.w #$70AC
    stx.w WMADDL
    bra .L2
.L1:
    ldx.w #$72AC
    stx.w WMADDL
.L2:
    lda.b #$7F
    sta.w WMADDH
    lda.b palette_slot_step
    sta.b effect_scratch_byte
    bne .L3
    lda.b #$FF
    jsr.w FieldTunnelEmptyLines
    rts
.L3:
    ldx.w #$0100
    stx.w WRDIVL
    lda.b effect_scratch_byte
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w WRMPYA
    lda.b effect_scratch_byte
    sta.b tunnel_dot_across+1
    lda.b #$80
    sta.b tunnel_dot_across
    stz.b tunnel_dot_down
    stz.b tunnel_dot_down+1
    sep #$10
    rep #$20
.L4:
    ldx.b tunnel_dot_down+1
    stx.w WRMPYB
    lda.b tunnel_dot_across
    sec
    sbc.w RDMPYL
    sta.b tunnel_dot_across
    bmi .L5
    xba
    sta.l round_window_widths,x
    ldy.b tunnel_dot_across+1
    sty.w WRMPYB
    lda.b tunnel_dot_down
    clc
    adc.w RDMPYL
    sta.b tunnel_dot_down
    bra .L4
.L5:
    lda.w #$0000
    sep #$20
    lda.b palette_slot_first
    sec
    sbc.b effect_scratch_byte
    bcc .L6
    jsr.w FieldTunnelEmptyLines
.L6:
    ldy.b round_window_middle_across
    ldx.b effect_scratch_byte
    cpx.b palette_slot_first
    bcc .L7
    ldx.b palette_slot_first
.L7:
    dex
.L8:
    tya
    sec
    sbc.l round_window_widths,x
    bcs .L9
    tdc
.L9:
    sta.w WMDATA
    tya
    clc
    adc.l round_window_widths,x
    bcc .L10
    lda.b #$FF
.L10:
    sta.w WMDATA
    dex
    bne .L8
    ldy.b round_window_middle_across
    ldx.b effect_scratch_byte
    lda.b palette_slot_first
    cmp.b #$FF
    bcs .L15
    clc
    adc.b effect_scratch_byte
    cmp.b #$FF
    bcc .L11
    lda.b #$FF
    sec
    sbc.b palette_slot_first
    tax
.L11:
    stx.b effect_pointer
    ldx.b effect_zero
.L12:
    tya
    sec
    sbc.l round_window_widths,x
    bcs .L13
    lda.b #$00
.L13:
    sta.w WMDATA
    tya
    clc
    adc.l round_window_widths,x
    bcc .L14
    lda.b #$FF
.L14:
    sta.w WMDATA
    inx
    cpx.b effect_pointer
    bne .L12
    lda.b #$00
    sec
    sbc.b effect_scratch_byte
    sec
    sbc.b palette_slot_first
    jsr.w FieldTunnelEmptyLines
.L15:
    rep #$10
    rts

; @routine FD:EC80 FieldTunnelEmptyLines
; WHAT IT DOES: Writes so many lines without a window to the list of edges.
; HOW: The left edge is 255 and the right one 0. Entered with a 16-bit index register it counts
; with the whole accumulator.
; WAITS: no.
; Entry: the number of lines; the other form takes 16 bits of it. Exit: nothing.
    %at($FDEC80, $FDEC80)
FieldTunnelEmptyLines:
    phx
    tax
    beq .L2
    lda.b #$FF
.L1:
    sta.w WMDATA
    stz.w WMDATA
    dex
    bne .L1
.L2:
    plx
    rts

; @routine FD:EC91 FieldTunnelSendStar
; WHAT IT DOES: Copies the star's tiles from work RAM into video memory.
; HOW: 8 KB through channel 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDEC91, $FDEC91)
FieldTunnelSendStar:
    lda.b #$80
    sta.w VMAIN
    stz.w MDMAEN
    lda.b #$41
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    lda.b #$7F
    sta.w A1B0
    ldx.w #$4000
    stx.w A1T0L
    ldx.w #$2000
    stx.w DAS0L
    ldx.w #$4000
    stx.w VMADDL
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine FD:ECC0 FieldTunnelClearStar
; WHAT IT DOES: Clears the 8 KB of work RAM that the star is drawn in.
; HOW: Through the port of work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDECC0, $FDECC0)
FieldTunnelClearStar:
    ldx.w #$4000
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$2000
.L1:
    stz.w WMDATA
    dex
    bne .L1
    rts

; @routine FD:ECD5 FieldTunnelStarDot
; WHAT IT DOES: Draws one dot of the star.
; HOW: From the dot's place across and down comes the tile, 16 tiles a row, and the line in it; the four
; bits of the colour go into the tile's four bit planes.
; WAITS: no.
; Entry: the colour in the accumulator's low byte; its high byte is added to the place (it is 0). Exit:
; nothing.
    %at($FDECD5, $FDECD5)
FieldTunnelStarDot:
    sta.b effect_scratch_byte
    lda.b tunnel_dot_down+1
    and.b #$07
    asl a
    sta.b effect_pointer
    stz.b effect_pointer+1
    lda.b tunnel_dot_down+1
    and.b #$F8
    lsr a
    lsr a
    xba
    rep #$21
    adc.b effect_pointer
    sta.b effect_pointer
    lda.w #$0000
    sep #$20
    lda.b tunnel_dot_across+1
    and.b #$F8
    rep #$20
    asl a
    asl a
    clc
    adc.b effect_pointer
    tax
    lda.w #$0000
    sep #$20
    lda.b tunnel_dot_across+1
    and.b #$07
    tay
    lsr.b effect_scratch_byte
    bcc .L1
    lda.l tunnel_star_tiles,x
    ora.w palette_slot_frames,y
    sta.l tunnel_star_tiles,x
    bra .L2
.L1:
    lda.l tunnel_star_tiles,x
    and.w palette_slots_rest+1,y
    sta.l tunnel_star_tiles,x
.L2:
    lsr.b effect_scratch_byte
    bcc .L3
    lda.l tunnel_star_tiles+1,x
    ora.w palette_slot_frames,y
    sta.l tunnel_star_tiles+1,x
    bra .L4
.L3:
    lda.l tunnel_star_tiles+1,x
    and.w palette_slots_rest+1,y
    sta.l tunnel_star_tiles+1,x
.L4:
    lsr.b effect_scratch_byte
    bcc .L5
    lda.l tunnel_star_tiles+16,x
    ora.w palette_slot_frames,y
    sta.l tunnel_star_tiles+16,x
    bra .L6
.L5:
    lda.l tunnel_star_tiles+16,x
    and.w palette_slots_rest+1,y
    sta.l tunnel_star_tiles+16,x
.L6:
    lsr.b effect_scratch_byte
    bcc .L7
    lda.l tunnel_star_tiles+17,x
    ora.w palette_slot_frames,y
    sta.l tunnel_star_tiles+17,x
    bra .L8
.L7:
    lda.l tunnel_star_tiles+17,x
    and.w palette_slots_rest+1,y
    sta.l tunnel_star_tiles+17,x
.L8:
    rts

; @routine FD:ED89 FieldTunnelMakeLines
; WHAT IT DOES: Sets up the five channels that change registers line by line during the flight, and works
; out how big the ground is on each line, so that it runs away toward the middle.
; HOW: Tables for the matrix's first row, its second row, its centre, the scroll position and the window.
; The matrix values are 256 lines of two words each. The size is 65535 divided by a number that shrinks
; from the top and bottom toward the middle line. The lists are read from their 17th line on. The original
; loads a factor of the multiplier that the routine it then calls writes over.
; WAITS: no.
; Entry: nothing. Exit: the accumulator as the last sum left it: only the high byte means anything.
    %at($FDED89, $FDED89)
FieldTunnelMakeLines:
    lda.b #$43
    sta.w DMAP1
    lda.b #$1B
    sta.w BBAD1
    ldx.w #$6000
    stx.w A1T1L
    lda.b #$7F
    sta.w A1B1
    sta.w DASB1
    lda.b #$43
    sta.w DMAP2
    lda.b #$1D
    sta.w BBAD2
    ldx.w #$6007
    stx.w A1T2L
    lda.b #$7F
    sta.w A1B2
    sta.w DASB2
    lda.b #$43
    sta.w DMAP3
    lda.b #$1F
    sta.w BBAD3
    ldx.w #$600E
    stx.w A1T3L
    lda.b #$7F
    sta.w A1B3
    sta.w DASB3
    lda.b #$43
    sta.w DMAP4
    lda.b #$0D
    sta.w BBAD4
    ldx.w #$6015
    stx.w A1T4L
    lda.b #$7F
    sta.w A1B4
    sta.w DASB4
    lda.b #$41
    sta.w DMAP5
    lda.b #$26
    sta.w BBAD5
    ldx.w #$74AC
    stx.w A1T5L
    lda.b #$7F
    sta.w A1B5
    sta.w DASB5
    lda.b #$F0
    sta.l tunnel_row_1_lines
    sta.l tunnel_row_1_lines_lower
    sta.l tunnel_row_2_lines
    sta.l tunnel_row_2_lines_lower
    sta.l tunnel_window_lines
    sta.l tunnel_window_lines_lower
    lda.b #$70
    sta.l tunnel_centre_lines
    sta.l tunnel_centre_lines_lower
    sta.l tunnel_scroll_lines
    sta.l tunnel_scroll_lines_lower
    lda.b #$00
    sta.l tunnel_row_1_end
    sta.l tunnel_row_2_end
    sta.l tunnel_centre_end
    sta.l tunnel_scroll_end
    sta.l tunnel_window_lines_end
    rep #$20
    lda.w #$605C
    sta.l tunnel_row_1_upper
    lda.w #$621C
    sta.l tunnel_row_1_lower
    lda.w #$685C
    sta.l tunnel_row_2_upper
    lda.w #$6A1C
    sta.l tunnel_row_2_lower
    lda.w #$701C
    sta.l tunnel_centre_upper_at
    lda.w #$7020
    sta.l tunnel_centre_lower_at
    lda.w #$7024
    sta.l tunnel_scroll_upper_at
    lda.w #$7028
    sta.l tunnel_scroll_lower_at
    lda.w #$70CC
    sta.l tunnel_window_upper
    lda.w #$71AC
    sta.l tunnel_window_lower
    lda.w #$0000
    sep #$20
    ldx.w #$601C
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.w #$FFFF
    stx.w WRDIVL
    ldx.b effect_zero
.L1:
    txa
    bpl .L2
    eor.b #$FF
.L2:
    asl a
    sta.w WRMPYA
    lda.b #$E0
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b effect_scratch_byte
    lda.b #$F0
    sec
    sbc.b effect_scratch_byte
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    sta.w WRMPYA
    lda.b #$FF
    jsr.w FieldTunnelLineSize
    stz.w WMDATA
    stz.w WMDATA
    inx
    cpx.w #$0100
    bne .L1
    ldx.w #$681C
    stx.w WMADDL
    lda.b #$7F
    sta.w WMADDH
    ldx.b effect_zero
.L3:
    txa
    bpl .L4
    eor.b #$FF
.L4:
    asl a
    sta.w WRMPYA
    lda.b #$E0
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b effect_scratch_byte
    lda.b #$F0
    sec
    sbc.b effect_scratch_byte
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    stz.w WMDATA
    stz.w WMDATA
    lda.b #$FF
    jsr.w FieldTunnelLineSize
    inx
    cpx.w #$0100
    bne .L3
    rts

; @routine FD:EF23 FieldTunnelLineSize
; WHAT IT DOES: Writes one matrix value of the tunnel's ground: the divider's outcome times a factor, by
; 64.
; HOW: Multiplies the two bytes of the quotient one after the other into 24 bits, shifts them down by six
; and sends the low 16 bits through the port of work RAM.
; WAITS: no.
; Entry: the factor; the divider holds the quotient. Exit: in the accumulator's high byte the value's low
; byte.
    %at($FDEF23, $FDEF23)
FieldTunnelLineSize:
    sta.w WRMPYA
    ldy.w RDDIVL
    sty.b effect_scratch_end
    lda.b effect_scratch_end
    sta.w WRMPYB
    stz.b effect_scratch_word
    stz.b effect_scratch_word+1
    nop
    ldy.w RDMPYL
    sty.b effect_scratch_colour
    lda.b effect_scratch_end+1
    sta.w WRMPYB
    nop
    rep #$21
    lda.b effect_scratch_colour+1
    adc.w RDMPYL
    sta.b effect_scratch_colour+1
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lsr.b effect_scratch_word
    ror.b effect_scratch_colour
    lda.b effect_scratch_colour
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    lda.b #$00
    rts

; @routine FD:EF6F FieldTunnelMakeColours
; WHAT IT DOES: Makes the tunnel's palette: 64 colours for the waves of the ground and 128 for the star.
; HOW: The first 256 colours are cleared. The ground's are blue that swells and fades, with a list of red
; added. The star's are 16 steps of blue that swell and fade, eight times over.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($FDEF6F, $FDEF6F)
FieldTunnelMakeColours:
    ldx.w #$2000
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0200
.L1:
    stz.w WMDATA
    dey
    bne .L1
    ldx.w #$2000
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0040
    rep #$20
    lda.b effect_zero
    sta.b effect_scratch_colour
.L2:
    lda.b effect_scratch_colour
    and.w #$003F
    asl a
    tax
    lda.l tunnel_ground_reds,x
    sta.b effect_scratch_word
    lda.b effect_scratch_colour
    and.w #$003F
    asl a
    tax
    lda.l tunnel_ground_blues,x
    xba
    asl a
    asl a
    ora.b effect_scratch_word
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rep #$20
    inc.b effect_scratch_colour
    dey
    bne .L2
    lda.w #$0000
    sep #$20
    ldx.w #$2100
    stx.w WMADDL
    lda.b #$7E
    sta.w WMADDH
    ldy.w #$0080
    rep #$20
    lda.b effect_zero
    sta.b effect_scratch_colour
.L3:
    lda.b effect_scratch_colour
    and.w #$000F
    asl a
    tax
    lda.l tunnel_star_blues,x
    xba
    asl a
    asl a
    sep #$20
    sta.w WMDATA
    xba
    sta.w WMDATA
    rep #$20
    inc.b effect_scratch_colour
    dey
    bne .L3
    lda.w #$0000
    sep #$20
    rts

; @routine FD:F123 FieldTunnelTintGround
; WHAT IT DOES: Lets the tint of the ground's bright waves change with the frames, between red and green.
; HOW: For 32 colours, the red part is a shade times a sine of the frame's number, the green part the same
; shade times the sine of the frame's number turned round. Blue stays.
; WAITS: no.
; Entry: the accumulator, whose high byte goes into the first place in the sine (it is 0). Exit: 0.
    %at($FDF123, $FDF123)
FieldTunnelTintGround:
    ldx.b effect_zero
.L1:
    lda.b tunnel_frame
    tay
    lda.w sine_table,y
    clc
    adc.b #$80
    sta.w WRMPYA
    lda.l tunnel_tint_shades,x
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    sta.b effect_scratch_word
    stz.b effect_scratch_word+1
    lda.b tunnel_frame
    eor.b #$FF
    tay
    lda.w sine_table,y
    clc
    adc.b #$80
    sta.w WRMPYA
    lda.l tunnel_tint_shades,x
    sta.w WRMPYB
    nop
    nop
    nop
    lda.w RDMPYH
    xba
    rep #$20
    lsr a
    lsr a
    lsr a
    ora.b effect_scratch_word
    sta.b effect_scratch_word
    lda.l screen_palettes+32,x
    and.w #$7C00
    ora.b effect_scratch_word
    sta.l screen_palettes+32,x
    lda.w #$0000
    sep #$20
    inx
    inx
    cpx.w #$0040
    bne .L1
    rts

; @routine FD:F1C1 FieldTunnelSendGround
; WHAT IT DOES: Copies the map of the tunnel's ground into video memory.
; HOW: 128 by 128 tile numbers through channel 0, into the low bytes, which in mode 7 are the map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDF1C1, $FDF1C1)
FieldTunnelSendGround:
    stz.w VMAIN
    stz.w MDMAEN
    lda.b #$40
    sta.w DMAP0
    lda.b #$18
    sta.w BBAD0
    lda.b #$7F
    sta.w A1B0
    ldx.w #$0000
    stx.w A1T0L
    ldx.b effect_zero
    stx.w VMADDL
    ldx.w #$4000
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine FD:F1ED FieldTunnelMakeGround
; WHAT IT DOES: Builds the map of the tunnel's ground, 128 by 128 tiles.
; HOW: The same 64 rows twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDF1ED, $FDF1ED)
FieldTunnelMakeGround:
    phd
    ldx.w #$2100
    phx
    pld
    ldx.w #$0000
    stx.b WMADDL
    lda.b #$7F
    sta.b WMADDH
    jsr.w FieldTunnelGroundRows
    jsr.w FieldTunnelGroundRows
    pld
    rts

; @routine FD:F204 FieldTunnelGroundRows
; WHAT IT DOES: Writes 64 rows of the ground: slanting bands that swing from side to side.
; HOW: Each row counts through 128 colour numbers from a start that follows a sine. Every fourth entry of
; the sine is taken.
; WAITS: no.
; Entry: the port of work RAM set to the place. Exit: nothing.
    %at($FDF204, $FDF204)
FieldTunnelGroundRows:
    sep #$10
    ldx.b #$00
.L1:
    lda.w sine_table,x
    clc
    adc.b #$80
    lsr a
    ldy.b #$80
.L2:
    and.b #$7F
    sta.b WMDATA
    inc a
    dey
    bne .L2
    inx
    inx
    inx
    inx
    bne .L1
    rep #$10
    rts

; @routine FD:F222 FieldTunnelSendSprites
; WHAT IT DOES: Copies the list of sprites to the picture.
; HOW: 544 bytes through channel 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDF222, $FDF222)
FieldTunnelSendSprites:
    stz.w OAMADDL
    stz.w MDMAEN
    lda.b #$40
    sta.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$0700
    stx.w A1T0L
    lda.b #$00
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts

; @routine FD:F24C FieldTunnelHideSprites
; WHAT IT DOES: Moves all sprites out of the picture.
; HOW: Line 240 for each of the 128, and for each the high bit of its place across set. From the last one
; down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDF24C, $FDF24C)
FieldTunnelHideSprites:
    ldx.w #$0200
    lda.b #$F0
.L1:
    sta.w sprite_table-3,x
    dex
    dex
    dex
    dex
    bne .L1
    ldx.w #$0020
    lda.b #$55
.L2:
    sta.w sprite_table+511,x
    dex
    bne .L2
    rts

; @routine FD:F266 FieldTunnelSendColours
; WHAT IT DOES: Copies the tunnel's palette to the picture.
; HOW: 256 colours through channel 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDF266, $FDF266)
FieldTunnelSendColours:
    stz.w CGADD
    stz.w MDMAEN
    lda.b #$42
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    ldx.w #$2000
    stx.w A1T0L
    lda.b #$7E
    sta.w A1B0
    sta.w DASB0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    rts
