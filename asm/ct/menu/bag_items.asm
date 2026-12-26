; The bag and the item tables: putting things in and taking them out, their classes, and lists of
; what fits.

; @routine C2:8791 MenuBagAdd
; WHAT IT DOES: Puts things of one kind into the bag.
; HOW: The numbers that stand for "nothing worn" are passed over. A kind that is there already gets the count
; added, never above 99; a new one takes the first free of the 256 places. With no place free nothing
; happens.
; WAITS: no.
; Entry: the item at $04C9, how many at $04CB. Exit: a word whose high byte is 0. The answer in A ($FF for a
; full bag) is not looked at.
    %at($C28791, $C2878D)
MenuBagAdd:
    phx
    php
    sep #$30
    lda.w item_chosen
    beq MenuBagDone
    cmp.b #$5A
    beq MenuBagDone
    cmp.b #$7B
    beq MenuBagDone
    cmp.b #$94
    beq MenuBagDone
    jsr.w MenuBagFind
    bcc .L3
.L1:
    lda.w bag_items,x
    beq .L2
    inx
    bne .L1
    lda.b #$FF
    bra MenuBagDone
.L2:
    lda.w item_chosen
    sta.w bag_items,x
    stz.w bag_counts,x
.L3:
    lda.w bag_counts,x
    clc
    adc.w pieces_chosen
    cmp.b #$63
    bcc MenuBagSetCount
    lda.b #$63

; @routine C2:87CD MenuBagSetCount
; WHAT IT DOES: Ends a change to the bag: writes how many there are now.
; HOW: Into the list of counts, then the common end.
; WAITS: no.
; Entry: count; place in the bag; the X register the caller had kept. Exit: nothing.
    %at($C287CD, $C287C9)
MenuBagSetCount:
    sta.w bag_counts,x
    lda.b #$00

; @routine C2:87D2 MenuBagDone
; WHAT IT DOES: The common end of the routines that change the bag.
; HOW: Gives the registers back; there is nothing else to it.
; WAITS: no.
; Entry: the X register the caller had kept. Exit: nothing.
    %at($C287D2, $C287CE)
MenuBagDone:
    plp
    plx
    rts

; @routine C2:87D5 MenuBagTake
; WHAT IT DOES: Takes things of one kind out of the bag.
; HOW: If the kind is there and there are enough, the count goes down; at 0 the place becomes free. Otherwise
; nothing changes.
; WAITS: no.
; Entry: the item at $04C9, how many at $04CB. Exit: nothing. The answer in A ($FF not there, $FE too few) is
; not looked at.
    %at($C287D5, $C287D1)
MenuBagTake:
    phx
    php
    sep #$30
    lda.w item_chosen
    beq .L2
    jsr.w MenuBagFind
    lda.b #$FF
    bcs .L2
    lda.w bag_counts,x
    sec
    sbc.w pieces_chosen
    bcc .L1
    bne MenuBagSetCount
    stz.w bag_items,x
    bra MenuBagSetCount
.L1:
    lda.b #$FE
.L2:
    plp
    plx
    rts

; @routine C2:87FA MenuBagFind
; WHAT IT DOES: Finds an item in the bag.
; HOW: Looks through all 256 places. A place with the item but a count of 0 does not count, and the search
; goes on with the item at $04C9.
; WAITS: no.
; Entry: item. Exit: the place, which is noted at $04C7 too, and carry clear; or 0 and carry set.
    %at($C287FA, $C287F6)
MenuBagFind:
    ldx.b #$00
.L1:
    cmp.w bag_items,x
    bne .L2
    lda.w bag_counts,x
    bne .L3
    lda.w item_chosen
.L2:
    inx
    bne .L1
    sec
    rts
.L3:
    stx.w bag_place_found
    stz.w bag_place_found+1
    clc
    rts

; @routine C2:8816 MenuCopyMember
; WHAT IT DOES: Copies a character's record to where the menus work on it.
; HOW: Has the common copying done, and keeps the registers.
; WAITS: no.
; Entry: member, 0 to 6. Exit: nothing.
    %at($C28816, $C28812)
