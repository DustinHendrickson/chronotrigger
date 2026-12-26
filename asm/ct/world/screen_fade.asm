; Fading the world map's picture in and out, and dissolving it into blocks: small objects started
; by scripts.

; @routine C2:158B WorldScriptFadeOut
; WHAT IT DOES: World script command 40: starts fading the picture out.
; HOW: Starts an object that takes the frames for each step from this command.
; WAITS: no.
; Entry: the script at $58. Exit: a, 2 bytes on; x and carry as starting an object leaves
; them; zero clear.
    %at($C2158B, $C2158B)
WorldScriptFadeOut:
    sep #$20
    ldx.w #lo16(WorldFadeOutRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0002
    rts

; @routine C2:1599 WorldScriptFadeIn
; WHAT IT DOES: World script command 41: starts fading the picture in.
; HOW: Starts an object that takes the frames for each step from this command.
; WAITS: no.
; Entry: the script at $58. Exit: a, 2 bytes on; x and carry as starting an object leaves
; them; zero clear.
    %at($C21599, $C21599)
WorldScriptFadeIn:
    sep #$20
    ldx.w #lo16(WorldFadeInRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0002
    rts

; @routine C2:15A7 WorldScriptIntoBlocks
; WHAT IT DOES: World script command 42: starts dissolving the picture into blocks.
; HOW: Starts an object that takes the layers and the frames for each step from this command.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves
; them; zero clear.
    %at($C215A7, $C215A7)
WorldScriptIntoBlocks:
    sep #$20
    ldx.w #lo16(WorldIntoBlocksRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0003
    rts

; @routine C2:15B5 WorldScriptFromBlocks
; WHAT IT DOES: World script command 43: starts making the picture clear again out of blocks.
; HOW: Starts an object that takes the layers and the frames for each step from this command.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; x and carry as starting an object leaves
; them; zero clear.
    %at($C215B5, $C215B5)
WorldScriptFromBlocks:
    sep #$20
    ldx.w #lo16(WorldFromBlocksRun)
    jsr.w WorldStartObject
    rep #$20
    lda.w #$0003
    rts

; @routine C2:20A2 WorldFadeOutRun
; WHAT IT DOES: The routine of the object that fades the picture out.
; HOW: Its state picks one of two routines.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when it is over.
    %at($C220A2, $C220A2)
WorldFadeOutRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldScreenFadeOutState,x)

; @routine C2:20AF WorldFadeOutStart
; WHAT IT DOES: Starts fading out, or makes the picture dark at once.
; HOW: If the picture is fading out already this object is over. The frames for each step come
; from the script's command, at which the slot's script pointer still stands. With 0 the
; screen goes off right away; the flag for fading out then stays set, an original slip, so
; later fades do nothing until something else clears it.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C220AF, $C220AF)
WorldFadeOutStart:
    lda.w world_screen_fades
    bit.b #$02
    bne .L1
    lda.b #$02
    tsb.w world_screen_fades
    ldx.b world_current_object
    inc.w world_object_state,x
    ldy.w world_object_script,x
    sty.b world_object_tiles
    lda.w world_object_script_bank,x
    sta.b world_object_x_fraction
    ldy.w #$0001
    lda.b [world_object_tiles],y
    bne .L2
    lda.b #$80
    sta.b world_object_x_speed
    stz.b world_screen_blank
.L1:
    sec
    rts
.L2:
    sta.w world_look_y_or_script_wait,x
    stz.w world_object_frames,x

; @routine C2:20DF WorldFadeOutStep
; WHAT IT DOES: One frame of fading out: after the frames for a step the picture gets darker.
; HOW: At brightness 0 the screen is switched off and the flag for fading out cleared.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is dark.
    %at($C220DF, $C220DF)
WorldFadeOutStep:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w world_look_y_or_script_wait,x
    bcs .L1
    clc
    rts
.L1:
    stz.w world_object_frames,x
    lda.b world_screen_blank
    beq .L2
    dec.b world_screen_blank
    beq .L2
    clc
    rts
.L2:
    lda.b #$80
    sta.b world_object_x_speed
    lda.b #$02
    trb.w world_screen_fades
    sec
    rts

