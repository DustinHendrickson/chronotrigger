; Whom an enemy's script action is meant for: by chance, by distance, and by how much HP is left.

; @routine C1:A452 BattleTargetMemberByChance
; WHAT IT DOES: Target choice 5: a party member drawn by chance.
; HOW: Settles who still stands first, then draws a number below 99 and cuts it at 33 and 66, again and again
; until a member who stands comes out. With the whole party down the list stays empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A452, $C1A452)
BattleTargetMemberByChance:
    stz.w chosen_count
    lda.w party_all_down
    bne .L6
.L1:
    ldx.w #$0000
    ldy.w #$0000
    jsr.w BattleUpdateFighterStands
    ldx.w #$0080
    ldy.w #$0001
    jsr.w BattleUpdateFighterStands
    ldx.w #$0100
    ldy.w #$0002
    jsr.w BattleUpdateFighterStands
    lda.w who_stands
    bpl .L2
    lda.w who_stands+1
    bpl .L2
    lda.w who_stands+2
    bpl .L2
    bra .L6
.L2:
    tdc
    tax
    lda.b #$63
    jsr.w BattleRandomBetween
    cmp.b #$21
    bcs .L3
    lda.b #$00
    bra .L5
.L3:
    cmp.b #$42
    bcs .L4
    lda.b #$01
    bra .L5
.L4:
    lda.b #$02
.L5:
    tay
    lda.w who_stands,y
    bmi .L1
    tya
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
.L6:
    rts

; @routine C1:A4AF BattleTargetNearestMember
; WHAT IT DOES: Target choice 6: the party member nearest to the enemy.
; HOW: The battle display's distance service finds the member; the list stays empty if there is none or the
; one found no longer stands.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A4AF, $C1A4AF)
BattleTargetNearestMember:
    tdc
    sta.w chosen_count
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    tdc
    sta.w distance_question
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    tdc
    lda.w found_fighter
    bmi .L1
    tax
    lda.w who_stands,x
    bmi .L1
    lda.w found_fighter
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    sta.w targets_left
.L1:
    rts

; @routine C1:A4E0 BattleTargetFarthestMember
; WHAT IT DOES: Target choice 7: the party member farthest from the enemy.
; HOW: The battle display's distance service finds the member; the list stays empty if there is none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A4E0, $C1A4E0)
BattleTargetFarthestMember:
    tdc
    sta.w chosen_count
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$01
    sta.w distance_question
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w found_fighter
    bmi .L1
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    sta.w targets_left
.L1:
    rts

; @routine C1:A508 BattleTargetWeakestMember
; WHAT IT DOES: Target choice 8: the party member with the least HP, but not none.
; HOW: The first member's HP should be the number to beat, and 32767 if it is 0. The test for that looks at a
; register that is always 0, so 32767 always stands there: the second or third member is taken whenever one
; of them has HP, and the first only when both are down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A508, $C1A508)
BattleTargetWeakestMember:
    tdc
    ldy.w fighter_hp
    cmp.b #$00
    bne .L1
    ldy.w #$7FFF
.L1:
    sty.b battle_work_fighter
    stz.w chosen_targets
    ldy.w second_member_hp
    beq .L2
    cpy.b battle_work_fighter
    bcs .L2
    sty.b battle_work_fighter
    lda.b #$01
    sta.w chosen_targets
.L2:
    ldy.w third_member_hp
    beq .L3
    cpy.b battle_work_fighter
    bcs .L3
    sty.b battle_work_fighter
    lda.b #$02
    sta.w chosen_targets
.L3:
    tdc
    lda.b #$01
    sta.w chosen_count
    stz.b battle_work_fighter+1
    rts

; @routine C1:A709 BattleTargetNearestOtherEnemy
; WHAT IT DOES: Target choice 17: the other enemy nearest to the actor.
; HOW: The battle display's distance service; the actor itself as the answer means there is none.
; WAITS: no.
; Entry: A's high byte goes on to the service. Exit: nothing.
    %at($C1A709, $C1A709)
BattleTargetNearestOtherEnemy:
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$02
    sta.w distance_question
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w found_fighter
    cmp.w distance_asker
    bne .L1
    lda.b #$FF
    sta.w chosen_targets
    stz.w chosen_count
    bra .L2
.L1:
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
.L2:
    rts

; @routine C1:A737 BattleTargetFarthestOtherEnemy
; WHAT IT DOES: Target choice 18: the other enemy farthest from the actor.
; HOW: The battle display's distance service; the actor itself as the answer means there is none.
; WAITS: no.
; Entry: A's high byte goes on to the service. Exit: nothing.
    %at($C1A737, $C1A737)
