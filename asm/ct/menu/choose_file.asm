; The screen at the start of the game: choosing a saved game or a new one, a new game with a finished
; game's things, and deleting a saved game.

; @routine C2:E613 MenuFileStart
; WHAT IT DOES: First step of the screen for choosing a game: draws it and lights it up.
; HOW: Goes on to the next step.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E613, $C2E770)
MenuFileStart:
    jsr.w MenuFileDraw
    inc.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:E61B MenuFileStep
; WHAT IT DOES: Second step of the screen for choosing a game.
; HOW: The two shoulder buttons alone on a saved game ask whether to delete it. Confirm loads a saved game,
; or begins a new one; at "New Game +" the finished game is chosen in a step of its own.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E61B, $C2E778)
MenuFileStep:
    lda.w second_pad+1
    cmp.b #$30
    bne .L1
    lda.b menu_cursor
    cmp.b #$03
    bcs .L1
    lda.b #$03
    sta.b menu_step
    jsr.w MenuCursorSound
    jmp.w MenuFileDeleteAsk
.L1:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L3
    jsr.w MenuFileShow
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L2
    jsr.w MenuCursorSound
.L2:
    rts
.L3:
    jsr.w MenuCursorSound
    sep #$30
    lda.b menu_cursor
    cmp.b #$03
    bcs .L4
    sta.b save_slot
    sta.w last_save_slot
    jsl MenuSaveRead
    bra MenuFileBegin
.L4:
    jsr.w MenuNewGameMemory
    lda.b #$01
    sta.l game_in_memory
    lda.l saved_rounds
    sta.w rounds_finished
    lda.l saved_new_game_plus
    beq MenuFileBeginNew
    lda.w new_game_column
    cmp.b #$78
    bne MenuFileBeginNew
    stz.w new_game_allowed
    jsr.w MenuFileAskFinished
    inc.b menu_step
    rts

; @routine C2:E683 MenuFileBeginNew
; WHAT IT DOES: Begins a new game.
; HOW: The first slot without a game becomes the one the save screen will offer, or the first of all. Goes
; on into starting the game.
; WAITS: only in what it calls.
; Entry: nothing. Exit: it does not come back.
    %at($C2E683, $C2E7E0)
MenuFileBeginNew:
    ldx.b #$00
.L1:
    lda.w save_slots_used,x
    beq .L2
    inx
    cpx.b #$03
    bcc .L1
    ldx.b #$00
.L2:
    stx.w last_save_slot

; @routine C2:E694 MenuFileBegin
; WHAT IT DOES: Starts the game that was loaded or made.
; HOW: The sound program is told whether the player wants stereo, then the menu gives way to the game.
; WAITS: only in what it calls.
; Entry: nothing. Exit: it does not come back.
    %at($C2E694, $C2E7F1)
MenuFileBegin:
    lda.b #$F3
    sta.w sound_command
    lda.w game_settings
    and.b #$08
    sta.w sound_value_1
    jsl SoundDoorRequest
    lda.w menu_frame_count
    sta.w new_game_number
    jmp.w MenuLeaveToGame

; @routine C2:E6AE MenuFileFinishedStep
; WHAT IT DOES: The step in which a finished game is chosen, for a new game with its things.
; HOW: Confirm loads what is kept of it and starts; cancel goes back to choosing a game and takes the
; question away.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E6AE, $C2E80B)
MenuFileFinishedStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L4
    jsr.w MenuFileShow
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    jsr.w MenuCursorSound
    sep #$30
    lda.b menu_cursor
    cmp.b #$03
    bcc .L3
    jmp.w MenuFileBeginNew
.L3:
    sta.b save_slot
    sta.w last_save_slot
    jsl MenuSaveReadNewGame
    jmp.w MenuFileBegin
.L4:
    jsr.w MenuCursorSound
    dec.b menu_step
    dec.w new_game_allowed
    lda.b #$03
    sta.b menu_cursor
    rep #$30
    stz.w text_lines_map+1216
    ldx.w #$52C0
    ldy.w #$52C2
    lda.w #$00FD
    mvn $7E,$7E
    stz.w finished_game_asked
    ldx.w #ver($FC1B,$FCFA)
    jmp.w MenuQueueTransfer

