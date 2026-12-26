; Taking an item from an enemy in the middle of a battle.

; @routine C1:E9D5 BattleStealItem
; WHAT IT DOES: Tries to take an item from an enemy, as charming does.
; HOW: The chance, three times as high with one accessory, against a random number below 100. When it
; comes, the attack's added effect is run once more to decide between the two things an enemy may have on
; him. Each can be taken once: a mark for each is cleared even when the enemy's record has no item there.
; WAITS: no.
; Entry: the chance in the first number, attacker and target chosen; Y's low byte goes through. Exit: the
; first number 0 for an item taken, 254 for a miss, 255 for nothing left to take; how it ended is also noted
; for the display.
    %at($C1E9D5, $C1E9D5)
BattleStealItem:
    stz.w theft_outcome
    ldx.w attacker_record
    lda.w fighter_accessory,x
    cmp.b #$A5
    bne .L1
    lda.b attack_number_1
    asl a
    clc
    adc.b attack_number_1
    sta.b attack_number_1
.L1:
    lda.b attack_number_1
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b attack_number_1
    beq .L2
    bcc .L2
    lda.b #$FE
    sta.b attack_number_1
    sta.w theft_outcome
    bra .L6
.L2:
    tdc
    lda.w struck_fighter
    tax
    stx.b battle_work_fourth
    lda.w who_takes_part,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_third
    lda.w step_effect
    sta.b added_effect_kept
    jsr.w BattleRunEffect
    lda.b attack_number_3
    beq .L3
    ldx.b battle_work_fourth
    lda.w loot_marks_or_member_checked,x
    bit.b #$80
    beq .L3
    and.b #$7F
    sta.w loot_marks_or_member_checked,x
    inc.w theft_outcome
    ldx.b battle_work_third
    lda.l enemy_loot_records+5,x
    bra .L4
.L3:
    ldx.b battle_work_fourth
    lda.w loot_marks_or_member_checked,x
    bit.b #$40
    beq .L5
    and.b #$BF
    inc.w theft_outcome
    sta.w loot_marks_or_member_checked,x
    ldx.b battle_work_third
    lda.l enemy_loot_records+4,x
.L4:
    cmp.b #$00
    beq .L5
    sta.b battle_work_item
    jsl BattleWinItem
    lda.b #$00
    sta.b attack_number_1
    bra .L6
.L5:
    lda.b #$FF
    sta.b attack_number_1
    sta.w theft_outcome
.L6:
    rts

; @routine C1:EFD3 BattleAddItemToMenu
; WHAT IT DOES: Adds one of an item to the list the battle's item menu shows. Nothing is known to reach it.
; HOW: The list has 256 places of 5 bytes. If the item is in it, its count goes up, to at most 99.
; Otherwise it goes to the first empty place; with no empty place either, to the place in Y at the entry.
; An item that cannot be used in battle goes to the store of items instead.
; WAITS: no.
; Entry: the item's number at $06; Y as said. Exit: nothing.
    %at($C1EFD3, $C1EFD3)
BattleAddItemToMenu:
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_fighter
    stx.b battle_work_record
    stx.b battle_work_second
    stx.b battle_work_third
.L1:
    ldx.b battle_work_record
    lda.w battle_item_list,x
    cmp.b battle_work_item
    beq .L4
    cmp.b #$00
    bne .L2
    lda.b battle_work_fighter
    bne .L2
    txy
    inc.b battle_work_fighter
.L2:
    rep #$20
    lda.b battle_work_record
    clc
    adc.w #$0005
    sta.b battle_work_record
    cmp.w #$0500
    bcs .L3
    tdc
    sep #$20
    bra .L1
.L3:
    tdc
    sep #$20
    sty.b battle_work_record
    lda.b #$01
    sta.b battle_work_table
    lda.b battle_work_item
    jsl BattleListItem
    lda.w action_failed
    beq .L6
    lda.b battle_work_item
    tay
    jsr.w BattleAddItem
    stz.w action_failed
    bra .L6
.L4:
    ldx.b battle_work_record
    lda.w battle_item_list+3,x
    inc a
    cmp.b #$63
    bcc .L5
    lda.b #$63
.L5:
    sta.w battle_item_list+3,x
.L6:
    rts
