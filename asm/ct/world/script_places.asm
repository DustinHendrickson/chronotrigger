; World script commands that change bytes: in the object's own slot and anywhere in low work RAM.

; @routine C2:120C WorldScriptClearField
; WHAT IT DOES: World script command 10: sets a byte of the object's slot to 0.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 2 bytes on; zero clear.
    %at($C2120C, $C2120C)
WorldScriptClearField:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    tdc
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:121D WorldScriptCountFieldUp
; WHAT IT DOES: World script command 11: adds 1 to a byte of the object's slot.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 2 bytes on; zero clear.
    %at($C2121D, $C2121D)
WorldScriptCountFieldUp:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    inc a
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:1230 WorldScriptCountFieldDown
; WHAT IT DOES: World script command 12: takes 1 from a byte of the object's slot.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 2 bytes on; zero clear.
    %at($C21230, $C21230)
WorldScriptCountFieldDown:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    dec a
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:1243 WorldScriptSetField
; WHAT IT DOES: World script command 13: sets a byte of the object's slot.
; HOW: The command holds the place in the slot and the value.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the place in the slot; zero clear.
    %at($C21243, $C21243)
WorldScriptSetField:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1257 WorldScriptSetFieldBits
; WHAT IT DOES: World script command 14: sets bits in a byte of the object's slot.
; HOW: The command holds the place in the slot and the bits.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the place in the slot; zero clear.
    %at($C21257, $C21257)
WorldScriptSetFieldBits:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    ora.b (world_current_object),y
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:126D WorldScriptClearFieldBits
; WHAT IT DOES: World script command 15: clears bits in a byte of the object's slot.
; HOW: The command holds the place in the slot and the bits.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the place in the slot; zero clear.
    %at($C2126D, $C2126D)
WorldScriptClearFieldBits:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    eor.b #$FF
    txy
    and.b (world_current_object),y
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1285 WorldScriptClearByte
; WHAT IT DOES: World script command 16: sets a byte of low work RAM to 0.
; HOW: The command holds its address.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
    %at($C21285, $C21285)
WorldScriptClearByte:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    stz.w world_argument_1,x
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1296 WorldScriptCountByteUp
; WHAT IT DOES: World script command 17: adds 1 to a byte of low work RAM.
; HOW: The command holds its address.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
    %at($C21296, $C21296)
WorldScriptCountByteUp:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    inc.w world_argument_1,x
    rep #$20
    lda.w #$0003
    rts

; @routine C2:12A7 WorldScriptCountByteDown
; WHAT IT DOES: World script command 18: takes 1 from a byte of low work RAM.
; HOW: The command holds its address.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x, the address; zero clear.
    %at($C212A7, $C212A7)
WorldScriptCountByteDown:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    dec.w world_argument_1,x
    rep #$20
    lda.w #$0003
    rts

; @routine C2:12B8 WorldScriptSetByte
; WHAT IT DOES: World script command 19: sets a byte of low work RAM.
; HOW: The command holds its address and the value.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
    %at($C212B8, $C212B8)
WorldScriptSetByte:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts

; @routine C2:12CE WorldScriptSetByteBits
; WHAT IT DOES: World script command 20: sets bits in a byte of low work RAM.
; HOW: The command holds its address and the bits.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
    %at($C212CE, $C212CE)
WorldScriptSetByteBits:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    ora.w world_argument_1,x
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts

; @routine C2:12E7 WorldScriptClearByteBits
; WHAT IT DOES: World script command 21: clears bits in a byte of low work RAM.
; HOW: The command holds its address and the bits.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the address; zero clear.
    %at($C212E7, $C212E7)
WorldScriptClearByteBits:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    eor.b #$FF
    and.w world_argument_1,x
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1302 WorldScriptCopyFieldToByte
; WHAT IT DOES: World script command 22: copies a byte of the object's slot to low work RAM.
; HOW: The command holds the place in the slot and the address.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 4 bytes on; x, the address; zero clear.
    %at($C21302, $C21302)
WorldScriptCopyFieldToByte:
    ldy.w #$0002
    lda.b [world_script],y
    tax
    dey
    lda.b [world_script],y
    and.w #$00FF
    tay
    sep #$20
    lda.b (world_current_object),y
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts

; @routine C2:131C WorldScriptCopyByteToField
; WHAT IT DOES: World script command 23: copies a byte of low work RAM to the object's slot.
; HOW: The command holds the place in the slot and the address.
; WAITS: no.
; Entry: the script at $58, the slot at $4E. Exit: a, 4 bytes on; x, the address; zero clear.
    %at($C2131C, $C2131C)
WorldScriptCopyByteToField:
    ldy.w #$0002
    lda.b [world_script],y
    tax
    dey
    lda.b [world_script],y
    and.w #$00FF
    tay
    sep #$20
    lda.w world_argument_1,x
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1336 WorldScriptCopyField
; WHAT IT DOES: World script command 24: copies a byte of the object's slot to another.
; HOW: The command holds the place written, then the place read.
; WAITS: no.
; Entry: a, whose high byte counts in both places; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the value copied, under that same high byte; zero clear.
    %at($C21336, $C21336)
WorldScriptCopyField:
    sep #$20
    ldy.w #$0002
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    tax
    ldy.w #$0001
    lda.b [world_script],y
    tay
    txa
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1350 WorldScriptCopyByte
; WHAT IT DOES: World script command 25: copies a byte of low work RAM to another.
; HOW: The command holds the address written, then the address read.
; WAITS: no.
; Entry: the script at $58. Exit: a, 5 bytes on; x, the address read; zero clear.
    %at($C21350, $C21350)
WorldScriptCopyByte:
    ldy.w #$0003
    lda.b [world_script],y
    tax
    ldy.w #$0001
    lda.b [world_script],y
    tay
    sep #$20
    lda.w world_argument_1,x
    sta.w world_argument_1,y
    rep #$20
    lda.w #$0005
    rts

; @routine C2:1ACA WorldScriptAddToField
; WHAT IT DOES: World script command 70: adds a number to a byte of the object's slot.
; HOW: The command holds the place in the slot and the number.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the place in the slot; the sum's carry; zero clear.
    %at($C21ACA, $C21ACA)
WorldScriptAddToField:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    clc
    adc.b (world_current_object),y
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1AE1 WorldScriptTakeFromField
; WHAT IT DOES: World script command 71: takes a number from a byte of the object's slot.
; HOW: The command holds the place in the slot and the number.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, 3 bytes on; x, the place in the slot; carry clear if it went below 0; zero clear.
    %at($C21AE1, $C21AE1)
WorldScriptTakeFromField:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    tay
    lda.b (world_current_object),y
    ldy.w #$0002
    sec
    sbc.b [world_script],y
    txy
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1AFB WorldScriptAddToByte
; WHAT IT DOES: World script command 72: adds a number to a byte of low work RAM.
; HOW: The command holds its address and the number.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the address; the sum's carry; zero clear.
    %at($C21AFB, $C21AFB)
WorldScriptAddToByte:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    clc
    adc.w world_argument_1,x
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1B15 WorldScriptTakeFromByte
; WHAT IT DOES: World script command 73: takes a number from a byte of low work RAM.
; HOW: The command holds its address and the number.
; WAITS: no.
; Entry: the script at $58. Exit: a, 4 bytes on; x, the address; carry clear if it went
; below 0; zero clear.
    %at($C21B15, $C21B15)
WorldScriptTakeFromByte:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    ldy.w #$0003
    sep #$20
    lda.w world_argument_1,x
    sec
    sbc.b [world_script],y
    sta.w world_argument_1,x
    rep #$20
    lda.w #$0004
    rts
