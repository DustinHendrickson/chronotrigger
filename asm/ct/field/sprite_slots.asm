; The slots that objects' pictures have in the sprites' video memory, each noted as free or with the object
; it belongs to. The event commands that load a character or an enemy give the slots out themselves; the
; routine here that would look for a free one is no longer called.

; @routine C0:6F79 SpriteSlotsFree
; WHAT IT DOES: Marks every slot for objects' pictures as free.
; HOW: 30 bytes of $80 through the work RAM port.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06F79, $C06F79)
SpriteSlotsFree:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$0B88
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    sep #$10
    ldx.b #$1E
    lda.b #$80
.L1:
    sta.b WMDATA
    dex
    bne .L1
    rep #$10
    pld
    rts

; @routine C0:6F9A SpriteSlotTake
; WHAT IT DOES: Nothing is known to call this. It would give the object at work a slot for its pictures, by
; the object's type.
; HOW: Only objects of types 3 and 4 get one here; for the others the table leads to a routine that does
; nothing. It is made for 8-bit index registers, as its two loops show, and for a direct page at 0: with
; the one the field uses now, the object at work lies 256 bytes further on.
; WAITS: no.
; Entry: the object, in work RAM. Exit: nothing.
    %at($C06F9A, $C06F9A)
SpriteSlotTake:
    ldx.b slot_object
    lda.w object_type,x
    bmi .L1
    asl a
    tax
    jsr.w (SpriteSlotForType,x)
.L1:
    rts

; @routine C0:6FB9 SpriteSlotNone
; WHAT IT DOES: Nothing: the types of object that get no slot this way.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C06FB9, $C06FB9)
SpriteSlotNone:
    rts

; @routine C0:6FBA SpriteSlotFind
; WHAT IT DOES: Looks for a free slot for the pictures of the object at work, or for two side by side if it
; is a large one. Only the dead routine before it leads here.
; HOW: The object's size is two bits of its picture data. Small ones look from slot 25 down to slot 1,
; large ones from slot 12 to 23 in steps of two. The slot's first tile and its number times 32 are stored
; for the object. If all are taken nothing changes. The original also says in the carry whether it found
; one, and nobody asks. It is made for 8-bit index registers.
; WAITS: no.
; Entry: the object, in work RAM. Exit: nothing.
    %at($C06FBA, $C06FBA)
SpriteSlotFind:
    ldx.b slot_object
    lda.w object_size,x
    and.b #$03
    beq .L1
    bra .L4
.L1:
    ldx.b #$19
.L2:
    lda.w sprite_slot_owners,x
    bpl .L3
    lda.b slot_object
    sta.w sprite_slot_owners,x
    txa
    rep #$20
    and.w #$00FE
    asl a
    asl a
    asl a
    asl a
    sta.b slot_scratch
    txa
    and.w #$0001
    asl a
    asl a
    asl a
    clc
    adc.b slot_scratch
    stx.b slot_scratch
    ldx.b slot_object
    sta.w object_first_tile,x
    sep #$20
    lda.b slot_scratch
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w object_sprite_list,x
    sep #$20
    sec
    rts
.L3:
    dex
    bne .L2
    clc
    rts
.L4:
    ldx.b #$0C
.L5:
    lda.w sprite_slot_owners,x
    bpl .L6
    lda.w sprite_slot_neighbour,x
    bpl .L6
    lda.b slot_object
    sta.w sprite_slot_owners,x
    sta.w sprite_slot_neighbour,x
    txa
    rep #$20
    and.w #$00FE
    asl a
    asl a
    asl a
    asl a
    sta.b slot_scratch
    txa
    and.w #$0001
    asl a
    asl a
    asl a
    clc
    adc.b slot_scratch
    stx.b slot_scratch
    ldx.b slot_object
    sta.w object_first_tile,x
    sep #$20
    lda.b slot_scratch
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w object_sprite_list,x
    sep #$20
    sec
    rts
.L6:
    inx
    inx
    cpx.b #$18
    bmi .L5
    clc
    rts

; @routine C0:7056 SpriteSlotGiveBack
; WHAT IT DOES: Gives back the slot of the object at work, if the slot is noted as his.
; HOW: The slot's number comes from the number of its tiles. If the next slot is his too, both are given
; back.
; WAITS: no.
; Entry: the object, in work RAM. Exit: a; only its high byte means anything.
    %at($C07056, $C07056)
SpriteSlotGiveBack:
    ldx.b current_object
    rep #$20
    lda.w object_sprite_list,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    lda.b current_object
    cmp.w sprite_slot_owners,x
    beq .L1
    clc
    rts
.L1:
    cmp.w sprite_slot_neighbour,x
    bne .L2
    lda.b #$80
    sta.w sprite_slot_neighbour,x
    sta.w sprite_slot_owners,x
    sec
    rts
.L2:
    lda.b #$80
    sta.w sprite_slot_owners,x
    sec
    rts

; The jump table of SpriteSlotTake.
    %at($C06FA7, $C06FA7)
SpriteSlotForType:
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotFind)
    dw lo16(SpriteSlotFind)
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotNone)
    dw lo16(SpriteSlotNone)
