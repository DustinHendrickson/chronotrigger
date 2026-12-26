; The small jobs the field has done by the menu's program: who is in the party, healing, equipment,
; the bag.

; @routine C2:8C36 MenuFieldJob
; WHAT IT DOES: Does one of thirteen small jobs on the party and the bag for the field.
; HOW: The job's number picks a routine from a table: 0 is he in the party, 1 put him into it, 2 take him out
; of it, 3 is he with us at all, 4 let him join, 5 have him go away, 6 fill all hit points, 7 fill all magic
; points, 8 set a mark in the cartridge RAM, 9 look for saved games, 10 put an item on him or take all off,
; 11 nothing, 12 how many of an item we have. Jobs 6, 7 and 10 give back a word, the others a byte.
; WAITS: no.
; Entry: the job; the item; the character. Exit: the job's answer; x and y have no meaning.
    %at($C28C36, $C28C33)
MenuFieldJob:
    phb
    phd
    php
    sep #$30
    pea.w $7E7E
    plb
    plb
    pea.w $0400
    pld
    sty.b job_member
    stx.b item_chosen
    asl a
    tax
    jsr.w (MenuFieldJobTable,x)

; @routine C2:8C4D MenuFieldJobDone
; WHAT IT DOES: Ends a job for the field.
; HOW: The answer is put by at $04C1 while the rest of the game's data about the party is brought up to date.
; After a job that answers with a byte the high byte handed back is 0. Entered with wide registers it keeps
; both bytes.
; WAITS: no.
; Entry: the answer. Exit: the answer, and x and y as the update left them.
    %at($C28C4D, $C28C4A)
MenuFieldJobDone:
    sta.b job_answer
    jsr.w MenuUpdateParty
    lda.b #$00
    xba
    lda.b job_answer
    plp
    pld
    plb

; @routine C2:8C5A MenuFieldJobNothing
; WHAT IT DOES: Nothing: it is job 11, and the end of all of them.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28C5A, $C28C57)
MenuFieldJobNothing:
    rts

; @routine C2:8C75 MenuIsInParty
; WHAT IT DOES: Tells whether a character is in the active party.
; HOW: Looks through the first three places.
; WAITS: no.
; Entry: the character at $04C0. Exit: 0 if he is, with his place, else $FF.
    %at($C28C75, $C28C72)
MenuIsInParty:
    lda.b #$03
    bra MenuFindInOrder

; @routine C2:8C79 MenuPutInParty
; WHAT IT DOES: Puts a character into the active party.
; HOW: He is taken from where he stood. He gets the first free of the three places; if there is none he takes
; the third, and who stood there goes to those who wait.
; WAITS: no.
; Entry: the character at $04C0. Exit: the last number written or moved.
    %at($C28C79, $C28C76)
MenuPutInParty:
    jsr.w MenuGoAway
    ldy.b #$00
.L1:
    lda.w party_members,y
    bmi MenuTakePlace
    iny
    cpy.b #$03
    bcc .L1
    ldx.w party_members+2
    lda.b job_member
    sta.w party_members+2
    txa
    bra MenuPutWithWaiting

; @routine C2:8C93 MenuTakePlace
; WHAT IT DOES: Gives a character a place in the marching order.
; HOW: He is also marked as one of those who have joined, at $29AF.
; WAITS: no.
; Entry: the place; the character at $04C0. Exit: the character.
    %at($C28C93, $C28C90)
MenuTakePlace:
    ldx.b job_member
    lda.l bit_masks_high_first,x
    tsb.w members_joined
    lda.b job_member
    sta.w party_members,y
    rts

; @routine C2:8CA2 MenuTakeFromParty
; WHAT IT DOES: Takes a character out of the active party, to those who wait.
; HOW: Those behind him move up, the third place is marked as empty, and he goes to the first free place
; further on.
; WAITS: no.
; Entry: the character at $04C0. Exit: $FF if he was not in the party, else the last number moved.
    %at($C28CA2, $C28C9F)
MenuTakeFromParty:
    jsr.w MenuIsInParty
    bne MenuOrderDone
.L1:
    cpy.b #$02
    beq .L2
    lda.w party_members+1,y
    sta.w party_members,y
    iny
    bra .L1
.L2:
    lda.w party_members,y
    ora.b #$80
    sta.w party_members,y
    lda.b job_member

; @routine C2:8CBE MenuPutWithWaiting
; WHAT IT DOES: Puts a character among those who wait.
; HOW: He takes the fourth place, who stood there the fifth, and so on, until one takes an empty place.
; WAITS: no.
; Entry: the character. Exit: what stood in the last place filled.
    %at($C28CBE, $C28CBB)
