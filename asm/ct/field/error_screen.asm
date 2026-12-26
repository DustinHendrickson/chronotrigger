; The screen of one colour that comes up when the field meets something that should never be.

; @routine C0:2E1E FieldErrorScreen
; WHAT IT DOES: Stops the game for good on a blank screen whose colour tells what went wrong.
; HOW: Everything on the screen is switched off, the backdrop gets the colour, and both interrupt routines
; are cut down to a bare return. Colours in use: $7FE0 no text set for the place, $7C1F too much enemy
; graphics, and others.
; WAITS: for ever; it never returns.
; Entry: x = the colour. Exit: none.
    %at($C02E1E, $C02E1E)
FieldErrorScreen:
    sei
    lda.b #$00
    pha
    plb
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    sta.w line_effect_channels
    sta.w TM
    sta.w TS
    sta.w CGADD
    rep #$20
    txa
    sep #$20
    sta.w CGDATA
    xba
    sta.w CGDATA
    lda.b #$40
    sta.w line_interrupt_jump
    lda.b #$40
    sta.w blank_interrupt_jump
    lda.b #$0F
    sta.w field_brightness
    lda.b #$81
    sta.w NMITIMEN
    lda.b #$0F
    sta.w INIDISP
    cli
.L1:
    bra .L1
