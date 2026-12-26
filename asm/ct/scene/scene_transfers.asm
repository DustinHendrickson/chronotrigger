; What the scenes send in the vertical blank: sprites, colours, pictures, and the setting up of line
; transfers.

; @routine 7E:36CC SceneSetLineTransfers
; WHAT IT DOES: Sets up the line transfers of a scene.
; HOW: Goes through a list in the program: five bytes for each channel from the first on, the way, the
; register, the table's address and bank; the bank serves for the table's pointers too. A way of $FF ends it.
; WAITS: no.
; Entry: list where it lies in bank $7E. Exit: where it ended.
    %ram_at($7E36CC, $7E36CC)
SceneSetLineTransfers:
    phd
    pea.w $4300
    pld
    pea.w $007E
    plb
    rep #$20
    ldx.w #$0000
.L1:
    lda.w scene_over_or_bank_start,y
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    lda.w scene_over_or_bank_start,y
    sta.b DMAP0,x
    lda.w pad_buttons,y
    sta.b A1T0L,x
    lda.w pad_buttons_put_aside,y
    sta.b A1B0,x
    sta.b DASB0,x
    txa
    clc
    adc.w #$0010
    tax
    tya
    clc
    adc.w #$0005
    tay
    bra .L1
.L2:
    sep #$20
    plb
    pld
    rts

; @routine 7E:380B SceneSendSprites
; WHAT IT DOES: A blank task: sends the sprite table and starts a new one.
; HOW: Finishes the last byte of the high table first. After the transfer the sprite that goes in front is
; set, and the places for the next frame's first sprite.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E380B, $7E380B)
SceneSendSprites:
    jsr.w SceneFinishHighTable
    ldx.w #$0000
    stx.w OAMADDL
    stz.w A1B7
    ldx.w #$0400
    stx.w DMAP7
    ldx.w #$0700
    stx.w A1T7L
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.b #$80
    sta.w OAMADDH
    lda.b front_sprite
    sta.w OAMADDL
    ldx.w #$0000
    stx.b sprite_list_next
    ldx.w #$0900
    stx.b sprite_bits_next
    rts

; @routine 7E:3843 SceneHideSprites
; WHAT IT DOES: A blank task: puts every sprite of the table in work RAM below the screen.
; HOW: Makes the matrix product $E0 and lets a transfer write its low byte 512 times, so that column, tile
; and attributes are $E0 too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E3843, $7E3843)
SceneHideSprites:
    lda.b #$01
    sta.w M7A
    stz.w M7A
    lda.b #$E0
    sta.w M7B
    stz.w A1B7
    lda.b #$34
    sta.w BBAD7
    ldx.w #$0700
    stx.w A1T7L
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w DMAP7
    sta.w MDMAEN
    stz.w M7B
    rts

; @routine 7E:3870 SceneFinishHighTable
; WHAT IT DOES: Finishes the last byte of the sprites' high table, which the sprites drawn may have filled in
; part.
; HOW: The bits come in from above two at a time; for each sprite missing of the four a pair is shifted in
; that puts the sprite beyond the left rim.
; WAITS: no.
; Entry: the places in both tables in work RAM. Exit: 4, carry set.
    %ram_at($7E3870, $7E3870)
SceneFinishHighTable:
    tdc
    xba
    sep #$20
    lda.b sprite_list_next
    lsr a
    lsr a
    and.b #$03
    tax
    lda.b (sprite_bits_next)
.L1:
    cpx.w #$0004
    beq .L2
    inx
    sec
    ror a
    lsr a
    bra .L1
.L2:
    sta.b (sprite_bits_next)
    rts

; @routine 7E:388B SceneSendColours
; WHAT IT DOES: A blank task: sends all 256 colours.
; HOW: One transfer.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E388B, $7E388B)
SceneSendColours:
    lda.b #$00
    sta.w DMAP7
    sta.w CGADD
    lda.b #$7E
    sta.w A1B7
    lda.b #$22
    sta.w BBAD7
    ldx.w #$2200
    stx.w A1T7L
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine 7E:38C3 SceneSendGiven
; WHAT IT DOES: Sends any piece of memory to a register, as told in work RAM.
; HOW: One transfer.
; WAITS: no; the light is off or it is the vertical blank.
; Entry: the way, the register, the address with its bank and the length in work RAM. Exit: nothing.
    %ram_at($7E38C3, $7E38C3)
SceneSendGiven:
    lda.w scene_scratch
    sta.w DMAP7
    lda.w scene_scratch+2
    sta.w BBAD7
    ldx.w scene_scratch+4
    stx.w A1T7L
    lda.w scene_scratch+6
    sta.w A1B7
    ldx.w scene_scratch+8
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rtl

; @routine 7E:38E7 SceneSendUnpacked
; WHAT IT DOES: Sends what was unpacked last to a register, mostly to video memory.
; HOW: One transfer; address and length are those of the unpacker.
; WAITS: no; the light is off or it is the vertical blank.
; Entry: the way and the register in work RAM. Exit: nothing.
    %ram_at($7E38E7, $7E38E7)
SceneSendUnpacked:
    lda.w scene_scratch
    sta.w DMAP7
    lda.w scene_scratch+2
    sta.w BBAD7
    ldx.w unpack_target
    stx.w A1T7L
    lda.w unpack_target_high+1
    sta.w A1B7
    ldx.w unpacked_size
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rtl

; @routine 7E:390B SceneShowPlaneFromPads
; WHAT IT DOES: Sets the plane's scroll and the point it turns about from low work RAM. Nothing found calls
; it; the places now hold the joypads and the frame counter.
; HOW: Writes the registers a byte at a time.
; WAITS: no.
; Entry: the four words in work RAM. Exit: nothing.
    %ram_at($7E390B, $7E390B)
SceneShowPlaneFromPads:
    lda.b pad_buttons
    sta.w BG1HOFS
    lda.b pad_buttons+1
    sta.w BG1HOFS
    lda.b pad_buttons_put_aside
    sta.w BG1VOFS
    lda.b pad_buttons_put_aside+1
    sta.w BG1VOFS
    lda.b held_buttons
    sta.w M7X
    lda.b held_buttons+1
    sta.w M7X
    lda.b frame_count
    sta.w M7Y
    lda.b frame_count+1
    sta.w M7Y
    rts
