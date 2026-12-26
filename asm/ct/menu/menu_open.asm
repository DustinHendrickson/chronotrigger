; Opening the menu and leaving it: the doors other programs come in by, the first set-up, and the
; ways out.

; @routine C2:8000 MenuOpenEntry
; WHAT IT DOES: The door by which the field and the world map open a menu screen.
; HOW: Goes on to the opening itself. The menu takes over the stack and comes back to the caller by the way
; out that stands on the stack it keeps, so nothing is handed back here and the caller is never skipped.
; WAITS: as long as the menu is open.
; Entry: code says which screen (0 the start, 1 the main menu, 2 a shop, 3 naming, 4 a new game with kept
; things, 5 changing members, 6 saving); argument is for that screen. Exit: false.
    %at($C28000, $C28000)
MenuOpenEntry:
    bra MenuOpen

; @routine C2:8002 MenuReadPadEntry
; WHAT IT DOES: The door by which the other parts of the game have the joypad read.
; HOW: Goes on to the next door.
; WAITS: for the hardware to finish reading the joypad.
; Entry: y goes along untouched. Exit: nothing; every register comes back.
    %at($C28002, $C28002)
MenuReadPadEntry:
    bra MenuReadPadFar

; @routine C2:8004 MenuFieldHelperEntry
; WHAT IT DOES: The door by which the field asks for one of the small jobs on the party and the bag.
; HOW: Goes on to the next door.
; WAITS: no.
; Entry: job is its number, x and y its arguments. Exit: the job's answer, and x and y.
    %at($C28004, $C28004)
MenuFieldHelperEntry:
    bra MenuFieldHelperFar

; @routine C2:8006 MenuReadPadFar
; WHAT IT DOES: Has the joypad read for a caller in another bank.
; HOW: Calls the reader, which lies in this bank.
; WAITS: for the hardware to finish reading the joypad.
; Entry: y goes along untouched. Exit: nothing; every register comes back.
    %at($C28006, $C28006)
MenuReadPadFar:
    jsr.w MenuReadPad
    rtl

; @routine C2:800A MenuFieldHelperFar
; WHAT IT DOES: Has one of the small jobs on the party and the bag done for a caller in another bank.
; HOW: Calls the chooser, which lies in this bank.
; WAITS: no.
; Entry: job is its number, x and y its arguments. Exit: the job's answer, and x and y.
    %at($C2800A, $C2800A)
MenuFieldHelperFar:
    jsr.w MenuFieldJob
    rtl

; @routine C2:800E MenuOpen
; WHAT IT DOES: Opens the menu on the screen asked for, or starts a new game where nothing has been saved up
; yet.
; HOW: The picture and all transfers are switched off and the caller's stack pointer is kept, for the way
; back. With code 0 and no game in memory the party, the bag and the event memory are emptied, the two marks
; beside the saved games are cleared, a number that depends on the frame is kept, and the field is started.
; Otherwise the menu is set up on a stack of its own, the first screen is looked up by the code, the vertical
; blank is allowed again and the tasks begin.
; WAITS: it does not come back; the menu's way out returns to the caller.
; Entry: code and argument as at the door; the last parameter means nothing. Exit: none.
    %at($C2800E, $C2800E)
MenuOpen:
    sei
    clc
    xce
    phd
    phb
    php
    sep #$20
    rep #$10
    pea.w $7E7E
    plb
    plb
    sta.w menu_code
    stx.w menu_argument
    lda.b #$80
    sta.l INIDISP
    lda.b #$01
    sta.l NMITIMEN
    lda.b #$00
    sta.l MDMAEN
    sta.l HDMAEN
    tsx
    stx.w menu_caller_stack
    lda.w menu_code
    bne .L1
    lda.l game_in_memory
    bne .L1
    jsr.w MenuNewGameMemory
    lda.b #$01
    sta.l game_in_memory
    lda.b #$00
    sta.l saved_new_game_plus
    sta.l saved_rounds
    lda.w menu_frame_count
    sta.w new_game_number
    jmp.w MenuStartField
.L1:
    ldx.w #$09FF
    txs
    jsr.w MenuSetUp
    lda.w menu_argument
    sta.w member_row
    sep #$30
    stz.w play_time_stopped
    ldx.w menu_code
    lda.l menu_code_screens,x
    sta.b menu_screen
    lda.b #$01
    sta.b button_repeat_next
    sta.b button_repeat_wait
    lda.b #$81
    sta.l NMITIMEN
    cli
    jmp.w MenuTasksBegin

