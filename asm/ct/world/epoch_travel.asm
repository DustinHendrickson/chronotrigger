; The Epoch going to another time and coming out of it, and what its flying needs besides: its
; pictures, its music, the tiles under it, and whether another craft stands in the way.

; @routine C2:4728 WorldEpochLeaveInTime
; WHAT IT DOES: The Epoch waits for the screen for travelling through time to be left, and then does
; what was chosen there: go away to another time, or stay.
; HOW: The chosen world's number is 0 while there is none, and negative for staying: the Epoch then
; hovers again, or, without wings, stands and lets the party out. For a journey it is led away by a
; script of the world's own code bank. Some worlds are not world maps for it: two of them lead to
; a place with a fixed tile, one of these to another place for an Epoch with wings, and a third
; does so only without wings and leaves a mark in the story's flags. Anywhere else it comes out over
; the same tile.
; In that third case the original has lost the object's slot and takes the Epoch's place from
; other memory; the journey sets the place anew. After an Epoch without wings has been told to stay
; the last flag is cleared with a 16-bit write, so the byte after it is cleared too.
; WAITS: no; looks again each frame until something is chosen.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24728, $C24728)
WorldEpochLeaveInTime:
    ldx.b world_current_object
    ldy.w world_chosen_time
    bne .L1
    jmp.w .L8
.L1:
    bpl .L3
    lda.b #$10
    trb.w world_epoch_status
    lda.w world_epoch_status
    bit.b #$20
    bne .L2
    lda.b #$40
    trb.w world_epoch_status
    lda.b #$2D
    jsr.w WorldSetPicture
    lda.b #$08
    sta.w world_object_state,x
    rep #$20
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    jmp.w .L8
.L2:
    lda.b #$03
    sta.w world_object_state,x
    jmp.w .L8
.L3:
    lda.b #$07
    sta.w world_object_state,x
    stz.w world_look_y_or_script_wait,x
    lda.b #$C2
    sta.w world_object_script_bank,x
    rep #$20
    lda.w #$4AAD
    sta.w world_object_script,x
    sep #$20
    cpy.w #$01D9
    bne .L4
    ldy.w #$0807
    sty.w party_tile_x
    lda.b #$01
    sta.w party_way
    tdc
    sta.l story_byte_epoch_arrival
    bra .L8
.L4:
    cpy.w #$01F7
    bne .L6
    ldx.w #$01D8
    ldy.w #$0807
    lda.w world_epoch_status
    bit.b #$20
    beq .L5
    ldx.w #$01B0
    ldy.w #$1807
.L5:
    stx.w world_chosen_time
    sty.w party_tile_x
    lda.b #$01
    sta.w party_way
    tdc
    sta.l story_byte_epoch_arrival
    ldx.b world_current_object
    bra .L8
.L6:
    cpy.w #$01F2
    bne .L7
    lda.w world_epoch_status
    bit.b #$20
    bne .L7
    ldx.w #$00F3
    stx.w world_chosen_time
    ldx.w #$0C08
    stx.w party_tile_x
    lda.b #$01
    sta.w party_way
    tdc
    sta.l story_byte_epoch_arrival
    lda.l story_flags_epoch_arrival
    ora.b #$01
    sta.l story_flags_epoch_arrival
    bra .L8
.L7:
    rep #$20
    lda.w world_object_x,x
    lsr a
    lsr a
    lsr a
    sta.w party_tile_x
    lda.w world_object_y,x
    lsr a
    lsr a
    lsr a
    sta.w party_tile_y
    sep #$20
    lda.w world_object_way,x
    sta.w party_way
.L8:
    ldy.w world_object_x,x
    sty.w world_epoch_x
    ldy.w world_object_y,x
    sty.w world_epoch_y
    stz.w world_step_flag
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:4823 WorldEpochFollowScript
; WHAT IT DOES: A script leads the Epoch out of the world or into it.
; HOW: Runs the object's script for this frame. At its end the Epoch is no longer in time: it hovers
; and looks up the tiles below, or, without wings, stands on the ground. Its place is kept.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24823, $C24823)
WorldEpochFollowScript:
    jsr.w WorldRunScript
    bcc .L2
    lda.b #$10
    trb.w world_epoch_status
    lda.w world_epoch_status
    bit.b #$20
    bne .L1
    lda.b #$40
    trb.w world_epoch_status
    lda.b #$2D
    jsr.w WorldSetPicture
    stz.w world_object_state,x
    rep #$20
    stz.w world_object_x_speed_fraction,x
    stz.w world_object_x_speed,x
    stz.w world_object_y_speed_fraction,x
    stz.w world_object_y_speed,x
    stz.w world_object_frames,x
    jsr.w WorldPictureScript
    bra .L2
.L1:
    ldx.b world_current_object
    lda.b #$03
    sta.w world_object_state,x
    rep #$20
    lda.w world_object_x,x
    sta.b world_look_x
    lda.w world_object_y,x
    sta.b world_look_y_or_script_wait
    jsr.w WorldTilesAtPlace
    jsr.w WorldTilesBelowPlace
    jsr.w WorldPictureScript
.L2:
    rep #$20
    lda.w world_object_x,x
    sta.w world_epoch_x
    lda.w world_object_y,x
    sta.w world_epoch_y
    sep #$20
    stz.w world_step_flag
    clc
    rts

; @routine C2:4888 WorldEpochWaitExit
; WHAT IT DOES: The Epoch without wings stands with the party in it until they get off; then its
; object starts over.
; HOW: The means of travel says when the party is getting off.
; WAITS: no; looks again each frame.
; Entry: the slot of the running object in work RAM. Exit: carry clear: the object stays.
    %at($C24888, $C24888)
