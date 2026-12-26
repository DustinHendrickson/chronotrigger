; Whom an enemy's script action is meant for, by the states the fighters are in.

; @routine C1:A541 BattleTargetMemberAnyStateByte1
; WHAT IT DOES: Target choice 09: one of the members with any bit of the first state byte.
; HOW: Byte 1D of the record, any bit; the search is the common one for the party.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A541, $C1A541)
BattleTargetMemberAnyStateByte1:
    tdc
    lda.b #$1D
    tax
    stx.b battle_work_third
    jsr.w BattleTargetMemberByAnyState
    rts

; @routine C1:A54B BattleTargetMemberAnyStateByte2
; WHAT IT DOES: Target choice 0A: one of the members with any bit of the second state byte.
; HOW: Byte 1E of the record, any bit; the search is the common one for the party.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A54B, $C1A54B)
BattleTargetMemberAnyStateByte2:
    tdc
    lda.b #$1E
    tax
    stx.b battle_work_third
    jsr.w BattleTargetMemberByAnyState
    rts

; @routine C1:A555 BattleTargetMemberAnyStateByte3
; WHAT IT DOES: Target choice 0B: one of the members with any bit of the third state byte.
; HOW: Byte 1F of the record, any bit; the search is the common one for the party.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A555, $C1A555)
BattleTargetMemberAnyStateByte3:
    tdc
    lda.b #$1F
    tax
    stx.b battle_work_third
    jsr.w BattleTargetMemberByAnyState
    rts

; @routine C1:A55F BattleTargetMemberAnyStateByte4
; WHAT IT DOES: Target choice 0C: one of the members with any bit of the fourth state byte.
; HOW: Byte 20 of the record, any bit; the search is the common one for the party.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A55F, $C1A55F)
BattleTargetMemberAnyStateByte4:
    tdc
    lda.b #$20
    tax
    stx.b battle_work_third
    jsr.w BattleTargetMemberByAnyState
    rts

; @routine C1:A569 BattleTargetMemberAnyStateByte5
; WHAT IT DOES: Target choice 0D: one of the members with any bit of the fifth state byte.
; HOW: Byte 21 of the record, any bit; the search is the common one for the party.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A569, $C1A569)
BattleTargetMemberAnyStateByte5:
    tdc
    lda.b #$21
    tax
    stx.b battle_work_third
    jsr.w BattleTargetMemberByAnyState
    rts

