; What the menus do in every vertical blank, the joypad, and the clock that counts the time played.

; @routine C2:840E MenuVerticalBlank
; WHAT IT DOES: The menus' vertical blank: sends what the screens have got ready, reads the joypad, counts
; the clock.
; HOW: It works on a stack of its own at $1DFD, since the tasks' stacks are small. Where the tasks have not
; finished the last frame ($0D01 still set) nothing is sent. Afterwards the line transfers go on again, less
; the one-time request in their top bit, and $0D01 tells the tasks that a new frame has begun. The brightness
; is $0D10, and 0 there switches the picture off. A short count that keeps sounds apart goes down too.
; WAITS: for the hardware to finish reading the joypad.
; Entry: it is an interrupt; the registers are kept for whatever it broke into. Exit: nothing.
    %at($C2840E, $C2840E)
MenuVerticalBlank:
    phb
    phx
    phy
    php
    rep #$30
    pea.w $0000
    plb
    plb
    tsx
    stx.w interrupted_stack
    ldx.w #$1DFD
    txs
    pha
    phd
    php
    sep #$20
    pea.w $0D00
    pld
    cmp.w RDNMI
    inc.b menu_frame_count
    lda.b #$80
    sta.w INIDISP
    lda.b menu_frame_ready
if !JP == 0
    bpl .L1
    nop
    nop
    bra .L2
else
    bmi .L2
endif
.L1:
    stz.w HDMAEN
    jsr.w MenuSendFrame
    lda.b line_table_marks
    and.b #$7F
    sta.w HDMAEN
    lda.b #$FF
    sta.b menu_frame_ready
.L2:
    jsr.w MenuFrameInput
    lda.b #$09
    sta.w BGMODE
    lda.b menu_brightness
    bne .L3
    lda.b #$80
.L3:
    sta.w INIDISP
    lda.w effect_pause
    beq .L4
    dec.w effect_pause
.L4:
    plp
    pld
    pla
    ldx.w interrupted_stack
    txs
    plp
    ply
    plx
    plb
    rti

; @routine C2:8472 MenuTimerInterrupt
; WHAT IT DOES: The menus' timer interrupt, which they have no use for.
; HOW: It returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28472, $C2846E)
MenuTimerInterrupt:
    rti

; @routine C2:8473 MenuFrameInput
; WHAT IT DOES: Reads the joypad for the menus and sees to buttons that repeat while they are held.
; HOW: If a screen asks for it ($0D18) the repeat starts afresh. After the joypad and the clock have been
; seen to, the longer a button is held the faster it repeats: $0D19 is 1 while nothing but Start is held,
; goes down to 0 with the first repeat, and the next wait comes from a table by it. The button at $2994 held
; together with Start is noted at $0D83, which the screens take as leaving.
; WAITS: for the hardware to finish reading the joypad.
; Entry: y goes along untouched. Exit: nothing.
    %at($C28473, $C2846F)
MenuFrameInput:
    php
    sep #$30
    lda.b repeat_afresh
    beq .L1
    lda.b #$01
    sta.w button_repeat_next
    sta.w button_repeat_wait
.L1:
    rep #$30
    phb
    phd
    php
    jsr.w MenuReadJoypad
    lda.w JOY2L
    sta.w second_pad
    jsr.w MenuCountClock
    plp
    pld
    plb
    lda.w pad_held
    and.w #$FFFE
    beq .L2
    lda.w pad_repeating
    beq .L3
    dec.b repeat_stage
    bpl .L3
    stz.b repeat_stage
    bra .L3
.L2:
    lda.w #$0001
    sta.b repeat_stage
.L3:
    sep #$30
    ldx.b repeat_stage
    lda.l repeat_waits,x
    sta.w button_repeat_next
    stz.b repeat_afresh
    lda.l button_settings+1
    ora.b #$01
    pha
    and.w pad_held
    cmp.b 1,s
    bne .L4
    sta.b leave_button_held
.L4:
    pla
    plp
    rts

; @routine C2:84D2 MenuReadPad
; WHAT IT DOES: Reads the joypad for the field, the battles and the world map, with the buttons the player
; chose.
; HOW: Reads it, turns the buttons into the game's eight actions, and counts the clock. All registers are
; kept.
; WAITS: for the hardware to finish reading the joypad.
; Entry: y goes along untouched. Exit: nothing.
    %at($C284D2, $C284CE)
MenuReadPad:
    phb
    phd
    phx
    phy
    php
    rep #$30
    pha
    php
    jsr.w MenuReadJoypad
    jsr.w MenuTranslateButtons
    jsr.w MenuCountClock
    plp
    pla
    plp
    ply
    plx
    pld
    plb
    rts

; @routine C2:84EC MenuReadJoypad
; WHAT IT DOES: Reads the first joypad: what is held, what is newly pressed, and what repeats.
; HOW: The buttons are packed so that A, X, L and R stand beside B, Y, Select and Start in one byte, and the
; directions in the next. L, R, Select and Start together start the game over. $F0 has what is new, $F4 the
; same and, each time the wait at $FD runs out, all that is held; the wait begins again from $FC.
; WAITS: for the hardware to finish reading the joypad.
; Entry: y goes along to the start of the game. Exit: nothing.
    %at($C284EC, $C284E8)
MenuReadJoypad:
    pea.w $0000
    pld
    pea.w $0000
    plb
    plb
    sep #$20
    lda.b #$01