MenuPutWithWaiting:
    ldy.b #$03
.L1:
    ldx.w party_members,y
    sta.w party_members,y
    txa
    bmi MenuOrderDone
    iny
    cpy.b #$09
    bcc .L1

; @routine C2:8CCE MenuOrderDone
; WHAT IT DOES: The common end of the routines above.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28CCE, $C28CCB)
MenuOrderDone:
    rts

; @routine C2:8CCF MenuIsWithUs
; WHAT IT DOES: Tells whether a character is with the party, active or waiting.
; HOW: Looks through all nine places.
; WAITS: no.
; Entry: the character at $04C0. Exit: 0 if he is, with his place, else $FF.
    %at($C28CCF, $C28CCC)
MenuIsWithUs:
    lda.b #$09

; @routine C2:8CD1 MenuFindInOrder
; WHAT IT DOES: Looks for a character in the first places of the marching order.
; HOW: The number of places is kept at $04C2 and each is compared.
; WAITS: no.
; Entry: how many places; the character at $04C0. Exit: 0 and his place, or $FF and the number of places; z
; is set for 0.
    %at($C28CD1, $C28CCE)
MenuFindInOrder:
    sta.b order_places
    ldy.b #$00
    tyx
.L1:
    lda.w party_members,y
    cmp.b job_member
    beq .L2
    iny
    cpy.b order_places
    bcc .L1
    dex
.L2:
    txa
    rts

; @routine C2:8CE5 MenuJoin
; WHAT IT DOES: Lets a character join, among those who wait.
; HOW: If he is not there already he gets the first free place from the fourth on. If there is none nothing
; happens.
; WAITS: no.
; Entry: the character at $04C0. Exit: 0 if he was there, else the last number looked at or written.
    %at($C28CE5, $C28CE2)
MenuJoin:
    jsr.w MenuIsWithUs
    beq .L2
    ldy.b #$03
.L1:
    lda.w party_members,y
    bmi MenuTakePlace
    iny
    cpy.b #$09
    bcc .L1
.L2:
    rts

; @routine C2:8CF7 MenuGoAway
; WHAT IT DOES: Has a character go away.
; HOW: His place in the marching order is marked as empty.
; WAITS: no.
; Entry: the character at $04C0. Exit: his number with bit 7 set, or $FF if he was not there.
    %at($C28CF7, $C28CF4)
MenuGoAway:
    jsr.w MenuIsWithUs
    bne .L1
    lda.w party_members,y
    ora.b #$80
    sta.w party_members,y
.L1:
    rts

; @routine C2:8D05 MenuFillHitPoints
; WHAT IT DOES: Fills everybody's hit points.
; HOW: All seven records.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C28D05, $C28D02)
MenuFillHitPoints:
    rep #$30
    ldy.w #$2600
.L1:
    jsr.w MenuFillHitPointsOne
    tya
    clc
    adc.w #$0050
    tay
    cpy.w #$2830
    bcc .L1
    lda.w #$0000
    rts

; @routine C2:8D1C MenuFillHitPointsOne
; WHAT IT DOES: Fills one character's hit points.
; HOW: The most he can have is his own number, with a half more for accessory $A1 and a quarter more for $A0,
; and never above 999.
; WAITS: no.
; Entry: the record. Exit: the hit points.
    %at($C28D1C, $C28D19)
MenuFillHitPointsOne:
    lda.w record_accessory,y
    and.w #$00FF
    tax
    lda.w menu_work+5,y
    cpx.w #$00A1
    beq .L2
    cpx.w #$00A0
    beq .L1
    lda.w #$0000
.L1:
    lsr a
.L2:
    lsr a
    clc
    adc.w menu_work+5,y
    cmp.w #$03E7
    bcc .L3
    lda.w #$03E7
.L3:
    sta.w menu_work+3,y
    rts

; @routine C2:8D45 MenuFillMagicPoints
; WHAT IT DOES: Fills everybody's magic points.
; HOW: In all seven records the most he can have is copied over what he has.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C28D45, $C28D42)
MenuFillMagicPoints:
    rep #$30
    ldy.w #$2600
.L1:
    sep #$20
    lda.w menu_work+9,y
    sta.w menu_work+7,y
    rep #$20
    tya
    clc
    adc.w #$0050
    tay
    cpy.w #$2830
    bcc .L1
    lda.w #$0000
    rts

; @routine C2:8D63 MenuSetSavedMark
; WHAT IT DOES: Sets a mark that stays in the cartridge RAM.
; HOW: $FF at $30:7FE2, beside the saved games. Beginning a new game without any clears it.
; WAITS: no.
; Entry: nothing. Exit: $FF.
    %at($C28D63, $C28D60)
