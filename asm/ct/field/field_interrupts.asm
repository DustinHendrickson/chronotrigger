; field_interrupts.c: what happens at the end of every picture on the map.
; The vertical blank brings the screen up to date; the line interrupt, some
; lines before it, sends small changes while the screen is still being
; finished. Here are also the entries the processor itself jumps to.

; @routine C0:EA63 FieldVerticalBlank
; WHAT IT DOES: The vertical blank on the map: sends everything that changed to the
; screen's memory and sets the registers for the next picture.
; HOW: When the main loop is not done with its frame only the registers are set. Else one
; piece of the text window goes first if any is asked for. If none is, a whole background
; can be, or half a one, which leaves no time for anything else, or a line of the staff
; names; and the text window's letters. Then come the palette, the sprites, the objects' new tiles and the
; strips the scrolling uncovered: a flag byte for each kind of strip, a bit for each
; background. The tables for line by line effects follow, and the flag the main loop
; waits on is cleared. The second background's whole map sets the first one's place
; again, not its own.
; WAITS: no.
; Entry: all registers are saved. Y is handed on to the menu's part of the blank, which
; runs every time. Exit: they are as they were.
    %at($C0EA63, $C0EA63)
FieldVerticalBlank:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    sep #$20
    lda.b #$00
    pha
    plb
    lda.w RDNMI
    lda.b #$00
    sta.w HDMAEN
    lda.b #$A1
    sta.w NMITIMEN
    lda.b #$09
    sta.w BGMODE
    lda.w frame_ready
    bne .L1
    brl .L29
.L1:
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    lda.b window_uploads_wanted
    beq .L6
    bit.b #$01
    beq .L2
    lda.b #$01
    trb.b window_uploads_wanted
    jsr.w WindowSendTiles
    brl .L16
.L2:
    bit.b #$02
    beq .L3
    lda.b #$02
    trb.b window_uploads_wanted
    jsr.w WindowSendOtherTiles
    brl .L16
.L3:
    bit.b #$04
    beq .L4
    lda.b #$04
    trb.b window_uploads_wanted
    jsr.w WindowLoadFrameTiles
    brl .L16
.L4:
    bit.b #$08
    beq .L5
    lda.b #$08
    trb.b window_uploads_wanted
    jsr.w WindowLoadPointerTiles
    brl .L16
.L5:
    brl .L16
.L6:
    lda.b map_uploads_wanted
    bne .L7
    brl .L14
.L7:
    cmp.b #$01
    bne .L8
    ldx.w background_map_places
    stx.b video_copy_place
    jsr.w MapSendPage
    stz.b map_uploads_wanted
    lda.w bg1_map_page
    ora.b #$01
    sta.l lines_map_addresses
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L8:
    cmp.b #$02
    bne .L9
    ldx.w background_map_places+2
    stx.b video_copy_place
    jsr.w MapSendPage
    stz.b map_uploads_wanted
    lda.w bg1_map_page
    ora.b #$01
    sta.l lines_map_addresses
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L9:
    cmp.b #$03
    bne .L10
    ldx.w background_map_places+6
    stx.b video_copy_place
    jsr.w MapSendPage
    stz.b map_uploads_wanted
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L10:
    cmp.b #$04
    bne .L11
    ldx.w background_map_places+4
    stx.b video_copy_place
    jsr.w MapSendPage
    stz.b map_uploads_wanted
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L11:
    bit.b #$08
    beq .L12
    jsr.w MapSendLayer3FirstPage
    lda.b #$08
    trb.b map_uploads_wanted
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L12:
    bit.b #$10
    beq .L13
    jsr.w MapSendLayer3SecondPage
    lda.b #$10
    trb.b map_uploads_wanted
    jsl FieldSetLineChannels
    stz.b frame_ready
    brl .L29
.L13:
    bit.b #$20
    beq .L14
    jsr.w FieldSendCreditsLine
    lda.b #$20
    trb.b map_uploads_wanted
.L14:
    lda.b letters_upload_wanted
    beq .L16
    bpl .L15
    stz.b letters_upload_wanted
.L15:
    jsr.w DialogueSendLine
    bra .L16
.L16:
    jsr.w MapSendColours
    jsr.w FieldSendSprites
    jsr.w ObjectPicturesUpload
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    lda.b lower_rows_wanted
    bit.b #$01
    beq .L17
    jsr.w MapSendLayer1LowerRow
    lda.b lower_rows_wanted
.L17:
    bit.b #$02
    beq .L18
    jsr.w MapSendLayer2LowerRow
    lda.b lower_rows_wanted
.L18:
    bit.b #$04
    beq .L19
    jsr.w MapSendLayer3LowerRow
.L19:
    lda.b upper_rows_wanted
    bit.b #$01
    beq .L20
    jsr.w MapSendLayer1UpperRow
    lda.b upper_rows_wanted
.L20:
    bit.b #$02
    beq .L21
    jsr.w MapSendLayer2UpperRow
    lda.b upper_rows_wanted
