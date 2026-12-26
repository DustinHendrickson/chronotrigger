; Clearing video memory, and keeping the world map's work RAM and event flags while something else runs.

; @routine C2:26A8 WorldClearVideoMemory
; WHAT IT DOES: Clears all of video memory.
; HOW: One DMA of 64 KB from a single word of zero in the ROM.
; WAITS: no.
; Entry: the screen off. Exit: x is 0.
    %at($C226A8, $C226A8)
WorldClearVideoMemory:
    ldx.w #$0000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    lda.b #$09
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$26D4
    stx.w A1T7L
    lda.b #$C2
    sta.w A1B7
    ldx.w #$0000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C2:26D6 WorldTakeEventFlags
; WHAT IT DOES: Copies the world's event flags to where the scripts can reach them, and notes how
; far the story is.
; HOW: Sixteen bytes, and the story's counter for itself.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C226D6, $C226D6)
WorldTakeEventFlags:
    rep #$20
    phb
    ldx.w #$01F0
    ldy.w #$1BA7
    lda.w #$000F
    mvn $00,$7F
    plb
    sep #$20
    lda.l story_progress
    sta.w world_story_point
    rts

; @routine C2:26F0 WorldGiveEventFlags
; WHAT IT DOES: Writes the world's event flags back to where the game keeps them.
; HOW: The same sixteen bytes the other way. The story's counter is not written back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C226F0, $C226F0)
WorldGiveEventFlags:
    rep #$20
    phb
    ldx.w #$1BA7
    ldy.w #$01F0
    lda.w #$000F
    mvn $7F,$00
    plb
    sep #$20
    rts

; @routine C2:2E23 WorldKeepWorkRam
; WHAT IT DOES: Keeps the engine's work RAM in bank 7F, for the time of the menu or the Epoch's
; screen.
; HOW: Six block moves.
; WAITS: no.
; Entry: the interrupts off. Exit: x, the end of the last part moved.
    %at($C22E23, $C22E23)
WorldKeepWorkRam:
    rep #$20
    phb
    ldx.w #$0000
    ldy.w #$3F00
    lda.w #$00EF
    mvn $7F,$00
    ldx.w #$0700
    ldy.w #$2800
    lda.w #$16FF
    mvn $7F,$00
    ldx.w #$B000
    ldy.w #$4000
    lda.w #$0507
    mvn $7F,$7E
    ldx.w #$4000
    ldy.w #$4600
    lda.w #$2FFF
    mvn $7F,$7E
    ldx.w #$7200
    ldy.w #$7600
    lda.w #$0BFF
    mvn $7F,$7E
    ldx.w #$7E00
    ldy.w #$8200
    lda.w #$07FF
    mvn $7F,$7E
    plb
    sep #$20
    rts

; @routine C2:2E72 WorldBringBackWorkRam
; WHAT IT DOES: Brings the engine's work RAM back from bank 7F.
; HOW: The same six block moves the other way.
; WAITS: no.
; Entry: the interrupts off. Exit: nothing.
    %at($C22E72, $C22E72)
WorldBringBackWorkRam:
    rep #$20
    phb
    ldx.w #$3F00
    ldy.w #$0000
    lda.w #$00EF
    mvn $00,$7F
    ldx.w #$2800
    ldy.w #$0700
    lda.w #$16FF
    mvn $00,$7F
    ldx.w #$4000
    ldy.w #$B000
    lda.w #$0507
    mvn $7E,$7F
    ldx.w #$4600
    ldy.w #$4000
    lda.w #$2FFF
    mvn $7E,$7F
    ldx.w #$7600
    ldy.w #$7200
    lda.w #$0BFF
    mvn $7E,$7F
    ldx.w #$8200
    ldy.w #$7E00
    lda.w #$07FF
    mvn $7E,$7F
    plb
    sep #$20
    rts
