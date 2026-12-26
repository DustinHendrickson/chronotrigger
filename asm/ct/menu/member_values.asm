; What a character is worth with what he wears: attack, defence, and the seven abilities; and the
; hidden bag.

; @routine C2:90FC MenuHideBag
; WHAT IT DOES: Shows an empty bag for as long as the story keeps the party's things from them.
; HOW: If $0D7E is set the 256 items and their counts are copied away to $9B96, and the items are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C290FC, $C290F9)
MenuHideBag:
    php
    rep #$30
    lda.w bag_hidden
    beq .L1
    ldx.w #$2400
    ldy.w #$9B96
    lda.w #$01FF
    mvn $7E,$7E
    stz.w bag_items
    ldx.w #$2400
    ldy.w #$2402
    lda.w #$00FD
    mvn $7E,$7E
.L1:
    plp
    rts

; @routine C2:9121 MenuShowBagAgain
; WHAT IT DOES: Puts the real bag back after an empty one was shown.
; HOW: If $0D7E is set the items and counts are copied back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29121, $C2911E)
MenuShowBagAgain:
    php
    rep #$30
    lda.w bag_hidden
    beq .L1
    ldx.w #$9B96
    ldy.w #$2400
    lda.w #$01FF
    mvn $7E,$7E
.L1:
    plp
    rts

; @routine C2:9137 MenuUpdateMemberValues
; WHAT IT DOES: Works a character's values out again and writes them into his record.
; HOW: The working out is done on the copy; accessory $A8 doubles the sixth ability afterwards. The hit
; points, which may have come down to a lower most, and the eleven bytes of values go into the record, the
; values into the copy too.
; WAITS: no.
; Entry: his record copied, and its address at $6F. Exit: nothing.
    %at($C29137, $C29134)
MenuUpdateMemberValues:
    php
    jsr.w MenuWorkOutValues
    sep #$20
    lda.w member_copy+42
    cmp.b #$A8
    bne .L1
    asl.w new_abilities+5
.L1:
    rep #$30
    ldy.b member_record_place
    lda.w member_copy+3
    sta.w menu_work+3,y
    ldx.w #$9B1C
    tya
    clc
    adc.w #$0036
    tay
    lda.w #$000A
    mvn $7E,$7E
    ldx.w #$9B1C
    ldy.w #$9AC6
    lda.w #$000A
    mvn $7E,$7E
    plp
    rts

; @routine C2:916E MenuWorkOutValues
; WHAT IT DOES: Works out what the character in the copy is worth with what he wears.
; HOW: The four things worn are gone through, accessory first; they give the most hit points, the sum of
; armour and helmet, the weapon's strength, and what is added to the abilities. Each ability gets its sum, up
; to its own most. The attack is a sum of the character's own kind divided by 3 or 9, the defence his second
; ability, stamina, and the armour; both stop at 255.
; WAITS: no.
; Entry: the record copied to $9A90. Exit: nothing; the values are at $9B1C.
    %at($C2916E, $C2916B)
MenuWorkOutValues:
    php
    rep #$30
    stz.w worn_abilities
    ldx.w #$0DAE
    ldy.w #$0DB0
    lda.w #$0006
    mvn $7E,$7E
    sep #$30
    lda.b #$03
    sta.w worn_place
.L1:
    jsr.w MenuAddWornThing
    dec.w worn_place
    bpl .L1
    ldx.b #$06
.L2:
    lda.l ability_numbers,x
    tay
    lda.w member_copy+11,y
    clc
    adc.w worn_abilities,y
    cmp.l number_limits,x
    bcc .L3
    lda.l number_limits,x
.L3:
    sta.w new_abilities,y
    dex
    bpl .L2
    lda.w member_copy
    and.b #$07
    asl a
    tax
    jsr.w (MenuAttackTable,x)
    sta.l WRDIVB
    lda.w new_abilities+1
    clc
    adc.w worn_defence
    bcc .L4
    lda.b #$FF
.L4:
    sta.w new_defence
    lda.l RDDIVL
    tax
    lda.l RDDIVH
    beq .L5
    ldx.b #$FF
.L5:
    stx.w new_attack
    plp
    rts

; @routine C2:91EB MenuAttackByPower
; WHAT IT DOES: Works out the attack of those who strike with a weapon in the hand.
; HOW: Five times the weapon and twelve times the first ability, power, to be divided by nine.
; WAITS: no.
; Entry: nothing. Exit: the divisor; the sum is in the divider.
    %at($C291EB, $C291E8)
MenuAttackByPower:
    lda.b #$05
    sta.l WRMPYA
    lda.w worn_attack
    sta.l WRMPYB
    xba
    nop
    rep #$20
    lda.l RDMPYL
    sta.b menu_work
    sep #$20
    lda.b #$0C
    sta.l WRMPYA
    lda.w new_abilities
    sta.l WRMPYB
    nop
    rep #$21
    lda.b menu_work
    adc.l RDMPYL
    sta.l WRDIVL
    sep #$20
    lda.b #$09
    rts

; @routine C2:9223 MenuAttackByAim
; WHAT IT DOES: Works out the attack of the two who shoot.
; HOW: Twice the weapon and the fifth ability, aim, to be divided by three.
; WAITS: no.
; Entry: nothing. Exit: the divisor; the sum is in the divider.
    %at($C29223, $C29220)
MenuAttackByAim:
    stz.b menu_work+1
    lda.w worn_attack
    sta.b menu_work
    tdc
    lda.w new_abilities+4
    rep #$21
    adc.b menu_work
    asl a
    sta.l WRDIVL
    sep #$20
    lda.b #$03
    rts

