; The parts of the ending flight: the routines its scripts call to change from one part to the next, with the
; screen dark and the lists of tasks emptied, and the switches made in the vertical blank.

; @routine 7E:89ED SceneUnpackToHighRam
; WHAT IT DOES: Sets the place pictures are unpacked to back to the usual one, $0200 in the high half of work
; RAM.
; HOW: Two words that lie over each other by a byte.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E89ED, $7E897D)
SceneUnpackToHighRam:
    php
    rep #$20
    lda.w #$7F00
    sta.l bank0(unpack_target_high)
    lda.w #$0200
    sta.l bank0(unpack_target)
    xba
    plp
    rts

; @routine 7E:8A01 SceneFlightPartGround
; WHAT IT DOES: Changes the ending flight to its part over the open ground: loads that part's tiles, maps and
; colors.
; HOW: Empties the task lists and turns the screen off, unpacks and sends the tiles of the two layers and the
; maps, clears the rest of each map, then sets the picture registers and the line transfers.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the setting of the line transfers left it.
    %ram_at($7E8A01, $7E8991)
SceneFlightPartGround:
    phd
    jsr.w SceneFrameTasksClear
    jsr.w SceneVblankTasksClear
    pea.w $7E00
    plb
    lda.w #$0000
    tcd
    sep #$20
    lda.b #$80
    sta.w INIDISP
    tdc
    sta.w HDMAEN
    lda.b #$80
    sta.w VMAIN
    jsr.w SceneUnpackToHighRam
    ldx.w #$6000
    stx.w VMADDL
    ldx.w #$00C6
    jsr.w SceneUnpack
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #$7000
    stx.w VMADDL
    ldx.w #$00C9
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$0700
    ldy.w #$1809
    jsr.w SceneClearVideo
    ldx.w #$7400
    stx.w VMADDL
    ldx.w #$00CC
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$0680
    ldy.w #$1809
    jsr.w SceneClearVideo
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$00B7
    jsr.w SceneUnpack
    ldy.w unpacked_size
    jsr.w SceneSendPointsSpread
    ldx.w #$0000
    stx.w VMADDL
    ldx.w #$00BA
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
    ldx.w #$2000
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    stz.w unpack_target_high+1
    ldx.w #$0060
    stx.b scene_scratch
    ldy.w #$2000
    ldx.w #ver($0093,$0099)
    jsr.w SceneCopyPiece
    jsr.w SceneCopyColours
    jsr.w SceneSendColours
    ldy.w #ver($9003,$8F93)
    jsr.w SceneSetLineTransfers
    lda.b #$01
    sta.w line_table_channels
    lda.b #$80
    sta.w M7SEL
    lda.b #$07
    sta.w BGMODE
    ldx.w #$0111
    stx.w TMW
    ldx.w #$1011
    stx.w TM
    lda.b #$21
    sta.w CGADSUB

; @routine 7E:8AF0 SceneFlightPartDone
; WHAT IT DOES: Ends a change of parts.
; HOW: Takes back the data bank and the direct page the change had put aside, and returns for it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8AF0, $7E8A80)
SceneFlightPartDone:
    plb
    rep #$20
    pld
    rts

; @routine 7E:8AF5 SceneFlightPartHorizon
; WHAT IT DOES: Changes the ending flight to the part where the ground rises and sinks behind a horizon.
; HOW: Keeps the pictures that are there. Sets other line transfers, a horizon at line 100 in all their
; tables, and the second layer to begin above the screen.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the setting of the line transfers left it.
    %ram_at($7E8AF5, $7E8A85)
SceneFlightPartHorizon:
    phd
    jsr.w SceneFrameTasksClear
    jsr.w SceneVblankTasksClear
    pea.w $7E00
    plb
    lda.w #$0000
    tcd
    sep #$20
    lda.b #$80
    sta.w INIDISP
    tdc
    sta.w HDMAEN
    ldy.w #ver($900E,$8F9E)
    jsr.w SceneSetLineTransfers
    lda.b #$0F
    sta.w line_table_channels
    ldx.w #$1013
    stx.w TM
    lda.b #$00
    sta.w WOBJSEL
    lda.b #$64
    sta.l horizon_table_3_upper
    sta.l horizon_table_3_lower
    sta.l horizon_table_2_upper
    sta.l horizon_table_2_lower
    sta.l horizon_table_5_upper
    sta.l horizon_table_5_lower
    lda.b #$70
    sta.w line_scroll_ground_y
    sta.w BG2VOFS
    lda.b #$FF
    sta.w line_scroll_ground_y+1
    sta.w BG2VOFS
    jmp.w SceneFlightPartDone

