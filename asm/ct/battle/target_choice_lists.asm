; Whom an enemy's script action is meant for: the plain lists and the single, fixed fighters.

; @routine C1:A3F6 BattleTargetNobody
; WHAT IT DOES: Target choice 0: leaves the list as it is, which is empty.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A3F6, $C1A3F6)
BattleTargetNobody:
    rts

; @routine C1:A3F7 BattleTargetWholeParty
; WHAT IT DOES: Target choice 1: every party member who stands.
; HOW: Goes through the list of fighters who are in the battle.
; WAITS: no.
; Entry: nothing. Exit: how many there are.
    %at($C1A3F7, $C1A3F7)
BattleTargetWholeParty:
    tdc
    tax
    tay
.L1:
    lda.w who_stands,y
    cmp.b #$FF
    beq .L2
    tya
    sta.w chosen_targets,x
    inx
.L2:
    iny
    cpy.w #$0003
    bne .L1
    txa
    sta.w chosen_count
    rts

; @routine C1:A411 BattleTargetEverybody
; WHAT IT DOES: Target choice 2: every party member and every enemy who stands.
; HOW: The party's list, and the enemies after it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A411, $C1A411)
BattleTargetEverybody:
    jsr.w BattleTargetWholeParty
    ldy.w #$0003
.L1:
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
    sta.w chosen_count
    rts

; @routine C1:A42E BattleTargetSelf
; WHAT IT DOES: Target choice 3: the enemy itself.
; HOW: Its number among the enemies and 3.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A42E, $C1A42E)
BattleTargetSelf:
    lda.w script_enemy
    clc
    adc.b #$03
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:A43D BattleTargetLastAttacker
; WHAT IT DOES: Target choice 4: the one who struck this enemy last.
; HOW: The low 4 bits of the first of the four bytes that keep what was last done to the enemy.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A43D, $C1A43D)
BattleTargetLastAttacker:
    tdc
    lda.w script_enemy
    asl a
    asl a
    tax
    lda.w last_attack_notes+12,x
    and.b #$0F
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:A6C3 BattleTargetOtherEnemies
; WHAT IT DOES: Target choice 15: all enemies but the one who acts.
; HOW: Goes through the enemies who are in the battle and leaves the actor out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A6C3, $C1A6C3)
BattleTargetOtherEnemies:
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
    sta.w chosen_count
    rts

; @routine C1:A6ED BattleTargetAllEnemies
; WHAT IT DOES: Target choice 16: all enemies, the actor too.
; HOW: Goes through the enemies who are in the battle.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1A6ED, $C1A6ED)
BattleTargetAllEnemies:
    tdc
    tax
    ldy.w #$0003
.L1:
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
    sta.w chosen_count
    rts

; @routine C1:AAAB BattleTargetEnemyPlace1
; WHAT IT DOES: Target choice 27: the enemy in the first place.
; HOW: Fighter 3, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAAB, $C1AAAB)
BattleTargetEnemyPlace1:
    lda.b #$03
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAB6 BattleTargetEnemyPlace2
; WHAT IT DOES: Target choice 28: the enemy in the second place.
; HOW: Fighter 4, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAB6, $C1AAB6)
BattleTargetEnemyPlace2:
    lda.b #$04
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAC1 BattleTargetEnemyPlace3
; WHAT IT DOES: Target choice 29: the enemy in the third place.
; HOW: Fighter 5, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAC1, $C1AAC1)
BattleTargetEnemyPlace3:
    lda.b #$05
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AACC BattleTargetEnemyPlace4
; WHAT IT DOES: Target choice 2A: the enemy in the fourth place.
; HOW: Fighter 6, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AACC, $C1AACC)
BattleTargetEnemyPlace4:
    lda.b #$06
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAD7 BattleTargetEnemyPlace5
; WHAT IT DOES: Target choice 2B: the enemy in the fifth place.
; HOW: Fighter 7, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAD7, $C1AAD7)
BattleTargetEnemyPlace5:
    lda.b #$07
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAE2 BattleTargetEnemyPlace6
; WHAT IT DOES: Target choice 2C: the enemy in the sixth place.
; HOW: Fighter 8, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAE2, $C1AAE2)
BattleTargetEnemyPlace6:
    lda.b #$08
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAED BattleTargetEnemyPlace7
; WHAT IT DOES: Target choice 2D: the enemy in the seventh place.
; HOW: Fighter 9, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAED, $C1AAED)
BattleTargetEnemyPlace7:
    lda.b #$09
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AAF8 BattleTargetEnemyPlace8
; WHAT IT DOES: Target choice 2E: the enemy in the eighth place.
; HOW: Fighter 10, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AAF8, $C1AAF8)
BattleTargetEnemyPlace8:
    lda.b #$0A
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB4E BattleTargetMemberPlace1
; WHAT IT DOES: Target choice 30: the first party member.
; HOW: Fighter 0, whether the member stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB4E, $C1AB4E)
BattleTargetMemberPlace1:
    lda.b #$00
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB59 BattleTargetMemberPlace2
; WHAT IT DOES: Target choice 31: the second party member.
; HOW: Fighter 1, whether the member stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB59, $C1AB59)
BattleTargetMemberPlace2:
    lda.b #$01
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB64 BattleTargetMemberPlace3
; WHAT IT DOES: Target choice 32: the third party member.
; HOW: Fighter 2, whether the member stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB64, $C1AB64)
BattleTargetMemberPlace3:
    lda.b #$02
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB6F BattleTargetEnemyPlace1Again
; WHAT IT DOES: Target choice 33: the enemy in the first place, as choice 27.
; HOW: Fighter 3, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB6F, $C1AB6F)
BattleTargetEnemyPlace1Again:
    lda.b #$03
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB7A BattleTargetEnemyPlace2Again
; WHAT IT DOES: Target choice 34: the enemy in the second place, as choice 28.
; HOW: Fighter 4, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB7A, $C1AB7A)
BattleTargetEnemyPlace2Again:
    lda.b #$04
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB85 BattleTargetEnemyPlace3Again
; WHAT IT DOES: Target choice 35: the enemy in the third place, as choice 29.
; HOW: Fighter 5, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB85, $C1AB85)
BattleTargetEnemyPlace3Again:
    lda.b #$05
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts

; @routine C1:AB90 BattleTargetEnemyPlace4Again
; WHAT IT DOES: Target choice 36: the enemy in the fourth place, as choice 2A.
; HOW: Fighter 6, whether it stands or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1AB90, $C1AB90)
BattleTargetEnemyPlace4Again:
    lda.b #$06
    sta.w chosen_targets
    lda.b #$01
    sta.w chosen_count
    rts