; @routine C2:923C MenuAttackByLevel
; WHAT IT DOES: Works out the attack of the one who fights with bare hands.
; HOW: Sixteen times the first ability, power, and a number from a table by the level, to be divided by nine.
; WAITS: no.
; Entry: nothing. Exit: the divisor; the sum is in the divider.
    %at($C2923C, $C29239)
MenuAttackByLevel:
    lda.b #$10
    sta.l WRMPYA
    lda.w new_abilities
    sta.l WRMPYB
    lda.w member_copy+18
    asl a
    tax
    rep #$21
    lda.l bare_hand_attack,x
    adc.l RDMPYL
    sta.l WRDIVL
    sep #$20
    lda.b #$09
    rts

; @routine C2:9261 MenuAddWornThing
; WHAT IT DOES: Counts in one of the four things worn.
; HOW: The place at $0DAD, 0 weapon, 1 armour, 2 helmet, 3 accessory, picks the routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29261, $C2925E)
MenuAddWornThing:
    php
    sep #$30
    lda.w worn_place
    asl a
    tax
    jsr.w (MenuWornThingTable,x)
    plp
    rts

; @routine C2:9276 MenuAddWeapon
; WHAT IT DOES: Counts in the weapon.
; HOW: Its strength is kept at $0DB5; then what it does for the abilities.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29276, $C29273)
MenuAddWeapon:
    ldx.w member_copy+41
    lda.w item_strengths,x
    sta.w worn_attack
    bra MenuAddToAbilities

; @routine C2:9281 MenuAddArmour
; WHAT IT DOES: Counts in the armour.
; HOW: As something that protects.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29281, $C2927E)
MenuAddArmour:
    ldx.w member_copy+40
    bra MenuAddProtection

; @routine C2:9286 MenuAddHelmet
; WHAT IT DOES: Counts in the helmet.
; HOW: As something that protects.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29286, $C29283)
MenuAddHelmet:
    ldx.w member_copy+39

; @routine C2:9289 MenuAddProtection
; WHAT IT DOES: Counts in something that protects.
; HOW: Its strength is added at $0DB6; then what it does for the abilities.
; WAITS: no.
; Entry: item. Exit: nothing.
    %at($C29289, $C29286)
MenuAddProtection:
    lda.w item_strengths,x
    clc
    adc.w worn_defence
    sta.w worn_defence
    bra MenuAddToAbilities

; @routine C2:9295 MenuAddAccessory
; WHAT IT DOES: Counts in the accessory.
; HOW: Works out the most hit points: a half more with $A1, a quarter more with $A0, at most 999. If the
; character has more than that now he loses what is over. Then what it does for the abilities.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29295, $C29292)
MenuAddAccessory:
    rep #$20
    ldx.w member_copy+42
    lda.w member_copy+5
    cpx.b #$A1
    beq .L2
    cpx.b #$A0
    beq .L1
    lda.w #$0000
.L1:
    lsr a
.L2:
    lsr a
    clc
    adc.w member_copy+5
    cmp.w #$03E7
    bcc .L3
    lda.w #$03E7
.L3:
    sta.w new_most_hit_points
    cmp.w member_copy+3
    bcs MenuAddToAbilities
    sta.w member_copy+3

; @routine C2:92C1 MenuAddToAbilities
; WHAT IT DOES: Counts in what a thing worn adds to the abilities.
; HOW: The item names one of a list of extras: a byte with a bit for each ability, and how much is added to
; those.
; WAITS: no.
; Entry: item. Exit: nothing.
    %at($C292C1, $C292BE)
MenuAddToAbilities:
    php
    rep #$20
    lda.w item_ability_extras,x
    and.w #$00FF
    beq .L3
    asl a
    tax
    lda.l ability_extras,x
    and.w #$FFFE
    sta.b menu_work
    sep #$30
    ldx.b #$00
.L1:
    asl.b menu_work
    bcc .L2
    lda.l ability_numbers,x
    tay
    lda.b menu_work+1
    clc
    adc.w worn_abilities,y
    sta.w worn_abilities,y
.L2:
    inx
    lda.b menu_work
    bne .L1
.L3:
    plp
    rts

; @routine C2:93A8 MenuCanWear
; WHAT IT DOES: Tells whether the character shown can wear an item.
; HOW: The item has a bit for each character; the whole byte is kept at $0D71 for others to look at. It does
; the same whichever width the index registers have.
; WAITS: no.
; Entry: the item at $04C9, the character's record at $9A90. Exit: his bit, or 0.
    %at($C293A8, $C293A5)
MenuCanWear:
    phx
    php
    sep #$30
    ldx.w item_chosen
    lda.w item_wearers,x
    sta.w item_users
    ldx.w member_copy
    and.l bit_masks_high_first,x
    plp
    plx
    rts

; The jump table of MenuWorkOutValues.
    %at($C291DB, $C291D8)
MenuAttackTable:
    dw lo16(MenuAttackByPower)
    dw lo16(MenuAttackByAim)
    dw lo16(MenuAttackByAim)
    dw lo16(MenuAttackByPower)
    dw lo16(MenuAttackByPower)
    dw lo16(MenuAttackByLevel)
    dw lo16(MenuAttackByPower)
    dw lo16(MenuAttackByPower)

; The jump table of MenuAddWornThing.
    %at($C2926E, $C2926B)
MenuWornThingTable:
    dw lo16(MenuAddWeapon)
    dw lo16(MenuAddArmour)
    dw lo16(MenuAddHelmet)
    dw lo16(MenuAddAccessory)
