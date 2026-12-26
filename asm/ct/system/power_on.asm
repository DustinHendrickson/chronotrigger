; The first registers written after the machine is switched on.

; @routine FD:C000 SystemPowerOnRegisters
; WHAT IT DOES: Puts every register of the picture and of the interrupts in a known state, the picture
; dark, and goes on to the game's start.
; HOW: Fast ROM is chosen first, then interrupts, block copies, the multiplier and the timers are cleared,
; then the picture's registers in the order of their addresses. The mode 7 matrix is set to one to one. The
; original also sets its stack to the top here.
; WAITS: no.
; Entry: the second index register, handed on as it is. Exit: never returns.
    %at($FDC000, $FDC000)
SystemPowerOnRegisters:
    rep #$10
    sep #$20
    ldx.w #$06FF
    txs
    lda.b #$00
    pha
    plb
    rep #$20
    lda.w #$4200
    tcd
    sep #$20
    lda.b #$01
    sta.b MEMSEL
    lda.b #$00
    sta.b NMITIMEN
    sta.b MDMAEN
    sta.b HDMAEN
    sta.b WRMPYA
    sta.b WRMPYB
    sta.b WRDIVL
    sta.b WRDIVH
    sta.b WRDIVB
    sta.b HTIMEL
    sta.b HTIMEH
    sta.b VTIMEL
    sta.b VTIMEH
    lda.b #$FF
    sta.b WRIO
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    lda.b #$80
    sta.b INIDISP
    lda.b #$63
    sta.b OBSEL
    lda.b #$00
    sta.b OAMADDL
    sta.b OAMADDH
    lda.b #$09
    sta.b BGMODE
    lda.b #$00
    sta.b MOSAIC
    sta.b BG1SC
    sta.b BG2SC
    sta.b BG3SC
    sta.b BG4SC
    sta.b BG12NBA
    sta.b BG34NBA
    sta.b BG1HOFS
    sta.b BG1HOFS
    sta.b BG1VOFS
    sta.b BG1VOFS
    sta.b BG2HOFS
    sta.b BG2HOFS
    sta.b BG2VOFS
    sta.b BG2VOFS
    sta.b BG3HOFS
    sta.b BG3HOFS
    sta.b BG3VOFS
    sta.b BG3VOFS
    sta.b BG4HOFS
    sta.b BG4HOFS
    sta.b BG4VOFS
    sta.b BG4VOFS
    sta.b VMAIN
    sta.b VMADDL
    sta.b VMADDH
    sta.b M7SEL
    sta.b M7A
    lda.b #$01
    sta.b M7A
    dec a
    sta.b M7B
    sta.b M7B
    sta.b M7C
    sta.b M7C
    sta.b M7D
    inc a
    sta.b M7D
    dec a
    sta.b M7X
    sta.b M7X
    sta.b M7Y
    sta.b M7Y
    sta.b CGADD
    sta.b W12SEL
    lda.b #$03
    sta.b W34SEL
    lda.b #$00
    sta.b WOBJSEL
    sta.b WH0
    sta.b WH1
    sta.b WH2
    sta.b WH3
    sta.b WBGLOG
    sta.b WOBJLOG
    sta.b TMW
    sta.b TSW
    sta.b CGWSEL
    sta.b CGADSUB
    lda.b #$1F
    sta.b TM
    sta.b TS
    lda.b #$C0
    sta.b COLDATA
    lda.b #$00
    sta.b SETINI
    jml FieldStartGame