MenuSetSavedMark:
    lda.b #$FF
    sta.l saved_new_game_plus
    rts

; @routine C2:8D6A MenuLookForSavedGames
; WHAT IT DOES: Finds out at the start whether there is a saved game, and empties the game's memory.
; HOW: The three saves are tested. With a good one only the event memory is emptied and $7F:0061 is 2, so
; that the start screen comes up; with none everything is made as for a new game and it is 0.
; WAITS: no.
; Entry: nothing. Exit: 0 or 2 in the low byte.
    %at($C28D6A, $C28D67)
MenuLookForSavedGames:
    sep #$30
    stz.b save_tested
.L1:
    jsl MenuSaveCheck
    ora.b #$00
    beq .L2
    inc.b save_tested
    lda.b save_tested
    cmp.b #$03
    bcc .L1
    jsr.w MenuNewGameMemory
    lda.b #$00
    bra .L3
.L2:
    jsr.w MenuClearEventMemory
    lda.b #$02
.L3:
    sta.l game_in_memory
    rts

; @routine C2:8D8F MenuEquipForField
; WHAT IT DOES: Puts an item on a character, or takes everything off him.
; HOW: With item 0 the four places get the numbers that stand for nothing worn; the sixth character, who
; fights with bare hands, keeps what stands for a weapon. What was worn is lost. With a thing to wear, what
; he wore in its place goes into the bag, the new thing goes on him and one of it is taken out of the bag.
; Then his hit points are filled. Items of no class to wear are passed over.
; WAITS: no.
; Entry: the character at $04C0, the item at $04C9; of A the high byte goes on. Exit: the hit points, or for
; an item nobody wears the class, 4.
    %at($C28D8F, $C28D8C)
MenuEquipForField:
    lda.b job_member
    sta.l WRMPYA
    lda.b #$50
    sta.l WRMPYB
    lda.b #$01
    sta.b pieces_chosen
    lda.b item_chosen
    sta.b job_item
    rep #$30
    bne .L2
    stz.b item_class
    lda.l RDMPYL
    clc
    adc.w #$2600
    sta.b job_record
    cmp.w #$2790
    bne .L1
    inc.b item_class
.L1:
    ldx.b item_class
    lda.l class_record_places,x
    and.w #$00FF
    clc
    adc.b job_record
    tay
    sep #$20
    lda.l nothing_worn_items,x
    sta.w menu_work,y
    inc.b item_class
    lda.b item_class
    cmp.b #$04
    rep #$30
    bcc .L1
    ldy.b job_record
    jmp.w MenuFillHitPointsOne
    %at($C28DE3, $C28DE0)
.L2:
    jsr.w MenuItemClass
    ldx.b item_class
    cpx.w #$0004
    bcs .L3
    lda.l RDMPYL
    clc
    adc.w #$2600
    sta.b job_record
    lda.l class_record_places,x
    and.w #$00FF
    clc
    adc.b job_record
    tax
    sep #$20
    lda.w menu_work,x
    sta.b item_chosen
    jsr.w MenuBagAdd
    lda.b job_item
    sta.b item_chosen
    sta.w menu_work,x
    jsr.w MenuBagTake
    rep #$30
    ldy.b job_record
    jsr.w MenuFillHitPointsOne
.L3:
    rts

; @routine C2:8E1E MenuCountItem
; WHAT IT DOES: Tells how many of an item are in the bag.
; HOW: Looks for it and reads the count of its place.
; WAITS: no.
; Entry: the item at $04C9. Exit: how many, 0 for none.
    %at($C28E1E, $C28E1B)
MenuCountItem:
    lda.b item_chosen
    jsr.w MenuBagFind
    lda.b #$00
    bcs .L1
    ldx.b bag_place_found
    lda.w bag_counts,x
.L1:
    rts

; The jump table of MenuFieldJob.
    %at($C28C5B, $C28C58)
MenuFieldJobTable:
    dw lo16(MenuIsInParty)
    dw lo16(MenuPutInParty)
    dw lo16(MenuTakeFromParty)
    dw lo16(MenuIsWithUs)
    dw lo16(MenuJoin)
    dw lo16(MenuGoAway)
    dw lo16(MenuFillHitPoints)
    dw lo16(MenuFillMagicPoints)
    dw lo16(MenuSetSavedMark)
    dw lo16(MenuLookForSavedGames)
    dw lo16(MenuEquipForField)
    dw lo16(MenuFieldJobNothing)
    dw lo16(MenuCountItem)