MenuCopyMember:
    phx
    php
    sep #$20
    jsr.w MenuCopyRecord
    plp
    plx
    rts

; @routine C2:8820 MenuCopyChosenMember
; WHAT IT DOES: Copies the record of the character whose row is at $71 to where the menus work on it.
; HOW: $78 becomes $FF if the row lies below the active party, else 0. The character comes from the list of
; members. It does the same whichever widths it is called with.
; WAITS: no.
; Entry: of A the high byte goes on into the answer. Exit: 0, or a word with bit 7 set if the row is empty.
    %at($C28820, $C2881C)
MenuCopyChosenMember:
    phx
    phy
    php
    sep #$30
    stz.b member_is_waiting
    ldx.b member_row
    cpx.b party_count
    bcc .L1
    dec.b member_is_waiting
.L1:
    lda.w member_list,x
    jsr.w MenuCopyRecord
    plp
    ply
    plx
    rts

; @routine C2:8839 MenuCopyRecord
; WHAT IT DOES: Copies a character's record, and his name behind it, to where the menus work on them.
; HOW: The records lie $50 bytes apart from $2600; where this one begins is kept at $6F. The names, six bytes
; each, lie from $2C23, in the order of the numbers the records begin with.
; WAITS: no.
; Entry: member in the low byte; a number with bit 7 set stands for nobody. Exit: 0, or A as it was for
; nobody.
    %at($C28839, $C28835)
MenuCopyRecord:
    sta.l WRMPYA
    ora.b #$00
    bmi .L1
    lda.b #$50
    sta.l WRMPYB
    nop
    rep #$31
    lda.w #$2600
    adc.l RDMPYL
    sta.b member_record_place
    tax
    ldy.w #$9A90
    lda.w #$004F
    mvn $7E,$7E
    sep #$20
    lda.w member_copy
    and.b #$07
    sta.l WRMPYA
    lda.b #$06
    sta.l WRMPYB
    rep #$21
    nop
    lda.w #$2C23
    adc.l RDMPYL
    tax
    lda.w #$0005
    mvn $7E,$7E
    inc a
.L1:
    rts

; @routine C2:8881 MenuItemClass
; WHAT IT DOES: Tells what class an item belongs to and its number within the class.
; HOW: The first numbers of the classes stand in a table: weapons, armour, helmets, accessories, and the
; rest. Both answers are also kept as words, the class at $04CC and the number at $04CE.
; WAITS: no.
; Entry: item. Exit: the class, 0 to 4.
    %at($C28881, $C2887D)
MenuItemClass:
    phx
    php
    sep #$30
    ldx.b #$00
.L1:
    cmp.l item_class_begins+1,x
    bcc .L2
    inx
    cpx.b #$04
    bcc .L1
.L2:
    sec
    sbc.l item_class_begins,x
    sta.w item_in_class
    stz.w item_in_class+1
    txa
    sta.w item_class
    stz.w item_class+1
    plp
    plx
    rts

; @routine C2:88AD MenuItemGeneralData
; WHAT IT DOES: Finds the entry with an item's price and who may use it.
; HOW: Each class has a table of its own in bank $CC, with entries of its own length. The place is kept at
; $0D28.
; WAITS: no.
; Entry: item. Exit: where its entry lies in the bank.
    %at($C288AD, $C288A9)
MenuItemGeneralData:
    php
    sep #$20
    jsr.w MenuItemClass
    lda.w item_in_class
    sta.l WRMPYA
    ldx.w item_class
    lda.l item_general_lengths,x
    sta.l WRMPYB
    rep #$30
    txa
    asl a
    tax
    lda.l item_general_tables,x
    adc.l RDMPYL
    sta.w item_general_entry
    tax
    plp
    rts

