; Using an item in the menu, and the facts about a thing to wear: on whom it works, how much, and
; what is left.

; @routine C2:AE91 MenuItemFacts
; WHAT IT DOES: Shows the facts about a thing to wear: its class and strength, and who can wear it.
; HOW: Names and numbers are laid out for the window's texts, then the window is drawn and switched on.
; WAITS: no.
; Entry: the item at $04C9. Exit: the last sending's answer; nobody looks at it.
    %at($C2AE91, $C2AEB1)
MenuItemFacts:
    php
    sep #$20
    jsr.w MenuItemWindowPlace
    jsr.w MenuItemWearers
    jsr.w MenuItemStrength
    ldx.w #ver($C0D5,$BEF9)
    jsr.w MenuCommandsRun
    lda.b #$04
    tsb.w line_table_marks
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC37,$FD16)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:AEB6 MenuItemWearers
; WHAT IT DOES: Lists the names of those who can wear the item.
; HOW: Of the item's bits for the characters only those of the ones who have joined count. The names are
; copied one behind the other to $9890.
; WAITS: no.
; Entry: the item at $04C9. Exit: nothing.
    %at($C2AEB6, $C2AED6)
MenuItemWearers:
    php
    rep #$30
    stz.w menu_work_block
    ldx.w #$9890
    ldy.w #$9892
    lda.w #$0027
    mvn $7E,$7E
    sep #$30
    ldx.w item_chosen
    lda.w item_wearers,x
    and.w members_joined
    sta.b menu_work
    lda.b #$06
    sta.l WRMPYA
    lda.b #$FF
    sta.b menu_work+1
    rep #$10
    ldy.w #$9890
.L1:
    inc.b menu_work+1
    asl.b menu_work
    bcs .L2
    lda.b menu_work
    bne .L1
    plp
    rts
.L2:
    lda.b menu_work+1
    sta.l WRMPYB
    rep #$21
    nop
    lda.w #$2C23
    adc.l RDMPYL
    tax
    lda.w #$0005
    mvn $7E,$7E
    sep #$20
    bra .L1

; @routine C2:AF0B MenuItemStrength
; WHAT IT DOES: Lays out a thing's strength and the word for what the strength is.
; HOW: The word comes from a table by the item's class; 0 and $FF behind it end the text.
; WAITS: no.
; Entry: the item at $04C9. Exit: nothing.
    %at($C2AF0B, $C2AF2B)
MenuItemStrength:
    php
    sep #$30
    ldx.w item_chosen
    lda.w item_strengths,x
    sta.w text_values
    rep #$30
    lda.w item_chosen
    jsr.w MenuItemClass
    lda.w item_class
    asl a
    tax
    lda.l strength_words,x
    tax
    ldy.w #$9990
    lda.w #ver($000A,$0007)
    mvn $7E,$FF
    lda.w #$00FF
if !JP == 0
    sta.w sorted_counts+11
else
    sta.w sorted_counts+8
endif
    plp
    rts

; @routine C2:AF42 MenuItemOpenMembers
; WHAT IT DOES: Opens the window with the characters an item can be used on.
; HOW: The windows and the figures are drawn; the figures appear a frame after the window. The American
; version hides them for that frame by a mark in each figure's place.
; WAITS: two frames.
; Entry: nothing. Exit: nothing.
    %at($C2AF42, $C2AF62)
MenuItemOpenMembers:
    php
    sep #$20
    ldx.w #ver($C0E4,$BF23)
    jsr.w MenuCommandsRun
    lda.b #$FF
    sta.w casting_figure
    jsr.w MenuCharactersHide
    jsr.w MenuItemWindowPlace
    ldx.w #ver($FC37,$FD16)
    jsr.w MenuQueueTransfer
    jsr.w MenuTaskPause
    jsr.w MenuItemDrawMembers
    lda.b #$01
    sta.w figure_tiles_limit
if !JP == 0
    jsr.w MenuItemFiguresHide
else
    jsr.w MenuFiguresTaskStart
endif
if !JP == 0
    jsr.w MenuFiguresTaskStart
else
    jsr.w MenuTaskPause
endif
if !JP == 0
    jsr.w MenuTaskPause
endif
    lda.b #$02
    sta.w figure_tiles_limit
