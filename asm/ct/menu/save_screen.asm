; The screen for saving the game: its steps, the question before an old game is written over, and the
; mark at the slot the cursor is on.

; @routine C2:CEDC MenuSaveStart
; WHAT IT DOES: First step of the save screen: it gets the cursor, if the game can be saved here.
; HOW: Four places have a bit that forbids it. Then the sound for no is heard and the menu's list keeps the
; cursor.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CEDC, $C2CF75)
MenuSaveStart:
    lda.w no_shelter_here
    ora.w saving_forbidden_1
    ora.w saving_forbidden_2
    ora.w saving_forbidden_3
    and.b #$40
    beq .L1
    stz.b menu_screen
    lda.b #$01
    sta.b menu_step
    jmp.w MenuSoundOne
.L1:
    jsr.w MenuCursorSound
    inc.b menu_step
    jmp.w MenuSaveOpen

; @routine C2:CEFD MenuSaveSlotStep
; WHAT IT DOES: Second step of the save screen: choosing one of the three slots.
; HOW: Confirm saves, or asks first; cancel leaves; all else shows the slot under the cursor.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CEFD, $C2CF96)
MenuSaveSlotStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi MenuSaveChosen
    bvs MenuSaveLeave
    jmp.w MenuSaveShow

; @routine C2:CF0A MenuSaveChosen
; WHAT IT DOES: A slot was chosen: an empty one is written at once, for one with a game the question comes
; first.
; HOW: The question is a step of its own; the cursor's place is kept for the way back.
; WAITS: for the frames that saving takes.
; Entry: the slot at $79. Exit: nothing.
    %at($C2CF0A, $C2CFA3)
MenuSaveChosen:
    ldx.b save_slot
    lda.w save_slots_used,x
    beq .L1
    jsr.w MenuCursorSound
    lda.b menu_cursor
    sta.w screen_work
    inc.b menu_step
    jmp.w MenuSaveQuestionOpen
.L1:
    jsr.w MenuSaveDo

; @routine C2:CF21 MenuSaveShowSlot
; WHAT IT DOES: Shows the window of a slot in the colour that was saved with it.
; HOW: Draws the window and sends its map and its tiles.
; WAITS: no.
; Entry: the slot at $79. Exit: nothing.
    %at($C2CF21, $C2CFBA)
MenuSaveShowSlot:
    jsr.w MenuSlotWindow
    ldx.w #ver($FC0D,$FCEC)
    jsr.w MenuQueueTransfer
    ldx.w #ver($CF30,$CFC9)
    jmp.w MenuQueueTransfer

; @routine C2:CF37 MenuSaveDo
; WHAT IT DOES: Saves the game, with its sound, and reads back what the screen shows of the slot.
; HOW: The slot is noted as one with a game before it is written.
; WAITS: two frames.
; Entry: the slot at $79; the carry is only handed on. Exit: the carry as it came.
    %at($C2CF37, $C2CFD0)
MenuSaveDo:
    lda.b #$19
    sta.w sound_command
    lda.b #$8A
    sta.w sound_value_1
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
    ldx.b save_slot
    lda.b #$FF
    sta.w save_slots_used,x
    jsl MenuSaveWrite
    jsr.w MenuTaskPause
    jsr.w MenuSlotKeep
    jmp.w MenuTaskPause

; @routine C2:CF5E MenuSaveLeave
; WHAT IT DOES: Leaves the save screen; the menu's list gets the cursor again.
; HOW: Goes to the routine all screens leave by.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CF5E, $C2CFF7)
MenuSaveLeave:
    jmp.w MenuBackToMain

; @routine C2:CF61 MenuSaveQuestionStep
; WHAT IT DOES: Third step of the save screen: the question whether the old game may be written over.
; HOW: The first answer saves; the other one and cancel go back to the slots.
; WAITS: for the frames that saving takes.
; Entry: nothing. Exit: nothing.
    %at($C2CF61, $C2CFFA)
MenuSaveQuestionStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs MenuSaveQuestionBack
    lda.b menu_cursor
    cmp.b cursor_before
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.b menu_cursor
    cmp.b #$03
    bne MenuSaveQuestionBack
    jsr.w MenuSaveDo
    lda.b #$01
    sta.b menu_step
    jsr.w MenuSaveQuestionClose
    jmp.w MenuSaveShowSlot

; @routine C2:CF88 MenuSaveQuestionBack
; WHAT IT DOES: Goes back from the question to choosing a slot.
; HOW: The question's window is taken away again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CF88, $C2D021)
MenuSaveQuestionBack:
    jsr.w MenuCursorSound
    lda.b #$01
    sta.b menu_step
    jmp.w MenuSaveQuestionClose

; @routine C2:CF92 MenuSaveNoticeStep
; WHAT IT DOES: A step that waits for confirm or cancel and then goes back to choosing a slot.
; HOW: Counts $0D9B down each frame meanwhile.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CF92, $C2D02B)
MenuSaveNoticeStep:
    dec.w cursor_hidden
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L1
    bvs MenuSaveQuestionBack
    rts
.L1:
    bra MenuSaveQuestionBack

; @routine C2:CFA2 MenuSaveShow
; WHAT IT DOES: Shows what the slot under the cursor holds: party, place, time and money.
; HOW: The mark moves to the slot, the text's lower half is emptied, and only a slot with a game is drawn.
; WAITS: no.
; Entry: the cursor at $54. Exit: the slot at $79 and $7F.
    %at($C2CFA2, $C2D03B)
MenuSaveShow:
    php
    sep #$20
    lda.b menu_cursor
    sta.b save_slot
    cmp.b list_scroll_first
    sta.b list_scroll_first
    beq .L1
    jsr.w MenuCursorSound
.L1:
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
    sep #$20
    ldx.b save_slot
    lda.w save_slots_used,x
    beq .L2
    jsr.w MenuSlotParty
.L2:
    ldx.w #ver($FC0D,$FCEC)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBDC,$FCBB)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC29,$FD08)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:CFFB MenuSaveMarkSlot
; WHAT IT DOES: Marks the slot under the cursor by the colours of its lines.
; HOW: Each frame the screen's colours are changed line by line from two tables. The one that says which
; lines is copied, and the entry of the slot gets another colour table.
; WAITS: no.
; Entry: the slot at $7F. Exit: nothing.
    %at($C2CFFB, $C2D094)
MenuSaveMarkSlot:
    php
    rep #$30
    ldx.w #ver($D044,$D0DD)
    ldy.w #$9720
    lda.w #$0020
    mvn $7E,$C2
    ldx.w #$9710
    ldy.w #$969A
    lda.w #$000F
    mvn $7E,$7E
    lda.w #$969A
    sta.w line_table_source
    lda.w #$9300
    sta.w line_table_target
    lda.w #$0010
    sta.w line_table_bytes
    sep #$30
    lda.b list_scroll_first
    asl a
    adc.b list_scroll_first
    tax
    lda.b #$20
    sta.w slide_table+3,x
    lda.b #$C0
    tsb.w line_table_marks
    rep #$20
    lda.w #$9740
    sta.w slide_table+4,x
    plp
    rts

; @routine C2:D065 MenuSaveDraw
; WHAT IT DOES: Draws the save screen.
; HOW: The three slots with their chapters, then the party of the slot that was used last.
; WAITS: two frames.
; Entry: the slot used last at $0414. Exit: nothing.
    %at($C2D065, $C2D0FE)
MenuSaveDraw:
    php
    sep #$20
    ldx.w #ver($C0ED,$BF2C)
    jsr.w MenuCommandsRun
    jsr.w MenuSlotsDraw
    ldx.w #ver($FC53,$FD32)
    jsr.w MenuQueueTransfer
    stz.w palettes_changed
    lda.b #$03
    sta.b menu_tasks+25
    jsr.w MenuTaskPause
    rep #$30
    stz.w layer_1_map+512
    ldx.w #$3000
    ldy.w #$3002
    lda.w #$05FD
    mvn $7E,$7E
