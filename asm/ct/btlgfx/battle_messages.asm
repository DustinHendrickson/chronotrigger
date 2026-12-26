; The battle's messages: a text is printed into a buffer of its own and shown in the band above the
; picture.

; @routine CD:01A5 BattleGfxMessageTime
; WHAT IT DOES: How long a message stays, by the player's setting of the message speed.
; HOW: Bits 3 to 5 of a setting pick one of eight numbers of frames, $20 to $FF.
; WAITS: no.
; Entry: a, of which only the high byte goes into the table's index. Exit: a the frames; c bit 2 of the
; setting.
    %at($CD01A5, $CD01A5)
BattleGfxMessageTime:
    lda.w message_settings
    lsr a
    lsr a
    lsr a
    and.b #$07
    tax
    lda.l message_times,x
    rts

; @routine CD:01B3 BattleGfxMessage
; WHAT IT DOES: Shows a battle message, waits until its time is over or a button is pressed, and takes it
; away.
; HOW: Some messages have a sound, from a table by message. After 16 frames the time by the player's setting
; begins; a button ends it early. Message 8 always stays 60 frames. Another 16 frames pass after the band has
; closed.
; WAITS: for the message's time or the A button, and 34 frames besides.
; Entry: a the message; its high byte goes into the table's index. Exit: A's high byte and carry.
    %at($CD01B3, $CD01B3)
BattleGfxMessage:
    pha
    pha
    pha
    ldx.w #$EF11
    stx.w text_list_pointer
    lda.b #$CE
    sta.w text_list_bank
    pla
    tax
    lda.l message_sounds,x
    cmp.b #$FF
    beq .L1
    ldx.w #$0080
    jsr.w BattleGfxPlaySound
.L1:
    pla
    jsr.w BattleGfxPrepareMessage
    jsr.w BattleGfxPrintMessage
    jsr.w BattleGfxWaitSixteenFrames
    jsr.w BattleGfxMessageTime
    sta.b shake_setting
    pla
    cmp.b #$08
    bne .L2
    lda.b #$3C
    jsr.w BattleGfxWaitFrames
    bra .L5
.L2:
    lda.b shake_setting
.L3:
    pha
    jsr.w BattleGfxWaitFrameWithMenus
    lda.b battle_buttons
    bpl .L4
    pla
    bra .L5
.L4:
    pla
    dec a
    bne .L3
.L5:
    stz.w message_band_open
    stz.w message_timed
    inc.w load_line_tables
    jsr.w BattleGfxWaitSixteenFrames
    rtl

; @routine CD:020A BattleGfxWaitSixteenFrames
; WHAT IT DOES: Lets 16 frames pass.
; HOW: Calls the routine that waits for a frame and does the menu's work in it.
; WAITS: 16 frames.
; Entry: a, of which only the high byte counts, and carry. Exit: both as the last frame leaves them.
    %at($CD020A, $CD020A)
BattleGfxWaitSixteenFrames:
    lda.b #$10
.L1:
    pha
    jsr.w BattleGfxWaitFrameWithMenus
    pla
    dec a
    bne .L1
    rts

; @routine CD:0215 BattleGfxMessageStay
; WHAT IT DOES: Shows a battle message and goes on with the battle; the frame routine takes it away in time.
; HOW: Prints it, leaves the number of frames for the countdown and starts that. Nothing is known to use
; this.
; WAITS: three frames.
; Entry: a the message. Exit: nothing.
    %at($CD0215, $CD0215)
BattleGfxMessageStay:
    ldx.w #$EF11
    stx.w text_list_pointer
    pha
    lda.b #$CE
    sta.w text_list_bank
    pla
    jsr.w BattleGfxPrepareMessage
    jsr.w BattleGfxPrintMessage
    jsr.w BattleGfxMessageTime
    sta.w message_countdown
    inc.w message_timed
    jsr.w BattleGfxWaitFrameWithMenus
    rtl

; @routine CD:0235 BattleGfxClearMessageFar
; WHAT IT DOES: Clears the message band's tiles, for callers in other banks.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0235, $CD0235)
BattleGfxClearMessageFar:
    jsr.w BattleGfxClearMessage
    rtl

; @routine CD:0239 BattleGfxClearMessage
; WHAT IT DOES: Clears the tiles the messages are printed into.
; HOW: 1024 bytes, eight stretches of 128 side by side, from the end of each to its beginning.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0239, $CD0239)
BattleGfxClearMessage:
    rep #$20
    tdc
    ldx.w #$0080
.L1:
    sta.w message_tiles_before,x
    sta.w message_tiles_upper+126,x
    sta.w message_tiles_upper+254,x
    sta.w message_tiles_upper+382,x
    sta.w message_tiles_upper+510,x
    sta.w message_tiles_lower+126,x
    sta.w message_tiles_lower+254,x
    sta.w message_tiles_lower+382,x
    dex
    dex
    bne .L1
    sep #$20
    rts

; @routine CD:025E BattleGfxPrepareMessage
; WHAT IT DOES: Gets the text printer ready to print a message into the message band's tiles.
; HOW: Hands it the message's number and the buffer, clears the buffer and lets the printer begin.
; WAITS: no.
; Entry: a the message; the list of texts is chosen. Exit: a: high byte from the printer, low byte the
; letters a call may print: $40 in the US version, $14 in the Japanese one.
    %at($CD025E, $CD025E)
BattleGfxPrepareMessage:
    sta.w text_number
    stz.w message_timed
    stz.w text_colour_kind
    ldx.w #$B400
    stx.w text_letters_pointer
    lda.b #$7E
    sta.w text_letters_pointer_bank
    stz.w text_manner
    jsr.w BattleGfxClearMessage
    jsl WorldTextStartEntry