; @routine C1:A573 BattleTargetMemberAsleep
; WHAT IT DOES: Target choice 0E: one of the members who sleep.
; HOW: Byte 1E of the record, bits 02, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A573, $C1A573)
BattleTargetMemberAsleep:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$02
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A5A3 BattleTargetMemberStopped
; WHAT IT DOES: Target choice 0F: one of the members who are stopped.
; HOW: Byte 1E of the record, bits 80, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A5A3, $C1A5A3)
BattleTargetMemberStopped:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$80
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A5D3 BattleTargetMemberConfused
; WHAT IT DOES: Target choice 10: one of the members who are confused.
; HOW: Byte 1E of the record, bits 04, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A5D3, $C1A5D3)
BattleTargetMemberConfused:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$04
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A603 BattleTargetMemberStateByte5Bit2
; WHAT IT DOES: Target choice 11: one of the members with bit 2 of the fifth state byte.
; HOW: Byte 21 of the record, bits 04, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A603, $C1A603)
BattleTargetMemberStateByte5Bit2:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$21
    sta.b battle_work_third
    lda.b #$04
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A633 BattleTargetMemberStateByte5Bit6
; WHAT IT DOES: Target choice 12: one of the members with bit 6 of the fifth state byte.
; HOW: Byte 21 of the record, bits 40, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A633, $C1A633)
BattleTargetMemberStateByte5Bit6:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$21
    sta.b battle_work_third
    lda.b #$40
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A663 BattleTargetMemberStateByte4Bit4
; WHAT IT DOES: Target choice 13: one of the members with bit 4 of the fourth state byte.
; HOW: Byte 20 of the record, bits 10, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A663, $C1A663)
BattleTargetMemberStateByte4Bit4:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$20
    sta.b battle_work_third
    lda.b #$10
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A693 BattleTargetMemberRecordByte1Bit3
; WHAT IT DOES: Target choice 14: one of the members with bit 3 of the second byte of their record.
; HOW: Byte 01 of the record, bits 08, looked at for each member; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A693, $C1A693)
BattleTargetMemberRecordByte1Bit3:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    tax
    lda.b #$01
    sta.b battle_work_third
    lda.b #$08
    sta.w states_asked
    stz.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0002
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    ldx.w #$0004
    inc.w member_asked
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A7A9 BattleTargetOthersAnyStateByte1
; WHAT IT DOES: Target choice 1A: one of the other enemies with any bit of the first state byte.
; HOW: Byte 1D of the record, bits FF, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A7A9, $C1A7A9)
BattleTargetOthersAnyStateByte1:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1D
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A7E5 BattleTargetEnemiesAnyStateByte1
; WHAT IT DOES: Target choice 1B: one of the enemies, the actor too, with any bit of the first state byte.
; HOW: Byte 1D of the record, bits FF, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A7E5, $C1A7E5)
BattleTargetEnemiesAnyStateByte1:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1D
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    jsr.w BattleTargetAddIfInState
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A819 BattleTargetOthersAnyStateByte2
; WHAT IT DOES: Target choice 1C: one of the other enemies with any bit of the second state byte.
; HOW: Byte 1E of the record, bits FF, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A819, $C1A819)
BattleTargetOthersAnyStateByte2:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A855 BattleTargetEnemiesAnyStateByte2
; WHAT IT DOES: Target choice 1D: one of the enemies, the actor too, with any bit of the second state byte.
; HOW: Byte 1E of the record, bits FF, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A855, $C1A855)
BattleTargetEnemiesAnyStateByte2:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    jsr.w BattleTargetAddIfInState
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A889 BattleTargetOthersAnyStateByte3
; WHAT IT DOES: Target choice 1E: one of the other enemies with any bit of the third state byte.
; HOW: Byte 1F of the record, bits FF, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A889, $C1A889)
BattleTargetOthersAnyStateByte3:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1F
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A8C5 BattleTargetEnemiesAnyStateByte3
; WHAT IT DOES: Target choice 1F: one of the enemies, the actor too, with any bit of the third state byte.
; HOW: Byte 1F of the record, bits FF, looked at for each enemy; then the choice among those found.
; The offset into the list of records should go up by 2 each time, but the routine stores what the look at
; the enemy handed back in its place. So from the third enemy on it is looked up at a chance place of that
; list.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A8C5, $C1A8C5)
BattleTargetEnemiesAnyStateByte3:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1F
    sta.b battle_work_third
    lda.b #$FF
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    jsr.w BattleTargetAddIfInState
    ldx.b battle_work_table
    inx
    inx
    sta.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A8F9 BattleTargetOthersAsleep
; WHAT IT DOES: Target choice 20: one of the other enemies who sleep.
; HOW: Byte 1E of the record, bits 02, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A8F9, $C1A8F9)
BattleTargetOthersAsleep:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$02
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A935 BattleTargetOthersStopped
; WHAT IT DOES: Target choice 21: one of the other enemies who are stopped.
; HOW: Byte 1E of the record, bits 80, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A935, $C1A935)
BattleTargetOthersStopped:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$80
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A971 BattleTargetOthersConfused
; WHAT IT DOES: Target choice 22: one of the other enemies who are confused.
; HOW: Byte 1E of the record, bits 04, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A971, $C1A971)
BattleTargetOthersConfused:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1E
    sta.b battle_work_third
    lda.b #$04
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A9AD BattleTargetOthersStateByte5Bit6
; WHAT IT DOES: Target choice 23: one of the other enemies with bit 6 of the fifth state byte.
; HOW: Byte 21 of the record, bits 40, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A9AD, $C1A9AD)
BattleTargetOthersStateByte5Bit6:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$21
    sta.b battle_work_third
    lda.b #$40
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:A9E9 BattleTargetOthersStateByte1Bit1
; WHAT IT DOES: Target choice 24: one of the other enemies with bit 1 of the first state byte.
; HOW: Byte 1D of the record, bits 02, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1A9E9, $C1A9E9)
BattleTargetOthersStateByte1Bit1:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$1D
    sta.b battle_work_third
    lda.b #$02
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:AA25 BattleTargetOthersRecordByte19Bit0
; WHAT IT DOES: Target choice 25: one of the other enemies with bit 0 of byte 19 of their record.
; HOW: Byte 19 of the record, bits 01, looked at for each enemy; then the choice among those found.
; WAITS: no.
; Entry: nothing. Exit: nothing; without a match the list is empty.
    %at($C1AA25, $C1AA25)