BattleTargetFarthestOtherEnemy:
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w distance_asker
    lda.b #$03
    sta.w distance_question
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    lda.w found_fighter
    cmp.w distance_asker
    bne .L1
    lda.b #$FF
    sta.w chosen_targets
    stz.w chosen_count
    bra .L2
.L1:
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
.L2:
    rts

; @routine C1:A765 BattleTargetWeakestEnemy
; WHAT IT DOES: Target choice 19: the enemy with the least HP, but not none; the actor may be it.
; HOW: Goes through the enemies who are in the battle and keeps the least HP seen. The list has one entry
; even if nobody was found.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A765, $C1A765)
BattleTargetWeakestEnemy:
    ldy.w #$FFFF
    sty.b battle_work_fighter
    tdc
    lda.b #$03
    sta.b battle_work_table
.L1:
    lda.b battle_work_table
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L2
    lda.b battle_work_table
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    ldy.w battle_work_fighter+1,x
    beq .L2
    cpy.b battle_work_fighter
    bcs .L2
    sty.b battle_work_fighter
    sep #$20
    lda.b battle_work_table
    sta.w chosen_targets
.L2:
    sep #$20
    tdc
    inc.b battle_work_table
    lda.b battle_work_table
    cmp.b #$0B
    bcc .L1
    lda.b #$01
    sta.w chosen_count
    stz.b battle_work_fighter+1
    rts

; @routine C1:AA61 BattleTargetWeakestOtherEnemy
; WHAT IT DOES: Target choice 26: the other enemy with the least HP, but not none.
; HOW: As choice 19, with the actor left out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AA61, $C1AA61)
BattleTargetWeakestOtherEnemy:
    ldy.w #$FFFF
    sty.b battle_work_fighter
    tdc
    lda.b #$03
    sta.b battle_work_table
.L1:
    lda.b battle_work_table
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L2
    txa
    cmp.w turn_actor
    beq .L2
    lda.b battle_work_table
    asl a
    tax
    rep #$20
    lda.l fighter_record_places,x
    tax
    ldy.w battle_work_fighter+1,x
    beq .L2
    cpy.b battle_work_fighter
    bcs .L2
    sty.b battle_work_fighter
    sep #$20
    lda.b battle_work_table
    sta.w chosen_targets
.L2:
    sep #$20
    tdc
    inc.b battle_work_table
    lda.b battle_work_table
    cmp.b #$0B
    bcc .L1
    lda.b #$01
    sta.w chosen_count
    stz.b battle_work_fighter+1
    rts

; @routine C1:AB9B BattleTargetStrongestMember
; WHAT IT DOES: Target choice 37: the party member with the most HP.
; HOW: Each member with as much as the best so far or more takes over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB9B, $C1AB9B)
BattleTargetStrongestMember:
    tdc
    ldy.w fighter_hp
    sty.b battle_work_fighter
    stz.w chosen_targets
    ldy.w second_member_hp
    cpy.b battle_work_fighter
    bcc .L1
    sty.b battle_work_fighter
    lda.b #$01
    sta.w chosen_targets
.L1:
    ldy.w third_member_hp
    cpy.b battle_work_fighter
    bcc .L2
    sty.b battle_work_fighter
    lda.b #$02
    sta.w chosen_targets
.L2:
    tdc
    lda.b #$01
    sta.w chosen_count
    stz.b battle_work_fighter+1
    rts

; @routine C1:ABC9 BattleTargetOtherEnemyByChance
; WHAT IT DOES: Target choice 38: one of the other enemies, drawn by chance.
; HOW: Lists the others who are in the battle and draws a place in the list. The loop that should empty the
; rest of the list compares with 0 and stops after the second entry.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1ABC9, $C1ABC9)
BattleTargetOtherEnemyByChance:
    tdc
    stz.b saved_strength
    tax
    lda.w script_enemy
    clc
    adc.b #$03
    sta.b battle_work_third
    ldy.w #$0003
.L1:
    cpy.b battle_work_third
    beq .L2
    lda.w who_stands,y
    cmp.b #$FF
    beq .L2
    tya
    sta.w chosen_targets,x
    inx
.L2:
    iny
    cpy.w #$000B
    bne .L1
    txa
    cmp.b #$02
    bcc .L4
    ldx.w #$0000
    jsr.w BattleRandomBetween
    tax
    lda.w chosen_targets,x
    sta.w chosen_targets
    lda.b #$FF
    ldx.w #$0001
.L3:
    sta.w chosen_targets,x
    inx
    cpx.w #$0000
    bcc .L3
    lda.b #$01
.L4:
    sta.w chosen_count
    rts