; @routine 7E:8B52 SceneFlightShowHorizon
; WHAT IT DOES: Moves the horizon with the way the flight looks up or down.
; HOW: The object's angle, at most 224, is the line of the horizon; a line table counts at most 127 lines at
; once, so it goes in as two halves. The second layer and the ground scroll against it.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8B52, $7E8AE2)
SceneFlightShowHorizon:
    rep #$20
    lda.w view_angle
    cmp.w #$00E0
    bmi .L1
    lda.w #$00E0
.L1:
    sep #$20
    lsr a
    sta.l horizon_table_3_upper
    sta.l horizon_table_3_lower
    sta.l horizon_table_2_upper
    adc.b #$00
    sta.l horizon_table_2_lower
    sta.l horizon_table_5_upper
    sta.l horizon_table_5_lower
    rep #$21
    lda.w view_angle
    adc.w #$0031
    eor.w #$FFFF
    inc a
    sta.w line_scroll_ground_y
    adc.w #$0020
    sep #$20
    sta.w BG2VOFS
    lda.w line_scroll_ground_y+1
    sta.w BG2VOFS
    rep #$20
    lda.w view_angle
    eor.w #$FFFF
    sec
    adc.w #$0080
    sta.w rival_request_or_sky_scroll_y
    ldx.w #$FF50
    stx.w line_scroll_sky_x
    rts

; @routine 7E:8BAF SceneFlightPartStars
; WHAT IT DOES: Changes the ending flight to its part among the stars.
; HOW: Scatters the stars at random, unpacks and sends their tiles, and loads their colors.
; WAITS: no.
; Entry: carry goes into the first random number. Exit: the Y register as the copy of the colors left it.
    %ram_at($7E8BAF, $7E8B3F)
SceneFlightPartStars:
    phd
    jsr.w SceneFrameTasksClear
    jsr.w SceneVblankTasksClear
    pea.w $7E00
    plb
    lda.w #$0000
    tcd
    sep #$20
    sta.w HDMAEN
    sta.w line_table_channels
    lda.b #$80
    sta.w INIDISP
    jsr.w SceneStarsScatter
    jsr.w SceneUnpackToHighRam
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
    stx.w unpack_target_high
    ldx.w #$0020
    stx.b scene_scratch
    ldy.w #$2120
    ldx.w #$0039
    jsr.w SceneCopyPiece
    jsr.w SceneCopyColours
    jmp.w SceneFlightPartDone

; @routine 7E:8C05 SceneClearSpriteSizes
; WHAT IT DOES: Clears the sizes and the ninth column bits of all sprites, for the next picture.
; HOW: Copies 32 zero bytes from the ROM over the last part of the sprite list.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8C05, $7E8B95)
SceneClearSpriteSizes:
    rep #$20
    ldx.w #$0000
    ldy.w #$0900
    lda.w #$001F
    mvn $00,$D2
    rts

; @routine 7E:8C14 SceneFlightPartTurning
; WHAT IT DOES: Changes the ending flight to its part with the one large turning picture.
; HOW: Unpacks and sends the tiles. The map is laid out by a routine shared with another scene; which routine
; puts a row and how far the numbers go on is written into it first. Then the letters' tiles, the colors and
; the picture registers follow.
; WAITS: no.
; Entry: nothing. Exit: the Y register as the copy of the colors left it.
    %ram_at($7E8C14, $7E8BA4)
SceneFlightPartTurning:
    phd
    jsr.w SceneFrameTasksClear
    jsr.w SceneVblankTasksClear
    pea.w $7E00
    plb
    lda.w #$0000
    tcd
    sep #$20
    sta.w HDMAEN
    sta.w line_table_channels
    lda.b #$80
    sta.w INIDISP
    sta.w M7SEL
    jsr.w SceneUnpackToHighRam
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    lda.b #$80
    sta.w VMAIN
    ldx.w #$00CF
    jsr.w SceneUnpack
    ldx.w #$6000
    stx.w VMADDL
    jsl SceneSendUnpacked
    ldx.w #$0000
    stx.w VMADDL
if !JP == 0
    lda.b #$F8
else
    lda.b #$C1
endif
if !JP == 0
    sta.l dot_tile_routine
else
    sta.l dot_tile_routine_jp
endif
    lda.b #$5E
if !JP == 0
    sta.l dot_tile_routine+1
else
    sta.l dot_tile_routine_jp+1
endif
    lda.b #$30
if !JP == 0
    sta.l dot_tile_step
else
    sta.l dot_tile_step_jp
endif
    ldy.w #$00A4
    jsr.w SceneSendDotTiles
    ldx.w #ver($00B1,$0054)
    jsr.w SceneUnpack
    ldx.w #$4400
    stx.w VMADDL
    jsr.w SceneSendTilesAndMap
    stz.w unpack_target_high+1
    ldx.w #$2020
    stx.w unpack_target
    ldx.w #ver($0054,$0057)
    jsr.w SceneUnpack
    jsr.w SceneSetTextColors
    jsr.w SceneCopyColours
    jsr.w SceneSendColours
    pea.w $0000
    pld
    ldx.w #$1001
    stx.w TM
    ldx.w #$0000
    stx.w TMW
    lda.b #$07
    sta.w BGMODE
    jmp.w SceneFlightPartDone