.L21:
    bit.b #$04
    beq .L22
    jsr.w MapSendLayer3UpperRow
.L22:
    lda.b right_columns_wanted
    bit.b #$01
    beq .L23
    jsr.w MapSendLayer1RightColumn
    lda.b right_columns_wanted
.L23:
    bit.b #$02
    beq .L24
    jsr.w MapSendLayer2RightColumn
    lda.b right_columns_wanted
.L24:
    bit.b #$04
    beq .L25
    jsr.w MapSendLayer3RightColumn
.L25:
    lda.b left_columns_wanted
    bit.b #$01
    beq .L26
    jsr.w MapSendLayer1LeftColumn
    lda.b left_columns_wanted
.L26:
    bit.b #$02
    beq .L27
    jsr.w MapSendLayer2LeftColumn
    lda.b left_columns_wanted
.L27:
    bit.b #$04
    beq .L28
    jsr.w MapSendLayer3LeftColumn
.L28:
    rep #$20
    stz.b lower_rows_wanted
    stz.b right_columns_wanted
    lda.w #$0100
    tcd
    sep #$20
    jsl FieldSetLineChannels
    stz.b frame_ready
.L29:
    jsl MenuReadPadEntry
    lda.w window_setting_bg12
    sta.w W12SEL
    lda.w window_setting_bg34
    sta.w W34SEL
    lda.w window_setting_sprites
    sta.w WOBJSEL
    lda.w second_window_left
    sta.w WH2
    lda.w second_window_right
    sta.w WH3
    lda.w colour_mixing_window
    sta.w CGWSEL
    lda.b #$E0
    sta.w COLDATA
    lda.w field_fixed_colour
    sta.w COLDATA
    lda.w line_effect_channels
    sta.w HDMAEN
    lda.w field_brightness
    bne .L30
    lda.b #$80
.L30:
    sta.w INIDISP
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C0:EC60 FieldWaitForBlank
; WHAT IT DOES: Ends the main loop's frame: lets the next vertical blank send what was
; made, and waits until it has.
; HOW: The frame count goes on, held to its top bit and the low ten bits. The flag that
; something is ready is raised, and the vertical blank clears it.
; WAITS: the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C0EC60, $C0EC60)
FieldWaitForBlank:
    rep #$20
    lda.w still_frame_count
    inc a
    and.w #$83FF
    sta.w still_frame_count
    sep #$20
    inc.w frame_ready
.L1:
    lda.w frame_ready
    bne .L1
    rts

; @routine C0:EC77 FieldSendCreditsLine
; WHAT IT DOES: Sends one line of the staff names, already made into tiles, to the third
; background's map.
; HOW: The line always starts at the beginning of the work area; its place on the map and
; its length were put in work RAM by the routine that made it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0EC77, $C0EC77)
FieldSendCreditsLine:
    ldx.w credits_line_place
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    lda.b #$01
    sta.w DMAP7
    lda.b #$18
    sta.w BBAD7
    ldx.w #$D800
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w credits_line_size
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:ECA3 FieldSendSprites
; WHAT IT DOES: Sends the frame's sprite table to the screen.
; HOW: All 544 bytes from page 7 of work RAM on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0ECA3, $C0ECA3)
FieldSendSprites:
    lda.b #$00
    sta.w OAMADDL
    sta.w OAMADDH
    lda.b #$00
    sta.w DMAP7
    lda.b #$04
    sta.w BBAD7
    ldx.w #$0700
    stx.w A1T7L
    lda.b #$00
    sta.w A1B7
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine C0:ECCC FieldLineInterrupt
; WHAT IT DOES: The line interrupt on the map, near the bottom of the picture: turns the
; screen off a little early and sends small changes of the map.
; HOW: Nothing is done while line interrupts are held off, or when the interrupt is not
; the timer's. It switches itself off until the next vertical blank, waits for the line's
; end and blacks the screen out. Then, frame about, the map tiles that changed go out or
; the pictures of the map's moving tiles: the bit that says which set of line tables comes
; next decides.
; WAITS: the end of the line.
; Entry: all registers are saved. Exit: they are as they were.
    %at($C0ECCC, $C0ECCC)
FieldLineInterrupt:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    sep #$20
    lda.l bank0(line_interrupt_off)
    bmi .L3
    lda.l TIMEUP
    bpl .L3
    lda.b #$81
    sta.l NMITIMEN
    lda.b #$00
    pha
    plb
.L1:
    lda.w HVBJOY
    bit.b #$40
    beq .L1
    lda.b #$80
    sta.w INIDISP
    lda.b #$00
    sta.w HDMAEN
    lda.w line_table_state
    and.b #$01
    bne .L2
    jsr.w FieldSendTileChanges
    bra .L3
.L2:
    jsl FieldMoveTilesEntry
.L3:
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C0:ED14 FieldNothing
; WHAT IT DOES: Nothing. Nothing is known to call it.
; HOW: A lone return between two routines.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0ED14, $C0ED14)
FieldNothing:
    rts
