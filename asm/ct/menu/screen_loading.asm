; Getting the picture ready for the menus: the picture unit's registers, tiles, colours, and empty
; sprites.

; @routine C2:940D MenuResetPicture
; WHAT IT DOES: Darkens the screen, gives all registers of the picture unit the menus' first values and
; clears memory.
; HOW: The screen mode is 1 with the third layer in front, sprites from $4000, tile maps from $5800, $6000
; and $6800. Every scroll register is written twice. Interrupts and transfers are switched off and the fast
; ROM on. Then nearly all of the video memory and of the first 64K of work RAM but the stack and the tasks'
; places, up to the shared places of the game, is cleared by transfers that read the same word over and over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2940D, $C2940A)
MenuResetPicture:
    phb
    phd
    php
    rep #$10
    sep #$20
    pea.w $0000
    plb
    plb
    pea.w $2100
    pld
    lda.b #$80
    sta.b INIDISP
    lda.b #$02
    sta.b OBSEL
    lda.b #$09
    sta.b BGMODE
    lda.b #$5A
    sta.b BG1SC
    lda.b #$62
    sta.b BG2SC
    lda.b #$6A
    sta.b BG3SC
    lda.b #$00
    sta.b BG4SC
    lda.b #$00
    sta.b BG12NBA
    lda.b #$07
    sta.b BG34NBA
    lda.b #$00
    sta.b MOSAIC
    sta.b BG1HOFS
    sta.b BG1HOFS
    sta.b BG1VOFS
    sta.b BG1VOFS
    sta.b BG2HOFS
    sta.b BG2HOFS
    sta.b BG2VOFS
    sta.b BG2VOFS
    sta.b BG3HOFS
    sta.b BG3HOFS
    sta.b BG3VOFS
    sta.b BG3VOFS
    sta.b BG4HOFS
    sta.b BG4HOFS
    sta.b BG4VOFS
    sta.b BG4VOFS
    lda.b #$80
    sta.b VMAIN
    ldx.w #$0000
    stx.b VMADDL
    lda.b #$00
    sta.b M7SEL
    sta.b M7A
    lda.b #$01
    sta.b M7A
    lda.b #$00
    sta.b M7B
    sta.b M7B
    sta.b M7C
    sta.b M7C
    sta.b M7D
    lda.b #$01
    sta.b M7D
    lda.b #$00
    sta.b M7X
    sta.b M7X
    sta.b M7Y
    sta.b M7Y
    sta.b CGADD
    sta.b W12SEL
    sta.b W34SEL
    sta.b WOBJSEL
    sta.b WH0
    sta.b WH1
    sta.b WH2
    sta.b WH3
    sta.b WBGLOG
    sta.b WOBJLOG
    sta.b TM
    sta.b TS
    sta.b TMW
    sta.b TSW
    sta.b CGWSEL
    sta.b CGADSUB
    sta.b SETINI
    lda.b #$E0
    sta.b COLDATA
    pea.w $4200
    pld
    ldx.w #$0000
    txa
    sta.b NMITIMEN
    stx.b HTIMEL
    stx.b VTIMEL
    sta.b MDMAEN
    sta.b HDMAEN
    lda.b #$01
    sta.b MEMSEL
    ldx.w #$0000
    stx.b RDMPYL
    stx.b JOY1L
    ldx.w #$1809
    stx.w DMAP0
    ldx.w #$FFFF
    stx.w DAS0L
    ldx.w #ver($9510,$950D)
    stx.w A1T0L
    lda.b #$C2
    sta.w A1B0
    lda.b #$01
    sta.w MDMAEN
    ldx.w #$0C00
    ldy.w #$1200
    jsr.w MenuClearMemory
    ldx.w #$2E00
    ldy.w #$D200
    jsr.w MenuClearMemory
    ldx.w #$0000
    ldy.w #$0100
    jsr.w MenuClearMemory
    plp
    pld
    plb
    rts

; @routine C2:9512 MenuClearMemory
; WHAT IT DOES: Clears a stretch of the first 64K of work RAM.
; HOW: By a transfer on channel 0 that reads the same byte of 0 again and again. The line transfers are
; switched off.
; WAITS: no.
; Entry: where; how many bytes. Exit: nothing.
    %at($C29512, $C2950F)
MenuClearMemory:
    phb
    php
    sep #$20
    pea.w $0000
    plb
    plb
    stz.w HDMAEN
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    sty.w DAS0L
    ldx.w #$8008
    stx.w DMAP0
    ldx.w #ver($9510,$950D)
    stx.w A1T0L
    lda.b #$C2
    sta.w A1B0
    lda.b #$01
    sta.w MDMAEN
    plp
    plb
    rts

; @routine C2:9542 MenuLoadTiles
; WHAT IT DOES: Copies a large piece of the menus' data from the ROM to work RAM.
; HOW: By a transfer on channel 0 from bank $FF.
; WAITS: no.
; Entry: where in the bank; where to in the first 64K; how many bytes. Exit: nothing.
    %at($C29542, $C2953F)