; @routine C2:8096 MenuSetUp
; WHAT IT DOES: Gets everything ready that all menu screens share.
; HOW: The two jumps for the vertical blank and the timer are copied to $0500. The sound program is told to
; silence or level what plays (orders $70, $18, $19, $82, $83). The registers are put in order, the lists the
; screens keep are emptied, and then: screen graphics, the saved games' summary, sprites, the first transfer,
; who is in the party, the settings, the windows' faces, and the item tables. The two versions call the
; graphics and the saved games' summary in the other order.
; WAITS: for the sound program, if it is behind.
; Entry: nothing. Exit: nothing.
    %at($C28096, $C28096)
MenuSetUp:
    rep #$30
    pea.w $0000
    pld
    ldx.w #$8406
    ldy.w #$0500
    lda.w #$0007
    mvn $7E,$C2
    sep #$20
    lda.b #$70
    sta.w sound_command
    stz.w sound_value_1
    jsl SoundDoorRequest
    lda.b #$18
    sta.w sound_command
    lda.b #$FF
    sta.w sound_value_1
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
    lda.b #$19
    sta.w sound_command
    jsl SoundDoorRequest
    lda.b #$82
    sta.w sound_command
    lda.b #$01
    sta.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    jsl SoundDoorRequest
    lda.b #$83
    sta.w sound_command
    jsl SoundDoorRequest
    rep #$20
    jsr.w MenuResetPicture
    lda.w #$FFFF
    sta.w layer_1_scroll_down
    sta.w layer_2_scroll_down
    sta.w layer_3_scroll_down
    stz.b menu_zero
    stz.b cursor_mirrored
    lda.w #$FFFF
    sta.w blank_letters
    ldx.w #$9B76
    ldy.w #$9B78
    lda.w #$001D
    mvn $7E,$7E
    sta.w member_list
    ldx.w #$0D5F
    ldy.w #$0D61
    lda.w #$0006
    mvn $7E,$7E
if !JP == 0
    jsr.w MenuLoadPictures
else
    jsr.w MenuSlotsRead
endif
if !JP == 0
    jsr.w MenuSlotsRead
else
    jsr.w MenuLoadPictures
endif
    jsr.w MenuHideSprites
    jsr.w MenuSendQueue
    jsr.w MenuListMembers
    jsr.w MenuUnpackSettings
    jsr.w MenuFiguresStart
    jsr.w MenuBuildItemTables

; @routine C2:813C MenuCountLowHitPoints
; WHAT IT DOES: Works out for every character the hit points below which the menu shows them as low.
; HOW: The most hit points of each of the seven records, divided by ten, into the list at $0D38.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2813C, $C2813C)
MenuCountLowHitPoints:
    php
    rep #$30
    ldx.b menu_zero
    txy
.L1:
    lda.w member_records+63,x
    sta.l WRDIVL
    sep #$20
    lda.b #$0A
    sta.l WRDIVB
    rep #$20
    nop
    txa
    clc
    adc.w #$0050
    tax
    iny
    iny
    lda.l RDDIVL
    sta.w active_members_only,y
    cpy.w #$000E
    bcc .L1
    plp
    rts

; @routine C2:816A MenuListMembers
; WHAT IT DOES: Lists who is with the party, without gaps.
; HOW: The nine places of the marching order are gone through. Whoever stands there goes into the list at
; $0D5F and his place into the one at $0D68. The first three places are also counted at $73, all of them at
; $75.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2816A, $C2816A)
MenuListMembers:
    php
    sep #$30
    ldx.b #$00
    txy
    stx.b party_count
    stx.b members_count
.L1:
    lda.w party_members,x
    bmi .L3
    sta.w member_list,y
    txa
    sta.w member_places,y
    iny
    cpx.b #$03
    bcs .L2
    inc.b party_count
.L2:
    inc.b members_count
.L3:
    inx
    cpx.b #$09
    bcc .L1
    plp
    rts