if !JP == 0
    sta.w help_text_shown
endif
    sep #$20
    lda.w last_save_slot
    sta.b save_slot
    sta.b list_scroll_first
    jsr.w MenuSlotParty
    ldx.w #ver($FC1B,$FCFA)
    jsr.w MenuQueueTransfer
    stz.w palettes_changed
    jsr.w MenuTaskPause
    ldx.w #$FFFF
    stx.w layer_3_scroll_down
    tdc
    ldx.w #ver($CC74,$CB0E)
    ldy.w #$94C0
    lda.b #$0F
    mvn $7E,$FF
    inc.w palettes_changed
    jsr.w MenuHideSprites
    jsr.w MenuBuildWindowShading
    lda.b #$19
    sta.w line_table_marks
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:D0DB MenuSaveClose
; WHAT IT DOES: Takes the save screen's mark away when the menu's list gets the cursor again.
; HOW: Switches the line tables for the colours off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D0DB, $C2D171)
MenuSaveClose:
    php
    sep #$20
    lda.b #$19
    sta.w line_table_marks
    plp
    rts

; @routine C2:D0E5 MenuSaveOpen
; WHAT IT DOES: Gives the cursor to the save screen.
; HOW: The choosing window, the mark at the slot, and at the end the cursor's sprite.
; WAITS: no.
; Entry: the slot at $7F. Exit: nothing.
    %at($C2D0E5, $C2D17B)
MenuSaveOpen:
    php
    sep #$20
    lda.b list_scroll_first
    sta.b menu_cursor
    ldx.w #ver($C138,$BF77)
    jsr.w MenuCommandsRun
    inc.w palettes_changed
    lda.b #$19
    sta.w line_table_marks
    jsr.w MenuSaveMarkSlot
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    jmp.w MenuCursorShow

; @routine C2:D4BB MenuSaveQuestionOpen
; WHAT IT DOES: Shows the question whether the old game may be written over, with the cursor on the first
; answer.
; HOW: A window list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D4BB, $C2D564)
MenuSaveQuestionOpen:
    php
    sep #$20
    lda.b #$03
    sta.b menu_cursor
    ldx.w #ver($C16F,$BFAE)
    jsr.w MenuCommandsRun
    lda.b #$75
    sta.w line_table_marks
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:D4D5 MenuSaveQuestionClose
; WHAT IT DOES: Takes the question away and puts the cursor back on the slot.
; HOW: A window list.
; WAITS: no.
; Entry: the cursor's place on the slots at $0F00. Exit: nothing.
    %at($C2D4D5, $C2D57E)
MenuSaveQuestionClose:
    php
    sep #$20
    ldx.w #ver($C191,$BFD0)
    jsr.w MenuCommandsRun
    lda.b #$59
    sta.w line_table_marks
    lda.w screen_work
    sta.b menu_cursor
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:D4F8 MenuSaveAloneStart
; WHAT IT DOES: First step of the save screen when the game opens it by itself, without the menu.
; HOW: Draws it, gives it the cursor and lights the screen up.
; WAITS: for the frames of the drawing.
; Entry: nothing. Exit: nothing.
    %at($C2D4F8, $C2D5A1)
MenuSaveAloneStart:
    jsr.w MenuDrawBackground
    jsr.w MenuSaveDraw
    jsr.w MenuSaveOpen
    inc.b menu_step
    jmp.w MenuStartFadeIn

; @routine C2:D506 MenuSaveAloneStep
; WHAT IT DOES: Second step of the save screen when the game opened it by itself.
; HOW: As in the menu, but cancel goes back to the game.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D506, $C2D5AF)
MenuSaveAloneStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bpl .L1
    jmp.w MenuSaveChosen
.L1:
    bvs .L2
    jmp.w MenuSaveShow
.L2:
    jmp.w MenuLeave
