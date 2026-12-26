; The interrupts of a battle: the one at the vertical blank and the one at a screen line. They share the work
; of a frame: transfers and scripts at the blank, layout changes or the frame's thinking at the line.

; @routine D1:E77C BattleGfxBlankInterrupt
; WHAT IT DOES: The vertical blank's interrupt during a battle: sends the frame's picture, counts frames and
; messages, and looks whether Start stops the battle.
; HOW: A mark keeps it from running into itself: if the last one, or the line interrupt, is still at work, it
; only turns the line tables off. The scratch bytes of the main program are put aside and brought back. The
; layers' scroll places are copied for the frame. The transfers and scripts are one routine, by the stage the
; battle's screen is in. A stopped battle counts no frames. The sums that the main program had begun in the
; multiplier are begun again.
; WAITS: no.
; Entry: nothing; registers are kept. Exit: nothing.
    %at($D1E77C, $D1E77C)
BattleGfxBlankInterrupt:
    rep #$30
    pha
    phx
    phy
    phb
    phd
    lda.w #$0000
    tcd
    tdc
    sep #$20
    sta.l HDMAEN
    lda.l RDNMI
    lda.b #$A1
    sta.l NMITIMEN
    lda.b battle_interrupt_busy
    beq .L1
    jmp.w .L10
.L1:
    inc.b battle_interrupt_busy
    rep #$30
    ldx.w #$0000
    ldy.w #$CC65
    lda.w #$002A
    mvn $7E,$7E
    lda.w screen_layers
    sta.w screen_layers_sent
    lda.w window_layers
    sta.w window_layers_sent
    lda.w colour_math
    sta.w colour_math_sent
    lda.w fixed_colour_now
    sta.w fixed_colour_sent
    tdc
    sep #$20
    pha
    plb
    sta.w HDMAEN
    lda.w STAT78
    lda.b #$80
    sta.w INIDISP
    sta.w VMAIN
    jsl BattleGfxFrameByKind
    lda.w battle_paused
    bne .L3
    jsl BattleGfxFieldColours
    ldx.b battle_frame_count
    inx
    stx.b battle_frame_count
    lda.w message_timed
    beq .L3
    dec.w message_countdown
    bne .L3
    lda.w speech_shown
    beq .L2
    lda.b #$FF
    sta.w speech_line
.L2:
    stz.w speech_shown
    stz.w message_band_open
    stz.w message_timed
    inc.w load_line_tables
.L3:
    lda.b battle_frame_kind
    cmp.b #$01
    bne .L5
    lda.w kept_battle_setup_flags
    and.b #$20
    bne .L4
    lda.w pause_locked
    bne .L4
    lda.l JOY1H
    and.b #$10
    beq .L5
    lda.w pause_button_held
    bne .L6
    lda.w battle_paused
    inc a
    and.b #$01
    sta.w battle_paused
    lda.b #$01
    sta.w pause_button_held
    bra .L6
.L4:
    stz.w battle_paused
.L5:
    stz.w pause_button_held
.L6:
    jsl BattleGfxRestoreSums
    lda.l full_brightness_in_effects
    beq .L9
    lda.l JOY1L
    and.b #$10
    beq .L7
    stz.w battle_paused
    stz.w pause_button_held
    bra .L9
.L7:
    lda.w pause_button_held
    beq .L9
    inc.w slow_motion_count
    lda.w slow_motion_count
    and.b #$03
    bne .L8
    lda.l JOY1L
    and.b #$20
    eor.b #$20
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
.L8:
    sta.w battle_paused
.L9:
    rep #$30
    ldx.w #$CC65
    ldy.w #$0000
    lda.w #$002A
    mvn $7E,$7E
    tdc
    sep #$20
    sta.b battle_interrupt_busy
    sta.l frame_wait_mark
.L10:
    rep #$30
    pld
    plb
    ply
    plx
    pla
    rti

; @routine D1:F4C0 BattleGfxLeavingInterrupt
; WHAT IT DOES: The vertical blank's interrupt while a battle is being left: sends sprites, sets brightness
; and scroll places, and goes on with the sound.
; HOW: The line tables' channels come from the field's routine. It runs with the data bank of what it
; interrupts, work RAM, and does not mind it everywhere: the channels and what should send the colours land
; in work RAM and not in the registers, a slip in the original.
; WAITS: no.
; Entry: nothing; registers are kept. Exit: nothing.
    %at($D1F4C0, $D1F4C0)
