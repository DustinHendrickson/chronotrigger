; The picture scripts of the world map's objects, their eight commands, and an object's movement.

; @routine C2:0E1D WorldPictureScript
; WHAT IT DOES: Runs the current object's picture script for a frame, which shows its picture.
; HOW: Commands run one after the other until one says to stop; the script's place goes back
; into the slot. A command's byte times two is the offset in the table of eight routines.
; WAITS: no.
; Entry: the object's slot at $4E. Exit: x, the slot.
    %at($C20E1D, $C20E1D)
WorldPictureScript:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_animation_bank,x
    sta.b world_picture_step+2
    rep #$20
    lda.w world_object_animation,x
    sta.b world_picture_step
.L1:
    lda.b [world_picture_step]
    and.w #$00FF
    asl a
    tax
    jsr.w (WorldPictureCommand,x)
    beq .L2
    clc
    adc.b world_picture_step
    sta.b world_picture_step
    bra .L1
.L2:
    ldx.b world_current_object
    lda.b world_picture_step
    sta.w world_object_animation,x
    sep #$20
    rts

; @routine C2:0E5A WorldPictureClearField
; WHAT IT DOES: Picture command 0: sets a byte of the object's slot to 0.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
; Exit: a, 2 bytes on; not the zero that stops.
    %at($C20E5A, $C20E5A)
WorldPictureClearField:
    sep #$20
    ldy.w #$0001
    lda.b [world_picture_step],y
    tay
    tdc
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:0E6B WorldPictureCountFieldUp
; WHAT IT DOES: Picture command 1: adds 1 to a byte of the object's slot.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
; Exit: a, 2 bytes on; not the zero that stops.
    %at($C20E6B, $C20E6B)
WorldPictureCountFieldUp:
    sep #$20
    ldy.w #$0001
    lda.b [world_picture_step],y
    tay
    lda.b (world_current_object),y
    inc a
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:0E7E WorldPictureCountFieldDown
; WHAT IT DOES: Picture command 2: takes 1 from a byte of the object's slot.
; HOW: The command's byte is the place in the slot.
; WAITS: no.
; Entry: a, whose high byte counts in the place; the script at $52, the slot at $4E.
; Exit: a, 2 bytes on; not the zero that stops.
    %at($C20E7E, $C20E7E)
WorldPictureCountFieldDown:
    sep #$20
    ldy.w #$0001
    lda.b [world_picture_step],y
    tay
    lda.b (world_current_object),y
    dec a
    sta.b (world_current_object),y
    rep #$20
    lda.w #$0002
    rts

; @routine C2:0E91 WorldPictureGoTo
; WHAT IT DOES: Picture command 3: goes back in the script, for pictures that repeat.
; HOW: The command's byte is the distance, with its sign. An original flaw: the zero flag
; comes from the test of the sign, so a distance forward counts as "stop here" and the
; script never gets past it. Only distances backward work.
; WAITS: no.
; Entry: the script at $52. Exit: a, the distance; zero set if it is not negative.
    %at($C20E91, $C20E91)
WorldPictureGoTo:
    ldy.w #$0001
    lda.b [world_picture_step],y
    and.w #$00FF
    bit.w #$0080
    beq .L1
    ora.w #$FF00
.L1:
    clc
    rts

; @routine C2:0EA3 WorldPictureShow
; WHAT IT DOES: Picture command 4: shows a picture for a number of frames.
; HOW: The first time the number goes into the slot; after that it counts down, and when it
; is at 0 the script goes on, all in the same frame. With the "stopped" flag set the picture
; stays and the count rests. The picture's data lies in the script's own bank.
; WAITS: no.
; Entry: the script at $52, the slot at $4E. Exit: a, 4 bytes on when the time is over;
; otherwise 0 and zero set.
    %at($C20EA3, $C20EA3)
WorldPictureShow:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_look,x
    bit.b #$40
    bne .L2
    lda.w world_other_y_or_animation_wait,x
    bne .L1
    ldy.w #$0003
    lda.b [world_picture_step],y
    sta.w world_other_y_or_animation_wait,x
    bra .L2
.L1:
    dec.w world_other_y_or_animation_wait,x
    bne .L2
    rep #$20
    lda.w #$0004
    clc
    rts