WorldEpochWaitExit:
    lda.w world_travel_by
    cmp.b #$05
    bne .L1
    ldx.b world_current_object
    stz.w world_object_state,x
.L1:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:48A9 WorldEpochShowWay
; WHAT IT DOES: Gives the Epoch the picture for the way it looks.
; HOW: Two lists of four, with and without wings. Scripts call it too.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: x: the slot; carry clear.
    %at($C248A9, $C248A9)
WorldEpochShowWay:
    ldx.b world_current_object
    tdc
    lda.w world_object_way,x
    tax
    lda.w world_epoch_status
    bit.b #$20
    bne .L1
    lda.l world_epoch_pictures_plain,x
    jmp.w WorldSetPicture
.L1:
    lda.l world_epoch_pictures_wings,x
    jmp.w WorldSetPicture

; @routine C2:48CD WorldEpochLeapAhead
; WHAT IT DOES: A script's own step: the object is put 512 pixels further on the way it flies, left
; or right.
; HOW: The sign of the speed across gives the side; the place is then brought back onto the map.
; WAITS: no.
; Entry: the slot of the running object in work RAM. Exit: x: the slot; carry as the map's edge left
; it.
    %at($C248CD, $C248CD)
WorldEpochLeapAhead:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_x_speed,x
    bmi .L1
    lda.w #$0200
    bra .L2
.L1:
    lda.w #$FE00
.L2:
    clc
    adc.w world_object_x,x
    sta.w world_object_x,x
    jmp.w WorldWrapPlace

; @routine C2:48E8 WorldEpochIsHere
; WHAT IT DOES: Says whether the Epoch stands where something else wants to come down.
; HOW: The Epoch must be in the game and in this very world. Its box, 8 pixels to all sides, is then
; tested against the other's.
; WAITS: no.
; Entry: the other's place and box at the scratch places. Exit: carry set if they touch.
    %at($C248E8, $C248E8)
WorldEpochIsHere:
    sep #$20
    lda.w world_epoch_status
    bpl .L1
    ldx.w place_number
    and.b #$FF
    cpx.w world_of_epoch
    bne .L1
    ldx.w world_epoch_x
    stx.b world_other_x
    ldx.w world_epoch_y
    stx.b world_other_y_or_animation_wait
    ldx.w #$4946
    stx.b world_tile_kinds_pointer
    lda.b #$C2
    sta.b world_tile_kinds_bank
    rep #$20
    jsr.w WorldThingsTouch
    bcc .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:4917 WorldDactylsAreHere
; WHAT IT DOES: Says whether the Dactyls stand where something else wants to come down.
; HOW: The party must have them, and this must be their world. The box of the first, 8 pixels to all
; sides, is then tested against the other's.
; WAITS: no.
; Entry: the other's place and box at the scratch places. Exit: carry set if they touch.
    %at($C24917, $C24917)
WorldDactylsAreHere:
    sep #$20
    lda.w world_dactyl_status
    bpl .L1
    ldx.w place_number
    and.b #$FF
    cpx.w #$01F3
    bne .L1
    ldx.w world_dactyl_x
    stx.b world_other_x
    ldx.w world_dactyl_y
    stx.b world_other_y_or_animation_wait
    ldx.w #$494E
    stx.b world_tile_kinds_pointer
    lda.b #$C2
    sta.b world_tile_kinds_bank
    rep #$20
    jsr.w WorldThingsTouch
    bcc .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:4A2A WorldEpochMusic
; WHAT IT DOES: The Epoch's music starts.
; HOW: Writes a full order for the sound program: play, the song, volume, balance. If the order is
; taken, the song is noted as the world's. The Epoch with and without wings had room for two
; songs here, but both are the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C24A2A, $C24A2A)
WorldEpochMusic:
    lda.b #$10
    sta.w world_sound_order
    lda.b #$FF
    sta.w world_sound_order_volume
    lda.b #$80
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    lda.w world_epoch_status
    bit.b #$20
    bne .L1
    lda.b #$13
    bra .L2
.L1:
    lda.b #$13
.L2:
    sta.w world_sound_order_song
    jsr.w WorldOrderSound
    bcs .L3
    lda.w world_sound_order_song
    sta.w world_song
.L3:
    rts

; @routine C2:4A58 WorldTilesBelowPlace
; WHAT IT DOES: Looks up what two more tiles are like, in the row below a place: a craft needs a
; larger free space for landing than a walker needs for walking.
; HOW: The place is in tiles already. The tiles are the column before it and its own, wrapped at the
; map's edges; their properties go into two bytes of the object.
; WAITS: no.
; Entry: the place in tiles, x and y, at two scratch words. Exit: the slot.
    %at($C24A58, $C24A58)
WorldTilesBelowPlace:
    sep #$20
    ldy.w #$5800
    sty.b world_object_tiles
    lda.b #$7E
    sta.b world_object_x_fraction
    ldy.w #$7000
    sty.b world_tile_kinds_pointer
    lda.b #$7E
    sta.b world_tile_kinds_bank
    rep #$20
    lda.b world_look_x
    dec a
    bpl .L1
    lda.w #$00BF
.L1:
    sta.b world_argument_1
    lda.b world_look_y_or_script_wait
    inc a
    and.w #$007F
    sta.b world_look_y_or_script_wait
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_object_x_distance_or_tiles,x
    lda.b world_look_x
    sta.b world_argument_1
    lda.b world_look_y_or_script_wait
    sta.b world_argument_2
    jsr.w WorldReadGround
    ldx.b world_current_object
    sta.w world_matrix_b_high,x
    rts