if !JP == 0
    jsr.w MenuItemFiguresShow
endif
    stz.w target_row
    stz.w target_can_use
    lda.b #$04
    tsb.w line_table_marks
    plp
    rts

if !JP == 0
; @routine C2:AF85 MenuItemFiguresHide
; WHAT IT DOES: Marks all figures as not to be drawn, while their pictures are made ready. Only the American
; version has it.
; HOW: Sets bit 0 of the same byte in each of the seven places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AF85, $C2AF85)
MenuItemFiguresHide:
    lda.b #$01
    tsb.w figure_hidden
    tsb.w figure_slots_after_first+24
    tsb.w figure_slots_after_first+88
    tsb.w figure_slots_after_first+152
    tsb.w figure_slots_after_first+216
    tsb.w figure_slots_after_first+280
    tsb.w last_order_figure_hidden
    rts
endif

if !JP == 0
; @routine C2:AF9D MenuItemFiguresShow
; WHAT IT DOES: Takes the mark off again. Only the American version has it.
; HOW: Clears bit 0 in each of the seven places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AF9D, $C2AF9D)
MenuItemFiguresShow:
    lda.b #$01
    trb.w figure_hidden
    trb.w figure_slots_after_first+24
    trb.w figure_slots_after_first+88
    trb.w figure_slots_after_first+152
    trb.w figure_slots_after_first+216
    trb.w figure_slots_after_first+280
    trb.w last_order_figure_hidden
    rts
endif

; @routine C2:AFB5 MenuItemWindowPlace
; WHAT IT DOES: Shifts the columns so that the small window stands where it does not hide the item.
; HOW: 32 columns have a word for each of two layers. In the American version it is always the right half of
; the screen; in the Japanese the half where the item under the cursor is not, and the cursor's column goes
; along.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AFB5, $C2AF9F)
MenuItemWindowPlace:
    php
if !JP
    lda.w bag_cursor
    lsr a
    lda.b #$08
    bcs .J1
    lda.b #$78
.J1:
    sta.w target_column_1
    sta.w target_column_2
    sta.w target_column_3
endif
    rep #$30
    stz.w text_lines_map
    ldx.w #$4E00
    ldy.w #$4E02
    lda.w #$007D
    mvn $7E,$7E
if !JP
    lda.w bag_cursor
    lsr a
    bcc .J2
else
    lda.w #$6090
endif
if !JP
    lda.w #$60AF
else
    sta.w text_lines_map+30
endif
if !JP
    sta.w text_lines_map+66
else
    ldx.w #$4E1E
endif
if !JP
    ldx.w #$4E42
    ldy.w #$4E44
    lda.w #$0019
    mvn $7E,$7E
    bra .L1
.J2:
    lda.w #$6090
    sta.w item_window_shift_left
    ldx.w #$4E1E
endif
    ldy.w #$4E20
    lda.w #$0019
    mvn $7E,$7E
    lda.w #$60AF
    sta.w text_lines_map+94
    ldx.w #$4E5E
    ldy.w #$4E60
    lda.w #$0019
    mvn $7E,$7E
.L1:
    plp
    rts

; @routine C2:AFED MenuItemDrawMembers
; WHAT IT DOES: Draws the characters of the active party in the small window, each with his figure.
; HOW: One after the other until a row is empty. The figure's place on the screen comes from a table, and who
; has few hit points left stands in another pose. In the Japanese version the figures stand further right if
; the window does.
; WAITS: no.
; Entry: only the high byte of A counts, and it only goes on to the copying of the record. Exit: nothing.
    %at($C2AFED, $C2B004)
MenuItemDrawMembers:
    php
    rep #$30
if !JP
    ldy.b menu_zero
    lda.w bag_cursor
    lsr a
    bcs .J1
    ldy.w #$7000
.J1:
    sty.b menu_work_22
endif
    ldx.w #$3580
    stx.b tile_map_place
    stz.b text_tile
    stz.b member_row
.L1:
    rep #$30
    jsr.w MenuCopyChosenMember
    ora.b menu_zero
    bne .L3
    jsr.w MenuNameAndColour
    ldx.w #ver($BE0E,$BC32)
    jsr.w MenuCommandsRun
    lda.w member_copy
    jsr.w MenuFigureSlot
    lda.b member_row
    asl a
    tax
    lda.l item_figure_places,x