; @routine C2:E705 MenuFileDeleteStep
; WHAT IT DOES: The step with the question whether a saved game is to be deleted.
; HOW: The first answer deletes it, the other one and cancel do not. Then it goes back to choosing a game.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E705, $C2E862)
MenuFileDeleteStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L3
    bvs .L2
    lda.b menu_cursor
    cmp.b cursor_before
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.b #$05
    sta.b menu_cursor
.L3:
    ldx.w #ver($C191,$BFD0)
    jsr.w MenuCommandsRun
    lda.b menu_cursor
    cmp.b #$04
    bne .L4
    jsr.w MenuFileDelete
.L4:
    lda.b #$5B
    sta.w line_table_marks
    lda.w screen_work
    sta.b menu_cursor
    lda.b #$01
    sta.b menu_step
    jsr.w MenuCursorSound
    ldx.w #ver($FC0D,$FCEC)
    jmp.w MenuQueueTransfer

; @routine C2:E743 MenuFileShow
; WHAT IT DOES: Keeps the cursor on the slots with a game and the new game, and shows what the slot under
; it holds.
; HOW: Goes on in the direction pressed until there is something. At the fourth place left and right change
; between the new game and the one with a finished game's things, once a game has been finished. The rest
; is as on the save screen.
; WAITS: only in what it calls.
; Entry: the cursor at $54, the direction at $5A. Exit: the slot at $79.
    %at($C2E743, $C2E8A0)
MenuFileShow:
    php
    sep #$30
.L1:
    ldx.b menu_cursor
    lda.w save_slots_used,x
    bne .L3
    lda.b pressed_directions
    and.b #$08
    bne .L2
    inx
    inx
.L2:
    dex
    txa
    and.b #$03
    sta.b menu_cursor
    bra .L1
.L3:
    lda.l saved_new_game_plus
    beq .L4
    lda.b menu_cursor
    cmp.b #$03
    bne .L4
    lda.b pressed_directions
    and.b #$03
    beq .L4
    lda.w new_game_column
    eor.b #$70
    sta.w new_game_column
    jsr.w MenuCursorSound
.L4:
    lda.b menu_cursor
    sta.b save_slot
    inc a
    and.b #$03
    sta.b list_scroll_first
    jsr.w MenuSaveMarkSlot
    rep #$30
    stz.w layer_1_map+1024
    ldx.w #$3200
    ldy.w #$3202
    lda.w #$023D
    mvn $7E,$7E
    ldx.w #$3200
    ldy.w #ver($5248,$524C)
    lda.w #ver($0011,$000D)
    mvn $7E,$7E
    ldy.w #ver($5288,$528C)
    lda.w #ver($0011,$000D)
    mvn $7E,$7E
    jsr.w MenuSlotParty
    ldx.w #ver($FBDC,$FCBB)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC0D,$FCEC)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC29,$FD08)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E7C3 MenuFileDraw
; WHAT IT DOES: Draws the screen for choosing a game.
; HOW: The slots as on the save screen, with the cursor on the one saved last, or on the new game if there
; is none. A second choice beside the new game is only drawn once a game has been finished.
; WAITS: only in what it calls.
; Entry: nothing. Exit: nothing.
    %at($C2E7C3, $C2E920)
MenuFileDraw:
    php
    sep #$20
    ldx.w #ver($C0ED,$BF2C)
    jsr.w MenuCommandsRun
    jsr.w MenuSlotsDraw
    lda.l saved_last_slot
    sta.b save_slot
    lda.w save_slots_used
    ora.w save_slots_used+1
    ora.w save_slots_used+2
    bne .L1
    lda.b #$03
    sta.b save_slot
.L1:
    lda.b save_slot
    sta.b menu_cursor
    jsr.w MenuSlotParty
    stz.b letter_attributes
    ldx.w #ver($C322,$C161)
    jsr.w MenuCommandsRun
    jsr.w MenuFileShow
    jsr.w MenuBuildWindowShading
    lda.l saved_new_game_plus
    beq .L2
    ldx.w #ver($C36B,$C1AA)
    jsr.w MenuCommandsRun
