; The list of an action's targets: made from a script's choice, kept for the enemy's turn, turned into bits.

; @routine C1:AC14 BattleTargetFromScript
; WHAT IT DOES: Reads the next byte of an enemy's script and makes the list of targets it asks for.
; HOW: Both lists are emptied first. With bit 7 set the byte means the fighter remembered from before, else
; it is the number of a target choice.
; WAITS: no.
; Entry: the script's position. Exit: A's high byte 0 and the carry set, from the loops over the lists.
    %at($C1AC14, $C1AC14)
BattleTargetFromScript:
    jsr.w BattleTargetClearLists
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    bpl BattleTargetByNumber
    lda.w script_target_remembered
    sta.w chosen_targets
    bra BattleTargetRememberFirst

; @routine C1:AC2C BattleTargetByNumber
; WHAT IT DOES: Carries out one target choice and keeps the list for the turn.
; HOW: Twice the number picks the routine; the list it made is copied beside.
; WAITS: no.
; Entry: A the number of the choice. Exit: A's high byte 0, carry set.
    %at($C1AC2C, $C1AC2C)
BattleTargetByNumber:
    asl a
    tax
    jsr.w (BattleTargetChoice,x)
    tdc
    tax
.L1:
    lda.w chosen_targets,x
    sta.w turn_targets,x
    inx
    cpx.w #$000B
    bcc .L1

; @routine C1:AC3F BattleTargetRememberFirst
; WHAT IT DOES: Notes the first target as the one the tech's own choice starts from.
; HOW: Copies one byte.
; WAITS: no.
; Entry: the list. Exit: nothing.
    %at($C1AC3F, $C1AC3F)
BattleTargetRememberFirst:
    lda.w chosen_targets
    sta.w chosen_target
    rts

; @routine C1:AC46 BattleTargetClearLists
; WHAT IT DOES: Empties the list of targets and its copy for the turn.
; HOW: 255 in all 11 places of both.
; WAITS: no.
; Entry: nothing. Exit: A 255 with high byte 0, carry set.
    %at($C1AC46, $C1AC46)
BattleTargetClearLists:
    tdc
    tax
    lda.b #$FF
.L1:
    sta.w chosen_targets,x
    sta.w turn_targets,x
    inx
    cpx.w #$000B
    bcc .L1
    rts

; @routine C1:AC57 BattleShowActionAndSettle
; WHAT IT DOES: Plays an action on the screen, then takes the damage it did from everybody's HP and MP.
; HOW: The battle display's service, then the settling of the damage tables.
; WAITS: until the picture of the action is over.
; Entry: A's high byte goes on to the display. Exit: A and carry as the settling left them.
    %at($C1AC57, $C1AC57)
BattleShowActionAndSettle:
    jsr.w BattleShowAction
    jsr.w BattleSettleDamage
    rts

; @routine C1:AC5E BattleShowEnemiesFall
; WHAT IT DOES: Shows those enemies fall who were marked for it.
; HOW: Each marked place gets the mark that its picture goes; the display's service is not asked while bit 5
; of the battle's switches is set. The common mark is taken back at the end.
; WAITS: as long as the display's service does.
; Entry: the marks. Exit: nothing.
    %at($C1AC5E, $C1AC5E)
BattleShowEnemiesFall:
    lda.w any_enemy_falls
    beq .L3
    tdc
    tax
.L1:
    lda.w enemy_falls,x
    beq .L2
    lda.b #$01
    sta.w enemy_gone_marks,x
.L2:
    inx
    cpx.w #$0008
    bcc .L1
    lda.w battle_setup_flags
    bit.b #$20
    bne .L3
    lda.b #$06
    jsr.w BattleGfxServiceEntry
.L3:
    stz.w any_enemy_falls
    rts

; @routine C1:AC85 BattleSettleDamage
; WHAT IT DOES: Takes the damage that stands in the tables from the fighters' HP and MP.
; HOW: Calls the routine that does it.
; WAITS: no.
; Entry: the tables. Exit: A and carry as that routine left them.
    %at($C1AC85, $C1AC85)
