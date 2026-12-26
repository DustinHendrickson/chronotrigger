; An object of the world map that sends a large block of tiles to video memory, a part each frame.

; @routine C2:10BF WorldScriptUpload
; WHAT IT DOES: World script command 3: starts sending a block of tiles to video memory.
; HOW: An object is started that takes the command's data from the script itself.
; WAITS: no.
; Entry: the script at $58. Exit: a, 10 bytes on; x and carry as starting an object leaves
; them; zero clear.
    %at($C210BF, $C210BF)
WorldScriptUpload:
    sep #$20
    ldx.w #lo16(WorldUploadRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$000A
    rts

; @routine C2:1CF5 WorldUploadRun
; WHAT IT DOES: The routine of the object that sends tiles: first the data, then the parts.
; HOW: Its state picks one of two routines.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when everything is sent.
    %at($C21CF5, $C21CF5)
WorldUploadRun:
    rep #$20
    lda.w world_object_state,x
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldTileUploadState,x)

; @routine C2:1D06 WorldUploadStart
; WHAT IT DOES: Takes the data of the upload from the script command, and sends the first part.
; HOW: The object was made with its maker's script pointer, which still stands at the command:
; source (3 bytes), place in video memory, tiles a frame, tiles in all. With 0 tiles a
; frame everything goes at once.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when everything is sent.
    %at($C21D06, $C21D06)
WorldUploadStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.w world_object_script,x
    sta.b world_object_tiles
    sep #$20
    lda.w world_object_script_bank,x
    sta.b world_object_x_fraction
    ldy.w #$0003
    lda.b [world_object_tiles],y
    sta.w world_object_animation_bank,x
    rep #$20
    ldy.w #$0001
    lda.b [world_object_tiles],y
    sta.w world_object_animation,x
    ldy.w #$0004
    lda.b [world_object_tiles],y
    sta.w world_other_y_or_animation_wait,x
    ldy.w #$0006
    lda.b [world_object_tiles],y
    sta.w world_object_x_fraction,x
    ldy.w #$0008
    lda.b [world_object_tiles],y
    sta.w world_object_x,x
    lda.w world_object_x_fraction,x
    bne WorldUploadPart
    lda.w world_object_x,x
    sta.w world_object_x_fraction,x

; @routine C2:1D4C WorldUploadPart
; WHAT IT DOES: Puts the next part of the tiles into the list for the vertical blank.
; HOW: A tile is 32 bytes, 16 words of video memory. Source, place and what is left move on.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when this was the last part.
    %at($C21D4C, $C21D4C)
WorldUploadPart:
    ldx.b world_current_object
    lda.w world_object_x_fraction,x
    cmp.w world_object_x,x
    bcc .L1
    lda.w world_object_x,x
.L1:
    sta.b world_look_x
    txy
    lda.b world_transfers_end
    and.w #$00FF
    tax
    sep #$20
    inc.b world_transfers_being_listed
    lda.w world_object_animation_bank,y
    sta.b world_transfers+2,x
    lda.b #$80
    sta.b world_transfers+7,x
    rep #$20
    lda.w world_object_animation,y
    sta.b world_transfers,x
    lda.w world_other_y_or_animation_wait,y
    sta.b world_transfers+3,x
    lda.b world_look_x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b world_transfers+5,x
    sta.b world_look_y_or_script_wait
    sep #$20
    txa
    clc
    adc.b #$08
    sta.b world_transfers_end
    stz.b world_transfers_being_listed
    tyx
    rep #$20
    lda.w world_object_x,x
    sec
    sbc.b world_look_x
    beq .L2
    sta.w world_object_x,x
    lda.b world_look_y_or_script_wait
    clc
    adc.w world_object_animation,x
    sta.w world_object_animation,x
    lda.b world_look_y_or_script_wait
    lsr a
    clc
    adc.w world_other_y_or_animation_wait,x
    sta.w world_other_y_or_animation_wait,x
    clc
    rts
.L2:
    sec
    rts

; The jump table of WorldUploadRun.
    %at($C21D02, $C21D02)
WorldTileUploadState:
    dw lo16(WorldUploadStart)
    dw lo16(WorldUploadPart)
