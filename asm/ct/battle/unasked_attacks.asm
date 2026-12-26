; Blows nobody ordered: those of berserk and confused members, and answers to an enemy's attack.

; @routine FD:AB30 BattleActOnItsOwn
; WHAT IT DOES: Lets a member who is berserk or confused act by himself when his turn comes.
; HOW: Berserk he strikes an enemy picked at random; confused anybody but himself, friend or enemy. Places
; where nobody stands are drawn again. For a berserk enemy only the note is made.
; WAITS: no.
; Entry: X the fighter's record, Y his number; A only its high byte. Exit: a note that the turn is used, or
; 0.
    %at($FDAB30, $FDAB30)
BattleActOnItsOwn:
    stz.w turn_cleared_byte
    stz.w action_failed
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    bit.b #$80
    bne .L1
    lda.w fighter_ailments,x
    bit.b #$04
    bne .L4
    bra .L6
.L1:
    cpy.w #$0003
    bcc .L2
    bra .L3
.L2:
    ldx.w #$0003
    lda.b #$0B
    jsl BattleFarRandom
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L2
    txa
    sta.w turn_targets
    lda.b #$80
    sta.w member_order_kind
    tya
    sta.w turn_actor
    jsl BattleFarMemberAttacks
.L3:
    inc.w action_failed
    bra .L6
.L4:
    sty.b battle_work_sixth
.L5:
    tdc
    tax
    lda.b #$0B
    jsl BattleFarRandom
    tax
    cpx.b battle_work_sixth
    beq .L5
    lda.w who_stands,x
    cmp.b #$FF
    beq .L5
    txa
    sta.w turn_targets
    lda.b #$80
    sta.w member_order_kind
    tya
    sta.w turn_actor
    jsl BattleFarMemberAttacks
    inc.w action_failed
.L6:
    rtl

; @routine FD:AC6E BattleAnswerAttack
; WHAT IT DOES: Lets the members who were just attacked strike back, if what they wear makes them.
; HOW: Goes through the three who were hit. By chance one either strikes the attacker at once or has his wait
; cut to 1, as what he wears says. It stops when the attacker has fallen.
; WAITS: no.
; Entry: the mark that an attack was made on the party, the list of those hit, the attacker at $22. Exit: the
; mark is cleared.
    %at($FDAC6E, $FDAC6E)
BattleAnswerAttack:
    lda.w party_may_answer
    beq .L4
    tdc
    sta.w struck_place
.L1:
    tdc
    lda.w struck_place
    tax
    lda.w fighters_struck,x
    cmp.b #$FF
    beq .L3
    tay
    rep #$20
    xba
    lsr a
    tax
    sta.b battle_work_fourth
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    bne .L3
    lda.w fighter_ailments,x
    bit.b #$8F
    bne .L3
    lda.w fighter_accessory_uses,x
    bit.b #$40
    beq .L3
    tdc
    tax
    lda.b #$64
    jsl BattleFarRandom
    ldx.b battle_work_fourth
    cmp.w fighter_accessory_value,x
    bcs .L3
    lda.w fighter_accessory_row,x
    bit.b #$80
    bne .L2
    lda.b #$01
    sta.w turn_waits,y
    bra .L3
.L2:
    tya
    sta.w turn_actor
    lda.b attacker_to_answer
    sta.w turn_targets
    jsl BattleFarMemberAttacks
    tdc
    lda.w turn_targets
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    bne .L4
.L3:
    inc.w struck_place
    lda.w struck_place
    cmp.b #$03
    bcc .L1
.L4:
    stz.w party_may_answer
    rtl