; @routine C2:2105 WorldFadeInRun
; WHAT IT DOES: The routine of the object that fades the picture in.
; HOW: Its state picks one of four routines.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when it is over.
    %at($C22105, $C22105)
WorldFadeInRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldScreenFadeInState,x)

; @routine C2:2116 WorldFadeInStart
; WHAT IT DOES: Starts fading in, or makes the picture fully bright at once.
; HOW: If any fade is at work this object is over, and it clears the flag for fading in even
; when that is another one's. The frames for each step come from the script's command. With 0
; the brightness is full right away and the state goes to the end. A picture that is not
; dark skips the state that switches the screen on.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C22116, $C22116)
WorldFadeInStart:
    lda.w world_screen_fades
    bne WorldFadeInEnd
    lda.b #$01
    tsb.w world_screen_fades
    ldx.b world_current_object
    ldy.w world_object_script,x
    sty.b world_object_tiles
    lda.w world_object_script_bank,x
    sta.b world_object_x_fraction
    ldy.w #$0001
    lda.b [world_object_tiles],y
    bne .L1
    stz.b world_object_x_speed
    lda.b #$0F
    sta.b world_screen_blank
    lda.b #$03
    sta.w world_object_state,x
    clc
    rts
.L1:
    sta.w world_look_y_or_script_wait,x
    inc.w world_object_state,x
    lda.b world_screen_blank
    beq .L2
    inc.w world_object_state,x
.L2:
    stz.w world_object_frames,x
    clc
    rts

; @routine C2:2152 WorldFadeInScreenOn
; WHAT IT DOES: The first step of fading in: after the frames for a step the screen is switched
; on, at the lowest brightness.
; HOW: Gives up if the picture has begun to fade out.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C22152, $C22152)
WorldFadeInScreenOn:
    lda.w world_screen_fades
    bit.b #$02
    bne WorldFadeInEnd
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w world_look_y_or_script_wait,x
    bcc .L1
    inc.w world_object_state,x
    stz.w world_object_frames,x
    stz.b world_object_x_speed
    inc.b world_screen_blank
.L1:
    clc
    rts

; @routine C2:216F WorldFadeInStep
; WHAT IT DOES: One frame of fading in: after the frames for a step the picture gets brighter.
; HOW: Gives up if the picture has begun to fade out; is over at full brightness.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C2216F, $C2216F)
WorldFadeInStep:
    lda.w world_screen_fades
    bit.b #$02
    bne WorldFadeInEnd
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w world_look_y_or_script_wait,x
    bcc .L1
    stz.w world_object_frames,x
    inc.b world_screen_blank
    lda.b world_screen_blank
    cmp.b #$0F
    beq WorldFadeInEnd
.L1:
    clc
    rts

; @routine C2:218D WorldFadeInEnd
; WHAT IT DOES: The end of fading in.
; HOW: Clears the flag for it.
; WAITS: no.
; Entry: nothing. Exit: carry set: the object is over.
    %at($C2218D, $C2218D)
WorldFadeInEnd:
    lda.b #$01
    trb.w world_screen_fades
    sec
    rts

; @routine C2:2194 WorldFromBlocksRun
; WHAT IT DOES: The routine of the object that makes the picture clear again out of blocks.
; HOW: Its state picks one of two routines.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C22194, $C22194)
WorldFromBlocksRun:
    rep #$20
    ldx.b world_current_object
    lda.w world_object_state,x
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldFromBlocksState,x)

; @routine C2:21A7 WorldFromBlocksStart
; WHAT IT DOES: Starts shrinking the blocks of the picture, or takes them away at once.
; HOW: The script's command holds the layers and the frames for each step, 0 for at once.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C221A7, $C221A7)
WorldFromBlocksStart:
    ldx.b world_current_object
    lda.w world_object_script,x
    sta.b world_object_tiles
    sep #$20
    lda.w world_object_script_bank,x
    sta.b world_object_x_fraction
    inc.w world_object_state,x
    ldy.w #$0001
    lda.b world_mosaic
    ora.b [world_object_tiles],y
    sta.b world_mosaic
    ldy.w #$0002
    lda.b [world_object_tiles],y
    bne .L1
    lda.b world_mosaic
    and.b #$0F
    sta.b world_mosaic
    sec
    rts
