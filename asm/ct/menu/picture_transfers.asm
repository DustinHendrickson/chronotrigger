; What the menus send to the video memory: the queue of transfers, the colours and the shading of
; the windows.

; @routine C2:8385 MenuQueueTransfer
; WHAT IT DOES: Puts one of the menus' fixed transfers into the queue for the next vertical blank.
; HOW: Eight bytes from this bank: where in video memory, where from (address and bank), how much; the
; eighth byte is not used.
; WAITS: no.
; Entry: order is the record's address in this bank. Exit: A with $FF in its high byte; x and y just past
; the bytes read and written.
    %at($C28385, $C28385)
MenuQueueTransfer:
    php
    jsr.w MenuQueueFree
    mvn $7E,$C2
    bra MenuQueueCount

; @routine C2:838E MenuQueueTransferFromRam
; WHAT IT DOES: The same for a transfer whose record a screen has made in work RAM.
; HOW: As above, from bank $7E.
; WAITS: no.
; Entry: order is the record's address in work RAM. Exit: nothing.
    %at($C2838E, $C2838E)
MenuQueueTransferFromRam:
    php
    jsr.w MenuQueueFree
    mvn $7E,$7E

; @routine C2:8395 MenuQueueCount
; WHAT IT DOES: Counts the transfer just put into the queue.
; HOW: The bytes used go up by eight.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28395, $C28395)
MenuQueueCount:
    sep #$20
    lda.w transfer_queue_bytes
    clc
    adc.b #$08
    sta.w transfer_queue_bytes
    plp
    rts

; @routine C2:83A2 MenuQueueFree
; WHAT IT DOES: Finds the first free place in the queue of transfers.
; HOW: The queue's beginning and the bytes used.
; WAITS: no.
; Entry: nothing. Exit: A 7, one less than a record's length, as a block move wants it; Y the place.
    %at($C283A2, $C283A2)
MenuQueueFree:
    rep #$31
    lda.w transfer_queue_bytes
    and.w #$00FF
    adc.w #$0C00
    tay
    lda.w #$0007
    rts

; @routine C2:8663 MenuSendQueue
; WHAT IT DOES: Sends everything in the queue to video memory.
; HOW: The queue is taken from its last record to its first, each by its own transfer on channel 7, two bytes
; at a time. It is marked empty before.
; WAITS: no.
; Entry: y comes back if the queue is empty. Exit: the bank the first record sent from, else y.
    %at($C28663, $C2865F)
MenuSendQueue:
    phb
    phd
    php
    sep #$30
    pea.w $0000
    plb
    plb
    ldx.w transfer_queue_bytes
    beq .L2
    stz.w transfer_queue_bytes
    rep #$21
    lda.w #$1801
    sta.w DMAP7
    txa
    adc.w #$0BF8
    ldx.b #$80
.L1:
    tcd
    lda.b menu_work
    sta.w VMADDL
    lda.b menu_work+2
    sta.w A1T7L
    ldy.b menu_work+4
    sty.w A1B7
    lda.b menu_work+5
    sta.w DAS7L
    stx.w MDMAEN
    tdc
    sec
    sbc.w #$0008
    cmp.w #$0C00
    bcs .L1
.L2:
    plp
    pld
    plb
    rts

; @routine C2:86A9 MenuSendColours
; WHAT IT DOES: Sends all colours to the screen if a screen has changed any.
; HOW: The mark for it is cleared; if it was set, 512 bytes go from $9480 to the colour memory by channel 7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C286A9, $C286A5)
MenuSendColours:
    phb
    php
    sep #$20
    pea.w $0000
    plb
    plb
    lda.b #$FF
    trb.w palettes_changed
    beq .L1
    ldx.w #$2200
    stx.w DMAP7
    ldx.w #$9480
    stx.w A1T7L
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$00
    sta.w CGADD
    lda.b #$80
    sta.w MDMAEN
.L1:
    plp
    plb
    rts

; @routine C2:86DD MenuBuildWindowShading
; WHAT IT DOES: Builds the line table that shades the menu's windows, light at the top and dark at the
; bottom.
; HOW: Channel 0 is set to write CGADSUB and COLDATA from work RAM. There are two tables, used in turn, so
; that the one on the screen is never changed. A list at $9D99 says what stands on the screen from top to
; bottom, two bytes for each part, ended by a byte with its top bit set. After a 0 comes the number of lines
; of a gap, which gets the shade in the middle of the scale, none. After anything else comes the height of a
; window: it is cut into sixteen strips by adding up sixteenths, each with the next shade of the scale from
; the ROM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C286DD, $C286D9)
MenuBuildWindowShading:
    php
    phb
    rep #$30
    ldx.w #ver($8771,$876D)
    ldy.w #$9DE9
    lda.w #$001F
    mvn $7E,$C2
    lda.w #$3101
    sta.l DMAP0
    lda.w #$007E
    sta.l A1B0
    ldy.w #$0000
    lda.w #$9E19
    ldx.w shading_table_shown
    bne .L1
    ldy.w #$0100
    lda.w #$9F19
.L1:
    sty.w shading_table_shown
    stz.w shading_height_sum
    ldx.w #$0000
.L2:
    sep #$20
    lda.w shading_plan,x
    bmi .L6
    rep #$20
    beq .L4
    lda.w shading_plan+1,x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    sta.w shading_strip_height
    phx
    ldx.w #$0000
.L3:
    rep #$20
    lda.w shading_height_sum
    clc
    adc.w shading_strip_height
    sta.w shading_height_sum
    sep #$20
    xba
    sta.w shading_tables,y
    stz.w shading_height_sum+1
    rep #$20
    lda.w shading_scale,x
    sta.w shading_tables+1,y
    inx
    inx
    iny
    iny
    iny
    cpx.w #$0020
    bcc .L3
    plx
    bra .L5
.L4:
    lda.w shading_plan+1,x
    sta.w shading_tables,y
    lda.w shading_scale+16
    sta.w shading_tables+1,y
    iny
    iny
    iny
.L5:
    inx
    inx
    bra .L2
.L6:
    plb
    plp
    rts