BattleTargetOthersRecordByte19Bit0:
    stz.w chosen_count
    stz.w decoys_found
    stz.w favoured_found
    tdc
    lda.b #$06
    tax
    stx.b battle_work_table
    lda.b #$19
    sta.b battle_work_third
    lda.b #$01
    sta.w states_asked
    lda.b #$03
    sta.w member_asked
.L1:
    lda.w member_asked
    cmp.w turn_actor
    beq .L2
    jsr.w BattleTargetAddIfInState
.L2:
    ldx.b battle_work_table
    inx
    inx
    stx.b battle_work_table
    inc.w member_asked
    lda.w member_asked
    cmp.b #$0B
    bcc .L1
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:AB03 BattleTargetEnemyReserved
; WHAT IT DOES: Target choice 2F: one of the enemy places whose flags have bit 7 set, by chance.
; HOW: The places are listed by their number among the enemies, from 0, not by the fighter's number, which is
; 3 more. With one or none the list stays; of several one is drawn and the rest of the list is emptied.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB03, $C1AB03)
BattleTargetEnemyReserved:
    tdc
    tax
    tay
.L1:
    lda.w enemy_place_flags,x
    bit.b #$80
    beq .L2
    txa
    sta.w chosen_targets,y
    iny
.L2:
    inx
    cpx.w #$0008
    bcc .L1
    cpy.w #$0000
    bne .L3
    tdc
    sta.w chosen_count
    bra .L5
.L3:
    tya
    sta.w chosen_count
    cmp.b #$02
    bcc .L5
    tdc
    tax
    lda.w chosen_count
    jsr.w BattleRandomBetween
    tax
    lda.w chosen_targets,x
    sta.w chosen_targets
    ldx.w #$0001
    lda.b #$FF
.L4:
    sta.w chosen_targets,x
    inx
    cpx.w #$000B
    bcc .L4
    lda.b #$01
    sta.w chosen_count
.L5:
    rts

; @routine C1:AD68 BattleTargetMemberByAnyState
; WHAT IT DOES: Puts one party member on the list out of those who have any bit of a state byte.
; HOW: Looks at each member with all bits asked for, then lets the choice routine take one.
; WAITS: no.
; Entry: the place of the state byte in the record stands in the scratch place. Exit: nothing.
    %at($C1AD68, $C1AD68)
BattleTargetMemberByAnyState:
    tdc
    sta.w chosen_count
    sta.w decoys_found
    sta.w favoured_found
    tay
    tax
    sty.w enemy_tested
    lda.b #$FF
    sta.w states_asked
    tdc
    sta.w member_asked
    sta.w chosen_count
    tax
    jsr.w BattleTargetAddIfInState
    lda.b #$01
    sta.w member_asked
    ldx.w #$0002
    jsr.w BattleTargetAddIfInState
    lda.b #$02
    sta.w member_asked
    ldx.w #$0004
    jsr.w BattleTargetAddIfInState
    jsr.w BattleTargetTakeOne
    rts

; @routine C1:ADA1 BattleTargetTakeOne
; WHAT IT DOES: Takes one fighter out of the list of those found: the first in the battle's order of
; preference.
; HOW: The order is a shuffled list of numbers made at the battle's start. When a fighter with bit 4 of the
; fourth state byte is among those found, only such a one may be taken: if the first match has no such mark,
; the original goes round for ever, and so does this. When the one taken has bit 5 of that byte, the member
; farthest away is taken instead.
; WAITS: no.
; Entry: the list, its length and how many have each mark. Exit: the list with one fighter, or empty.
    %at($C1ADA1, $C1ADA1)