BattleSettleDamage:
    jsr.w BattleEnterPoints
    rts

; @routine C1:AC89 BattleNoteEnemyAction
; WHAT IT DOES: Writes down what an enemy did, in the four bytes each target keeps of its last attacker.
; HOW: The first byte is the enemy's number as a fighter, with bit 7 for a plain attack (action 1) and bit 6
; for a tech (action 2); the second is the tech's number. Other actions leave the second byte as it is.
; WAITS: no.
; Entry: a the enemy's number; the tech's number in the scratch place. Exit: the first byte in the scratch
; place.
    %at($C1AC89, $C1AC89)
BattleNoteEnemyAction:
    clc
    adc.b #$03
    ora.w attack_note
    sta.w attack_note
    stz.w attack_note+3
    lda.w script_action_kind
    cmp.b #$00
    bne .L1
    stz.w attack_note+1
    bra .L3
.L1:
    cmp.b #$01
    bne .L2
    lda.w attack_note
    ora.b #$80
    sta.w attack_note
    stz.w attack_note+1
    lda.b #$04
    sta.w attack_step+5
    bra .L3
.L2:
    cmp.b #$02
    bne .L3
    lda.w attack_note
    ora.b #$40
    sta.w attack_note
    lda.b battle_work_table
    sta.w attack_note+1
.L3:
    lda.w attack_note
    sta.b battle_work_fifth
    rts

; @routine C1:ACCE BattleActionReachCode
; WHAT IT DOES: Turns the current action's code for its reach into the number the display uses.
; HOW: 1 and 2 become 4, 3 and 4 become 13, any other stays.
; WAITS: no.
; Entry: the code. Exit: the number in the scratch place and in A, high byte 0.
    %at($C1ACCE, $C1ACCE)
BattleActionReachCode:
    tdc
    lda.w script_action_reach
    tax
    cpx.w #$0001
    bne .L1
    lda.b #$04
.L1:
    cpx.w #$0002
    bne .L2
    lda.b #$04
.L2:
    cpx.w #$0003
    bne .L3
    lda.b #$0D
.L3:
    cpx.w #$0004
    bne .L4
    lda.b #$0D
.L4:
    sta.b battle_work_table
    rts

; @routine C1:ACF2 BattleOrderEnemyAction
; WHAT IT DOES: Puts who acts, the kind of action and its number into the order for the battle display.
; HOW: Four bytes.
; WAITS: no.
; Entry: the enemy's action. Exit: nothing.
    %at($C1ACF2, $C1ACF2)
BattleOrderEnemyAction:
    tdc
    sta.w action_order_start
    lda.w turn_actor
    sta.w action_actor
    lda.w script_action_kind
    sta.w action_kind
    lda.w script_action_number
    sta.w action_number
    rts

; @routine C1:AD09 BattleOrderMainTarget
; WHAT IT DOES: Puts the first target into the order for the battle display, as a bit.
; HOW: Bit 15 is fighter 0, bit 14 fighter 1 and so on. Without a target the word is 0.
; WAITS: no.
; Entry: the list; the carry goes through if it is empty. Exit: A 0, or 255 if the first entry is empty; the
; carry of the last thing done.
    %at($C1AD09, $C1AD09)
BattleOrderMainTarget:
    tdc
    tax
    stx.w action_main_target
    lda.w chosen_count
    beq .L3
    lda.w chosen_targets
    cmp.b #$FF
    beq .L3
    tax
    stx.b battle_work_first
    rep #$20
    lda.w #$8000
.L1:
    ldx.b battle_work_first
    beq .L2
    lsr a
    dec.b battle_work_first
    bra .L1
.L2:
    ora.w action_main_target
    sta.w action_main_target
    tdc
    sep #$20
.L3:
    rts

