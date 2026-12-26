; A picture that turns and grows over moving stars, and what other scenes use of it: the picture's matrix and
; the stars.

; @routine 7E:53BB SceneTurningPictureSetUp
; WHAT IT DOES: Sets up the scene with a picture that turns and grows over moving stars: pictures, map,
; colours, object scripts, stars and the screen's layers.
; HOW: The large picture's dots are unpacked, split two to a byte and sent to the picture memory's high
; bytes; its map goes to the low bytes. The object scripts run once before the first picture is shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E53BB, $7E53BB)
SceneTurningPictureSetUp:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$0000
    stx.w VMADDL
    stz.w unpack_target_high+1
    ldx.w #$0C00
    stx.w unpack_target
    ldx.w #$002D
    jsr.w SceneUnpack
    ldy.w unpacked_size
    rep #$20
    tya
    asl a
    sta.w unpacked_size
    sep #$20
    jsr.w SceneSpreadPoints
    lda.b #$7F
    sta.w unpack_target_high+1
    ldx.w #$0200
    stx.w unpack_target
    stz.w scene_scratch
    lda.b #$19
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    stz.w unpack_target_high+1
    stz.b scene_scratch+1
    lda.b #$60
    sta.b scene_scratch
    ldy.w #$0C00
    ldx.w #$003F
    jsr.w SceneCopyPiece
    lda.b #$7F
    sta.w unpack_target_high+1
    ldx.w #$0200
    stx.w unpack_target
    ldx.w #$0042
    jsr.w SceneUnpack
    ldx.w #$4000
    stx.w VMADDL
    jsr.w SceneSendByTileList
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    ldx.w #$4600
    stx.w VMADDL
    ldx.w #$0033
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$0030
    jsr.w SceneUnpack
    jsl SceneSpaceTiles
    tdc
    sta.w VMAIN
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$2200
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0380
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$3C80
    jsr.w SceneClearVideoLowBytes
    stz.w unpack_target_high+1
    stz.b scene_scratch+1
    lda.b #$20
    sta.b scene_scratch
    ldy.w #$2200
    ldx.w #$003C
    jsr.w SceneCopyPiece
    asl.b scene_scratch
    ldy.w #$2300
    ldx.w #$0036
    jsr.w SceneCopyPiece
    tdc
    sta.l shown_palettes
    sta.l shown_palettes+1
    rep #$20
    lda.w #$552A
    sta.w object_a_script
    lda.w #$5568
    sta.w object_b_script
    ldx.w #$0010
    stx.w TM
    phb
    jsr.w SceneObjectA
    plb
    sep #$20
    pea.w $0000
    pld
    jsr.w SceneStarsScatter
    lda.b #$07
    sta.w BGMODE
    lda.b #$80
    sta.w M7SEL
    ldx.w #$0606
    stx.w scene_fade_frames
    ldx.w #$6460
    stx.w BG1SC
    lda.b #$68
    sta.w BG3SC
    lda.b #$55
    sta.w BG12NBA
    sta.w BG34NBA
    lda.b #$02
    sta.w CGWSEL
    rts

; @routine 7E:54EA SceneSendByTileList
; WHAT IT DOES: Sends 96 sprite tiles to the picture memory in the order of a list.
; HOW: Each byte of the list is a tile's number; its 32 bytes go out as 16 words. The count is kept at the
; end of work RAM.
; WAITS: no.
; Entry: the tiles unpacked, the list in place, the picture memory's address set. Exit: nothing.
    %ram_at($7E54EA, $7E54EA)
SceneSendByTileList:
    ldx.w #$0C00
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    pea.w $007F
    plb
    ldx.w #$0060
    stx.w tiles_to_send
    rep #$20
    lda.w #$2100
    tcd
.L1:
    lda.b WMDATA
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    ldy.w #$0010
.L2:
    lda.w scene_unpack_buffer,x
    sta.b VMDATAL
    inx
    inx
    dey
    bne .L2
    dec.w tiles_to_send
    bne .L1
    lda.w #$0000
    tcd
    sep #$20
    plb
    rts

; @routine 7E:55F9 SceneStarsQuicken
; WHAT IT DOES: A frame task: a number of the stars' object script grows by two.
; HOW: Adds to the object's sixth word.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E55F9, $7E55F9)
SceneStarsQuicken:
    lda.w object_b_growing_or_flyer_angle
    clc
    adc.w #$0002
    sta.w object_b_growing_or_flyer_angle
    rts

