; Unpacked pictures on their way to the picture memory in another form: tiles of bit planes as single dots,
; small tiles as large ones, and a map 32 wide in one that is 128 wide.

; @routine 7E:5AB2 SceneSendTilesAndMap
; WHAT IT DOES: Sends unpacked tiles, then a map of 32 by 32 into the corner of the turning ground's 128 by
; 128 map, and clears a stretch of the picture memory.
; HOW: Of the map's words only the low bytes count; after each row come 96 empty places. The clearing copies
; one fixed byte to the low bytes that follow.
; WAITS: no.
; Entry: the size and place of the tiles as the unpacking left them. Exit: the value of the last write, 128.
    %ram_at($7E5AB2, $7E5AB2)
SceneSendTilesAndMap:
    jsl SceneSendUnpacked
    ldx.w #$0200
    stx.w WMADDL
    lda.b #$00
    sta.w VMAIN
    ldx.w #$0000
    stx.w VMADDL
    ldy.w #$0020
    tyx
.L1:
    lda.w WMDATA
    sta.w VMDATAL
    lda.w WMDATA
    dex
    bne .L1
    lda.b #$00
    ldx.w #$0060
.L2:
    sta.w VMDATAL
    dex
    bne .L2
    ldx.w #$0020
    dey
    bne .L1
    ldx.w #$1808
    stx.w DMAP7
    ldx.w #$350B
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$1000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine 7E:5E3C SceneSendDotTiles
; WHAT IT DOES: Sends unpacked tiles of bit planes to the picture memory as the turning ground's tiles, a
; byte a dot.
; HOW: The routine for one tile and the step from tile to tile are written into the instructions beforehand:
; 16 colours with a step of 16 more, or 256 colours with 48 more.
; WAITS: no.
; Entry: tiles how many. Exit: nothing.
    %ram_at($7E5E3C, $7E5E05)
SceneSendDotTiles:
    pea.w $007F
    plb
    ldx.w #$0200
.L1:
    jsr.w SceneDotTile16
    rep #$21
    txa
    adc.w #$0010
    tax
    sep #$20
    dey
    bne .L1
    plb
    rts

; @routine 7E:5E54 SceneDotTile16
; WHAT IT DOES: Sends one tile of 16 colours to the picture memory as 64 dots of a byte each.
; HOW: A row's four planes are put side by side, and each dot takes one bit from each.
; WAITS: no.
; Entry: at where the tile lies among the unpacked data. Exit: the place 16 bytes on.
    %ram_at($7E5E54, $7E5E1D)
SceneDotTile16:
    lda.b #$08
    sta.b whirl_window_2_shown
.L1:
    rep #$20
    lda.w second_bank_start,x
    sta.b scene_work_3b
    lda.w second_bank_start+16,x
    sta.b whirl_window_1_shown
    inx
    inx
    sep #$20
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    tdc
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    dec.b whirl_window_2_shown
    beq .L2
    jmp.w .L1
.L2:
    rts

; @routine 7E:5EF8 SceneDotTile256
; WHAT IT DOES: Sends one tile of 256 colours to the picture memory as 64 dots of a byte each.
; HOW: As SceneDotTile16, with eight planes.
; WAITS: no.
; Entry: at where the tile lies among the unpacked data. Exit: the place 16 bytes on.
    %ram_at($7E5EF8, $7E5EC1)
SceneDotTile256:
    lda.b #$08
    sta.b tile_rows_left_or_whirl_row_x
.L1:
    rep #$20
    lda.w second_bank_start,x
    sta.b scene_work_3b
    lda.w second_bank_start+16,x
    sta.b whirl_window_1_shown
    lda.w second_bank_start+32,x
    sta.b whirl_window_2_shown
    lda.w second_bank_start+48,x
    sta.b figure_upload_place
    inx
    inx
    sep #$20
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    asl.b figure_upload_place+1
    rol a
    asl.b figure_upload_place
    rol a
    asl.b whirl_window_2_shown+1
    rol a
    asl.b whirl_window_2_shown
    rol a
    asl.b whirl_window_1_shown+1
    rol a
    asl.b whirl_window_1_shown
    rol a
    asl.b scene_work_3b+1
    rol a
    asl.b scene_work_3b
    rol a
    sta.l VMDATAH
    dec.b tile_rows_left_or_whirl_row_x
    beq .L2
    jmp.w .L1
.L2:
    rts

; @routine 7E:66B0 SceneSendWidenedTiles
; WHAT IT DOES: Sends unpacked tiles of 4 colours to the picture memory as tiles of 16 colours.
; HOW: After the 8 words of each tile come 8 empty ones for the two planes it lacks.
; WAITS: no.
; Entry: tiles how many. Exit: 0.
    %ram_at($7E66B0, $7E6640)
SceneSendWidenedTiles:
    phd
    pea.w $2100
    pld
    ldy.w unpack_target
    sty.b WMADDL
.L1:
    ldy.w #$0008
.L2:
    lda.b WMDATA
    sta.b VMDATAL
    lda.b WMDATA
    sta.b VMDATAH
    dey
    bne .L2
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    sty.b VMDATAL
    dex
    bne .L1
    pld
    rts
