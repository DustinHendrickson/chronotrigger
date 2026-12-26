; Battle start, picture memory: the fonts, window tiles and tile maps that go to video RAM, one step a
; frame.

; @routine CC:E000 BattleGfxStartVramStep
; WHAT IT DOES: Sends the battle's font, window tiles and first tile maps to video RAM while the battle
; starts, one part each time it is called.
; HOW: A step number says which part is next. 0 is nothing to do yet. 1 sends the font (4 KB) and two rows of
; small tiles; 2 sends the window tile map, two empty tile rows, the panel's tile map and four more tiles; 3
; sends the tile map of the lower window and 3 KB of sprite tiles. Each step moves the number on; from 4 on
; it does nothing.
; WAITS: no. It is meant for the vertical blank, when video RAM can be written.
; Entry: nothing. Exit: nothing.
    %at($CCE000, $CCE000)
BattleGfxStartVramStep:
    lda.w start_copy_step
    bne .L1
    rtl
.L1:
    dec a
    beq .L2
    jmp.w .L3
.L2:
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$60
    sta.l A1T7L
    lda.b #$8C
    sta.l A1T7H
    lda.b #$FF
    sta.l A1B7
    lda.b #$00
    sta.l DAS7L
    lda.b #$10
    sta.l DAS7H
    tdc
    sta.l VMADDL
    lda.b #$58
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$C2
    sta.l A1T7L
    lda.b #$5E
    sta.l A1T7H
    lda.b #$D1
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$60
    sta.l VMADDL
    tdc
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$82
    sta.l A1T7L
    lda.b #$5E
    sta.l A1T7H
    lda.b #$D1
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$20
    sta.l VMADDL
    tdc
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    inc.w start_copy_step
    rtl
.L3:
    dec a
    beq .L4
    jmp.w .L5
.L4:
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$C0
    sta.l A1T7L
    lda.b #$0C
    sta.l A1T7H
    lda.b #$00
    sta.l A1B7
    lda.b #$80
    sta.l DAS7L
    lda.b #$07
    sta.l DAS7H
    lda.b #$20
    sta.l VMADDL
    lda.b #$78
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$02
    sta.l A1T7L
    lda.b #$5F
    sta.l A1T7H
    lda.b #$D1
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$60
    sta.l VMADDL
    lda.b #$01
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$02
    sta.l A1T7L
    lda.b #$5F
    sta.l A1T7H
    lda.b #$D1
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$20
    sta.l VMADDL
    lda.b #$01
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$FD
    sta.l A1T7L
    lda.b #$7F
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    lda.b #$C0
    sta.l DAS7L
    lda.b #$01
    sta.l DAS7H
    tdc
    sta.l VMADDL
    lda.b #$7B
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$BD
    sta.l A1T7L
    lda.b #$81
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    tdc
    sta.l VMADDL
    lda.b #$78
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    jsr.w BattleGfxSendMarkerTiles
    inc.w start_copy_step
    rtl
.L5:
    dec a
    bne .L6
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
    tdc
    sta.l VMADDL
    lda.b #$7A
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$00
    sta.l A1T7L
    lda.b #$2D
    sta.l A1T7H
    lda.b #$7E
    sta.l A1B7
    lda.b #$00
    sta.l DAS7L
    lda.b #$0C
    sta.l DAS7H
    lda.b #$00
    sta.l VMADDL
    lda.b #$18
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    inc.w start_copy_step
.L6:
    rtl

; @routine CC:E22E BattleGfxSendMarkerTiles
; WHAT IT DOES: Sends two tiles, each in an upper and a lower half, to the start of the sprite tiles in video
; RAM.
; HOW: Two copies of 64 bytes out of the font bank, to words $0000 and $0100: the two halves lie one tile row
; apart.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCE22E, $CCE22E)
BattleGfxSendMarkerTiles:
    lda.b #$01
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$F0
    sta.l A1T7L
    lda.b #$9C
    sta.l A1T7H
    lda.b #$FF
    sta.l A1B7
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    tdc
    sta.l VMADDL
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$30
    sta.l A1T7L
    lda.b #$9D
    sta.l A1T7H
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    tdc
    sta.l VMADDL
    inc a
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    rts

; @routine CC:E290 BattleGfxSendSpareMarkerTiles
; WHAT IT DOES: Sends the next two tiles of the same set to video RAM, beside the ones the battle does send.
; HOW: Two copies of 64 bytes, to words $0060 and $0160. The kind of copy and the source bank are left from
; whatever used the channel last. Nothing is known to call this.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCE290, $CCE290)
BattleGfxSendSpareMarkerTiles:
    lda.b #$70
    sta.l A1T7L
    lda.b #$9D
    sta.l A1T7H
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$60
    sta.l VMADDL
    tdc
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    lda.b #$B0
    sta.l A1T7L
    lda.b #$9D
    sta.l A1T7H
    lda.b #$40
    sta.l DAS7L
    lda.b #$00
    sta.l DAS7H
    lda.b #$60
    sta.l VMADDL
    lda.b #$01
    sta.l VMADDH
    lda.b #$80
    sta.l MDMAEN
    rts
