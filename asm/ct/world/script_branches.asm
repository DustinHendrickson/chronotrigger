; World script commands that jump if a byte is this or that: a byte of the object's slot, or of low
; work RAM.

; @routine C2:1375 WorldScriptLoop
; WHAT IT DOES: World script command 27: takes 1 from a byte of the object's slot and jumps
; until it is 0.
; HOW: The command holds the place in the slot and the distance, counted from the command. As in
; all these commands a distance of 0 would stop the script for the frame.
; WAITS: no.
; Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
; script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
    %at($C21375, $C21375)
WorldScriptLoop:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    dec a
    sta.b (world_current_object),y
    beq .L2
    ldy.w #$0002
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0003
    rts

; @routine C2:1398 WorldScriptIfFieldZero
; WHAT IT DOES: World script command 28: jumps if a byte of the object's slot is 0.
; HOW: The command holds the place in the slot and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
; script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
    %at($C21398, $C21398)
WorldScriptIfFieldZero:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    bne .L2
    ldy.w #$0002
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0003
    rts

; @routine C2:13B8 WorldScriptIfFieldNotZero
; WHAT IT DOES: World script command 29: jumps if a byte of the object's slot is not 0.
; HOW: The command holds the place in the slot and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
; script at $58, the slot at $4E. Exit: a, the distance or 3; carry clear after a jump.
    %at($C213B8, $C213B8)
WorldScriptIfFieldNotZero:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tay
    lda.b (world_current_object),y
    beq .L2
    ldy.w #$0002
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0003
    rts

; @routine C2:13D8 WorldScriptIfFieldNot
; WHAT IT DOES: World script command 30: jumps if a byte of the object's slot is not a value.
; HOW: The command holds the place in the slot, the value and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, the distance or 4; x, the place in the slot; carry set if it does not jump.
    %at($C213D8, $C213D8)
WorldScriptIfFieldNot:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    cmp.b (world_current_object),y
    beq .L2
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:13FC WorldScriptIfField
; WHAT IT DOES: World script command 31: jumps if a byte of the object's slot is a value.
; HOW: The command holds the place in the slot, the value and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $58, the slot at $4E.
; Exit: a, the distance or 4; x, the place in the slot; carry clear after a jump, otherwise
; set if the value is the larger.
    %at($C213FC, $C213FC)
WorldScriptIfField:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    cmp.b (world_current_object),y
    bne .L2
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1420 WorldScriptIfFieldBits
; WHAT IT DOES: World script command 32: jumps if any of some bits is set in a byte of the
; object's slot.
; HOW: The command holds the place in the slot, the bits and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
; script at $58, the slot at $4E. Exit: a, the distance or 4; x, the place in the slot;
; carry clear after a jump.
    %at($C21420, $C21420)
WorldScriptIfFieldBits:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    and.b (world_current_object),y
    beq .L2
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1444 WorldScriptIfNoFieldBits
; WHAT IT DOES: World script command 33: jumps if none of some bits is set in a byte of the
; object's slot.
; HOW: The command holds the place in the slot, the bits and the distance.
; WAITS: no.
; Entry: a, whose high byte counts in the place; c, handed on if it does not jump; the
; script at $58, the slot at $4E. Exit: a, the distance or 4; x, the place in the slot;
; carry clear after a jump.
    %at($C21444, $C21444)
WorldScriptIfNoFieldBits:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    tax
    iny
    lda.b [world_script],y
    txy
    and.b (world_current_object),y
    bne .L2
    tdc
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:1469 WorldScriptIfByteZero
; WHAT IT DOES: World script command 34: jumps if a byte of low work RAM is 0.
; HOW: The command holds its address and the distance.
; WAITS: no.
; Entry: the script at $58; c, handed on if it does not jump.
; Exit: a, the distance or 4; x, the address; carry clear after a jump.
    %at($C21469, $C21469)
WorldScriptIfByteZero:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    tdc
    sep #$20
    lda.w world_argument_1,x
    bne .L2
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:148B WorldScriptIfByteNotZero
; WHAT IT DOES: World script command 35: jumps if a byte of low work RAM is not 0.
; HOW: The command holds its address and the distance.
; WAITS: no.
; Entry: the script at $58; c, handed on if it does not jump.
; Exit: a, the distance or 4; x, the address; carry clear after a jump.
    %at($C2148B, $C2148B)
WorldScriptIfByteNotZero:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    tdc
    sep #$20
    lda.w world_argument_1,x
    beq .L2
    ldy.w #$0003
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0004
    rts

; @routine C2:14AD WorldScriptIfByteNot
; WHAT IT DOES: World script command 36: jumps if a byte of low work RAM is not a value.
; HOW: The command holds its address, the value and the distance.
; WAITS: no.
; Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry set if it does
; not jump.
    %at($C214AD, $C214AD)
WorldScriptIfByteNot:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    cmp.w world_argument_1,x
    beq .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts

; @routine C2:14D2 WorldScriptIfByte
; WHAT IT DOES: World script command 37: jumps if a byte of low work RAM is a value.
; HOW: The command holds its address, the value and the distance.
; WAITS: no.
; Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry clear after a
; jump, otherwise set if the value is the larger.
    %at($C214D2, $C214D2)
WorldScriptIfByte:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    cmp.w world_argument_1,x
    bne .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts

; @routine C2:14F7 WorldScriptIfByteBits
; WHAT IT DOES: World script command 38: jumps if any of some bits is set in a byte of low
; work RAM.
; HOW: The command holds its address, the bits and the distance.
; WAITS: no.
; Entry: the script at $58; c, handed on if it does not jump.
; Exit: a, the distance or 5; x, the address; carry clear after a jump.
    %at($C214F7, $C214F7)
WorldScriptIfByteBits:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    and.w world_argument_1,x
    beq .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts

; @routine C2:151C WorldScriptIfNoByteBits
; WHAT IT DOES: World script command 39: jumps if none of some bits is set in a byte of low
; work RAM.
; HOW: The command holds its address, the bits and the distance.
; WAITS: no.
; Entry: the script at $58; c, handed on if it does not jump.
; Exit: a, the distance or 5; x, the address; carry clear after a jump.
    %at($C2151C, $C2151C)
WorldScriptIfNoByteBits:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    sep #$20
    ldy.w #$0003
    lda.b [world_script],y
    and.w world_argument_1,x
    bne .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts

; @routine C2:1541 WorldScriptIfByteBelow
; WHAT IT DOES: World script command 76: jumps if a byte of low work RAM is less than a value.
; HOW: The command holds its address, the value and the distance. The byte is read as a word.
; WAITS: no.
; Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry set if it does
; not jump.
    %at($C21541, $C21541)
WorldScriptIfByteBelow:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    ldy.w #$0003
    lda.w world_argument_1,x
    sep #$20
    cmp.b [world_script],y
    bcs .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts

; @routine C2:1566 WorldScriptIfByteFrom
; WHAT IT DOES: World script command 77: jumps if a byte of low work RAM is a value or more.
; HOW: The command holds its address, the value and the distance. The byte is read as a word.
; WAITS: no.
; Entry: the script at $58. Exit: a, the distance or 5; x, the address; carry clear either way.
    %at($C21566, $C21566)
WorldScriptIfByteFrom:
    ldy.w #$0001
    lda.b [world_script],y
    tax
    ldy.w #$0003
    lda.w world_argument_1,x
    sep #$20
    cmp.b [world_script],y
    bcc .L2
    tdc
    iny
    lda.b [world_script],y
    rep #$20
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    rts
.L2:
    rep #$20
    lda.w #$0005
    rts