BattleTargetTakeOne:
    tdc
    lda.w chosen_count
    beq BattleTargetTaken
    cmp.b #$02
    bcc BattleTargetKeepFirst
    lda.w favoured_found
    beq .L3
    tdc
    tax
    tay
.L1:
    lda.w chosen_targets,y
    and.b #$0F
    cmp.w enemy_search_order,x
    beq .L2
    iny
    tya
    cmp.w chosen_count
    bcc .L1
    tdc
    tay
    inx
    txa
    cmp.b #$08
    bcc .L1
    bra BattleTargetKeepFirst
.L2:
    lda.w chosen_targets,y
    bpl .L1
    sta.w chosen_targets
    bra .L6
.L3:
    tdc
    tax
    tay
.L4:
    lda.w chosen_targets,y
    and.b #$0F
    cmp.w enemy_search_order,x
    beq .L5
    iny
    tya
    cmp.w chosen_count
    bcc .L4
    tdc
    tay
    inx
    txa
    cmp.b #$08
    bcc .L4
    bra BattleTargetKeepFirst
.L5:
    lda.w chosen_targets,y
    sta.w chosen_targets
.L6:
    lda.w decoys_found
    beq BattleTargetKeepFirst
    lda.w chosen_targets
    bit.b #$40
    beq BattleTargetKeepFirst
    jsr.w BattleTargetFarthestMember
    bra BattleTargetTaken

; @routine C1:AE0D BattleTargetTakeNone
; WHAT IT DOES: Empties the list of targets. Nothing is known to reach it.
; HOW: Sets its length to 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AE0D, $C1AE0D)
BattleTargetTakeNone:
    tdc
    sta.w chosen_count
    bra BattleTargetTaken

; @routine C1:AE13 BattleTargetKeepFirst
; WHAT IT DOES: Makes the first fighter of the list the only one.
; HOW: Length 1, and the marks beside the fighter's number go.
; WAITS: no.
; Entry: the list. Exit: nothing.
    %at($C1AE13, $C1AE13)
BattleTargetKeepFirst:
    lda.b #$01
    sta.w chosen_count
    lda.w chosen_targets
    and.b #$0F
    sta.w chosen_targets

; @routine C1:AE20 BattleTargetTaken
; WHAT IT DOES: Nothing: the common end of the choice.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AE20, $C1AE20)
BattleTargetTaken:
    rts

; @routine C1:AE70 BattleTargetAddIfInState
; WHAT IT DOES: Puts a fighter on the list if its record has one of the bits asked for and the fighter is not
; down.
; HOW: Bits 5 and 4 of the fourth state byte are noted beside the number, as bits 6 and 7, and counted.
; WAITS: no.
; Entry: x twice the fighter's number; the number, the place in the record and the bits in their places.
; Exit: the last byte looked at, which one caller stores by mistake.
    %at($C1AE70, $C1AE70)
BattleTargetAddIfInState:
    tdc
    stz.b saved_strength
    lda.w member_asked
    tay
    lda.w who_stands,y
    cmp.b #$FF
    beq .L2
    rep #$20
    lda.l fighter_record_places,x
    sta.b battle_work_fourth
    clc
    adc.b battle_work_third
    tax
    tdc
    sep #$20
    lda.w battle_work_first,x
    bit.w states_asked
    beq .L2
    ldx.b battle_work_fourth
    lda.w saved_states,x
    bmi .L2
    tdc
    lda.w chosen_count
    tay
    lda.w member_asked
    sta.w chosen_targets,y
    inc.w chosen_count
    ldx.b battle_work_fourth
    lda.w added_effect_kept,x
    bit.b #$20
    beq .L1
    lda.w chosen_targets,y
    ora.b #$40
    sta.w chosen_targets,y
    inc.w decoys_found
.L1:
    lda.w added_effect_kept,x
    bit.b #$10
    beq .L2
    lda.w chosen_targets,y
    ora.b #$80
    sta.w chosen_targets,y
    inc.w favoured_found
.L2:
    stz.b saved_speed
    rts
