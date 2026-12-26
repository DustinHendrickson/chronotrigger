; The world map's entry points, and what it sets up once: registers, interrupts, its own variables.

; @routine C2:0000 WorldEntry
; WHAT IT DOES: The bank's first entry: goes to the world map.
; HOW: A jump to the start of the engine.
; WAITS: see the engine's start; it does not come back.
; Entry: nothing; the map to open is at $0100. Exit: never.
    %at($C20000, $C20000)
WorldEntry:
    jmp.w WorldStart

; @routine C2:0003 WorldTextStartEntry
; WHAT IT DOES: The bank's entry for starting a text window, for the parts in other banks.
; HOW: A jump to the routine that does it.
; WAITS: no.
; Entry: what the text routines keep in work RAM. Exit: the registers as that routine leaves them.
    %at($C20003, $C20003)
WorldTextStartEntry:
    jmp.w TextStart

; @routine C2:0006 WorldTextStartEntryUnused
; WHAT IT DOES: The same as the entry before it. Nothing is known to call it.
; HOW: A jump to the start of a text window.
; WAITS: no.
; Entry: what the text routines keep in work RAM. Exit: nothing anybody reads.
    %at($C20006, $C20006)
WorldTextStartEntryUnused:
    jmp.w TextStart

; @routine C2:0009 WorldTextStepEntry
; WHAT IT DOES: The bank's entry for one step of a text window, for the parts in other banks.
; HOW: A jump to the routine that does it.
; WAITS: no.
; Entry: what the text routines keep in work RAM. Exit: A as that routine leaves it.
    %at($C20009, $C20009)
WorldTextStepEntry:
    jmp.w TextStep

; @routine C2:000C WorldTextStepEntryUnused
; WHAT IT DOES: The same as the entry before it. Nothing is known to call it.
; HOW: A jump to the step of a text window.
; WAITS: no.
; Entry: what the text routines keep in work RAM. Exit: nothing anybody reads.
    %at($C2000C, $C2000C)
WorldTextStepEntryUnused:
    jmp.w TextStep

; @routine C2:000F WorldStart
; WHAT IT DOES: Starts the world map engine: everything off, registers and variables set,
; and on to opening the map.
; HOW: Interrupts, DMA and the screen are switched off first. The program runs at the
; fast speed from here.
; WAITS: the main loop it ends in waits for every vertical blank and never comes back.
; Entry: the map and the leader's place at $0100 to $0103. Exit: never.
    %at($C2000F, $C2000F)
WorldStart:
    sei
    sep #$20
    rep #$10
    lda.b #$00
    sta.w NMITIMEN
    sta.w MDMAEN
    sta.w HDMAEN
    lda.b #$8F
    sta.w INIDISP
    lda.b #$01
    sta.w MEMSEL
    lda.b #$00
    pha
    plb
    xba
    lda.b #$00
    tcd
    jsr.w WorldSetRegisters
    jsr.w WorldClearVariables
    jsr.w WorldSetInterrupts
    jsr.w WorldClearTransfers
    jsr.w WorldClearColours
    jmp.w WorldOpenMap

; @routine C2:0043 WorldSetRegisters
; WHAT IT DOES: Gives every picture register its first value for the world map: mode 1
; with layers 1 and 2 as a 64 tile wide map and layer 3 for text.
; HOW: Straight down the registers. The original reaches them through the direct page
; register, so it works whatever the data bank is. Colour maths is set to add the
; sub screen to layer 3 at half strength. Then the multiplier and the timers of the processor are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20043, $C20043)
WorldSetRegisters:
    phd
    pea.w $2100
    pld
    lda.b #$60
    sta.b OBSEL
    ldx.w #$0000
    stx.b OAMADDL
    lda.b #$09
    sta.b BGMODE
    lda.b #$00
    sta.b MOSAIC
    lda.b #$61
    sta.b BG1SC
    lda.b #$69
    sta.b BG2SC
    lda.b #$79
    sta.b BG3SC
    lda.b #$79
    sta.b BG4SC
    lda.b #$22
    sta.b BG12NBA
    lda.b #$77
    sta.b BG34NBA
    lda.b #$00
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
    lda.b #$80
    sta.b VMAIN
    ldx.w #$0000
    stx.b VMADDL
    lda.b #$00
    sta.b M7SEL
    sta.b M7A
    lda.b #$01
    sta.b M7A
    lda.b #$00
    sta.b M7B
    sta.b M7B
    sta.b M7C
    sta.b M7C
    sta.b M7D
    lda.b #$01
    sta.b M7D
    lda.b #$00
    sta.b M7X
    sta.b M7X
    sta.b M7Y
    sta.b M7Y
    sta.b CGADD
    sta.b W12SEL
    sta.b W34SEL
    sta.b WOBJSEL
    sta.b WH0
    sta.b WH1
    sta.b WH2
    sta.b WH3
    sta.b WBGLOG
    sta.b WOBJLOG
    lda.b #$17
    sta.b TM
    lda.b #$13
    sta.b TS
    lda.b #$00
    sta.b TMW
    sta.b TSW
    lda.b #$02
    sta.b CGWSEL
    lda.b #$44
    sta.b CGADSUB
    lda.b #$E0
    sta.b COLDATA
    lda.b #$00
    sta.b SETINI
    pea.w $4200
    pld
    lda.b #$FF
    sta.b WRIO
    lda.b #$00
    sta.b WRMPYA
    sta.b WRMPYB
    sta.b WRDIVL
    sta.b WRDIVH
    sta.b WRDIVB
    sta.b HTIMEL
    sta.b HTIMEH
    sta.b VTIMEL
    sta.b VTIMEH
    pld
    rts

; @routine C2:0110 WorldSetInterrupts
; WHAT IT DOES: Makes the vertical blank and the timer interrupt lead to the world map's
; own routines.
; HOW: The vectors in the ROM jump to two places in work RAM; a long jump is written to each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20110, $C20110)
WorldSetInterrupts:
    lda.b #$5C
    sta.w blank_interrupt_jump
    sta.w line_interrupt_jump
    ldx.w #$015E
    stx.w blank_interrupt_jump+1
    ldx.w #$0345
    stx.w line_interrupt_jump+1
    lda.b #$C2
    sta.w blank_interrupt_jump+3
    lda.b #$C2
    sta.w line_interrupt_jump+3
    rts

; @routine C2:012F WorldClearVariables
; WHAT IT DOES: Clears the engine's variables at $0000 to $00EF and sets the copies of
; the picture registers that do not start at 0.
; HOW: A block move onto the next byte, which carries the two zero bytes at the start on
; to the end. The screen starts dark, in mode 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2012F, $C2012F)
WorldClearVariables:
    phb
    rep #$20
    stz.b world_argument_1
    ldx.w #$0000
    ldy.w #$0001
    lda.w #$00EE
    mvn $00,$00
    sep #$20
    plb
    lda.b #$80
    sta.b world_object_x_speed
    lda.b #$09
    sta.b world_object_y_speed_fraction
    lda.b #$01
    sta.b world_matrix_a_high
    sta.b world_matrix_d_high
    inc.b world_window_1_left
    inc.b world_window_2_left
    lda.b #$17
    sta.b world_main_screen
    lda.b #$13
    sta.b world_sub_screen
    rts
