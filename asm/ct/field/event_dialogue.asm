; Event commands that open the text window: plain text, text with a choice of answers, and where the texts
; lie.

; @routine C0:3557 EventSetText
; WHAT IT DOES: Event command $B8: says where the texts of this place lie.
; HOW: Keeps the three-byte address from the command. Without it any command that shows text ends in the
; error screen.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03557, $C03557)
EventSetText:
    tyx
    inx
    lda.l script_data,x
    sta.b dialogue_list
    inx
    lda.l script_data,x
    sta.b dialogue_list+1
    inx
    lda.l script_data,x
    sta.b dialogue_list_bank
    inx
    sec
    rts

; @routine C0:3570 EventShowText
; WHAT IT DOES: Event command $BB: shows a text in the window and waits until it has been read.
; HOW: The window's place is left to the game. While the window is in use, by this object or another, the
; command is read again each frame.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C03570, $C03570)
EventShowText:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    lda.b #$01
    sta.l object_text_shown,x
    tyx
    inx
    lda.l script_data,x
    sta.b dialogue_text_number
    lda.b current_object
    sta.b speaker_object
    stz.b dialogue_text_mark
    lda.b #$01
    sta.b dialogue_step
    stz.b dialogue_place_wanted
    lda.b #$20
    trb.b field_state_switches
    tyx
    clc
    rts
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    tyx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts

; @routine C0:35B5 EventShowTextTop
; WHAT IT DOES: Event command $C1: shows a text in the window at the top of the screen.
; HOW: Like the plain command, with the window's place set.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C035B5, $C035B5)
EventShowTextTop:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    lda.b #$01
    sta.l object_text_shown,x
    tyx
    inx
    lda.l script_data,x
    sta.b dialogue_text_number
    lda.b current_object
    sta.b speaker_object
    stz.b dialogue_text_mark
    lda.b #$01
    sta.b dialogue_step
    lda.b #$01
    sta.b dialogue_place_wanted
    lda.b #$20
    trb.b field_state_switches
    tyx
    clc
    rts
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    tyx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts

; @routine C0:35FC EventShowTextBottom
; WHAT IT DOES: Event command $C2: shows a text in the window at the bottom of the screen.
; HOW: Like the plain command, with the window's place set.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C035FC, $C035FC)
EventShowTextBottom:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    lda.b #$01
    sta.l object_text_shown,x
    tyx
    inx
    lda.l script_data,x
    sta.b dialogue_text_number
    lda.b current_object
    sta.b speaker_object
    stz.b dialogue_text_mark
    lda.b #$01
    sta.b dialogue_step
    lda.b #$02
    sta.b dialogue_place_wanted
    lda.b #$20
    trb.b field_state_switches
    tyx
    clc
    rts
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    tyx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts

; @routine C0:3643 EventAsk
; WHAT IT DOES: Event command $C0: shows a text with a choice of answers and waits for the player's
; choice.
; HOW: The window's place is left to the game. The number of the answer is kept with the object, where
; the script can look at it.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C03643, $C03643)
EventAsk:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    stz.b dialogue_place_wanted
    bra EventStartAsking
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    lda.b choice_answer
    sta.l object_result,x
    stz.b choice_state
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts

; @routine C0:3674 EventStartAsking
; WHAT IT DOES: Opens the window for a text with a choice.
; HOW: The command's third byte has the lines the answers stand on, the last in bits 0 and 1, the first
; in bits 2 and 3.
; WAITS: no.
; Entry: x = the object, y = the command. Exit: x = this command again, carry clear.
    %at($C03674, $C03674)
EventStartAsking:
    lda.b #$01
    sta.l object_text_shown,x
    tyx
    inx
    lda.l script_data,x
    sta.b dialogue_text_number
    inx
    lda.l script_data,x
    sta.b field_scratch_word
    and.b #$03
    sta.b choice_last_line
    lda.b field_scratch_word
    lsr a
    lsr a
    and.b #$03
    sta.b choice_first_line
    lda.b #$01
    sta.b choice_state
    lda.b current_object
    sta.b speaker_object
    stz.b dialogue_text_mark
    lda.b #$01
    sta.b dialogue_step
    lda.b #$20
    trb.b field_state_switches
    tyx
    clc
    rts

; @routine C0:36AA EventAskTop
; WHAT IT DOES: Event command $C3: a text with a choice, in the window at the top of the screen.
; HOW: Like the plain command, with the window's place set.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C036AA, $C036AA)
EventAskTop:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    lda.b #$01
    sta.b dialogue_place_wanted
    bra EventStartAsking
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    lda.b choice_answer
    sta.l object_result,x
    stz.b choice_state
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts

; @routine C0:36DD EventAskBottom
; WHAT IT DOES: Event command $C4: a text with a choice, in the window at the bottom of the screen.
; HOW: Like the plain command, with the window's place set.
; WAITS: for the window, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C036DD, $C036DD)
EventAskBottom:
    lda.b dialogue_list_bank
    bne .L1
    ldx.w #$7FE0
    brl FieldErrorScreen
.L1:
    lda.b dialogue_step
    bne .L3
    ldx.b current_object
    lda.l object_text_shown,x
    bne .L2
    lda.b #$02
    sta.b dialogue_place_wanted
    brl EventStartAsking
.L2:
    lda.b #$00
    sta.l object_text_shown,x
    lda.b choice_answer
    sta.l object_result,x
    stz.b choice_state
    tyx
    inx
    inx
    inx
    sec
    rts
.L3:
    tyx
    clc
    rts