; @routine C2:82B2 MenuLeave
; WHAT IT DOES: Leaves the menu and goes back to whoever opened it. It is a step of the menu's main task.
; HOW: All tasks are stopped, what other parts keep about the party is brought up to date, and the picture
; fades out. Then the stack pointer kept at the opening is taken back, and with it the caller's
; registers and the way back to it.
; WAITS: for the picture to fade.
; Entry: nothing. Exit: it goes on after the call that opened the menu.
    %at($C282B2, $C282B2)
MenuLeave:
    rep #$10
    sep #$20
    lda.b #$FF
    jsr.w MenuTasksStop
    jsr.w MenuUpdateParty
    jsr.w MenuFadeOut
    lda.b #$80
    sta.l INIDISP
    lda.b #$01
    sta.l NMITIMEN
    lda.b #$00
    sta.l MDMAEN
    sta.l HDMAEN
    xba
    ldx.w menu_caller_stack
    txs
    plp
    plb
    pld
    sei
    rtl

; @routine C2:82E1 MenuMarkWornAccessories
; WHAT IT DOES: Notes for the battles which of five special accessories somebody wears.
; HOW: Five bytes from $2857 are cleared. In each of the seven records an accessory from $AE to $B2 marks its
; byte with $80, if its own byte among the five from $04A4 is not 0.
; WAITS: no.
; Entry: nothing. Exit: x and y as the loop left them, of which only the low bytes count.
    %at($C282E1, $C282E1)
MenuMarkWornAccessories:
    php
    rep #$30
    stz.w accessories_worn
    ldx.w #$2857
    ldy.w #$2859
    lda.w #$0002
    mvn $7E,$7E
    ldx.w #$2600
.L1:
    lda.w #$0000
    sep #$20
    lda.w record_accessory,x
    cmp.b #$AE
    bcc .L2
    cmp.b #$B3
    bcs .L2
    tay
    lda.w accessory_marks_base,y
    beq .L2
    lda.b #$80
    sta.w accessory_worn_base,y
.L2:
    rep #$20
    txa
    clc
    adc.w #$0050
    tax
    cmp.w #$2830
    bcc .L1
    plp
    rts

; @routine C2:8320 MenuLeaveToGame
; WHAT IT DOES: Leaves the start screen for the game, once a saved game has been loaded or a new one begun.
; HOW: Like the usual way out, but it does not go back to the caller: it runs on into starting the field.
; WAITS: for the picture to fade.
; Entry: nothing. Exit: it does not come back.
    %at($C28320, $C28320)
MenuLeaveToGame:
    rep #$10
    sep #$20
    lda.b #$FF
    jsr.w MenuTasksStop
    jsr.w MenuUpdateParty
    jsr.w MenuFadeOut

; @routine C2:832F MenuStartField
; WHAT IT DOES: Starts the game in the field.
; HOW: Picture, interrupts and transfers off, the stack back to its usual place, and the field's own start.
; WAITS: it does not come back.
; Entry: nothing. Exit: none.
    %at($C2832F, $C2832F)
MenuStartField:
    lda.b #$80
    sta.l INIDISP
    lda.b #$01
    sta.l NMITIMEN
    lda.b #$00
    sta.l MDMAEN
    sta.l HDMAEN
    ldx.w #$06FF
    txs
    jml FieldEnter

; @routine C2:834D MenuUpdateParty
; WHAT IT DOES: Brings up to date what the rest of the game reads about the party after the menu changed it.
; HOW: For each of the first three places with somebody in it six bytes are copied from bank $D1 to $21BA,
; $20 bytes on for every one copied; a routine works out from the character and his weapon which six. Then
; the techniques they know are worked out again, and the special accessories they wear.
; WAITS: no.
; Entry: nothing. Exit: x and y as the last part left them.
    %at($C2834D, $C2834D)
MenuUpdateParty:
    phb
    php
    rep #$10
    sep #$20
    pea.w $7E7E
    plb
    plb
    ldy.w #$21BA
    ldx.w #$0000
.L1:
    sep #$20
    lda.w party_members,x
    bmi .L2
    phx
    jsr.w MenuWeaponColours
    mvn $7E,$D1
    plx
    rep #$20
    tya
    clc
    adc.w #$001A
    tay
.L2:
    inx
    cpx.w #$0003
    bcc .L1
    jsl MenuTriplesKnown
    jsr.w MenuMarkWornAccessories
    plp
    plb
    rts