BattleGfxLeavingInterrupt:
    rep #$30
    pha
    phx
    phy
    phb
    phd
    lda.w #$0000
    tcd
    tdc
    sep #$20
    sta.l HDMAEN
    lda.l RDNMI
    lda.b #$A1
    sta.l NMITIMEN
    stz.b screen_scratch+2
    jsl BattleGfxSendColours
    jsl FieldEnterLineTables
    sta.w stray_hdma_byte
    lda.l bank0(screen_scratch)
    sta.l INIDISP
    lda.b #$7E
    pha
    plb
    lda.w field_scroll_places
    sta.l BG1HOFS
    lda.w field_scroll_places+1
    sta.l BG1HOFS
    lda.w field_scroll_places+2
    sta.l BG1VOFS
    lda.w field_scroll_places+3
    sta.l BG1VOFS
    lda.w field_scroll_places+4
    sta.l BG2HOFS
    lda.w field_scroll_places+5
    sta.l BG2HOFS
    lda.w field_scroll_places+6
    sta.l BG2VOFS
    lda.w field_scroll_places+7
    sta.l BG2VOFS
    lda.w field_scroll_places+8
    sta.l BG3HOFS
    lda.w field_scroll_places+9
    sta.l BG3HOFS
    lda.w field_scroll_places+10
    sta.l BG3VOFS
    lda.w field_scroll_places+11
    sta.l BG3VOFS
    jsl BattleGfxFieldColours
    jsl FieldMoveColoursEntry
    rep #$30
    pld
    plb
    ply
    plx
    pla
    rti

; @routine D1:FE4C BattleGfxChangeLayout
; WHAT IT DOES: Gives the screen the line tables of another layout when one is asked for, or when the
; picture's other tile map comes on.
; HOW: The layout's number is the sum of its base, which tile map is on, and whether a message is shown.
; WAITS: no.
; Entry: a, high byte used (0 in use). Exit: nothing.
    %at($D1FE4C, $D1FE4C)
BattleGfxChangeLayout:
    lda.w window_layout
    cmp.w window_layout_shown
    beq .L1
    sta.w window_layout_shown
    bra .L2
.L1:
    lda.w load_line_tables
    beq .L3
.L2:
    lda.w screen_layout
    clc
    adc.w window_layout_shown
    clc
    adc.w message_band_open
    jsl BattleGfxLoadLineTables
    stz.w load_line_tables
.L3:
    rts

; @routine D1:FE71 BattleGfxRestoreSums
; WHAT IT DOES: Begins the hardware's sum again that an interrupt may have spoiled for the main program.
; HOW: The main program notes the numbers of its multiplication or division, and which of the two it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1FE71, $D1FE71)
BattleGfxRestoreSums:
    lda.l irq_kept_sum_divides
    beq .L1
    lda.b irq_kept_dividend
    sta.l WRDIVL
    lda.b irq_kept_dividend+1
    sta.l WRDIVH
    lda.b irq_kept_divisor
    sta.l WRDIVB
    rtl
.L1:
    lda.b irq_kept_factor_a
    sta.l WRMPYA
    lda.b irq_kept_factor_b
    sta.l WRMPYB
    rtl

; @routine D1:FE97 BattleGfxLineInterrupt
; WHAT IT DOES: The line interrupt of a battle, below the picture: turns the screen off early, and then on
; even frames changes the layout if one is asked for, on odd frames runs a frame of the battle's figures.
; HOW: The work is shared out so that neither frame takes too long. A stopped battle does not run the
; figures. The mark that keeps the vertical blank's interrupt from starting is set meanwhile.
; WAITS: for the end of the line it began in.
; Entry: nothing; registers are kept. Exit: nothing.
    %at($D1FE97, $D1FE97)
BattleGfxLineInterrupt:
    rep #$30
    pha
    phx
    phy
    phb
    phd
    lda.w #$0000
    tcd
    sep #$20
    inc.b battle_interrupt_busy
    rep #$10
    lda.l TIMEUP
    lda.b #$81
    sta.l NMITIMEN
    tdc
    pha
    plb
    sta.w HDMAEN
.L1:
    lda.w HVBJOY
    and.b #$40
    beq .L1
    lda.b #$80
    sta.w INIDISP
    lda.b battle_frame_count
    and.b #$01
    bne .L2
    lda.b #$7E
    pha
    plb
    jsr.w BattleGfxChangeLayout
    bra .L3
.L2:
    lda.l battle_paused
    bne .L3
    php
    jsl FieldMoveTilesEntry
    plp
.L3:
    ldx.w #$0000
    phx
    pld
    sep #$20
    jsl BattleGfxRestoreSums
    stz.b battle_interrupt_busy
    rep #$30
    pld
    plb
    ply
    plx
    pla
    rti