.L2:
    lda.b world_picture_step+2
    sta.b world_picture+2
    rep #$20
    ldy.w #$0001
    lda.b [world_picture_step],y
    sta.b world_picture
    jsr.w WorldShowPicture
    tdc
    clc
    rts

; @routine C2:0EDC WorldPictureWait
; WHAT IT DOES: Picture command 5: shows nothing for a number of frames.
; HOW: The same count in the slot as for a picture, without its "stopped" flag.
; WAITS: no.
; Entry: the script at $52, the slot at $4E. Exit: a, 2 bytes on when the time is over;
; otherwise 0 and zero set.
    %at($C20EDC, $C20EDC)
WorldPictureWait:
    sep #$20
    ldx.b world_current_object
    lda.w world_other_y_or_animation_wait,x
    bne .L1
    ldy.w #$0001
    lda.b [world_picture_step],y
    sta.w world_other_y_or_animation_wait,x
    bra .L2
.L1:
    dec.w world_other_y_or_animation_wait,x
    bne .L2
    rep #$20
    lda.w #$0002
    clc
    rts
.L2:
    rep #$20
    tdc
    clc
    rts

; @routine C2:0F00 WorldPictureSendTiles
; WHAT IT DOES: Picture command 6: has tiles sent to video memory in the next vertical blank.
; HOW: The command holds the source's bank, its address, the place in video memory and the
; length. They become the next entry of the list, which is locked meanwhile.
; WAITS: no.
; Entry: the script at $52. Exit: a, 8 bytes on; not the zero that stops.
    %at($C20F00, $C20F00)
WorldPictureSendTiles:
    sep #$30
    ldx.b world_transfers_end
    inc.b world_transfers_being_listed
    ldy.b #$01
    lda.b [world_picture_step],y
    sta.w world_transfers+2,x
    lda.b #$80
    sta.b world_transfers+7,x
    rep #$20
    ldy.b #$02
    lda.b [world_picture_step],y
    sta.b world_transfers,x
    ldy.b #$04
    lda.b [world_picture_step],y
    sta.b world_transfers+3,x
    ldy.b #$06
    lda.b [world_picture_step],y
    sta.b world_transfers+5,x
    sep #$20
    txa
    clc
    adc.b #$08
    sta.b world_transfers_end
    stz.b world_transfers_being_listed
    rep #$30
    lda.w #$0008
    rts

; @routine C2:0F35 WorldPictureEnd
; WHAT IT DOES: Picture command 7: the script ends; nothing is shown.
; HOW: It stops here every frame. The carry it sets is read by nobody.
; WAITS: no.
; Entry: nothing. Exit: a is 0 and zero set.
    %at($C20F35, $C20F35)
WorldPictureEnd:
    tdc
    sec
    rts

; @routine C2:0F38 WorldMoveObject
; WHAT IT DOES: Moves the current object by its speed.
; HOW: x and y are 32 bits each, 16 of them for the parts of a pixel, and so are the speeds.
; WAITS: no.
; Entry: the object's slot at $4E. Exit: x, the slot.
    %at($C20F38, $C20F38)
WorldMoveObject:
    rep #$20
    ldx.b world_current_object
    clc
    lda.w world_object_x_fraction,x
    adc.w world_object_x_speed_fraction,x
    sta.w world_object_x_fraction,x
    lda.w world_object_x,x
    adc.w world_object_x_speed,x
    sta.w world_object_x,x
    clc
    lda.w world_object_y_fraction,x
    adc.w world_object_y_speed_fraction,x
    sta.w world_object_y_fraction,x
    lda.w world_object_y,x
    adc.w world_object_y_speed,x
    sta.w world_object_y,x
    rts

; The jump table of WorldPictureScript.
    %at($C20E4A, $C20E4A)
WorldPictureCommand:
    dw lo16(WorldPictureClearField)
    dw lo16(WorldPictureCountFieldUp)
    dw lo16(WorldPictureCountFieldDown)
    dw lo16(WorldPictureGoTo)
    dw lo16(WorldPictureShow)
    dw lo16(WorldPictureWait)
    dw lo16(WorldPictureSendTiles)
    dw lo16(WorldPictureEnd)