.L1:
    bit.w HVBJOY
    bne .L1
    ldx.b pad_held
    stx.b pad_held_before
    lda.w JOY1L
    and.b #$F0
    sta.b pad_held
    lda.w JOY1H
    and.b #$0F
    sta.b pad_held+1
    lda.w JOY1H
    lsr a
    lsr a
    lsr a
    lsr a
    tsb.b pad_held
    rep #$30
    lda.w JOY1L
    cmp.w #$3030
    bne .L2
    jml SystemReset
.L2:
    lda.b pad_held
    eor.b pad_held_before
    and.b pad_held
    sta.b pad_pressed
    sta.b pad_repeating
    sep #$10
    ldx.b button_repeat_wait
    lda.b pad_held
    and.b pad_held_before
    beq .L3
    dex
    bne .L4
    tsb.b pad_repeating
.L3:
    ldx.b button_repeat_next
.L4:
    stx.b button_repeat_wait
    rts

; @routine C2:8545 MenuTranslateButtons
; WHAT IT DOES: Turns buttons into the actions the player has given them, for new, held and repeating ones.
; HOW: The same work on the words at $F0, $F2 and $F4, with the results at $F6, $F8 and $FA.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28545, $C28541)
MenuTranslateButtons:
    sep #$30
    pea.w $7E7E
    plb
    plb
    ldy.b #$00
    tyx
    jsr.w MenuTranslateWord
    jsr.w MenuTranslateWord

; @routine C2:8555 MenuTranslateWord
; WHAT IT DOES: Turns the buttons of one word into the game's eight actions.
; HOW: For each action the buttons are compared with the ones set for it, and the answer is rotated into the
; result. The directions are copied as they are.
; WAITS: no.
; Entry: word is the offset of the buttons, 0, 2 or 4; settings the offset of the set of buttons, 0.
; Exit: the offset of the next word.
    %at($C28555, $C28551)
MenuTranslateWord:
    stz.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+5,y
    cmp.w button_settings+5,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+3,y
    cmp.w button_settings+3,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+4,y
    cmp.w button_settings+4,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+1,y
    cmp.w button_settings+1,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+6,y
    cmp.w button_settings+6,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+7,y
    cmp.w button_settings+7,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings+2,y
    cmp.w button_settings+2,y
    ror.b action_pressed,x
    lda.b pad_pressed,x
    and.w button_settings,y
    cmp.w button_settings,y
    ror.b action_pressed,x
    lda.b pad_pressed+1,x
    sta.b action_pressed+1,x
    inx
    inx
    rts

; @routine C2:85AE MenuCountClock
; WHAT IT DOES: Counts the time played by one frame.
; HOW: Six counters from $0400, each with its limit from a table, from frames up to the hours. One that
; reaches its limit goes back to 0 and the next goes up. When the last one has run over $0406 is set. While
; $0407 is not 0 the clock stands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C285AE, $C285AA)
MenuCountClock:
    sep #$30
    pea.w $0400
    pld
    lda.b play_time_stopped
    bne .L2
    ldx.b #$00
.L1:
    inc.b play_time,x
    lda.b play_time,x
    cmp.l play_time_limits,x
    bcc .L2
    stz.b play_time,x
    inx
    cpx.b #$06
    bcc .L1
    lda.b #$01
    sta.b play_time+6
.L2:
    rts

; @routine C2:85D6 MenuSendFrame
; WHAT IT DOES: Sends everything the menus have got ready for the picture.
; HOW: The scroll of layers 1 to 3 is read from $0D04 through the work RAM port, six registers of two bytes.
; Sixteen registers from W12SEL on are copied from $9680, and the sprites sent by channel 7. If the top bit
; of $0D13 asks for it, the line table a screen has made is moved to its place: the small block move in work
; RAM is written first, and its addresses and length are at $9694. Then the colours, the shading table in use
; for channel 0, and at last the queue.
; WAITS: no.
; Entry: nothing. Exit: the bank the queue's first transfer sent from, or what the moves left in Y.
    %at($C285D6, $C285D2)
MenuSendFrame:
    ldx.w #$0D04
    stx.w WMADDL
    lda.b #$00
    sta.w WMADDH
    ldx.w #$210D
.L1:
    lda.w WMDATA
    sta.w menu_work,x
    lda.w WMDATA
    sta.w menu_work,x
    inx
    cpx.w #$2113
    bcc .L1
    lda.b #$00
    xba
    ldx.w #$9680
    ldy.w #$2123
    lda.b #$0F
    mvn $00,$7E
    ldx.w #$0000
    stx.w OAMADDL
    ldx.w #$0400
    stx.w DMAP7
    ldx.w #$0700
    stx.w A1T7L
    ldx.w #$0220
    stx.w DAS7L
    lda.b #$7E
    sta.w A1B7
    lda.b #$80
    sta.w MDMAEN
    lda.b #$80
    trb.b line_table_marks
    beq .L2
    phb
    php
    pea.w $7E7E
    plb
    plb
    rep #$30
    ldx.w #$7E54
    stx.w block_move_code
    ldx.w #$6B7E
    stx.w block_move_code+2
    ldx.w line_table_source
    ldy.w line_table_target
    lda.w line_table_bytes
    dec a
    jsl MenuBlockMove
    plp
    plb
.L2:
    jsr.w MenuSendColours
    ldx.w #$9E19
    lda.l shading_table_shown+1
    beq .L3
    ldx.w #$9F19
.L3:
    stx.w A1T0L