if !JP
    adc.b menu_work_22
endif
    sta.w figure_place,y
    lda.b tile_map_place
    clc
    adc.w #$0140
    sta.b tile_map_place
    sep #$20
    lda.b #$00
    sta.w figure_hidden,y
    lda.w hit_points_palette
    beq .L2
    lda.b #$12
.L2:
    sta.w figure_pose,y
    inc.b member_row
    lda.b member_row
    cmp.b party_count
    bcc .L1
.L3:
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    plp
    rts

; @routine C2:B0AB MenuItemUse
; WHAT IT DOES: Uses the item under the cursor.
; HOW: Two tables say on whom it works, what it heals and how much; an amount of 15 stands for everything.
; The highest bit set in the first byte of its entry picks what is done: healing for the first and the fourth
; bit, the fourth with chance; the fifth is the item for the whole party, no bit the ones that raise an
; ability for good.
; WAITS: while the player chooses, and for what is shown.
; Entry: the item at $04C9; y goes through. Exit: the registers as they are left; nobody looks at them.
    %at($C2B0AB, $C2B0AE)
MenuItemUse:
    php
    sep #$20
    lda.w item_chosen
    jsr.w MenuItemClass
    ldx.w item_in_class
    lda.l item_reach,x
    inc a
    and.b #$03
    asl a
    asl a
    sta.w effect_kind
    jsr.w MenuItemEffectData
    lda.l item_entry_1,x
    ora.w effect_kind
    sta.w effect_kind
    lda.l item_entry_2,x
    and.b #$0F
    sta.w effect_amount
    cmp.b #$0F
    bne .L1
    lda.b #$40
    sta.w effect_amount
.L1:
    lda.l battle_data_bank,x
    jsr.w MenuHighestBit
    jsr.w (MenuItemUseTable,x)
    plp

; @routine C2:B0ED MenuItemNoUse
; WHAT IT DOES: Nothing: for the kinds of items the menu does nothing with. It is also the end of using any
; item.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B0ED, $C2B0F0)
MenuItemNoUse:
    rts

; @routine C2:B0FA MenuHighestBit
; WHAT IT DOES: Finds the highest bit that is set among the first five.
; HOW: Shifts the byte left until one comes out.
; WAITS: no.
; Entry: the byte. Exit: twice the bit's number counted from the top, 10 if none is set.
    %at($C2B0FA, $C2B0FD)
MenuHighestBit:
    ldx.b menu_zero
.L1:
    asl a
    bcs .L2
    inx
    inx
    cpx.w #$000A
    bcc .L1
.L2:
    rts

; @routine C2:B107 MenuItemUseByChance
; WHAT IT DOES: Uses the item whose effect is a matter of chance.
; HOW: The effect is drawn, then it is used like any other that heals.
; WAITS: as the healing does.
; Entry: nothing. Exit: the registers as they are left; nobody looks at them.
    %at($C2B107, $C2B10A)
MenuItemUseByChance:
    jsr.w MenuDrawEffect
    jmp.w MenuItemUseToHeal

; @routine C2:B10D MenuDrawEffect
; WHAT IT DOES: Draws one of four effects by chance.
; HOW: A number from the table of random numbers, picked by the frame count, times 100 gives 0 to 99. Below 5
; it is the first, below 20 the second, below 50 the third, else the fourth.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B10D, $C2B110)
MenuDrawEffect:
    php
    sep #$30
    lda.b #$64
    sta.l WRMPYA
    ldx.w menu_frame_count
    lda.l random_numbers,x
    sta.l WRMPYB
    xba
    xba
    nop
    lda.l RDMPYH
    ldx.b #$00
.L1:
    cmp.l chance_limits,x
    bcc .L2
    inx
    cpx.b #$03
    bcc .L1
.L2:
    txa
    asl a
    tax
    jsr.w (MenuDrawnEffectTable,x)
    plp
    rts

; @routine C2:B149 MenuEffectFillBoth
; WHAT IT DOES: The first effect: fills hit points and magic points.
; HOW: Notes it for the healing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B149, $C2B14C)
MenuEffectFillBoth:
    lda.b #$C2
    sta.w effect_kind
    lda.b #$40
    sta.w effect_amount
    rts

