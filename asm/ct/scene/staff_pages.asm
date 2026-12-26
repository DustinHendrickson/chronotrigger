; The short staff list: one of five pages of names, shown for a second and a half each time the scene is
; called.

; @routine 7E:6B04 SceneStaffPageSetUp
; WHAT IT DOES: Shows the next page of the short staff list: the names in the ground layer and the duties
; above them in small sprites.
; HOW: The page's number is counted on each time and goes from 5 back to 1. The map and the sprites are
; emptied with blocks of the ROM and of the program, then the page's two texts are written straight to the
; picture and the sprite memory. Two tasks see to the fade in and to the end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6B04, $7E6A94)
SceneStaffPageSetUp:
    ldx.w #$0000
    stx.w VMADDL
    jsr.w SceneStaffLetters
    ldx.w #$0100
    stx.w VMADDL
    ldx.w #$0300
    stx.w unpack_target
    ldx.w #$0036
    jsr.w SceneSendWidenedTiles
    ldx.w #$0400
    stx.w VMADDL
    ldx.w #$1809
    stx.w DMAP7
    ldx.w #$0000
    stx.w A1T7L
    lda.b #$D2
    sta.w A1B7
    ldx.w #$0800
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$0100
    stx.w OAMADDL
    ldx.w #$0408
    stx.w DMAP7
    ldx.w #$0000
    stx.w A1T7L
    lda.b #$D2
    sta.w A1B7
    ldx.w #$0020
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$0000
    stx.w OAMADDL
    ldx.w #$0408
    stx.w DMAP7
    ldx.w #$4565
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.b #$7E
    sta.w WMADDH
    rep #$20
    lda.w race_points_or_text_place
    and.w #$00FF
    inc a
    cmp.w #$0006
    bne .L1
    lda.w #$0001
.L1:
    sta.w race_points_or_text_place
    dec a
    asl a
    tax
    lda.l staff_page_names,x
    sta.w WMADDL
    sep #$20
    phx
    jsr.w SceneStaffWriteNames
    plx
    rep #$20
    lda.l staff_page_duties,x
    sta.w WMADDL
    lda.w #$0000
    sta.w OAMADDL
    sep #$20
    jsr.w SceneStaffWriteDuties
    lda.b #$11
    sta.w TM
    lda.b #$04
    sta.w BG1SC
    lda.b #$00
    sta.w OBSEL
    ldx.w #$0101
    stx.w scene_fade_frames
    ldx.w #$347A
    jsr.w SceneAddFrameTask
    ldx.w #ver($6BE5,$6B75)
    jsr.w SceneAddFrameTask

; @routine 7E:6BE4 SceneStaffNothing
; WHAT IT DOES: Nothing: the common way out of the staff page's set-up and of its task.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6BE4, $7E6B74)
SceneStaffNothing:
    rts

; @routine 7E:6BE5 SceneStaffPageWait
; WHAT IT DOES: A frame task: after 90 frames it becomes the task that fades the staff page out and ends the
; scene.
; HOW: Looks at the frame count. The sprite list is started over each frame.
; WAITS: no.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
    %ram_at($7E6BE5, $7E6B75)
SceneStaffPageWait:
    stz.b sprite_list_next
    ldx.w #$0900
    stx.b sprite_bits_next
    lda.b frame_count
    cmp.w #$005A
    bne SceneStaffNothing
    ldx.w #$34E3
    jmp.w SceneReplaceFrameTask

; @routine 7E:6BF9 SceneStaffLetters
; WHAT IT DOES: Sets the staff page's four shades and sends the small letters for its sprites.
; HOW: Black, white and two greys, for the ground and for the sprites. The letters are unpacked and the first
; 512 bytes of them sent.
; WAITS: no.
; Entry: the picture memory's address set. Exit: nothing.
    %ram_at($7E6BF9, $7E6B89)
SceneStaffLetters:
    pea.w $007E
    plb
    ldx.w #$0000
    stx.w shown_palettes
    stx.w sprite_shades
    ldx.w #$77BD
    stx.w shown_palettes+2
    stx.w sprite_shades+2
    ldx.w #$4631
    stx.w shown_palettes+4
    stx.w sprite_shades+4
    ldx.w #$1CE7
    stx.w shown_palettes+6
    stx.w sprite_shades+6
    plb
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    lda.b #$80
    sta.w VMAIN
    lda.b #$7F
    sta.w unpack_target_high+1
    ldx.w #$0200
    stx.w unpack_target
    ldx.w #ver($00AE,$00B4)
    jsr.w SceneUnpack
    ldx.w #$0200
    stx.w unpacked_size
    jsl SceneSendUnpacked
    rts

; @routine 7E:6C4D SceneStaffWriteNames
; WHAT IT DOES: Writes a staff page's names into the ground layer's map.
; HOW: Each line of the text begins with its place in the picture memory and ends with 0; 255 ends the text.
; A space is the empty tile.
; WAITS: no.
; Entry: work RAM's reading place at the text. Exit: nothing.
    %ram_at($7E6C4D, $7E6BDD)
SceneStaffWriteNames:
    pea.w $2100
    pld
.L1:
    lda.b WMDATA
    cmp.b #$FF
    beq .L4
    sta.b VMADDL
    lda.b WMDATA
    sta.b VMADDH
.L2:
    lda.b WMDATA
    beq .L1
    cmp.b #$20
    bne .L3
    lda.b #$40
.L3:
    sec
    sbc.b #$40
    sta.b VMDATAL
    stz.b VMDATAH
    bra .L2
.L4:
    rts

; @routine 7E:6C71 SceneStaffWriteDuties
; WHAT IT DOES: Writes a staff page's duties as small sprites, straight to the sprite memory.
; HOW: Each line of the text begins with its column and its line on the screen and ends with 0; 255 ends the
; text. Letters are 5 dots apart; a space only moves on.
; WAITS: no.
; Entry: work RAM's reading place at the text, the sprite memory's address set. Exit: nothing.
    %ram_at($7E6C71, $7E6C01)
SceneStaffWriteDuties:
    pea.w $2100
    pld
.L1:
    lda.b WMDATA
    cmp.b #$FF
    beq .L4
    sta.w sprite_offset_x
    lda.b WMDATA
    sta.w sprite_offset_y
.L2:
    lda.b WMDATA
    beq .L1
    cmp.b #$20
    beq .L3
    sec
    sbc.b #$21
    pha
    lda.w sprite_offset_x
    sta.b OAMDATA
    lda.w sprite_offset_y
    sta.b OAMDATA
    pla
    sta.b OAMDATA
    lda.b #$00
    sta.b OAMDATA
.L3:
    lda.w sprite_offset_x
    clc
    adc.b #$05
    sta.w sprite_offset_x
    bra .L2
.L4:
    rts