.L1:
    sta.w world_look_y_or_script_wait,x
    stz.w world_object_frames,x

; @routine C2:21D6 WorldFromBlocksStep
; WHAT IT DOES: One frame of the picture getting clear: after the frames for a step the blocks
; shrink by a pixel.
; HOW: Takes 1 from the high half of the mosaic register's copy, until it is 0.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when the picture is clear.
    %at($C221D6, $C221D6)
WorldFromBlocksStep:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w world_look_y_or_script_wait,x
    bcs .L1
    clc
    rts
.L1:
    stz.w world_object_frames,x
    lda.b world_mosaic
    and.b #$F0
    beq .L2
    lda.b world_mosaic
    sec
    sbc.b #$10
    sta.b world_mosaic
    clc
    rts
.L2:
    sec
    rts

; @routine C2:21F8 WorldIntoBlocksRun
; WHAT IT DOES: The routine of the object that dissolves the picture into blocks.
; HOW: Its state picks one of two routines.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry set when it is over.
    %at($C221F8, $C221F8)
WorldIntoBlocksRun:
    rep #$20
    lda.w world_object_state,x
    and.w #$00FF
    asl a
    tax
    jmp.w (WorldIntoBlocksState,x)

; @routine C2:2209 WorldIntoBlocksStart
; WHAT IT DOES: Starts dissolving the picture into blocks, or does it at once.
; HOW: The script's command holds the layers and the frames for each step, 0 for at once.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when it is over.
    %at($C22209, $C22209)
WorldIntoBlocksStart:
    ldx.b world_current_object
    lda.w world_object_script,x
    sta.b world_object_tiles
    sep #$20
    lda.w world_object_script_bank,x
    sta.b world_object_x_fraction
    inc.w world_object_state,x
    ldy.w #$0001
    lda.b world_mosaic
    ora.b [world_object_tiles],y
    sta.b world_mosaic
    ldy.w #$0002
    lda.b [world_object_tiles],y
    bne .L1
    lda.b world_mosaic
    ora.b #$F0
    sta.b world_mosaic
    sec
    rts
.L1:
    sta.w world_look_y_or_script_wait,x
    stz.w world_object_frames,x

; @routine C2:2238 WorldIntoBlocksStep
; WHAT IT DOES: One frame of the picture dissolving: after the frames for a step the blocks
; grow by a pixel.
; HOW: Adds 1 to the high half of the mosaic register's copy, until it is 15.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry set when the blocks are the largest.
    %at($C22238, $C22238)
WorldIntoBlocksStep:
    sep #$20
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.w world_look_y_or_script_wait,x
    bcs .L1
    clc
    rts
.L1:
    stz.w world_object_frames,x
    lda.b world_mosaic
    clc
    adc.b #$10
    sta.b world_mosaic
    and.b #$F0
    cmp.b #$F0
    beq .L2
    clc
    rts
.L2:
    sec
    rts

; The jump table of WorldFadeOutRun.
    %at($C220AB, $C220AB)
WorldScreenFadeOutState:
    dw lo16(WorldFadeOutStart)
    dw lo16(WorldFadeOutStep)

; The jump table of WorldFadeInRun.
    %at($C2210E, $C2210E)
WorldScreenFadeInState:
    dw lo16(WorldFadeInStart)
    dw lo16(WorldFadeInScreenOn)
    dw lo16(WorldFadeInStep)
    dw lo16(WorldFadeInEnd)

; The jump table of WorldFromBlocksRun.
    %at($C221A3, $C221A3)
WorldFromBlocksState:
    dw lo16(WorldFromBlocksStart)
    dw lo16(WorldFromBlocksStep)

; The jump table of WorldIntoBlocksRun.
    %at($C22205, $C22205)
WorldIntoBlocksState:
    dw lo16(WorldIntoBlocksStart)
    dw lo16(WorldIntoBlocksStep)
