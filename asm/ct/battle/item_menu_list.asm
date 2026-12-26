; The list behind the battle's item menu: 256 places of 5 bytes, each with an item, how it may be used and
; how many there are. The party's weapons have a short list of the same form.

; @routine FD:AEF2 BattleListWeapons
; WHAT IT DOES: Makes the short list of the party's weapons that the item menu shows apart.
; HOW: Three places of 5 bytes. The weapon's record names the character who can use it; if he is in the
; battle, the bit of his place is noted.
; WAITS: no.
; Entry: the party's records. Exit: A only its high byte; the carry set.
    %at($FDAEF2, $FDAEF2)
BattleListWeapons:
    tdc
    tax
.L1:
    sta.l bank0(party_equipment),x
    inx
    cpx.w #$000F
    bne .L1
    tdc
    tax
    stx.b battle_work_fighter
    stx.b battle_work_third
.L2:
    ldx.b battle_work_fighter
    rep #$20
    txa
    asl a
    tax
    lda.l fighter_record_places,x
    tax
    tdc
    sep #$20
    lda.w record_weapon,x
    sta.b battle_work_item
    beq .L8
    tax
    stx.b battle_factor_or_dividend
    lda.b #$06
    tax
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_record
    lda.b battle_work_item
    ldx.b battle_work_third
    sta.l bank0(party_equipment),x
    tdc
    tay
    ldx.b battle_work_record
    lda.l weapon_users,x
.L3:
    bit.b #$80
    bne .L4
    asl a
    iny
    cpy.w #$0008
    bcc .L3
.L4:
    lda.w member_place_of,y
    bmi .L7
    tax
    lda.b #$80
.L5:
    dex
    bmi .L6
    lsr a
    bra .L5
.L6:
    ldx.b battle_work_third
    sta.l bank0(party_equipment)+4,x
.L7:
    ldx.b battle_work_fighter
    lda.b #$80
    ldx.b battle_work_third
    sta.w party_equipment+2,x
    lda.b #$01
    sta.w party_equipment+3,x
.L8:
    rep #$20
    lda.b battle_work_third
    clc
    adc.w #$0005
    sta.b battle_work_third
    tdc
    sep #$20
    inc.b battle_work_fighter
    lda.b battle_work_fighter
    cmp.b #$03
    bcs .L9
    jmp.w .L2
.L9:
    rtl

; @routine FD:AF80 BattleListItem
; WHAT IT DOES: Puts an item in the next place of the item menu's list.
; HOW: The number is tested, but both ways lead to the same place: weapons once went another way.
; WAITS: no.
; Entry: A the item, the place at $04, how many there are at $0E. Exit: a mark that is not 0 when the item
; cannot be used in battle; A only its high byte.
    %at($FDAF80, $FDAF80)
BattleListItem:
    stz.w action_failed
    sta.b battle_work_item
    cmp.b #$5A
    bcs BattleListUsableItem
    bra BattleListUsableItem

; @routine FD:AF8B BattleListWeapon
; WHAT IT DOES: Puts a weapon in the item menu's list, with the bit of the member who can use it.
; HOW: The record names the character; a weapon nobody can use leaves the place empty. Nothing is known to
; reach it.
; WAITS: no.
; Entry: A the weapon, the place at $04, how many at $0E; the carry goes through the product. Exit: nothing.
    %at($FDAF8B, $FDAF8B)
BattleListWeapon:
    ldx.b battle_work_record
    sta.w battle_item_list,x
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
    sta.w battle_item_list,x
    bra BattleListNextPlace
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
    sta.w battle_item_list+4,x
.L5:
    lda.b #$80
    ldx.b battle_work_record
    sta.w battle_item_list+2,x
    bra BattleListItemCount

; @routine FD:AFD7 BattleListUsableItem
; WHAT IT DOES: Puts an item in the list if it can be used in battle.
; HOW: Only items from a certain number on, whose record of three bytes has the bit for it. The list gets how
; it chooses its targets and the rest of the record's first byte.
; WAITS: no.
; Entry: the item at $06, the place at $04; A only its high byte. Exit: A only its high byte.
    %at($FDAFD7, $FDAFD7)
BattleListUsableItem:
    lda.b battle_work_item
    cmp.b #$BC
    bcc BattleListItemNot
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
    beq BattleListItemNot
    lda.b battle_work_item
    ldx.b battle_work_record
    sta.w battle_item_list,x
    ldx.b battle_work_third
    lda.l item_reach,x
    ldx.b battle_work_record
    sta.w battle_item_list+1,x
    ldx.b battle_work_fighter
    lda.l item_use_records,x
    and.b #$7F
    ldx.b battle_work_record
    sta.w battle_item_list+2,x

; @routine FD:B015 BattleListItemCount
; WHAT IT DOES: Writes how many there are of the item just put in the list, and goes on to the next place.
; HOW: The fourth byte of the place.
; WAITS: no.
; Entry: the count at $0E, the place at $04. Exit: A only its high byte.
    %at($FDB015, $FDB015)
BattleListItemCount:
    lda.b battle_work_table
    ldx.b battle_work_record
    sta.w battle_item_list+3,x

; @routine FD:B01C BattleListNextPlace
; WHAT IT DOES: Goes on to the next place of the list.
; HOW: 5 bytes further.
; WAITS: no.
; Entry: the place at $04. Exit: A only its high byte.
    %at($FDB01C, $FDB01C)
BattleListNextPlace:
    rep #$20
    lda.b battle_work_record
    clc
    adc.w #$0005
    sta.b battle_work_record
    tdc
    sep #$20
    bra BattleListItemDone

; @routine FD:B02B BattleListItemNot
; WHAT IT DOES: Marks that an item was not put in the list.
; HOW: Counts the mark up; the place in the list stays free for the next item.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB02B, $FDB02B)
BattleListItemNot:
    inc.w action_failed

; @routine FD:B02E BattleListItemDone
; WHAT IT DOES: Counts an item of the party's store as dealt with.
; HOW: Two counters: the place in the store, and one whose return to 0 ends the loop after 256.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB02E, $FDB02E)
BattleListItemDone:
    inc.b battle_work_first
    inc.b battle_work_second
    rtl