; @routine 7E:5640 ScenePictureNextScript
; WHAT IT DOES: Called by the stars' object script: starts the picture's next script, and puts all stars
; behind it.
; HOW: The branch that picks a star's priority is written over, so that it always goes on to the low one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5640, $7E5640)
ScenePictureNextScript:
    lda.w #$0080
    sta.w star_priority_opcode
    lda.w #$5604
    sta.w object_a_script
    rts

; @routine 7E:564D ScenePictureLastScript
; WHAT IT DOES: Called by the stars' object script: starts the picture's last script.
; HOW: Sets the place the other object's script goes on from.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E564D, $7E564D)
ScenePictureLastScript:
    lda.w #$5635
    sta.w object_a_script
    rts

; @routine 7E:5654 ScenePictureShow
; WHAT IT DOES: Puts the turning picture on the screen as it was worked out: its turn and size, its centre
; and its place.
; HOW: The four numbers of the matrix, the two of the centre and the two scrolls go out a byte at a time.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5654, $7E5654)
ScenePictureShow:
    pea.w $0A00
    pld
    lda.b matrix_a_or_phase
    sta.w M7A
    lda.b matrix_a_or_phase+1
    sta.w M7A
    lda.b matrix_b_or_line_step
    sta.w M7B
    lda.b matrix_b_or_line_step+1
    sta.w M7B
    lda.b matrix_c_or_turn_added
    sta.w M7C
    lda.b matrix_c_or_turn_added+1
    sta.w M7C
    lda.b matrix_d
    sta.w M7D
    lda.b matrix_d+1
    sta.w M7D
    lda.b view_centre_x
    sta.w M7X
    lda.b view_centre_x+1
    sta.w M7X
    lda.b view_centre_y
    sta.w M7Y
    lda.b view_centre_y+1
    sta.w M7Y
    lda.b view_scroll_x
    sta.w BG1HOFS
    lda.b view_scroll_x+1
    sta.w BG1HOFS
    lda.b view_scroll_y
    sta.w BG1VOFS
    lda.b view_scroll_y+1
    sta.w BG1VOFS
    rts

; @routine 7E:56A9 ScenePictureTurn
; WHAT IT DOES: Turns the picture on by one frame's step and works out its matrix.
; HOW: The step is 22, or 23 with the carry it is entered with; a full turn is 1024.
; WAITS: no.
; Entry: c the carry. Exit: nothing.
    %ram_at($7E56A9, $7E56A9)
ScenePictureTurn:
    lda.w #$0A00
    tcd
    lda.b view_angle
    adc.w #$0016
    sta.b view_angle

; @routine 7E:56B4 ScenePictureMatrix
; WHAT IT DOES: Works out the turning picture's matrix from its angle and its size.
; HOW: The cosine times the size is the first and the last number, the sine times the size the second, and
; the third is its opposite.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E56B4, $7E56B4)
ScenePictureMatrix:
    lda.b view_angle
    jsr.w SceneCosine
    jsr.w ScenePictureScale
    sta.b matrix_a_or_phase
    sta.b matrix_d
    lda.b view_angle
    jsr.w SceneSine
    jsr.w ScenePictureScale
    sta.b matrix_b_or_line_step
    eor.w #$FFFF
    inc a
    sta.b matrix_c_or_turn_added
    rts

; @routine 7E:56D1 ScenePictureScale
; WHAT IT DOES: Multiplies a sine or cosine by the turning picture's size.
; HOW: The product is made without sign and gets the sign back; its two middle bytes are the result.
; WAITS: no.
; Entry: part the number, n true when it is negative. Exit: the product.
    %ram_at($7E56D1, $7E56D1)
ScenePictureScale:
    php
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b object_a_scratch
    lda.b view_size
    sta.b object_a_scratch+2
    jsr.w SceneMultiply
    lda.b object_a_scratch+5
    plp
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    rts

; @routine 7E:56EB ScenePictureSprites
; WHAT IT DOES: A frame task: draws a fixed group of large sprites at the left edge, line 112.
; HOW: Hands their description to the sprite routine.
; WAITS: no.
; Entry: nothing. Exit: the next free place in the sprite list.
    %ram_at($7E56EB, $7E56EB)
ScenePictureSprites:
    lda.w #$0000
    sta.b sprite_offset_x
    lda.w #$0070
    sta.b sprite_offset_y
    lda.w #$56FD
    jsl SceneDrawLargeParts
    rts