if !JP == 0
    lda.b #$40
else
    lda.b #$14
endif
    rts

; @routine CD:027F BattleGfxPrintMessage
; WHAT IT DOES: Prints the prepared message and opens the message band.
; HOW: The printer does the letters it was given in one call; two frames send the tiles, then the band's mark
; is set and the screen's layout is loaded anew.
; WAITS: two frames.
; Entry: a the letters to print. Exit: A's high byte.
    %at($CD027F, $CD027F)
BattleGfxPrintMessage:
    sta.w text_letters_per_call
    jsl WorldTextStepEntry
    jsr.w BattleGfxEffectWaitFrame
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$10
    sta.w message_band_open
    inc.w load_line_tables
    rts

; @routine CD:0295 BattleGfxEnemySpeech
; WHAT IT DOES: Shows a line that an enemy speaks in battle and goes on; explanations stay away meanwhile.
; HOW: Counts itself as a message on the screen. The line that is shown already is not printed again. The
; time by the player's setting is left for the countdown.
; WAITS: eleven frames if it prints.
; Entry: a the line. Exit: A's high byte.
    %at($CD0295, $CD0295)
BattleGfxEnemySpeech:
    inc.w speech_shown
    ldx.w #ver($CBC9,$D000)
    stx.w text_list_pointer
    pha
    lda.b #$CC
    sta.w text_list_bank
    pla
    cmp.w speech_line
    beq .L1
    sta.w speech_line_next
    jsr.w BattleGfxPrepareMessage
    jsr.w BattleGfxPrintMessage
    lda.b #$08
    jsr.w BattleGfxWaitFrames
    jsr.w BattleGfxMessageTime
    sta.w message_countdown
    lda.w speech_line_next
    sta.w speech_line
    inc.w message_timed
    jsr.w BattleGfxWaitFrameWithMenus
.L1:
    rtl

; @routine CD:02CB BattleGfxHelpMessage12
; WHAT IT DOES: Shows battle message 12 as an explanation above the windows, unless an enemy's speech is
; there.
; HOW: Leaves the message's number and goes on with the common part.
; WAITS: no.
; Entry: a what is explained, and carry. Exit: A's high byte and carry.
    %at($CD02CB, $CD02CB)
BattleGfxHelpMessage12:
    ldx.w speech_shown
    beq .L1
    rtl
.L1:
    pha
    lda.b #$0C
    sta.b shake_setting
    bra BattleGfxHelpMessage

; @routine CD:02D8 BattleGfxHelpMessage11
; WHAT IT DOES: Shows battle message 11 as an explanation above the windows, unless an enemy's speech is
; there.
; HOW: Leaves the message's number and runs into the common part.
; WAITS: no.
; Entry: a what is explained, and carry. Exit: A's high byte and carry.
    %at($CD02D8, $CD02D8)
BattleGfxHelpMessage11:
    ldx.w speech_shown
    beq .L1
    rtl
.L1:
    pha
    lda.b #$0B
    sta.b shake_setting

; @routine CD:02E3 BattleGfxHelpMessage
; WHAT IT DOES: Shows one of the battle's own messages as an explanation, printed letter by letter.
; HOW: Notes what is explained; the same thing again, or $FF for nothing, prints nothing. The frames that
; follow print the text.
; WAITS: no.
; Entry: a, of which only the high byte counts; s1 what is explained, pushed before the jump. The message's
; number lies in a scratch place. Exit: A's high byte; c set when nothing was printed.
    %at($CD02E3, $CD02E3)
BattleGfxHelpMessage:
    pla
    cmp.w help_subject
    beq .L1
    sta.w help_subject
    cmp.b #$FF
    beq .L1
    ldx.w #$EF11
    stx.w text_list_pointer
    lda.b shake_setting
    pha
    lda.b #$CE
    sta.w text_list_bank
    pla
    jsr.w BattleGfxPrepareMessage
    lda.b #$10
    sta.w message_band_open
    inc.w load_line_tables
    lda.b #$01
    sta.w help_printing
.L1:
    rtl

; @routine CD:0310 BattleGfxTechHelp
; WHAT IT DOES: Shows the explanation of a tech above the windows, printed letter by letter, unless an
; enemy's speech is there.
; HOW: As the other explanations, with the texts of the techs: the tech's number is the text's.
; WAITS: no.
; Entry: a the tech or $FF, and carry. Exit: A's high byte and carry.
    %at($CD0310, $CD0310)
BattleGfxTechHelp:
    ldx.w speech_shown
    beq .L1
    rtl
.L1:
    cmp.w help_subject
    beq .L2
    sta.w help_subject
    cmp.b #$FF
    beq .L2
    ldx.w #ver($3A09,$3800)
    stx.w text_list_pointer
    pha
    lda.b #$CC
    sta.w text_list_bank
    pla
    jsr.w BattleGfxPrepareMessage
    lda.b #$10
    sta.w message_band_open
    inc.w load_line_tables
    lda.b #$01
    sta.w help_printing
.L2:
    rtl

; @routine CD:04DF BattleGfxPrintHelpLetter
; WHAT IT DOES: Prints one more letter of an explanation, if one is being printed.
; HOW: The printer says whether letters are left. The countdown that takes the text away starts anew each
; time.
; WAITS: no.
; Entry: a, of which only the high byte counts, and carry. Exit: A's high byte and carry.
    %at($CD04DF, $CD04DF)
BattleGfxPrintHelpLetter:
    lda.w help_printing
    beq .L1
    lda.b #$01
    sta.w text_letters_per_call
    jsl WorldTextStepEntry
    lda.w text_stop
    sta.w help_printing
    jsr.w BattleGfxMessageTime
    sta.w message_countdown
    inc.w message_timed
.L1:
    rts