MenuLoadTiles:
    phb
    php
    rep #$30
    pea.w $0000
    plb
    plb
    sta.w A1T0L
    stx.w WMADDL
    sty.w DAS0L
    ldx.w #$8000
    stx.w DMAP0
    sep #$20
    lda.b #$00
    sta.w WMADDH
    lda.b #$FF
    sta.w A1B0
    lda.b #$01
    sta.w MDMAEN
    plp
    plb
    rts

; @routine C2:960B MenuUnpackTiles
; WHAT IT DOES: Turns tiles of eight colours into the form for sixteen.
; HOW: Of the 24 bytes of a tile the first sixteen are copied as they are; each of the last eight becomes a
; word, so that the fourth plane is empty.
; WAITS: no.
; Entry: how many tiles; where in bank $FF; where to in work RAM. Exit: nothing.
    %at($C2960B, $C29608)
MenuUnpackTiles:
    sta.b menu_work+2
.L1:
    lda.w #$000F
    mvn $7E,$FF
    lda.w #$0008
    sta.b menu_work
.L2:
    lda.l menu_data,x
    and.w #$00FF
    sta.w menu_work,y
    inx
    iny
    iny
    dec.b menu_work
    bne .L2
    dec.b menu_work+2
    bne .L1
    rts

; @routine C2:962E MenuFillFourthPlane
; WHAT IT DOES: Moves what is drawn in some tiles to the upper eight of the sixteen colours.
; HOW: For each line the first three planes are put together and written as the fourth, so that only the
; empty dots stay as they are.
; WAITS: no.
; Entry: where in work RAM; how many tiles. Exit: nothing.
    %at($C2962E, $C2962B)
MenuFillFourthPlane:
    php
.L1:
    sep #$20
    lda.b #$08
    sta.b menu_work
.L2:
    lda.w menu_work,x
    ora.w menu_work+1,x
    ora.w menu_work_plane_3,x
    sta.w menu_work_plane_4,x
    inx
    inx
    dec.b menu_work
    bne .L2
    rep #$21
    txa
    adc.w #$0010
    tax
    dey
    bne .L1
    plp
    rts

; @routine C2:9653 MenuFillUpperPlanes
; WHAT IT DOES: Moves what is drawn in some tiles of four colours to the last four of the sixteen.
; HOW: For each line the first two planes are put together and written as the third and as the fourth.
; WAITS: no.
; Entry: where in work RAM; how many tiles. Exit: nothing.
    %at($C29653, $C29650)
MenuFillUpperPlanes:
    php
.L1:
    sep #$20
    lda.b #$08
    sta.b menu_work
.L2:
    lda.w menu_work,x
    ora.w menu_work+1,x
    sta.w menu_work_plane_3,x
    sta.w menu_work_plane_4,x
    inx
    inx
    dec.b menu_work
    bne .L2
    rep #$21
    txa
    adc.w #$0010
    tax
    dey
    bne .L1
    plp
    rts

; @routine C2:9678 MenuFillThirdPlane
; WHAT IT DOES: Moves what is drawn in one tile of four colours to the second four of the sixteen.
; HOW: For each line the first two planes are put together and written as the third; the fourth is cleared.
; WAITS: no.
; Entry: where in work RAM. Exit: sixteen bytes further on.
    %at($C29678, $C29675)
MenuFillThirdPlane:
    ldy.w #$0008
.L1:
    lda.w menu_work,x
    ora.w menu_work+1,x
    and.w #$00FF
    sta.w menu_work_plane_3,x
    inx
    inx
    dey
    bne .L1
    rts

; @routine C2:968D MenuLoadPictures
; WHAT IT DOES: Loads all tiles and colours the menus' screens share, and the look of the windows.
; HOW: The letters come first with four colours and are spread to sixteen; some are given other colours on
; the way. The other tiles are unpacked behind them. Each part is built in work RAM and sent to video memory
; at once, for the screen is dark. Last come the first colours and the windows in the style the player has
; chosen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2968D, $C2968A)
MenuLoadPictures:
    rep #$30
    lda.w #$8E60
    ldx.w #$5000
    ldy.w #$0E00
    jsr.w MenuLoadTiles
    lda.w #ver($C9FC,$C896)
    ldx.w #$5100
    ldy.w #$0100
    jsr.w MenuLoadTiles
    lda.w #$00F0
    sta.b menu_work
    ldx.w #$4F00
    ldy.w #$3000
.L1:
    lda.w #$000F
    mvn $7E,$7E
    tya
    clc
    adc.w #$0010
    tay
    dec.b menu_work
    bne .L1
    ldx.w #$33E0
    jsr.w MenuFillThirdPlane
    ldx.w #ver($4880,$3C60)
.L2:
    jsr.w MenuFillThirdPlane
    txa
    clc
    adc.w #$0010
    tax
    cpx.w #ver($49C0,$3DA0)
    bcc .L2
    ldx.w #ver($FC6F,$FD4E)
    ldy.w #$0C00
    lda.w #$000F
    mvn $7E,$C2
    lda.w #$0010
    sta.w transfer_queue_bytes
    jsr.w MenuSendQueue
if !JP == 0
    ldx.w #$D5E4
    ldy.w #$4E00
    lda.w #$05FF
    mvn $7E,$FF
    ldy.w #$5400
else
    ldy.w #$4E00
endif
if !JP == 0
    ldx.w #$DBE4
else
    ldx.w #$D298
endif
if !JP == 0
    lda.w #$0095
else
    lda.w #$0075
endif
    jsr.w MenuUnpackTiles
    ldx.w #ver($5400,$4E00)
    ldy.w #ver($0008,$0018)
    jsr.w MenuFillFourthPlane
    ldx.w #$4E00
    ldy.w #$2E00
    lda.w #ver($129F,$0E9F)
    mvn $7E,$7E
    ldx.w #ver($FC7F,$FD5E)
    jsr.w MenuQueueTransfer
    jsr.w MenuSendQueue
    lda.w #$9E10
    ldx.w #$2E00
    ldy.w #$1400
    jsr.w MenuLoadTiles
    ldx.w #ver($5F00,$5B00)
    ldy.w #$4200
    lda.w #$019F
    mvn $7E,$7E
    ldx.w #$2E00
    ldy.w #$00A4
    jsr.w MenuFillFourthPlane
    ldx.w #ver($FC8F,$FD6E)
    ldy.w #$0C00
    lda.w #$0017
    mvn $7E,$C2
    sep #$20
    lda.b #$18
    sta.w transfer_queue_bytes
    jsr.w MenuSendQueue
    rep #$30
    ldx.w #$9C68
    ldy.w #$9480
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C68
    ldy.w #$9488
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #$9C78
    ldy.w #$94A0
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #ver($CBBC,$CA56)
    ldy.w #$94A8
    lda.w #$0007
    mvn $7E,$FF
    ldx.w #ver($CBC4,$CA5E)
    ldy.w #$9560
    lda.w #$001F
    mvn $7E,$FF
    rep #$30
    ldx.w #$2E00
    ldy.w #$1000
    jsr.w MenuClearMemory
    ldx.w #ver($5C00,$5800)
    ldy.w #$2E80
    lda.w #$017F
    mvn $7E,$7E
    ldy.w #$3080
    lda.w #$017F
    mvn $7E,$7E
    ldx.w #$2E00
    ldy.w #$3200
    lda.w #$03FF
    mvn $7E,$7E
    ldx.w #$3200
    ldy.w #$0020
    jsr.w MenuFillFourthPlane
    ldx.w #$9CF0
    ldy.w #$3200
    lda.w #$003F
    mvn $7E,$FF
    ldx.w #$9D30
    ldy.w #$3400
    lda.w #$003F
    mvn $7E,$FF
    ldx.w #$9D70
    ldy.w #$3240
    lda.w #$003F
    mvn $7E,$FF
    ldx.w #$9DB0
    ldy.w #$3440
    lda.w #$003F
    mvn $7E,$FF
    ldx.w #$3200
    ldy.w #$0004
    jsr.w MenuFillUpperPlanes
    ldx.w #$3400
    ldy.w #$0004
    jsr.w MenuFillUpperPlanes
    ldx.w #ver($FC87,$FD66)
    jsr.w MenuQueueTransfer
    jsr.w MenuSendQueue
    ldx.w #$2E00
    ldy.w #$4000
    jsr.w MenuClearMemory
    ldx.w #$9DF0
    ldy.w #$9580
    lda.w #$001F
    mvn $7E,$FF
    lda.w #$0001
    tsb.w palettes_changed
    jsr.w MenuSendColours
    sep #$20
    ldx.w #$0010
    stx.w frame_first_tile
    lda.w game_settings+1
    and.b #$07
    sta.w window_design_chosen
    jmp.w MenuSettingsLoadWindow

; @routine C2:984A MenuHideSprites
; WHAT IT DOES: Takes all sprites off the screen.
; HOW: Every one goes to line $E0, below the picture; in the table of high bits all are made large and on the
; screen's side.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2984A, $C2983B)
MenuHideSprites:
    phb
    php
    rep #$30
    lda.w #$E000
    sta.w sprite_table
    ldx.w #$0700
    ldy.w #$0702
    lda.w #$01FD
    mvn $7E,$7E
    lda.w #$AAAA
    sta.w sprite_high_table
    ldx.w #$0900
    ldy.w #$0902
    lda.w #$001D
    mvn $7E,$7E
    plp
    plb
    rts