; @routine 7E:8CB2 SceneSetTextColors
; WHAT IT DOES: Sets the first four colors for the text of the staff roll: black and three from light to
; dark.
; HOW: Writes them into the colors the fades lead to.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8CB2, $7E8C42)
SceneSetTextColors:
    pea.w $007E
    plb
    ldx.w #$0000
    stx.w screen_palettes
    ldx.w #$77BD
    stx.w screen_palettes+2
    ldx.w #$4631
    stx.w screen_palettes+4
    ldx.w #$1CE7
    stx.w screen_palettes+6
    plb
    rts

; @routine 7E:8CD0 SceneFlightPartRoll
; WHAT IT DOES: Gets the ending flight's staff roll ready: its letters and pictures are unpacked and the map
; for the picture behind it is made. Scene 15 has no roll: its script goes to the last part instead.
; HOW: The pictures stay in work RAM for the uploads that follow, one a frame. The map repeats a square of 4
; by 4 tiles over all its 32 by 32 places.
; WAITS: no.
; Entry: nothing. Exit: the address behind the cleared task list, or 0 when the map was made.
    %ram_at($7E8CD0, $7E8C60)
SceneFlightPartRoll:
    phd
    jsr.w SceneFrameTasksClear
    pea.w $7E00
    plb
    lda.w #$5B00
    sep #$20
    sta.w HDMAEN
    lda.w scene_number
    and.b #$0F
    cmp.b #$0F
    bne .L1
    ldx.w #ver($9315,$92A5)
    stx.w object_a_script
    jmp.w SceneFlightPartDone
.L1:
    jsr.w SceneUnpackToHighRam
    ldx.w #ver($00AE,$00B4)
    jsr.w SceneUnpack
    ldx.w #$0400
    stx.w unpack_target
    ldx.w #ver($008D,$0093)
    jsr.w SceneUnpack
    ldx.w #$0F00
    stx.w unpack_target
    ldx.w #$00C0
    jsr.w SceneUnpack
    pea.w $2100
    pld
    ldx.w #$1000
    stx.b WMADDL
    lda.b #$08
    sta.w scene_scratch
    ldy.w #$0000
.L2:
    ldx.w #$0000
.L3:
    lda.b #$08
    sta.w scene_scratch+2
.L4:
    txa
    sta.b WMDATA
    sty.b WMDATA-1
    inc a
    sta.b WMDATA
    sty.b WMDATA-1
    inc a
    sta.b WMDATA
    sty.b WMDATA-1
    inc a
    sta.b WMDATA
    sty.b WMDATA-1
    dec.w scene_scratch+2
    bne .L4
    inx
    inx
    inx
    inx
    cpx.w #$0010
    bne .L3
    dec.w scene_scratch
    bne .L2
    jmp.w SceneFlightPartDone

; @routine 7E:8DF3 SceneFlightPartLight
; WHAT IT DOES: Gets the ending flight's last part ready, where a light opens over the picture.
; HOW: Loads two sets of colors, makes one more set black, and puts the corners of the light at the right end
; of the screen, all in the same row.
; WAITS: no.
; Entry: page the direct page of the object whose script asks. Exit: the address behind the black colors.
    %ram_at($7E8DF3, $7E8D83)
SceneFlightPartLight:
    phd
    pea.w $7E00
    plb
    sep #$20
    ldx.w #$0000
    stx.w unpack_target_high
    ldx.w #$0020
    stx.b object_a_scratch
    ldy.w #$21E0
    ldx.w #ver($00A2,$00A8)
    jsr.w SceneCopyPiece
    ldy.w #$2000
    ldx.w #ver($00AB,$00B1)
    jsr.w SceneCopyPiece
    jsr.w SceneCopyColours
    phb
    rep #$20
    ldx.w #$0000
    ldy.w #$23C0
    lda.w #$001F
    mvn $7E,$D2
    sep #$20
    plb
    ldx.w #$00E0
    stx.w rival_gain_or_light_point_x
    ldx.w #$0080
    stx.w rival_side_or_light_height
    stx.w light_corner_4_height
    stx.w light_corner_3_height
    stx.w light_corner_2_height
    jmp.w SceneFlightPartDone