.L2:
    inc.w palettes_changed
    lda.b #$1B
    sta.w line_table_marks
    rep #$30
    ldx.w #ver($CC74,$CB0E)
    ldy.w #$94C0
    lda.w #$000F
    mvn $7E,$FF
    ldx.w #ver($CE30,$CC8A)
    ldy.w #$9560
    lda.w #$001F
    mvn $7E,$FF
    ldx.w #ver($FC53,$FD32)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBCE,$FCAD)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBF8,$FCD7)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC14,$FCF3)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E841 MenuFileAskFinished
; WHAT IT DOES: Writes the question which game's things the new game is to start with.
; HOW: In the US version the text is drawn with its own letters and gets its place in the map here; in the
; Japanese version it is a window list.
; WAITS: no.
; Entry: nothing. Exit: $0D84 is not 0 while the question stands there.
    %at($C2E841, $C2E99E)
MenuFileAskFinished:
    php
    rep #$30
if !JP == 0
    sep #$20
    inc.w finished_game_asked
    lda.b #$03
    sta.w text_number
    ldx.w #$5E00
    stx.w help_line
    ldx.w #$CF3B
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
    jsr.w MenuTextDraw
    rep #$20
    ldx.w #$52C8
    ldy.w #$0008
    lda.w #$3021
    jsr.w MenuTextTilesPlaceIn
    ldx.w #$5348
    ldy.w #$0009
    lda.w #$3062
    jsr.w MenuTextTilesPlaceIn
    ldx.w #$E88A
else
    ldx.w #$C1D0
endif
if !JP == 0
    jsr.w MenuQueueTransfer
else
    jsr.w MenuCommandsRun
    inc.w finished_game_asked
endif
if !JP == 0
    ldx.w #$FC1B
else
    ldx.w #$FCFA
endif
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:E891 MenuFileDeleteAsk
; WHAT IT DOES: Shows the question whether the saved game under the cursor is to be deleted.
; HOW: The cursor goes to the first answer, its place on the slots is kept. The only caller has made sure
; that the cursor is on a slot, which is what the carry says.
; WAITS: no.
; Entry: the carry set for no slot, the cursor at $54. Exit: the slot at $79.
    %at($C2E891, $C2E9B2)
MenuFileDeleteAsk:
    tdc
    lda.b menu_cursor
    sta.b save_slot
    bcs .L1
    sta.w screen_work
    lda.b #$04
    sta.b menu_cursor
    lda.b #$7F
    sta.w line_table_marks
    ldx.w #ver($C391,$C1DA)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
.L1:
    rts

; @routine C2:E8B7 MenuFileDelete
; WHAT IT DOES: Deletes a saved game.
; HOW: One byte of the slot's mark in the cartridge is written over, so the slot does not count any more.
; Without any game left the choice of a finished game's things goes away too. The slot is drawn with "no
; data" in a plain window.
; WAITS: one frame.
; Entry: the slot at $79. Exit: nothing.
    %at($C2E8B7, $C2E9D8)
MenuFileDelete:
    php
    sep #$30
    ldx.b save_slot
    stz.w save_slots_used,x
    stz.w save_slot_colours,x
    lda.b save_slot
    asl a
    tax
    sta.l saved_marks,x
    lda.b #$7E
    sta.w menu_work_block+4
    lda.w save_slots_used
    ora.w save_slots_used+1
    ora.w save_slots_used+2
    bne .L1
    sta.l saved_new_game_plus
    lda.b #$08
    sta.w new_game_column
.L1:
    rep #$30
    lda.w #$0200
    sta.w menu_work_block+5
    lda.b member_is_waiting
    and.w #$0300
    sta.b menu_work
    asl a
    adc.w #$7000
    sta.w menu_work_block+2
    tax
    tay
    lda.w #$7900
    adc.b menu_work
    sta.w menu_work_block
if !JP
    stz.w menu_work,x
    iny
    iny
    lda.w #$01FD
    mvn $7E,$7E
    jsr.w MenuSlotNumber
    ldx.w #$9890
    jsr.w MenuQueueTransferFromRam
else
    jsr.w MenuSlotNoData
endif
if !JP
    jsr.w MenuTaskPause
else
    jsr.w MenuTaskPause
endif
if !JP
    jsr.w MenuSlotWindow
else
    ldx.w #$9890
endif
if !JP
    ldx.w #$EA46
else
    jsr.w MenuQueueTransferFromRam
    jsr.w MenuSlotWindow
endif
if !JP
    jsr.w MenuQueueTransfer
endif
    plp
    rts