; @routine 7E:576A SceneCopy32
; WHAT IT DOES: Copies 32 bytes inside the program's bank. Nothing is known to call it.
; HOW: One block move.
; WAITS: no.
; Entry: from and to, places in the bank. Exit: nothing.
    %ram_at($7E576A, $7E576A)
SceneCopy32:
    phb
    php
    rep #$20
    lda.w #$001F
    mvn $7E,$7E
    plp
    plb
    rts

; @routine 7E:5777 SceneStarsScatter
; WHAT IT DOES: Gives all 128 stars a place in space by chance.
; HOW: Two random bytes across and down, and one of 0 to 127 for the depth.
; WAITS: no.
; Entry: a and c go into the first random number. Exit: nothing.
    %ram_at($7E5777, $7E5777)
SceneStarsScatter:
    ldx.w #$0000
.L1:
    jsr.w SceneRandom
    sta.w scene_buffer_one,x
    jsr.w SceneRandom
    sta.w scene_buffer_one+1,x
    jsr.w SceneRandom
    and.b #$7F
    sta.w star_depths,x
    stx.w scene_scratch+2
    inx
    inx
    inx
    inx
    cpx.w #$0200
    bne .L1
    rts

; @routine 7E:579B SceneStarsMove
; WHAT IT DOES: A frame task: flies all stars on and draws them, each a sprite.
; HOW: The stars' object holds how fast they move in depth, across and down. One that leaves the depth range
; at either end gets a new place by chance. Across and down are divided by the depth; one of 16 pictures goes
; by the depth, and nearer stars have a higher priority, unless the branch for that has been written over.
; Carries run from sum to sum.
; WAITS: only as long as the divider needs.
; Entry: x and c go into the first random number and sum. Exit: the end of the stars in the sprite list.
    %ram_at($7E579B, $7E579B)
SceneStarsMove:
    sep #$20
    ldy.b sprite_list_next
.L1:
    lda.w object_b_work_00
    bmi .L2
    adc.w star_depths,y
    cmp.b #$7F
    bmi .L4
    bra .L3
.L2:
    adc.w star_depths,y
    bpl .L4
.L3:
    pha
    jsr.w SceneRandom
    sta.w scene_buffer_one,y
    jsr.w SceneRandom
    sta.w scene_buffer_one+1,y
    pla
.L4:
    and.b #$7F
    sta.w star_depths,y
    adc.b #$80
    sta.b scene_work_44
    lda.w object_b_work_02
    adc.w scene_buffer_one,y
    sta.w scene_buffer_one,y
    lda.w object_b_work_04
    adc.w scene_buffer_one+1,y
    sta.w scene_buffer_one+1,y
    lda.w scene_buffer_one,y
    php
    rep #$20
    xba
    and.w #$FF00
    bpl .L5
    eor.w #$FFFF
    inc a
.L5:
    sta.w WRDIVL
    sep #$20
    lda.b scene_work_44
    sta.w WRDIVB
    lsr a
    lsr a
    lsr a
    and.b #$0F
    clc
    adc.b #$60
    sta.w sprite_table+2,y
    lda.w RDDIVL
    lsr a
    plp
    bpl .L6
    eor.b #$FF
    inc a
.L6:
    adc.b #$80
    sta.w sprite_table,y
    lda.w scene_buffer_one+1,y
    php
    rep #$20
    xba
    and.w #$FF00
    bpl .L7
    eor.w #$FFFF
    inc a
.L7:
    sta.w WRDIVL
    sep #$20
    lda.b scene_work_44
    sta.w WRDIVB
    lda.w sprite_table+2,y
    cmp.b #$68
    bmi .L8
    lda.b #$02
    bra .L9
.L8:
    lda.b #$32
.L9:
    sta.w sprite_table+3,y
    lda.w RDDIVL
    lsr a
    plp
    bpl .L10
    eor.b #$FF
    inc a
.L10:
    adc.b #$70
    sta.w sprite_table+1,y
    iny
    iny
    iny
    iny
    cpy.w #$0200
    beq .L11
    jmp.w .L1
.L11:
    rts

; @routine 7E:5855 SceneStarsSteer
; WHAT IT DOES: A frame task: turns the direction the stars fly in into their speeds inward and across.
; HOW: The sine and the cosine of the stars' angle over 32. The shift takes no care of the sign, but only the
; low bytes are used after.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E5855, $7E5855)
SceneStarsSteer:
    pea.w $0B00
    pld
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneSine
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b object_b_work_02
    lda.b object_b_growing_or_flyer_angle
    jsr.w SceneCosine
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b object_b_work_00
    rts