; @routine C2:B154 MenuEffectFillHitPoints
; WHAT IT DOES: The second effect: fills the hit points.
; HOW: Notes it for the healing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B154, $C2B157)
MenuEffectFillHitPoints:
    lda.b #$82
    sta.w effect_kind
    lda.b #$40
    sta.w effect_amount
    rts

; @routine C2:B15F MenuEffectSomeMagicPoints
; WHAT IT DOES: The third effect: gives thirty magic points back.
; HOW: Three times the strength of ten, always the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B15F, $C2B162)
MenuEffectSomeMagicPoints:
    lda.b #$41
    sta.w effect_kind
    lda.b #$03
    sta.w effect_amount
    lda.b #$8A
    sta.w effect_strength
    rts

; @routine C2:B16F MenuEffectSomeHitPoints
; WHAT IT DOES: The fourth effect: gives fifty hit points back.
; HOW: Once the strength of fifty, always the same.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B16F, $C2B172)
MenuEffectSomeHitPoints:
    lda.b #$80
    sta.w effect_kind
    lda.b #$01
    sta.w effect_amount
    lda.b #$B2
    sta.w effect_strength
    rts

; @routine C2:B17F MenuItemUseToHeal
; WHAT IT DOES: Uses an item that heals.
; HOW: The strength is fifty for hit points and ten for magic points, always the same; the item's amount says
; how many times.
; WAITS: while the player chooses, and for what is shown.
; Entry: nothing. Exit: the registers as they are left; nobody looks at them.
    %at($C2B17F, $C2B182)
MenuItemUseToHeal:
    lda.b #$B2
    bit.w effect_kind
    bmi .L1
    lda.b #$8A
.L1:
    sta.w effect_strength

if !JP
; @routine_jp C2:B18E MenuItemHealMembersJp
; WHAT IT DOES: Lets the player choose whom to heal, and heals, until he cancels.
; HOW: The same as in the American version; only the cursor's places have other numbers.
; WAITS: a frame each time round, and for the numbers shown.
; Entry: what the item does at $0DBD to $0DC0. Exit: the registers as they are left; nobody looks at them.
    %at($C2B18E, $C2B18E)
MenuItemHealMembersJp:
    lda.b #$17
    sta.b menu_cursor
    sta.w second_hand_row
    sta.w target_first_row
    sta.w scroll_bar_off
    jsr.w MenuItemOpenMembers
    lda.w effect_kind
    and.b #$08
    beq .J1
    jsr.w MenuStartAllHands
.J1:
    jsr.w MenuTaskPause
    jsr.w MenuReadButtons
    jsr.w MenuTargetMove
    bit.w menu_buttons
    bvs MenuItemCloseMembers
    bpl .J1
    lda.w target_can_use
    bne .J2
    jsr.w MenuSoundOne
    bra .J1
.J2:
    jsr.w MenuHealAndShow
    jsr.w MenuItemUsed
    bra .J1
endif

if !JP == 0
; @routine C2:B18B MenuItemHealMembers
; WHAT IT DOES: Lets the player choose whom to heal, and heals, until he cancels.
; HOW: With an item for the whole party every character gets a hand. Confirming where nothing can be healed
; makes the sound of refusal; else the healing is shown, one item is taken out of the bag, and the choice
; goes on.
; WAITS: a frame each time round, and for the numbers shown.
; Entry: what the item does at $0DBD to $0DC0. Exit: the registers as they are left; nobody looks at them.
    %at($C2B18B, $C2B18B)
MenuItemHealMembers:
    lda.b #$0C
    sta.b menu_cursor
    sta.w second_hand_row
    sta.w target_first_row
    sta.w scroll_bar_off
    jsr.w MenuItemOpenMembers
    lda.w effect_kind
    and.b #$08
    beq .L1
    jsr.w MenuStartAllHands
.L1:
    jsr.w MenuTaskPause
    jsr.w MenuReadButtons
    jsr.w MenuTargetMove
    bit.w menu_buttons
    bvs MenuItemCloseMembers
    bpl .L1
    lda.w target_can_use
    bne .L2
    jsr.w MenuSoundOne
    bra .L1
.L2:
    jsr.w MenuHealAndShow
    jsr.w MenuItemUsed
    bra .L1
endif