; @routine C1:AD35 BattleOrderOtherTargets
; WHAT IT DOES: Puts all targets but the first into the order for the battle display, as bits.
; HOW: From the last down to the second; the bits are as for the first target.
; WAITS: no.
; Entry: the list; the carry goes through if there are none. Exit: A 0; the carry of the last thing done.
    %at($C1AD35, $C1AD35)
BattleOrderOtherTargets:
    tdc
    tax
    stx.w action_all_targets
    lda.w chosen_count
    beq .L4
    sta.b battle_work_fighter
.L1:
    dec.b battle_work_fighter
    lda.b battle_work_fighter
    beq .L4
    tax
    lda.w chosen_targets,x
    tax
    stx.b battle_work_first
    rep #$20
    lda.w #$8000
.L2:
    ldx.b battle_work_first
    beq .L3
    lsr a
    dec.b battle_work_first
    bra .L2
.L3:
    ora.w action_all_targets
    sta.w action_all_targets
    tdc
    sep #$20
    bra .L1
.L4:
    rts

; @routine C1:AE21 BattleTargetTakeMarked
; WHAT IT DOES: Takes one fighter with bit 7 set out of the list made by a script's condition.
; HOW: Goes along the battle's shuffled order of fighters. When a number of the list is met there, the entry
; looked at for bit 7 is the one at the place in the order, not the one just met. A list of one entry without
; bit 7 gives fighter 1. With nobody found the count of failures goes up.
; WAITS: no.
; Entry: the list; A's high byte comes back if the list is empty. Exit: A's high byte, else 0.
    %at($C1AE21, $C1AE21)
BattleTargetTakeMarked:
    lda.w chosen_count
    beq .L7
    cmp.b #$01
    beq .L4
    tdc
    tax
    tay
.L1:
    lda.w chosen_targets,x
    and.b #$0F
    cmp.w fighter_order_drawn,y
    beq .L3
.L2:
    iny
    tya
    cmp.b #$0B
    bcc .L1
    tdc
    tay
    inx
    txa
    cmp.b #$0B
    bcc .L1
    bra .L7
.L3:
    lda.w chosen_targets,y
    bit.b #$80
    beq .L2
    bra .L6
.L4:
    tdc
    tax
.L5:
    lda.w chosen_targets,x
    bit.b #$80
    bne .L6
    inx
    txa
    cmp.w chosen_count
    bne .L5
.L6:
    and.b #$7F
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    bra .L8
.L7:
    inc.w script_result
.L8:
    rts

; @routine C1:AED3 BattleBringBackHiddenEnemy
; WHAT IT DOES: Looks for an enemy kind that was in the battle's start list but is not there now, and puts it
; back. Nothing is known to reach it.
; HOW: Compares the kind with both lists place by place; the first place that differs gets it, and bit 7 of
; its flags goes. If there is none the failure mark is set.
; WAITS: no.
; Entry: the kind in the scratch place. Exit: nothing.
    %at($C1AED3, $C1AED3)
BattleBringBackHiddenEnemy:
    tdc
    tax
    sta.w script_result
    lda.b battle_work_table
.L1:
    cmp.w who_takes_part+3,x
    bne .L2
    cmp.w who_stands+3,x
    bne .L3
.L2:
    inx
    cpx.w #$0008
    bcc .L1
    lda.b #$01
    sta.w script_result
    bra .L4
.L3:
    sta.w who_stands+3,x
    lda.w enemy_place_flags,x
    and.b #$7F
    sta.w enemy_place_flags,x
.L4:
    rts

; @routine C1:AEFD BattleRememberScriptTarget
; WHAT IT DOES: Keeps the first target of a script condition, for actions that mean the same fighter.
; HOW: The switch goes from 1 to 80 when the target is kept, and from 80 to 0 the next time.
; WAITS: no.
; Entry: the list and the switch. Exit: nothing.
    %at($C1AEFD, $C1AEFD)
