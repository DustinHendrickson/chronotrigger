; An item taken from an enemy during the battle: shown by the display, and put where it belongs.

; @routine FD:B655 BattleWinItem
; WHAT IT DOES: Gives the party an item in the middle of a battle.
; HOW: Finds the place of the acting member in a list of 8 bytes for each, then goes on by the kind of the
; item. The number is tested, but both ways lead to the same place.
; WAITS: no.
; Entry: the item at $06, the member who acts; the carry goes through the product. Exit: nothing.
    %at($FDB655, $FDB655)
BattleWinItem:
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_fighter
    stx.b battle_work_record
    stx.b battle_work_second
    stx.b battle_work_third
    lda.w turn_actor
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0008
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_record
    stz.w action_failed
    lda.b battle_work_item
    cmp.b #$5A
    bcs BattleWinUsableItem
    bra BattleWinUsableItem

; @routine FD:B67F BattleWinWeapon
; WHAT IT DOES: Would enter a weapon that was won, with the bit of the member who can use it.
; HOW: As when the item menu's list is made. Nothing is known to reach it.
; WAITS: no.
; Entry: A the weapon, the place at $04; the carry goes through the product. Exit: nothing.
    %at($FDB67F, $FDB67F)
BattleWinWeapon:
    ldx.b battle_work_record
    sta.w items_picked,x
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_fighter
    tdc
    tay
    ldx.b battle_work_fighter
    lda.l weapon_users,x
.L1:
    bit.b #$80
    bne .L2
    asl a
    iny
    cpy.w #$0008
    bcc .L1
    tdc
    ldx.b battle_work_record
    sta.w items_picked,x
    bra BattleWinItemForMenu
.L2:
    lda.w member_place_of,y
    bmi .L5
    tax
    lda.b #$80
.L3:
    dex
    bmi .L4
    lsr a
    bra .L3
.L4:
    ldx.b battle_work_record
    sta.w items_picked+4,x
.L5:
    lda.b #$80
    ldx.b battle_work_record
    sta.w items_picked+2,x
    bra BattleWinOneItem

; @routine FD:B6CB BattleWinUsableItem
; WHAT IT DOES: Enters an item that was won, if it can be used in battle.
; HOW: The same tests as when the item menu's list is made. Any other item only goes to the store.
; WAITS: no.
; Entry: the item at $06, the place at $04; A only its high byte. Exit: nothing.
    %at($FDB6CB, $FDB6CB)
BattleWinUsableItem:
    lda.b battle_work_item
    cmp.b #$BC
    bcc BattleWinItemForStore
    lda.b battle_work_item
    sec
    sbc.b #$BC
    tax
    stx.b battle_work_third
    asl a
    clc
    adc.b battle_work_third
    tax
    stx.b battle_work_fighter
    ldx.b battle_work_fighter
    lda.l item_use_records,x
    bit.b #$80
    beq BattleWinItemForStore
    lda.b battle_work_item
    ldx.b battle_work_record
    sta.w items_picked,x
    ldx.b battle_work_third
    lda.l item_reach,x
    ldx.b battle_work_record
    sta.w items_picked+1,x
    ldx.b battle_work_fighter
    lda.l item_use_records,x
    and.b #$7F
    ldx.b battle_work_record
    sta.w items_picked+2,x

; @routine FD:B709 BattleWinOneItem
; WHAT IT DOES: Writes that one of the item was won.
; HOW: The fourth byte of the place.
; WAITS: no.
; Entry: the place at $04; A only its high byte. Exit: nothing.
    %at($FDB709, $FDB709)
BattleWinOneItem:
    lda.b #$01
    ldx.b battle_work_record
    sta.w items_picked+3,x

; @routine FD:B710 BattleWinItemForMenu
; WHAT IT DOES: Marks for the display that the item goes into the item menu.
; HOW: One bit of the note on how the theft ended.
; WAITS: no.
; Entry: A only its high byte. Exit: nothing.
    %at($FDB710, $FDB710)
BattleWinItemForMenu:
    lda.w theft_outcome
    ora.b #$02
    sta.w theft_outcome
    bra BattleWinItemNotForStore

; @routine FD:B71A BattleWinItemForStore
; WHAT IT DOES: Has the item put in the party's store, because it cannot be used in battle.
; HOW: Sets the mark the last step looks at.
; WAITS: no.
; Entry: A only its high byte. Exit: nothing.
    %at($FDB71A, $FDB71A)
BattleWinItemForStore:
    inc.w action_failed
    bra BattleWinItemDone

; @routine FD:B71F BattleWinItemNotForStore
; WHAT IT DOES: Keeps the item out of the store: the menu has it.
; HOW: Clears the mark the last step looks at.
; WAITS: no.
; Entry: A only its high byte. Exit: nothing.
    %at($FDB71F, $FDB71F)
BattleWinItemNotForStore:
    stz.w action_failed

; @routine FD:B722 BattleWinItemDone
; WHAT IT DOES: Puts the item in the party's store if it was marked for it.
; HOW: Calls the routine for that and clears the mark.
; WAITS: no.
; Entry: the mark, the item at $06; A only its high byte. Exit: nothing.
    %at($FDB722, $FDB722)
BattleWinItemDone:
    lda.w action_failed
    beq .L1
    lda.b battle_work_item
    tay
    jsl BattleFarStoreItem
    stz.w action_failed
.L1:
    rtl