; @routine C2:88D8 MenuItemEffectData
; WHAT IT DOES: Finds the entry that says what an item does.
; HOW: A second set of tables in bank $CC, again one for each class with its own length. The item's class and
; number must have been worked out before. The place is kept at $0D2A.
; WAITS: no.
; Entry: nothing. Exit: where the entry lies in the bank, in both.
    %at($C288D8, $C288D4)
MenuItemEffectData:
    php
    sep #$20
    lda.w item_in_class
    sta.l WRMPYA
    ldx.w item_class
    lda.l item_effect_lengths,x
    sta.l WRMPYB
    rep #$30
    txa
    asl a
    tax
    lda.l item_effect_tables,x
    adc.l RDMPYL
    sta.w item_effect_entry
    tax
    plp
    rts

; @routine C2:8900 MenuCountWearers
; WHAT IT DOES: Counts for the shop how many of the characters wear the item at $04C9.
; HOW: The item's class says which byte of a record to look at. The list of characters at $104D ends with a
; byte that has bit 7 set, or after seven; each gets a 1 or a 0 at $1056, and the sum is at $0D82.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28900, $C288FC)
MenuCountWearers:
    php
    sep #$30
    ldx.w item_class
    lda.l class_record_places,x
    sta.b menu_work
    stz.b menu_work+1
    stz.w wearers_count
    ldx.b #$00
    lda.b #$50
    sta.l WRMPYA
    lda.w members_joined
    sta.b menu_work+2
    rep #$10
.L1:
    sep #$20
    lda.w shop_members,x
    bmi .L3
    sta.l WRMPYB
    stz.w shop_member_wears,x
    rep #$31
    lda.b menu_work
    adc.l RDMPYL
    tay
    sep #$20
    lda.w member_records,y
    cmp.w item_chosen
    bne .L2
    inc.w shop_member_wears,x
    inc.w wearers_count
.L2:
    inx
    cpx.w #$0007
    bcc .L1
.L3:
    plp
    rts

; @routine C2:8953 MenuListEquipment
; WHAT IT DOES: Lists what of the bag the character shown could wear in the chosen place, the best first.
; HOW: The place at $77 gives the first item number of its class and the one after its last. What lies
; between in the bag and fits the character goes into the list at $0F00, with its count at $0F62; $0FC6
; counts them. Then the list is sorted by the number that says how strong a thing is. Things for which it is
; 0 end the sorting's inner search early.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28953, $C2894F)
MenuListEquipment:
    php
    sep #$30
    stz.w wearable_count
    lda.w equipment_place
    asl a
    tax
    lda.l wearable_first_items,x
    sta.b menu_work
    lda.l wearable_end_items,x
    sta.b menu_work+1
    ldy.b #$00
    tyx
.L1:
    lda.w bag_items,y
    beq .L2
    cmp.b menu_work
    bcc .L2
    cmp.b menu_work+1
    bcs .L2
    sta.w item_chosen
    jsr.w MenuCanWear
    ora.b #$00
    beq .L2
    lda.w item_chosen
    sta.w screen_work,x
    lda.w bag_counts,y
    sta.w wearable_counts,x
    inc.w wearable_count
    inx
.L2:
    iny
    cpy.b #$F2
    bcc .L1
    stz.w screen_work,x
    stz.b menu_work+1
.L3:
    ldx.b menu_work+1
    ldy.w screen_work,x
    beq .L6
    lda.w item_strengths,y
    sta.b menu_work
.L4:
    inx
    ldy.w screen_work,x
    lda.w item_strengths,y
    beq .L5
    cmp.b menu_work
    bcc .L4
    sta.b menu_work
    phy
    lda.w wearable_counts,x
    pha
    ldy.b menu_work+1
    lda.w screen_work,y
    sta.w screen_work,x
    lda.w wearable_counts,y
    sta.w wearable_counts,x
    pla
    sta.w wearable_counts,y
    pla
    sta.w screen_work,y
    bra .L4
.L5:
    inc.b menu_work+1
    bra .L3
.L6:
    plp
    rts