; @routine C2:B1C7 MenuItemCloseMembers
; WHAT IT DOES: Closes the window with the characters.
; HOW: The cursor goes back to the bag, the figures and the second hands go away, and the window's part of
; the tile map is cleared.
; WAITS: no.
; Entry: whether the player cancelled, which makes the sound. Exit: the last sending's answer; nobody looks
; at it.
    %at($C2B1C7, $C2B1CA)
MenuItemCloseMembers:
    bvc .L1
    jsr.w MenuCursorSound
.L1:
    lda.w bag_cursor
    sta.b menu_cursor
    lda.b #$04
    trb.w line_table_marks
    stz.w scroll_bar_off
    jsr.w MenuCharactersHide
    lda.b #$40
    jsr.w MenuTasksStop
    rep #$30
    stz.w text_lines_map+640
    ldx.w #$5080
    ldy.w #$5082
    lda.w #$03FD
    mvn $7E,$7E
    ldx.w #ver($FBFF,$FCDE)
    jmp.w MenuQueueTransfer

; @routine C2:B1F8 MenuItemUseShelter
; WHAT IT DOES: Uses the item that heals the whole party, hit points and magic points.
; HOW: The kind is noted, and it goes on as for any other that heals. The amount is what the item's entry
; says.
; WAITS: while the player chooses, and for what is shown.
; Entry: nothing. Exit: the registers as they are left; nobody looks at them.
    %at($C2B1F8, $C2B1FB)
MenuItemUseShelter:
    lda.b #$CA
    sta.w effect_kind
if !JP == 0
    jmp.w MenuItemHealMembers
else
    jmp.w MenuItemHealMembersJp
endif

; @routine C2:B200 MenuItemRaiseAbility
; WHAT IT DOES: Uses one of the three items that raise an ability of a character for good.
; HOW: The item says which: $CD the power, $CE the magic, the other the speed. Then the player chooses as for
; healing.
; WAITS: a frame each time round, and for the numbers shown.
; Entry: the item at $04C9. Exit: the registers as they are left; nobody looks at them.
    %at($C2B200, $C2B203)
MenuItemRaiseAbility:
    sep #$30
    ldx.b #$01
    lda.w item_chosen
    cmp.b #$CD
    beq .L1
    ldx.b #$06
    cmp.b #$CE
    beq .L1
    ldx.b #$02
.L1:
    stx.w effect_kind
    rep #$10
if !JP == 0
    lda.b #$0C
else
    lda.b #$17
endif
    sta.b menu_cursor
    sta.w second_hand_row
    sta.w target_first_row
    sta.w scroll_bar_off
    jsr.w MenuItemOpenMembers
.L2:
    jsr.w MenuTaskPause
    jsr.w MenuReadButtons
    jsr.w MenuItemMoveMember
    bit.w menu_buttons
    bvs MenuItemCloseMembers
    bpl .L2
    lda.w target_can_use
    bne .L3
    jsr.w MenuSoundOne
    bra .L2
.L3:
    jsr.w MenuItemAbilityRise
    jsr.w MenuItemUsed
    bra .L2

; @routine C2:B24A MenuItemMoveMember
; WHAT IT DOES: Keeps the cursor among the characters while one is chosen whose ability is to be raised.
; HOW: Beyond the last it goes to the first and the other way round. Then it is found out whether the item
; would do anything for the one it is at.
; WAITS: no.
; Entry: nothing. Exit: 2, which nobody looks at.
    %at($C2B24A, $C2B24D)
MenuItemMoveMember:
    php
    sep #$30
    lda.b menu_cursor
    sec
    sbc.w target_first_row
    cmp.b party_count
    bcc .L3
    lda.b pressed_directions
    bit.b #$08
    bne .L1
    lda.w target_first_row
    bra .L2
.L1:
    lda.b party_count
    dec a
    clc
    adc.w target_first_row
.L2:
    sta.b menu_cursor
.L3:
    jsr.w MenuItemAbilityCanRise
    lda.b #$02
    sta.w figure_tiles_limit
    plp
    rts

