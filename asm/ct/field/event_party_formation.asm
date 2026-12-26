; Event commands that send the three members of the party to places of their own and bring them together
; again.

; @routine C0:326C EventSendParty
; WHAT IT DOES: Event command $D9: the leader and the followers walk to a tile each and turn the way they
; are told.
; HOW: The first time it fills in the game's own three walking scripts and starts them for those members
; there are; a counter then says that the walk has begun, 3 for one member, 2 for two, 1 for three. Each
; arrival counts one up. From 4 on the command empties the followers' trail and goes on once nobody is at
; the most urgent level any longer. The original writes the trail's zeros twice, as if for words.
; WAITS: for the members, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again or the next one, y = y's low byte; carry clear.
    %at($C0326C, $C0326C)
EventSendParty:
    sty.b script_position_kept
    lda.l party_sending
    beq .L6
    cmp.b #$04
    bcs .L2
.L1:
    tyx
    clc
    rts
.L2:
    tdc
    xba
    lda.b trail_leader_place
    sta.b trail_second_place
    sta.b trail_third_place
    tax
    lda.b #$00
    sta.l trail_steps_x,x
    sta.l trail_steps_x,x
    sta.l trail_speeds_x,x
    sta.l trail_speeds_x,x
    sta.l trail_ground_marks,x
    lda.b leader_object
    bmi .L3
    tax
    lda.w object_script_level,x
    beq .L1
.L3:
    lda.b second_member_object
    bmi .L4
    tax
    lda.w object_script_level,x
    beq .L1
.L4:
    lda.b third_member_object
    bmi .L5
    tax
    lda.w object_script_level,x
    beq .L1
.L5:
    lda.b #$00
    sta.l party_sending
    iny
    iny
    iny
    iny
    iny
    iny
    iny
    tyx
    clc
    rts
.L6:
    stz.b player_control
    ldx.b leader_object
    lda.w object_script_level,x
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b leader_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    ldx.b leader_object
    lda.w #$171F
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    rep #$10
    ldx.b script_position_kept
    inx
    lda.l script_data,x
    sta.b field_scratch_count
    and.b #$7F
    sta.l leader_walk_goal
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    and.b #$7F
    sta.l leader_walk_goal+1
    lda.b field_scratch_count
    bmi .L8
    lda.b field_scratch_row
    bmi .L7
    lda.b #$00
    bra .L10
.L7:
    lda.b #$01
    bra .L10
.L8:
    lda.b field_scratch_row
    bmi .L9
    lda.b #$02
    bra .L10
.L9:
    lda.b #$03
.L10:
    sta.l leader_walk_goal+3
    tdc
    xba
    lda.b second_member_object
    bpl .L11
    lda.b #$03
    sta.l party_sending
    ldx.b script_position_kept
    clc
    rts
.L11:
    tax
    lda.w object_script_level,x
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b second_member_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    ldx.b second_member_object
    lda.w #$173F
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    rep #$10
    ldx.b script_position_kept
    inx
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_count
    and.b #$7F
    sta.l second_walk_goal
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    and.b #$7F
    sta.l second_walk_goal+1
    lda.b field_scratch_count
    bmi .L13
    lda.b field_scratch_row
    bmi .L12
    lda.b #$00
    bra .L15
.L12:
    lda.b #$01
    bra .L15
.L13:
    lda.b field_scratch_row
    bmi .L14
    lda.b #$02
    bra .L15
.L14:
    lda.b #$03
.L15:
    sta.l second_walk_goal+3
    tdc
    xba
    lda.b third_member_object
    bpl .L16
    lda.b #$02
    sta.l party_sending
    ldx.b script_position_kept
    clc
    rts
.L16:
    tax
    lda.w object_script_level,x
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b third_member_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    ldx.b third_member_object
    lda.w #$175F
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    rep #$10
    ldx.b script_position_kept
    inx
    inx
    inx
    inx
    inx
    lda.l script_data,x
    sta.b field_scratch_count
    and.b #$7F
    sta.l third_walk_goal
    inx
    lda.l script_data,x
    sta.b field_scratch_row
    and.b #$7F
    sta.l third_walk_goal+1
    lda.b field_scratch_count
    bmi .L18
    lda.b field_scratch_row
    bmi .L17
    lda.b #$00
    bra .L20
.L17:
    lda.b #$01
    bra .L20
.L18:
    lda.b field_scratch_row
    bmi .L19
    lda.b #$02
    bra .L20
.L19:
    lda.b #$03
.L20:
    sta.l third_walk_goal+3
    lda.b #$01
    sta.l party_sending
    ldx.b script_position_kept
    clc
    rts

; @routine C0:345A EventGatherParty
; WHAT IT DOES: Event command $DA: the followers walk to the leader, and follow again from there.
; HOW: Both get the game's own script for walking to the leader. A counter starts at 1 for two followers
; and 2 for one; each arrival counts one up, and at 3 the trail is emptied and the script goes on. A
; party of one has nothing to do.
; WAITS: for the followers, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set (clear if
; there is no follower).
    %at($C0345A, $C0345A)
EventGatherParty:
    sty.b script_position_kept
    tyx
    tdc
    xba
    lda.b second_member_object
    bpl .L1
    inx
    clc
    rts
.L1:
    lda.b field_state_switches
    bit.b #$01
    beq .L3
    lda.l party_gathering
    cmp.b #$03
    bcs .L2
    tyx
    clc
    rts
.L2:
    lda.b #$01
    trb.b field_state_switches
    tdc
    xba
    lda.b trail_leader_place
    sta.b trail_second_place
    sta.b trail_third_place
    tax
    lda.b #$00
    sta.l trail_steps_x,x
    sta.l trail_steps_x,x
    sta.l trail_speeds_x,x
    sta.l trail_speeds_x,x
    sta.l trail_ground_marks,x
    ldx.b script_position_kept
    inx
    sec
    rts
.L3:
    stx.b field_scratch_c3
    lda.b second_member_object
    tax
    lda.w object_script_level,x
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b second_member_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    ldx.b second_member_object
    lda.w #$16FF
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    rep #$10
    ldx.b field_scratch_c3
    tdc
    xba
    lda.b third_member_object
    bpl .L4
    lda.b #$02
    sta.l party_gathering
    ldx.b script_position_kept
    lda.b #$01
    tsb.b field_state_switches
    clc
    rts
.L4:
    stx.b field_scratch_c3
    tax
    lda.w object_script_level,x
    sta.w WRMPYA
    lda.b #$80
    sta.w WRMPYB
    nop
    nop
    rep #$30
    clc
    lda.w RDMPYL
    adc.b third_member_object
    sta.b field_scratch_word
    lda.w object_script_position,x
    ldx.b field_scratch_word
    sta.l saved_script_positions,x
    ldx.b third_member_object
    lda.w #$16FF
    sta.w object_script_position,x
    sep #$30
    lda.b #$00
    sta.w object_script_level,x
    stz.w object_command_under_way,x
    stz.w object_steps_left,x
    stz.w object_script_countdown,x
    rep #$10
    ldx.b field_scratch_c3
    lda.b #$01
    sta.l party_gathering
    lda.b #$01
    tsb.b field_state_switches
    clc
    rts
