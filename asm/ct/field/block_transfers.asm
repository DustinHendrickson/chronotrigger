; Copies through the screen's transfer hardware that are described in one small record: from memory to video
; memory, and the quick way to fill work RAM with zeros.

; @routine C0:2DC8 FieldCopyToVideo
; WHAT IT DOES: Copies a block of memory to video memory.
; HOW: Everything comes from the transfer record: where in video memory, the kind of transfer, the memory
; address with its bank, and the length.
; WAITS: no; the screen must be off or in its vertical blank.
; Entry: the record is filled in. Exit: nothing.
    %at($C02DC8, $C02DC8)
FieldCopyToVideo:
    ldx.b video_copy_place
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    lda.b video_copy_mode
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.b video_copy_from
    stx.w A1T7L
    lda.b video_copy_bank
    sta.w A1B7
    ldx.b video_copy_size
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:2DF1 FieldClearMemory
; WHAT IT DOES: Fills a block of memory with zeros.
; HOW: The screen chip is given 0 times 0 to multiply, and its product is then copied over the block again
; and again by the transfer hardware, which goes backwards here, from the port to memory.
; WAITS: no.
; Entry: the address, its bank and the length in the transfer record. Exit: a = $80, x = the length.
    %at($C02DF1, $C02DF1)
FieldClearMemory:
    lda.b #$00
    sta.w M7A
    sta.w M7A
    sta.w M7B
    sta.w M7B
    lda.b #$80
    sta.w DMAP7
    lda.b #$34
    sta.w BBAD7
    ldx.b video_copy_from
    stx.w A1T7L
    lda.b video_copy_bank
    sta.w A1B7
    ldx.b video_copy_size
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts
