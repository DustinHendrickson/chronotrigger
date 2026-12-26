; The way into the packed scene program and the entry jumps other banks use to reach the services of this
; one.

; @routine C3:0000 SystemSceneStartEntry
; WHAT IT DOES: The door through which the field starts one of the scenes (race, title pictures, endings).
; HOW: A jump to the loader below.
; WAITS: no; it never comes back.
; Entry: scene the scene's number with its flags. Exit: none.
    %at($C30000, $C30000)
SystemSceneStartEntry:
    bra SystemSceneStart

; @routine C3:0002 SystemUnpackDataEntry
; WHAT IT DOES: The door to the unpacker for every other bank.
; HOW: A jump.
; WAITS: no.
; Entry: the packed data's address and the place it goes to, in the unpacker's own places. Exit: its length
; there.
    %at($C30002, $C30002)
SystemUnpackDataEntry:
    jmp.w SystemUnpackData

; @routine C3:0008 SystemCircleWindowEntry
; WHAT IT DOES: The door to the routine that draws a round window.
; HOW: A jump.
; WAITS: no.
; Entry: shape which halves to draw and how. Exit: nothing.
    %at($C30008, $C30008)
SystemCircleWindowEntry:
    jmp.w SystemCircleWindow

; @routine C3:000E SystemWindowWipeEntry
; WHAT IT DOES: The door to the ragged wipe of a window's edge.
; HOW: A jump.
; WAITS: no.
; Entry: noise any number; it stirs the random numbers. Exit: nothing.
    %at($C3000E, $C3000E)
SystemWindowWipeEntry:
    jmp.w SystemWindowWipe

; @routine C3:0011 SystemFourCornerWindowEntry
; WHAT IT DOES: The door to the routine that draws a window with four free corners.
; HOW: A jump.
; WAITS: no.
; Entry: the corners in the routine's places. Exit: nothing.
    %at($C30011, $C30011)
SystemFourCornerWindowEntry:
    jmp.w SystemFourCornerWindow

; @routine C3:0014 SystemSceneStart
; WHAT IT DOES: Unpacks the scene program into work RAM and starts it with the scene asked for.
; HOW: The two interrupt jumps in low work RAM are pointed at small handlers of this bank first. If the
; scene's bit 7 is set, the picture on the screen is kept while the unpacking goes on: the frame interrupt
; turns the light on and a line interrupt near the bottom turns it off, so that the picture stands and
; nothing below it shows. The packed program's address is the second entry of the table of packed data.
; WAITS: no; it never comes back.
; Entry: scene the scene's number, with bit 7 keep the picture. Exit: none.
    %at($C30014, $C30014)
SystemSceneStart:
    sei
    pha
    lda.b #$5C
    sta.w blank_interrupt_jump
    sta.w line_interrupt_jump
    ldx.w #ver($0529,$056A)
    stx.w line_interrupt_jump+1
    ldx.w #ver($0548,$0589)
    stx.w blank_interrupt_jump+1
    lda.b #$C3
    sta.w blank_interrupt_jump+3
    sta.w line_interrupt_jump+3
    lda.b #$01
    sta.w NMITIMEN
    pla
    sta.w scene_number
    bit.b #$80
    beq .L1
    lda.b #$0F
    sta.w INIDISP
    stz.w HDMAEN
    lda.b #$A1
    sta.w NMITIMEN
    ldx.w #$00D3
    stx.w VTIMEL
    lda.w TIMEUP
    cli
.L1:
    rep #$20
    lda.l scene_data_table+3
    sta.w unpack_source
    lda.w #$3000
    sta.w unpack_target
    sep #$20
    stz.w unpack_target_bank
    lda.b #$C3
    sta.w unpack_source_bank
    jsl SystemUnpackData
    jml SceneRun

; @routine C3:0529 SystemLoaderLineIrq
; WHAT IT DOES: While a scene is being unpacked, turns the light off below the picture that was left
; standing.
; HOW: The line interrupt. It lets a horizontal blank that is under way end and takes the next, so that the
; light goes off between two lines.
; WAITS: the next horizontal blank.
; Entry: nothing. Exit: nothing.
    %at($C30529, $C3056A)
SystemLoaderLineIrq:
    sep #$20
    pha
    lda.l TIMEUP
.L1:
    lda.l HVBJOY
    bit.b #$40
    bne .L1
.L2:
    lda.l HVBJOY
    bit.b #$40
    beq .L2
    lda.b #$80
    sta.l INIDISP
    pla
    rti

; @routine C3:0548 SystemLoaderNmi
; WHAT IT DOES: While a scene is being unpacked, turns the light on again for the next frame of the picture
; that was left standing.
; HOW: The frame interrupt: it answers it and sets full light.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C30548, $C30589)
SystemLoaderNmi:
    sep #$20
    pha
    lda.l RDNMI
    lda.b #$0F
    sta.l INIDISP
    pla
    rti
