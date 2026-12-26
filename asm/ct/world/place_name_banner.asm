; The name of a place on the world map: a line of text in letters of their own widths, made of
; eight sprites, that hangs over the leader or under the Epoch.

; @routine C2:5628 WorldPlaceNameRun
; WHAT IT DOES: The object of the place's name, once a frame.
; HOW: The object's state picks the handler: start, wait for a name, draw the letters, show.
; WAITS: no.
; Entry: x: the object's slot. Exit: carry clear: the object stays.
    %at($C25628, $C25628)
WorldPlaceNameRun:
    rep #$20
    lda.w world_object_state,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    jmp.w (WorldPlaceNameState,x)

; @routine C2:563F WorldPlaceNameStart
; WHAT IT DOES: Sets the object of the place's name up.
; HOW: Sets the sprite's attributes and gives it a picture of eight sprites that is built in work
; RAM, because how many are shown can change. Goes straight on to waiting for a name.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C2563F, $C2563F)
WorldPlaceNameStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    stz.w world_object_tiles,x
    stz.w world_object_tiles_high,x
    jsr.w WorldPlaceNameBuildPicture
    rep #$20
    ldx.b world_current_object
    lda.w #$8600
    sta.w world_object_animation,x
    sep #$20
    lda.b #$7E
    sta.w world_object_animation_bank,x

; @routine C2:5663 WorldPlaceNameWait
; WHAT IT DOES: Waits until there is a name to show, and has its text begun.
; HOW: The name's number, the list of names, the way of drawing and the room for the letters are given
; to the text program. The first letter is drawn at once.
; WAITS: no; looks again each frame.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25663, $C25663)
WorldPlaceNameWait:
    lda.w world_place_name
    bne .L1
    clc
    rts
.L1:
    ldx.b world_current_object
    inc.w world_object_state,x
    stz.w world_other_y_or_animation_wait,x
    lda.w world_place_name
    sta.w text_number
    rep #$10
    ldx.w #$F400
    stx.w text_list_pointer
    lda.b #$C6
    sta.w text_list_bank
    lda.b #$02
    sta.w text_manner
    ldx.w #$8621
    stx.w text_letters_pointer
    lda.b #$7E
    sta.w text_letters_pointer_bank
    jsl TextStart

; @routine C2:5699 WorldPlaceNameDraw
; WHAT IT DOES: Draws one letter of the name a frame, and at the end asks for the picture to be sent.
; HOW: The text program says when it has more to come. The finished letters are two rows of 384 bytes;
; both are put on the list of what the next vertical blank sends to video memory. The list is
; marked as being written meanwhile. Shows the name in the same frame.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C25699, $C25699)
WorldPlaceNameDraw:
    lda.b #$01
    sta.w text_letters_per_call
    jsl TextStep
    lda.w text_stop
    cmp.b #$10
    bne .L1
    clc
    rts
.L1:
    ldx.b world_current_object
    inc.w world_object_state,x
    sep #$30
    inc.w world_transfers_being_listed
    ldx.w world_transfers_end
    lda.b #$7E
    sta.w world_transfers+2,x
    sta.w world_transfers+10,x
    lda.b #$80
    sta.w world_transfers+7,x
    sta.w world_transfers+15,x
    rep #$20
    lda.w #$8621
    sta.w world_transfers,x
    lda.w #$8821
    sta.w world_transfers+8,x
    lda.w #$1E00
    sta.w world_transfers+3,x
    lda.w #$1F00
    sta.w world_transfers+11,x
    lda.w #$0180
    sta.w world_transfers+5,x
    sta.w world_transfers+13,x
    sep #$20
    txa
    clc
    adc.b #$10
    sta.w world_transfers_end
    stz.w world_transfers_being_listed
    rep #$10

; @routine C2:56F9 WorldPlaceNameShow
; WHAT IT DOES: Shows the name, centred over the leader or 64 pixels below the Epoch.
; HOW: When there is no name any more, or it is to be drawn anew, the letters are cleared and the
; object waits again. While the Epoch goes through time nothing is shown. The American version
; always shows six sprites and moves the name left by half the width the letters came to. The
; Japanese one, whose letters are all as wide, takes the number of sprites and the way to the left
; from two lists by the number of letters.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C256F9, $C256F9)
WorldPlaceNameShow:
    sep #$20
    ldx.b world_current_object
    lda.w world_place_name
    bne .L1
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldPlaceNameClear
    bra .L2
.L1:
    lda.w world_place_name_again
    beq .L2
    lda.b #$01
    sta.w world_object_state,x
    stz.w world_place_name_again
    jsr.w WorldPlaceNameClear
    clc
    rts
.L2:
    lda.w world_epoch_status
    bit.b #$10
    bne .L6
    rep #$20
    ldx.b world_current_object
    lda.w world_travel_by
    and.w #$00FF
    cmp.w #$0002
    beq .L3
    lda.w world_walker_places
    sta.w world_object_x,x
    lda.w world_walker_places+2
    sta.w world_object_y,x
    bra .L4
.L3:
    lda.w world_epoch_x
    sta.w world_object_x,x
    lda.w world_epoch_y
    clc
    adc.w #$0040
    sta.w world_object_y,x
.L4:
    sep #$30
if !JP == 0
    lda.b #$06
else
    ldx.w text_letters_in_line
    lda.l world_place_name_sprites,x
endif
    sta.l world_place_name_picture+4
if !JP
    lda.l world_place_name_offsets,x
endif
    rep #$30
if !JP == 0
    lda.w text_pixel_x
endif
    and.w #$00FF
if !JP == 0
    lsr a
    eor.w #$FFFF
    inc a
else
    bit.w #$0080
    beq .L5
    ora.w #$FF00
endif
.L5:
    ldx.b world_current_object
    clc
    adc.w world_object_x,x
    sta.w world_object_x,x
    jsr.w WorldPictureScript
.L6:
    clc
    rts

; @routine C2:5775 WorldPlaceNameBuildPicture
; WHAT IT DOES: Lays the picture of the place's name in work RAM: how eight sprites side by side make a
; line.
; HOW: Copies 4 bytes of an animation script and the 25 bytes of the picture it shows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25775, $C2577E)
WorldPlaceNameBuildPicture:
    rep #$20
    lda.l world_place_name_picture_source
    sta.l world_place_name_picture
    lda.l world_place_name_picture_source+2
    sta.l world_place_name_picture+2
    phb
    ldx.w #ver($57C6,$57CF)
    ldy.w #$8604
    lda.w #$0018
    mvn $7E,$C2
    plb
    sep #$20
    rts

; @routine C2:5798 WorldPlaceNameClear
; WHAT IT DOES: Clears the room the letters of a place's name are drawn in.
; HOW: Writes a zero word and copies it along, 1024 bytes in all.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25798, $C257A1)
WorldPlaceNameClear:
    rep #$20
    phb
    tdc
    sta.l world_place_name_letters
    ldx.w #$8621
    ldy.w #$8622
    lda.w #$03FE
    mvn $7E,$7E
    plb
    sep #$20
    rts

; The jump table of WorldPlaceNameRun.
    %at($C25637, $C25637)
WorldPlaceNameState:
    dw lo16(WorldPlaceNameStart)
    dw lo16(WorldPlaceNameWait)
    dw lo16(WorldPlaceNameDraw)
    dw lo16(WorldPlaceNameShow)
