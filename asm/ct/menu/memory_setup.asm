; What the menus fill in before anything is shown: a new game's memory, the item tables, the bag tidied.

; @routine C2:956E MenuNewGameMemory
; WHAT IT DOES: Makes the memory as it is at the beginning of a new game.
; HOW: The event memory and the settings are done first. The bag is emptied, the seven characters' records
; are copied from the ROM, there is no money, the first character stands alone in the marching order and
; alone has joined.
; WAITS: no.
; Entry: nothing. Exit: a word with $FF in its high byte.
    %at($C2956E, $C2956B)
MenuNewGameMemory:
    php
    rep #$30
    jsr.w MenuClearEventMemory
    stz.w bag_items
    ldx.w #$2400
    ldy.w #$2402
    lda.w #$01FD
    mvn $7E,$7E
    ldx.w #$0000
    ldy.w #$2600
    lda.w #$027F
    mvn $7E,$CC
    stz.w party_money
    stz.w party_money+1
    lda.w #$0080
    sta.w party_members
    sta.w members_joined
    ldx.w #$2980
    ldy.w #$2981
    lda.w #$0007
    mvn $7E,$7E
    stz.w saved_place_data
    ldx.w #$2C7C
    ldy.w #$2C7E
    lda.w #$001B
    mvn $7E,$7E
    plp
    rts

; @routine C2:95BB MenuClearEventMemory
; WHAT IT DOES: Clears the event memory, the clock and the settings, and gives the settings their first
; values.
; HOW: $7F:0000 to $01FF, $0400 to $04FF and thirty-two bytes from $2990. Then twelve bytes from the ROM
; become the settings and buttons, and the last nine of them also go to $0408.
; WAITS: no.
; Entry: nothing. Exit: a word with $FF in its high byte.
    %at($C295BB, $C295B8)
MenuClearEventMemory:
    php
    rep #$30
    phb
    lda.w #$0000
    sta.l story_progress
    ldx.w #$0000
    ldy.w #$0002
    lda.w #$01FD
    mvn $7F,$7F
    plb
    stz.w play_time
    ldx.w #$0400
    ldy.w #$0402
    lda.w #$00FD
    mvn $7E,$7E
    stz.w game_settings
    ldx.w #$2990
    ldy.w #$2992
    lda.w #$001D
    mvn $7E,$7E
    ldx.w #ver($FCA6,$FD85)
    ldy.w #$2990
    lda.w #$000B
    mvn $7E,$C2
    ldx.w #ver($FCA9,$FD88)
    ldy.w #$0408
    lda.w #$0008
    mvn $7E,$C2
    plp
    rts

; @routine C2:9875 MenuBuildItemTables
; WHAT IT DOES: Gets the bag, the characters and the facts about all items ready for the screens.
; HOW: The bag is tidied and the marks for what the story and the place allow are set. For each of the 242
; items the flags, the price, who can use it and what it adds are gathered from its class's table into tables
; of their own from $7700, and the address of its name into another. Accessories say in a second table
; whether they add to abilities; for all that is worn the strength is gathered too. Away from a world map and
; from a save point the item $C8 loses its mark as usable. Then who may use techniques and all characters'
; values are worked out, and the money is copied for the counter on the screen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29875, $C29866)
MenuBuildItemTables:
    php
    rep #$30
    jsr.w MenuTidyBag
    stz.w things_taken_away
    stz.w bag_hidden
    lda.l story_marks
    bit.w #$0001
    beq .L1
    dec.w things_taken_away
    bit.w #$0002
    bne .L1
    dec.w bag_hidden
.L1:
    stz.w not_on_world_map
    stz.w no_shelter_here
    lda.w #$FFFF
    sta.w active_members_only
    lda.w place_number
    cmp.w #$01F0
    bcs .L2
    dec.w not_on_world_map
    lda.l place_marks
    bmi .L2
    dec.w no_shelter_here
.L2:
    stz.b menu_work
.L3:
    sep #$20
    lda.b menu_work
    jsr.w MenuItemGeneralData
    ldy.b menu_work
    lda.l battle_data_bank,x
    and.b #$1E
    sta.w item_or_tech_flags,y
    lda.l item_entry_3,x
    sta.w item_wearers,y
    lda.l item_entry_4,x
    sta.w item_ability_extras,y
    rep #$20
    lda.b menu_work
    asl a
    tay
    lda.l item_entry_1,x
    sta.w item_values,y
    inc.b menu_work
    lda.b menu_work
    cmp.w #$00F2
    bcc .L3
    lda.w #$0B5E
    sta.b menu_work
    ldy.b menu_zero
.L4:
    lda.b menu_work
    sta.w item_names,y
    clc
    adc.w #ver($000B,$0009)
    sta.b menu_work
    iny
    iny
    cpy.w #$01E4
    bcc .L4
    stz.w item_wearers+188
    ldx.w #$7ABC
    ldy.w #$7ABE
    lda.w #$0033
    mvn $7E,$7E
    stz.w item_ability_extras+148
    ldx.w #$7B94
    ldy.w #$7B96
    lda.w #$005B
    mvn $7E,$7E
    lda.w #$0094
    sta.b menu_work
    sep #$20
.L5:
    lda.b menu_work
    jsr.w MenuItemClass
    jsr.w MenuItemEffectData
    ldy.b menu_work
    lda.l item_entry_1,x
    bit.b #$40
    beq .L6
    lda.l item_entry_2,x
    sta.w item_ability_extras,y
.L6:
    inc.b menu_work
    lda.b menu_work
    cmp.b #$BC
    bcc .L5
    stz.b menu_work
    stz.b menu_work+1
.L7:
    lda.b menu_work
    jsr.w MenuItemClass
    jsr.w MenuItemEffectData
    ldy.b menu_work
    lda.l battle_data_bank,x
    sta.w item_strengths,y
    inc.b menu_work
    lda.b menu_work
    cmp.b #$94
    bcc .L7
    lda.w no_shelter_here
    beq .L8
    lda.b #$02
    trb.w item_or_tech_flags+200
.L8:
    jsl MenuTechListsMake
    jsr.w MenuUpdateAllValues
    ldx.w party_money
    stx.w money_shown
    lda.w party_money+2
    sta.w money_shown_high
    plp
    rts

; @routine C2:9988 MenuTidyBag
; WHAT IT DOES: Takes out of the bag what should not be there.
; HOW: Each of the 256 places with a count of 0, no item, one of the numbers for nothing worn, or a number
; that is no item becomes empty.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29988, $C29979)
MenuTidyBag:
    php
    sep #$30
    ldx.b #$00
.L1:
    lda.w bag_counts,x
    beq .L2
    lda.w bag_items,x
    beq .L2
    cmp.b #$5A
    beq .L2
    cmp.b #$7B
    beq .L2
    cmp.b #$94
    beq .L2
    cmp.b #$F2
    bcc .L3
.L2:
    stz.w bag_items,x
    stz.w bag_counts,x
.L3:
    inx
    bne .L1
    plp
    rts

; @routine C2:99B2 MenuUpdateAllValues
; WHAT IT DOES: Works out the values of all seven characters again.
; HOW: Copies each record, works its values out and writes them back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C299B2, $C299A3)
MenuUpdateAllValues:
    php
    rep #$30
    stz.b menu_work+2
.L1:
    lda.b menu_work+2
    jsr.w MenuCopyMember
    jsr.w MenuUpdateMemberValues
    inc.b menu_work+2
    lda.b menu_work+2
    cmp.w #$0007
    bcc .L1
    plp
    rts
