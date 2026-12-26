; Event commands that end the player's stay for a while or for good: battles, and the ways to another
; place.

; @routine C0:3A83 EventBattle
; WHAT IT DOES: Event command $D8: starts a battle where the party stands, and waits until it is over.
; HOW: Hands the two bytes of battle settings on and asks the main loop for the battle. When it has been
; fought another flag is set, which this command clears.
; WAITS: for the battle, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, carry clear.
    %at($C03A83, $C03A83)
EventBattle:
    lda.b field_requests
    bit.b #$01
    bne .L1
    lda.b field_requests_done
    bit.b #$01
    bne .L2
    tyx
    inx
    lda.l script_data,x
    sta.l battle_setup_flags
    inx
    lda.l script_data,x
    sta.l battle_options
    lda.b field_requests
    ora.b #$21
    sta.b field_requests
    stz.b player_control
.L1:
    clc
    tyx
    rts
.L2:
    lda.b #$01
    trb.b field_requests_done
    clc
    tyx
    inx
    inx
    inx
    rts

; @routine C0:3AB7 EventGoToPlace
; WHAT IT DOES: Event command $E0: the party goes to another place, at the end of the frame.
; HOW: Keeps the destination and asks the main loop for the change; the screen goes back to full
; brightness. The script stays at this command until the place is gone. If a change is wanted already
; nothing is done.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear.
    %at($C03AB7, $C03AB7)
EventGoToPlace:
    lda.b field_requests
    bmi .L1
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    and.w #$01FF
    sta.b exit_place_number
    inx
    inx
    lda.l script_data,x
    sta.b exit_position
    sep #$20
    lda.b field_scratch_word+1
    lsr a
    and.b #$0F
    sta.b exit_facing
    lda.b field_scratch_word+1
    and.b #$80
    tsb.b exit_facing
    lda.b field_requests
    ora.b #$80
    sta.b field_requests
    lda.b #$0F
    sta.b field_brightness
    tyx
    clc
    rts
.L1:
    tyx
    clc
    rts

; @routine C0:3AF1 EventSetPlaceAfter
; WHAT IT DOES: Event command $DC: sets the destination that waits as the third one, which the main loop
; turns into the present place when it starts over.
; HOW: Reads it like the other commands of its kind.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03AF1, $C03AF1)
EventSetPlaceAfter:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    and.w #$01FF
    sta.b last_entry_place
    inx
    inx
    lda.l script_data,x
    sta.b last_entry_x
    sep #$20
    lda.b field_scratch_word+1
    lsr a
    and.b #$0F
    sta.b last_entry_facing
    lda.b field_scratch_word+1
    and.b #$80
    tsb.b last_entry_facing
    inx
    inx
    sec
    rts

; @routine C0:3B1B EventSetPlace
; WHAT IT DOES: Event command $DD: overwrites which place this is and where the party came in, without
; going anywhere.
; HOW: Reads the destination like the other commands of its kind, into the record of the present place.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03B1B, $C03B1B)
EventSetPlace:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    and.w #$01FF
    sta.b place_number
    inx
    inx
    lda.l script_data,x
    sta.b arrival_column
    sep #$20
    lda.b field_scratch_word+1
    lsr a
    and.b #$0F
    sta.b entry_facing
    lda.b field_scratch_word+1
    and.b #$80
    tsb.b entry_facing
    inx
    inx
    sec
    rts

; @routine C0:3B45 EventSetPlaceNoFade
; WHAT IT DOES: Event command $DE: the same as $DD, and the next place comes up without fading in.
; HOW: Sets the flag for that and goes on like $DD.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry set.
    %at($C03B45, $C03B45)
EventSetPlaceNoFade:
    lda.b #$01
    sta.b no_fade_in
    bra EventSetPlace

; @routine C0:3B4B EventGoToPlaceAtOnce
; WHAT IT DOES: Event command $E1: the party goes to another place at once.
; HOW: Waits for the vertical blank, switches the screen's transfers off, keeps the present place as the
; one before, makes the destination the present one, and starts the field's program over with a fresh
; stack.
; WAITS: for the vertical blank.
; Entry: y = the command. Exit: none, the field starts over.
    %at($C03B4B, $C03B4B)
EventGoToPlaceAtOnce:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    sta.b field_scratch_word
    and.w #$01FF
    sta.b exit_place_number
    inx
    inx
    lda.l script_data,x
    sta.b exit_position
    sep #$20
    lda.b field_scratch_word+1
    lsr a
    and.b #$0F
    sta.b exit_facing
    lda.b field_scratch_word+1
    and.b #$80
    tsb.b exit_facing
.L1:
    lda.w RDNMI
    bpl .L1
    jsr.w FieldDarkenScreen
    ldx.b place_number
    stx.b left_place_number
    ldx.b arrival_column
    stx.b left_x
    lda.b entry_facing
    sta.b left_facing
    ldx.b exit_place_number
    stx.b place_number
    ldx.b exit_position
    stx.b arrival_column
    lda.b exit_facing
    sta.b entry_facing
    ldx.w #$06FF
    txs
    brl FieldEnter

; @routine C0:3B98 EventGoToPlaceNoFade
; WHAT IT DOES: Event command $DF: the party goes to another place at once, and that comes up without
; fading in.
; HOW: Sets the flag for that and goes on like $E1.
; WAITS: for the vertical blank.
; Entry: y = the command. Exit: none, the field starts over.
    %at($C03B98, $C03B98)
EventGoToPlaceNoFade:
    lda.b #$01
    sta.b no_fade_in
    bra EventGoToPlaceAtOnce

; @routine C0:3B9E EventGoToPlaceByVariables
; WHAT IT DOES: Event command $E2: the party goes to the place that four of the script's variables
; describe.
; HOW: The place takes a whole word from its variable, the coordinates and the facing one byte each. The
; rest is as for $E0.
; WAITS: by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, y's low byte, carry clear.
    %at($C03B9E, $C03B9E)
EventGoToPlaceByVariables:
    lda.b field_requests
    bmi .L1
    sty.b script_position_kept
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    lda.l event_script_variables,x
    sta.b exit_place_number
    iny
    tyx
    lda.l script_data,x
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b exit_position
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b exit_position+1
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    sta.b exit_facing
    lda.b field_requests
    ora.b #$80
    sta.b field_requests
    lda.b #$0F
    sta.b field_brightness
    ldx.b script_position_kept
    clc
    rts
.L1:
    tyx
    clc
    rts

; @routine C0:3C05 EventAllowExits
; WHAT IT DOES: Event command $E3: sets or clears the switch that lets the player leave the place, by
; exits and by the menu.
; HOW: The byte of the command is kept as it is; the commands for battles and for sending the party about
; clear it too.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C03C05, $C03C05)
EventAllowExits:
    iny
    tyx
    lda.l script_data,x
    sta.b player_control
    iny
    tyx
    sec
    rts
