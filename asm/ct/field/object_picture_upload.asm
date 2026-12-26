; The objects' new pictures on their way to video memory.

; @routine C0:B1B2 ObjectPicturesUpload
; WHAT IT DOES: Sends the pictures of the objects that have taken a new step of their moving picture to video
; memory.
; HOW: Goes through a short list, two transfers for each entry, with channel 7. The list ends with an entry
; of 0, and is marked as empty afterwards.
; WAITS: no; the transfers hold the processor until they are over.
; Entry: the list; y = the caller's. Exit: y, or the low byte of the last transfer's size.
    %at($C0B1B2, $C0B1B2)
ObjectPicturesUpload:
    rep #$20
    lda.w #$0900
    tcd
    sep #$20
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD7
    lda.b #$01
    sta.w DMAP7
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0000
.L1:
    lda.b object_upload_waiting,x
    beq .L2
    ldy.b object_upload_place,x
    sty.w VMADDL
    ldy.b object_upload_from,x
    sty.w A1T7L
    ldy.b object_upload_size,x
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldy.b object_upload_place_second,x
    sty.w VMADDL
    ldy.b object_upload_from_second,x
    sty.w A1T7L
    ldy.b object_upload_size_second,x
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    inx
    inx
    bra .L1
.L2:
    stz.b object_upload_waiting
    rts
