; Taking the menu away from party members whom partners need for a technique, or who can no longer act.

; @routine FD:A8A5 BattleCanTakePart
; WHAT IT DOES: Tells whether a fighter can take part in a technique with others.
; HOW: He cannot when he has fallen, is berserk, stopped, asleep or confused.
; WAITS: no.
; Entry: A the fighter. Exit: the answer in its place, 0 for yes and 1 for no; A only its high byte.
    %at($FDA8A5, $FDA8A5)
BattleCanTakePart:
    stz.w fighter_cannot_act
    rep #$20
    xba
    lsr a
    tay
    tdc
    sep #$20
    lda.w fighter_down_state,y
    bit.b #$80
    bne .L1
    lda.w fighter_barrier_states,y
    ora.w fighter_gear_barriers,y
    bit.b #$80
    bne .L1
    lda.w fighter_ailments,y
    bit.b #$86
    beq .L2
.L1:
    lda.b #$01
    sta.w fighter_cannot_act
.L2:
    rtl

; @routine FD:A8CE BattlePartnerActed
; WHAT IT DOES: Takes the menu and the turn from a member who has just acted as a partner.
; HOW: An item he had picked is given back, his entry among the menus is emptied, and he waits again.
; WAITS: no.
; Entry: the member in his place. Exit: nothing.
    %at($FDA8CE, $FDA8CE)
BattlePartnerActed:
    tdc
    lda.b partner_in_hand
    asl a
    asl a
    asl a
    sec
    sbc.b partner_in_hand
    tax
    jsl BattleFarReturnItem
    stz.w member_menu_entries,x
    stz.w member_menu_entries+1,x
    lda.b #$FF
    sta.w member_menu_entries+5,x
    tdc
    lda.b partner_in_hand
    tax
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    sta.w gauge_wait_shown,x
    sta.w gauge_length_shown,x
    stz.w member_ready,x
    stz.w turn_clock_marks,x
    rts

; @routine FD:A8FE BattlePartnerActedClose
; WHAT IT DOES: The same for a member whose menu is open, and has the display close it.
; HOW: Without an open menu nothing is done.
; WAITS: as long as the display's service for closing a menu does.
; Entry: the member in his place. Exit: A only its high byte.
    %at($FDA8FE, $FDA8FE)
BattlePartnerActedClose:
    tdc
    lda.b partner_in_hand
    tax
    lda.w member_ready,x
    beq .L1
    lda.b partner_in_hand
    asl a
    asl a
    asl a
    sec
    sbc.b partner_in_hand
    tax
    jsl BattleFarReturnItem
    stz.w member_menu_entries,x
    stz.w member_menu_entries+1,x
    lda.b #$FF
    sta.w member_menu_entries+5,x
    tdc
    lda.b partner_in_hand
    sta.b menu_member
    tax
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    sta.w gauge_wait_shown,x
    sta.w gauge_length_shown,x
    stz.w member_ready,x
    stz.w turn_clock_marks,x
    jsl BattleCloseMenuFar
.L1:
    rts

; @routine FD:A93C BattlePartnersActed
; WHAT IT DOES: Takes the menu and the turn from every member who took part in the technique.
; HOW: Three marks, one for each member.
; WAITS: no.
; Entry: the marks. Exit: nothing.
    %at($FDA93C, $FDA93C)
BattlePartnersActed:
    lda.w members_to_withdraw
    beq .L1
    stz.b partner_in_hand
    jsr.w BattlePartnerActed
.L1:
    lda.w members_to_withdraw+1
    beq .L2
    lda.b #$01
    sta.b partner_in_hand
    jsr.w BattlePartnerActed
.L2:
    lda.w members_to_withdraw+2
    beq .L3
    lda.b #$02
    sta.b partner_in_hand
    jsr.w BattlePartnerActed
.L3:
    rtl

; @routine FD:A95F BattlePartnersActedClose
; WHAT IT DOES: The same, but only for those whose menu is open, and has the display close it.
; HOW: Three marks, one for each member.
; WAITS: as long as the display's service for closing a menu does.
; Entry: the marks; A only its high byte. Exit: A only its high byte.
    %at($FDA95F, $FDA95F)
BattlePartnersActedClose:
    lda.w members_to_withdraw
    beq .L1
    stz.b partner_in_hand
    jsr.w BattlePartnerActedClose
.L1:
    lda.w members_to_withdraw+1
    beq .L2
    lda.b #$01
    sta.b partner_in_hand
    jsr.w BattlePartnerActedClose
.L2:
    lda.w members_to_withdraw+2
    beq .L3
    lda.b #$02
    sta.b partner_in_hand
    jsr.w BattlePartnerActedClose
.L3:
    rtl
