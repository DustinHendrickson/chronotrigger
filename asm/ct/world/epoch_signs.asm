; The seven signs round the Epoch's dial: each lights up when the needle comes to its era.

; @routine C2:7143 WorldEpochSign
; WHAT IT DOES: The object of one sign on the dial, once a frame.
; HOW: Its state picks one of five routines: place it, wait dark, light up, stay lit, go dark.
; WAITS: no.
; Entry: X, the object. Exit: carry as that routine leaves it, always clear.
    %at($C27143, $C27097)
WorldEpochSign:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldEpochSignState,x)

; @routine C2:7156 WorldEpochSignStart
; WHAT IT DOES: Puts a sign in its place on the dial.
; HOW: A table has two bytes for each era, across and down.
; WAITS: no.
; Entry: the high byte of A takes part in the index; it is 0 in the game.
; Exit: carry as the
; next routine leaves it.
    %at($C27156, $C270AA)
WorldEpochSignStart:
    ldx.b world_current_object
    txy
    inc.w world_object_state,x
    lda.b #$B0
    sta.w world_object_look,x
    stz.w world_object_tiles,x
    stz.w world_object_tiles_high,x
    lda.w world_object_tiles_above,x
    asl a
    tax
    lda.l epoch_sign_places,x
    sta.w world_object_x,y
    lda.l epoch_sign_places_down,x
    sta.w world_object_y,y
    tyx
    stz.w world_tile_kinds_bank,x
    stz.w world_trail_try,x

; @routine C2:7181 WorldEpochSignDark
; WHAT IT DOES: A dark sign waits for the needle and then begins to light up.
; HOW: Compares the era the needle rests on with its own. A table has two pictures for each era;
; the first is the lit one.
; WAITS: no.
; Entry: the high byte of A takes part in the index; it is 0 in the game.
; Exit: carry clear, the object goes on.
    %at($C27181, $C270D5)
WorldEpochSignDark:
    ldx.b world_current_object
    lda.w epoch_dial_era
    cmp.w world_object_tiles_above,x
    bne .L1
    inc.w world_object_state,x
    lda.w world_object_tiles_above,x
    asl a
    tax
    lda.l epoch_sign_pictures,x
    jsr.w WorldSetPicture
    jsr.w WorldPictureScript
.L1:
    clc
    rts

; @routine C2:719F WorldEpochSignLighting
; WHAT IT DOES: Runs the picture of a sign that lights up.
; HOW: When the picture's script says it has come to its end, the state moves on.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C2719F, $C270F3)
WorldEpochSignLighting:
    ldx.b world_current_object
    lda.w world_other_y_or_animation_wait,x
    bne .L1
    inc.w world_object_state,x
.L1:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:71AE WorldEpochSignLit
; WHAT IT DOES: A lit sign waits until the needle has left its era and then begins to go dark.
; HOW: The second picture of its era is the dark one.
; WAITS: no.
; Entry: the high byte of A takes part in the index; it is 0 in the game.
; Exit: carry clear, the object goes on.
    %at($C271AE, $C27102)
WorldEpochSignLit:
    ldx.b world_current_object
    lda.w epoch_dial_era
    cmp.w world_object_tiles_above,x
    beq .L1
    inc.w world_object_state,x
    lda.w world_object_tiles_above,x
    asl a
    tax
    lda.l epoch_sign_pictures_going_dark,x
    jsr.w WorldSetPicture
.L1:
    jsr.w WorldPictureScript
    clc
    rts

; @routine C2:71CC WorldEpochSignDarkening
; WHAT IT DOES: Runs the picture of a sign that goes dark.
; HOW: When the picture's script says it has come to its end, the sign waits for the needle again.
; WAITS: no.
; Entry: nothing. Exit: carry clear, the object goes on.
    %at($C271CC, $C27120)
WorldEpochSignDarkening:
    ldx.b world_current_object
    lda.w world_other_y_or_animation_wait,x
    bne .L1
    lda.b #$01
    sta.w world_object_state,x
.L1:
    jsr.w WorldPictureScript
    clc
    rts

; The jump table of WorldEpochSign.
    %at($C2714C, $C270A0)
WorldEpochSignState:
    dw lo16(WorldEpochSignStart)
    dw lo16(WorldEpochSignDark)
    dw lo16(WorldEpochSignLighting)
    dw lo16(WorldEpochSignLit)
    dw lo16(WorldEpochSignDarkening)