; @routine C2:B275 MenuItemAbilityCanRise
; WHAT IT DOES: Finds out whether the ability of the character under the cursor can still rise.
; HOW: It is compared with the most it can be. $0DBC becomes 2 if it can, else 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B275, $C2B278)
MenuItemAbilityCanRise:
    stz.w target_can_use
    lda.b menu_cursor
    sec
    sbc.w target_first_row
    sta.b member_row
    cmp.w target_row
    sta.w target_row
    beq .L1
    jsr.w MenuCursorSound
.L1:
    jsr.w MenuCopyChosenMember
    ldx.w effect_kind
    beq .L2
    lda.l ability_numbers_base,x
    tay
    lda.w member_copy+11,y
    cmp.l ability_limits_base,x
    bcs .L2
    lda.b #$02
    sta.w target_can_use
.L2:
    rts

; @routine C2:B2A7 MenuItemAbilityRise
; WHAT IT DOES: Raises an ability of the chosen character by one, and shows a 1 over his figure.
; HOW: The number is shown the way healed hit points are. The ability itself goes up in his record as a word,
; and so does the count of what he has gained that way, up to 99, in a part of the record of its own. Then
; his values are worked out again.
; WAITS: until the number has gone.
; Entry: nothing. Exit: nothing.
    %at($C2B2A7, $C2B2AA)
MenuItemAbilityRise:
    php
    rep #$30
    ldx.w #ver($CBAC,$CA46)
    ldy.w #$9588
    lda.w #$0007
    mvn $7E,$FF
    lda.w #$FFFF
    sta.w shown_hit_points
    ldx.w #lo16(WorldRunScript)
    ldy.w #$0F65
    lda.w #$0009
    mvn $7E,$7E
    lda.w target_row
    and.w #$0003
    asl a
    tax
    lda.w #$0001
    sta.w shown_hit_points,x
    jsr.w MenuShowNumbers
    sep #$30
    lda.w target_row
    sta.b member_row
    jsr.w MenuCopyChosenMember
    tdc
    ldx.w effect_kind
    lda.l ability_gain_places,x
    rep #$31
    adc.b member_record_place
    sta.b menu_work
    lda.l ability_numbers_base,x
    and.w #$00FF
    clc
    adc.b member_record_place
    tax
    inc.w menu_work+11,x
    sep #$20
    ldx.b menu_work
    lda.w record_gains,x
    cmp.b #$63
    bcs .L1
    inc a
    sta.w record_gains,x
.L1:
    jsr.w MenuCopyChosenMember
    jsr.w MenuUpdateMemberValues
    plp
    rts

; @routine C2:B31C MenuItemUsed
; WHAT IT DOES: Takes the item that was used out of the bag and draws bag and characters again.
; HOW: For the item whose effect is a matter of chance the next effect is drawn at once. When the last one is
; gone $0DBD becomes 0, so that nothing more can be done.
; WAITS: no.
; Entry: the place in the bag at $0F00. Exit: whether the item's number is $C9 or more; nobody looks at it.
    %at($C2B31C, $C2B31F)
MenuItemUsed:
    lda.b #$01
    sta.w pieces_chosen
    ldx.w screen_work
    lda.w bag_items,x
    sta.w item_chosen
    cmp.b #$C9
    bne .L1
    jsr.w MenuDrawEffect
.L1:
    jsr.w MenuBagTake
    jsr.w MenuItemListRedrawRow
    ldx.w screen_work
    lda.w bag_counts,x
    bit.b #$FF
    bne .L2
    stz.w effect_kind
.L2:
    lda.w bag_items,x
    jsr.w MenuHelpShow
    jsr.w MenuItemDrawMembers
    lda.b #$01
    sta.w figure_tiles_limit
    rts

; The jump table of MenuItemUse.
    %at($C2B0EE, $C2B0F1)
MenuItemUseTable:
    dw lo16(MenuItemUseToHeal)
    dw lo16(MenuItemNoUse)
    dw lo16(MenuItemNoUse)
    dw lo16(MenuItemUseByChance)
    dw lo16(MenuItemUseShelter)
    dw lo16(MenuItemRaiseAbility)

; The jump table of MenuDrawEffect.
    %at($C2B141, $C2B144)
MenuDrawnEffectTable:
    dw lo16(MenuEffectFillBoth)
    dw lo16(MenuEffectFillHitPoints)
    dw lo16(MenuEffectSomeMagicPoints)
    dw lo16(MenuEffectSomeHitPoints)