; @routine 7E:8E44 SceneFlightShowLight
; WHAT IT DOES: Switches the picture registers for the last part: mode 4, the first layer lit by the second
; and the sprites inside the window of the light.
; HOW: The window's edges come line by line from the table made each frame. The task then ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E8E44, $7E8DD4)
SceneFlightShowLight:
    pea.w $2100
    pld
    lda.b #$21
    sta.b CGADSUB
    lda.b #$E0
    sta.b COLDATA
    lda.b #$01
    sta.b TM
    lda.b #$12
    sta.b TS
    lda.b #$04
    sta.b BGMODE
    lda.b #$4C
    sta.b BG2SC
    lda.b #$06
    sta.b BG12NBA
    lda.b #$60
    sta.b BG3SC
    lda.b #$30
    sta.b W12SEL
    lda.b #$02
    sta.b TSW
    lda.b #$00
    sta.b WH0
    sta.b WH2
    lda.b #$00
    sta.b SETINI
    ldy.w #ver($9029,$8FB9)
    jsr.w SceneSetLineTransfers
    lda.b #$01
    sta.w line_table_channels
    jmp.w SceneEndBlankTask

; @routine 7E:90A7 SceneClearVideoLowBytes
; WHAT IT DOES: Fills the low bytes of a stretch of video memory with zero.
; HOW: Sets the kind of transfer and goes on into the routine that does it.
; WAITS: no.
; Entry: count how many bytes, from where video memory's address stands. Exit: nothing.
    %ram_at($7E90A7, $7E9037)
SceneClearVideoLowBytes:
    ldy.w #$1808

; @routine 7E:90AA SceneClearVideo
; WHAT IT DOES: Fills a stretch of video memory with zero.
; HOW: A transfer that reads one byte over and over; the byte is a zero kept in the program.
; WAITS: no.
; Entry: count how many bytes, way the kind of transfer and the register it goes to. Exit: nothing.
    %ram_at($7E90AA, $7E903A)
SceneClearVideo:
    stx.w DAS7L
    sty.w DMAP7
    ldx.w #$350B
    stx.w A1T7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    rts

; @routine 7E:96FB SceneFlightStopScaling
; WHAT IT DOES: Stops the scaling of the flyer.
; HOW: The main loop gets a routine that does nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E96FB, $7E968B)
SceneFlightStopScaling:
    lda.w #lo16(SceneDoNothing)
    sta.w main_loop_routine
    rts

; @routine 7E:9F2B SceneRollUploadLetters
; WHAT IT DOES: Sends the letters' tiles for the ending flight's staff roll to video memory.
; HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E9F2B, $7E9EBB)
SceneRollUploadLetters:
    ldx.w #$5000
    stx.w VMADDL
    ldy.w #$0A00
    ldx.w #$0400
    bra SceneRollUploadAndEnd

; @routine 7E:9F39 SceneRollUploadMap
; WHAT IT DOES: Sends the map of the picture behind the staff roll to video memory.
; HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E9F39, $7E9EC9)
SceneRollUploadMap:
    ldx.w #$4C00
    stx.w VMADDL
    ldy.w #$0800
    ldx.w #$1000
    bra SceneRollUploadAndEnd

; @routine 7E:9F47 SceneRollUploadPattern
; WHAT IT DOES: Sends the tiles of the picture behind the staff roll to video memory.
; HOW: Sets place and size and goes on into the routine that sends a piece and ends the task.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E9F47, $7E9ED7)
SceneRollUploadPattern:
    ldx.w #$0000
    stx.w VMADDL
    ldy.w #$0100
    ldx.w #$0F00

; @routine 7E:9F53 SceneRollUploadAndEnd
; WHAT IT DOES: Sends one piece of the staff roll's pictures and ends the task that asked for it.
; HOW: Goes on in the loop over the tasks.
; WAITS: no.
; Entry: from the piece's place in the high half of work RAM, count its bytes, task the offset in the list
; the loop had saved. Exit: nothing.
    %ram_at($7E9F53, $7E9EE3)
SceneRollUploadAndEnd:
    jsr.w SceneRollUpload
    jmp.w SceneEndBlankTask

; @routine 7E:9F59 SceneRollUpload
; WHAT IT DOES: Sends one piece of the staff roll's pictures to video memory.
; HOW: One transfer of words.
; WAITS: no.
; Entry: from the piece's place in the high half of work RAM, count its bytes. Exit: nothing.
    %ram_at($7E9F59, $7E9EE9)
SceneRollUpload:
    sty.w DAS7L
    stx.w A1T7L
    ldx.w #$1801
    stx.w DMAP7
    lda.b #$7F
    sta.w A1B7
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    rts

; @routine 7E:9F73 SceneRollClearTiles
; WHAT IT DOES: Clears the tiles behind the picture's own, so that nothing of the part before shows.
; HOW: A transfer of a zero, then the task ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E9F73, $7E9F03)
SceneRollClearTiles:
    lda.b #$80
    sta.w VMAIN
    ldx.w #$20A0
    stx.w VMADDL
    ldx.w #$06C0
    ldy.w #$1809
    jsr.w SceneClearVideo
    jmp.w SceneEndBlankTask