BattleRememberScriptTarget:
    lda.w second_condition_mark
    bit.b #$01
    bne .L1
    lda.w second_condition_mark
    bit.b #$80
    bne .L2
    bra .L3
.L1:
    tdc
    lda.w chosen_targets
    and.b #$0F
    sta.w script_target_remembered
    lda.b #$80
    sta.w second_condition_mark
    bra .L3
.L2:
    tdc
    sta.w second_condition_mark
.L3:
    rts

; The jump table of BattleTargetByNumber.
    %at($C1B8BB, $C1B8BB)
BattleTargetChoice:
    dw lo16(BattleTargetNobody)
    dw lo16(BattleTargetWholeParty)
    dw lo16(BattleTargetEverybody)
    dw lo16(BattleTargetSelf)
    dw lo16(BattleTargetLastAttacker)
    dw lo16(BattleTargetMemberByChance)
    dw lo16(BattleTargetNearestMember)
    dw lo16(BattleTargetFarthestMember)
    dw lo16(BattleTargetWeakestMember)
    dw lo16(BattleTargetMemberAnyStateByte1)
    dw lo16(BattleTargetMemberAnyStateByte2)
    dw lo16(BattleTargetMemberAnyStateByte3)
    dw lo16(BattleTargetMemberAnyStateByte4)
    dw lo16(BattleTargetMemberAnyStateByte5)
    dw lo16(BattleTargetMemberAsleep)
    dw lo16(BattleTargetMemberStopped)
    dw lo16(BattleTargetMemberConfused)
    dw lo16(BattleTargetMemberStateByte5Bit2)
    dw lo16(BattleTargetMemberStateByte5Bit6)
    dw lo16(BattleTargetMemberStateByte4Bit4)
    dw lo16(BattleTargetMemberRecordByte1Bit3)
    dw lo16(BattleTargetOtherEnemies)
    dw lo16(BattleTargetAllEnemies)
    dw lo16(BattleTargetNearestOtherEnemy)
    dw lo16(BattleTargetFarthestOtherEnemy)
    dw lo16(BattleTargetWeakestEnemy)
    dw lo16(BattleTargetOthersAnyStateByte1)
    dw lo16(BattleTargetEnemiesAnyStateByte1)
    dw lo16(BattleTargetOthersAnyStateByte2)
    dw lo16(BattleTargetEnemiesAnyStateByte2)
    dw lo16(BattleTargetOthersAnyStateByte3)
    dw lo16(BattleTargetEnemiesAnyStateByte3)
    dw lo16(BattleTargetOthersAsleep)
    dw lo16(BattleTargetOthersStopped)
    dw lo16(BattleTargetOthersConfused)
    dw lo16(BattleTargetOthersStateByte5Bit6)
    dw lo16(BattleTargetOthersStateByte1Bit1)
    dw lo16(BattleTargetOthersRecordByte19Bit0)
    dw lo16(BattleTargetWeakestOtherEnemy)
    dw lo16(BattleTargetEnemyPlace1)
    dw lo16(BattleTargetEnemyPlace2)
    dw lo16(BattleTargetEnemyPlace3)
    dw lo16(BattleTargetEnemyPlace4)
    dw lo16(BattleTargetEnemyPlace5)
    dw lo16(BattleTargetEnemyPlace6)
    dw lo16(BattleTargetEnemyPlace7)
    dw lo16(BattleTargetEnemyPlace8)
    dw lo16(BattleTargetEnemyReserved)
    dw lo16(BattleTargetMemberPlace1)
    dw lo16(BattleTargetMemberPlace2)
    dw lo16(BattleTargetMemberPlace3)
    dw lo16(BattleTargetEnemyPlace1Again)
    dw lo16(BattleTargetEnemyPlace2Again)
    dw lo16(BattleTargetEnemyPlace3Again)
    dw lo16(BattleTargetEnemyPlace4Again)
    dw lo16(BattleTargetStrongestMember)
    dw lo16(BattleTargetOtherEnemyByChance)
