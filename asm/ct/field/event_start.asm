; Getting a place's event script ready: unpacking it, giving every object its first values, and
; running the start-up part of each object's script.

; @routine C0:56A6 EventStartPlace
; WHAT IT DOES: Sets every object of a place going when the player comes in: clears what the last
; place left, runs the start-up scripts, and starts the place's music.
; HOW: Sets the scan lines up to which scripts ($48) and sprites ($78) may take their time in a
; frame, empties the lists the parts of the field keep, runs the start-up scripts and then the first
; object's script on from there, and last calls the menu bank's service number 11.
; WAITS: no.
; Entry: the script is unpacked. Exit: nothing.
    %at($C056A6, $C056A6)
EventStartPlace:
    ldx.w #$0048
    stx.b script_line_limit
    ldx.w #$0078
    stx.b pose_line_limit
    stz.w object_upload_waiting
    jsr.w SpriteSlotsFree
    jsr.w ObjectPalettesFree
    jsr.w ObjectTileRoomClear
    jsr.w EventForgetEnemyGraphics
    jsr.w ObjectListsClear
    jsr.w ObjectStatesClear
    jsr.w EventStartObjects
    jsr.w EventRunPlaceScript
    tdc
    xba
    lda.b #$0B
    jsl MenuFieldHelperEntry
    rts

; @routine C0:56D4 EventLoadScript
; WHAT IT DOES: Unpacks the event script of the place the player is going to.
; HOW: The place's record gives the number of the script, and a table of 3-byte pointers gives where it
; lies packed. It is unpacked to the start of the script buffer, its length is checked, and the game's own
; little scripts are put behind it.
; WAITS: no.
; Entry: the place's record is chosen. Exit: nothing.
    %at($C056D4, $C056D4)
EventLoadScript:
    rep #$20
    ldx.b place_record_offset
    lda.l place_script_number,x
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l scripts_address,x
    sta.w unpack_source
    lda.w #$2000
    sta.w unpack_target
    sep #$20
    lda.l scripts_bank,x
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    jsr.w EventCheckScript
    brl EventAddOwnScripts

; @routine C0:5709 EventStartObjects
; WHAT IT DOES: Gives every object of a place its first values and runs the start-up part of its script,
; which says who or what the object is, where it stands and how it looks.
; HOW: Each object has a word in some twenty tables that lie $80 apart. All of them are filled through the
; work RAM port: the script's position (the first of the object's 16 function pointers), script level 7
; (nothing running), a turn every 4 frames, no place in the queues, type 7, no tile yet, and so on. Then
; every object's start-up function is run in one go, up to its first 0 command, without heeding the
; commands that ask to wait. An object is left out if the high byte of its type has its top bit set, which
; cannot happen here. A place of no objects would fill 256 of each.
; WAITS: no.
; Entry: the script is unpacked. Exit: the low byte of the script position register, as the last routine
; left it.
    %at($C05709, $C05709)
EventStartObjects:
    ldx.w #$0200
    stx.b video_copy_size
    ldx.w #$0200
    stx.b video_copy_from
    lda.b #$7F
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    phd
    lda.l script_object_count
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$1180
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    clc
    lda.b #$00
    ldx.w #$0000
.L1:
    lda.l script_data,x
    sta.b WMDATA
    lda.l script_data_high,x
    sta.b WMDATA
    rep #$20
    txa
    adc.w #$0020
    tax
    sep #$20
    cpx.w field_scratch_word
    bmi .L1
    ldx.w #$1C00
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$07
    ldy.b #$00
.L2:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L2
    rep #$10
    ldx.w #$1000
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
.L3:
    ldx.b #$04
    stx.b WMDATA
    ldx.b #$00
    stx.b WMDATA
    dec a
    bne .L3
    rep #$10
    ldx.w #$1080
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
.L4:
    ldx.b #$80
    stx.b WMDATA
    stx.b WMDATA
    dec a
    bne .L4
    rep #$10
    ldx.w #$1100
    stx.b WMADDL
    sep #$10
    lda.b #$3F
    ldx.b #$80
    ldy.b #$00
.L5:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L5
    rep #$10
    ldx.w #$1100
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$07
    ldy.b #$00
.L6:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L6
    rep #$10
    ldx.w #$1800
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$FF
.L7:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L7
    rep #$10
    ldx.w #$1880
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$FF
.L8:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L8
    rep #$10
    ldx.w #$1A00
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$10
    ldy.b #$00
.L9:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L9
    rep #$10
    ldx.w #$1A80
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$01
.L10:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L10
    rep #$10
    ldx.w #$1780
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$00
.L11:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L11
    rep #$10
    ldx.w #$1C80
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$03
    ldy.b #$00
.L12:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L12
    rep #$10
    ldx.w #$0F80
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$80
    ldy.b #$00
.L13:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L13
    rep #$10
    ldx.w #$0B00
    stx.b WMADDL
    lda.b #$01
    sta.b WMADDH
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$00
.L14:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L14
    rep #$10
    ldx.w #$0B80
    stx.b WMADDL
    sep #$10
    lda.l script_object_count
    ldx.b #$FF
    ldy.b #$FF
.L15:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L15
    rep #$10
    pld
    ldx.w #$0100
    stx.b video_copy_size
    ldx.w #$1900
    stx.b video_copy_from
    lda.b #$00
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    ldx.w #$15C0
    stx.b video_copy_size
    ldx.w #$0580
    stx.b video_copy_from
    lda.b #$7F
    sta.b video_copy_bank
    jsr.w FieldClearMemory
    lda.b #$80
    sta.b script_queue_first
    sta.b script_queue_last
    sta.b pose_queue_first
    sta.b pose_queue_last
    ldx.w #$8000
    stx.b enemy_tiles_free_place
    stz.b enemy_tiles_loaded
    lda.l script_object_count
    rep #$20
    and.w #$00FF
    asl a
    sta.b object_loop_end
    ldx.w #$0000
.L16:
    stz.w object_solidity,x
    stz.w object_jumps,x
    lda.w object_type,x
    bmi .L19
    lda.w object_script_position,x
    stx.b current_object
    tax
    sep #$20
.L17:
    lda.l script_data,x
    beq .L18
    txy
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    jsr.w (EventCommand,x)
    bra .L17
.L18:
    rep #$20
    inx
    txa
    ldx.b current_object
    sta.w object_script_position,x
.L19:
    inx
    inx
    cpx.b object_loop_end
    bne .L16
    sep #$20
    brl PartyTrailStart

; @routine C0:5929 EventForgetEnemyGraphics
; WHAT IT DOES: Empties the list of the enemy graphics this place has loaded.
; HOW: 16 bytes of $FF.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05929, $C05929)
EventForgetEnemyGraphics:
    lda.b #$FF
    sta.w enemy_tiles_numbers
    sta.w enemy_tiles_numbers+1
    sta.w enemy_tiles_numbers+2
    sta.w enemy_tiles_numbers+3
    sta.w enemy_tiles_numbers+4
    sta.w enemy_tiles_numbers+5
    sta.w enemy_tiles_numbers+6
    sta.w enemy_tiles_numbers+7
    sta.w enemy_tiles_numbers+8
    sta.w enemy_tiles_numbers+9
    sta.w enemy_tiles_numbers+10
    sta.w enemy_tiles_numbers+11
    sta.w enemy_tiles_numbers+12
    sta.w enemy_tiles_numbers+13
    sta.w enemy_tiles_numbers+14
    sta.w enemy_tiles_numbers+15
    rts

; @routine C0:5C90 EventFindEnemyGraphics
; WHAT IT DOES: Tells whether an enemy's graphics are already loaded for another object, so that they can
; be shared; if not, notes that this object is the one that loads them.
; HOW: Looks through a list of 16 graphics numbers, each with the object that loaded it. A list with no
; empty entry stops the game with the error screen.
; WAITS: no.
; Entry: the graphics number and the object at work, in work RAM. Exit: c = already loaded, and then a =
; the object that has them; otherwise a = this object.
    %at($C05C90, $C05C90)
EventFindEnemyGraphics:
    lda.b field_scratch_place_2
    ldx.w #$0000
.L1:
    cmp.w enemy_tiles_numbers,x
    beq .L4
    inx
    cpx.w #$0010
    bmi .L1
    ldx.w #$0000
    lda.b #$FF
.L2:
    cmp.w enemy_tiles_numbers,x
    beq .L3
    inx
    cpx.w #$0010
    bmi .L2
    ldx.w #$4010
    brl FieldErrorScreen
.L3:
    lda.b field_scratch_place_2
    sta.w enemy_tiles_numbers,x
    lda.b current_object
    sta.w enemy_tiles_owners,x
    clc
    rts
.L4:
    lda.w enemy_tiles_owners,x
    sec
    rts

; @routine C0:5CC7 EventCheckScript
; WHAT IT DOES: Makes sure that what was unpacked can be an event script; if not, the error screen comes
; up.
; HOW: A buffer that starts with the two bytes that end a line of text (13, 10) is an empty file, not a
; script. A script must not be longer than $1700 bytes either, because the game's own little scripts lie
; behind it.
; WAITS: no.
; Entry: the script and its length are in work RAM. Exit: nothing.
    %at($C05CC7, $C05CC7)
EventCheckScript:
    lda.l script_object_count
    cmp.b #$0D
    bne .L1
    lda.l script_data
    cmp.b #$0A
    bne .L1
    ldx.w #$01F0
    brl FieldErrorScreen
.L1:
    ldx.w #$1700
    cpx.w unpacked_size
    bpl .L2
    ldx.w #$000F
    brl FieldErrorScreen
.L2:
    rts

; @routine C0:5CEC EventAddOwnScripts
; WHAT IT DOES: Puts the game's own little scripts behind the place's script: what the party's members do
; when the game itself moves them.
; HOW: Five block copies: one script in which a follower goes to the leader, then three times the same one,
; for the three members, in which one walks to a tile (which is filled in later) and turns, and a last
; short one. Each of the first four copies takes 32 bytes, more than its script is long.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05CEC, $C05CEC)
EventAddOwnScripts:
    rep #$20
    ldx.w #$5D37
    ldy.w #$3700
    phb
    lda.w #$001F
    mvn $7F,$C0
    plb
    ldx.w #$5D50
    ldy.w #$3720
    phb
    lda.w #$001F
    mvn $7F,$C0
    plb
    ldx.w #$5D50
    ldy.w #$3740
    phb
    lda.w #$001F
    mvn $7F,$C0
    plb
    ldx.w #$5D50
    ldy.w #$3760
    phb
    lda.w #$001F
    mvn $7F,$C0
    plb
    ldx.w #$5D68
    ldy.w #$3780
    phb
    lda.w #$0005
    mvn $7F,$C0
    plb
    sep #$20
    rts

; The jump table of EventStartObjects.
    %at($C05D6E, $C05D6E)
EventCommand:
    dw lo16(EventReturn)
    dw lo16(EventUnusedCommand)
    dw lo16(EventCall)
    dw lo16(EventCallWaitStart)
    dw lo16(EventCallWaitEnd)
    dw lo16(EventCallMember)
    dw lo16(EventCallMemberWaitStart)
    dw lo16(EventCallMemberWaitEnd)
    dw lo16(EventFunctionsOff)
    dw lo16(EventFunctionsOn)
    dw lo16(EventRemoveObject)
    dw lo16(EventScriptOff)
    dw lo16(EventScriptOn)
    dw lo16(EventSetMoveSwitches)
    dw lo16(EventSetArrival)
    dw lo16(EventFaceUp)
    dw lo16(EventJumpForward)
    dw lo16(EventJumpBack)
    dw lo16(EventIfByte)
    dw lo16(EventIfWord)
    dw lo16(EventIfVariableByte)
    dw lo16(EventIfVariableWord)
    dw lo16(EventIfFlags)
    dw lo16(EventFaceDown)
    dw lo16(EventIfStoryBefore)
    dw lo16(EventResultFromVariable)
    dw lo16(EventIfResult)
    dw lo16(EventFaceLeft)
    dw lo16(EventResultFromFlags)
    dw lo16(EventFaceRight)
    dw lo16(EventFaceOtherUp)
    dw lo16(EventFaceOtherDown)
    dw lo16(EventGetLeader)
    dw lo16(EventGetPlace)
    dw lo16(EventGetMemberPlace)
    dw lo16(EventGetFacing)
    dw lo16(EventGetMemberFacing)
    dw lo16(EventFaceOtherLeft)
    dw lo16(EventFaceOtherRight)
    dw lo16(EventIfShown)
    dw lo16(EventIfOnScreen)
    dw lo16(EventBeginCredits)
    dw lo16(EventClearCreditsUpper)
    dw lo16(EventClearCreditsLower)
    dw lo16(EventPlaceThirdLayer)
    dw lo16(EventIfAnyButton)
    dw lo16(EventPaletteEffect)
    dw lo16(EventPlaceCreditsLine)
    dw lo16(EventIfDashHeld)
    dw lo16(EventIfConfirmHeld)
    dw lo16(EventNextCreditsLine)
    dw lo16(EventObjectPalette)
    dw lo16(EventIfAHeld)
    dw lo16(EventIfBHeld)
    dw lo16(EventIfXHeld)
    dw lo16(EventIfYHeld)
    dw lo16(EventIfLHeld)
    dw lo16(EventIfRHeld)
    dw lo16(EventUnusedCommand)
    dw lo16(EventIfDashPressed)
    dw lo16(EventIfConfirmPressed)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventIfAPressed)
    dw lo16(EventIfBPressed)
    dw lo16(EventIfXPressed)
    dw lo16(EventIfYPressed)
    dw lo16(EventIfLPressed)
    dw lo16(EventIfRPressed)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventSetSpriteTime)
    dw lo16(EventReadByte)
    dw lo16(EventReadWord)
    dw lo16(EventWriteByte)
    dw lo16(EventWriteWord)
    dw lo16(EventWriteVariableByte)
    dw lo16(EventWriteVariableWord)
    dw lo16(EventCopyBlock)
    dw lo16(EventSetByte)
    dw lo16(EventSetWord)
    dw lo16(EventCopyByte)
    dw lo16(EventCopyWord)
    dw lo16(EventGetFlagByte)
    dw lo16(EventGetFlagWord)
    dw lo16(EventGetStory)
    dw lo16(EventSetFlagByte)
    dw lo16(EventLoadCharacter0)
    dw lo16(EventPutFlagByte)
    dw lo16(EventPutFlagWord)
    dw lo16(EventSetStory)
    dw lo16(EventAddNumber)
    dw lo16(EventLoadCharacter1)
    dw lo16(EventAddByte)
    dw lo16(EventAddWord)
    dw lo16(EventSubtractNumber)
    dw lo16(EventSubtractWord)
    dw lo16(EventSubtractByte)
    dw lo16(EventLoadCharacter2)
    dw lo16(EventSetBit)
    dw lo16(EventClearBit)
    dw lo16(EventSetFlag)
    dw lo16(EventClearFlag)
    dw lo16(EventAndNumber)
    dw lo16(EventLoadCharacter4)
    dw lo16(EventOrNumber)
    dw lo16(EventLoadCharacter3)
    dw lo16(EventXorNumber)
    dw lo16(EventLoadCharacter5)
    dw lo16(EventLoadCharacter6)
    dw lo16(EventUnusedCommand)
    dw lo16(EventShiftRight)
    dw lo16(EventUnusedCommand)
    dw lo16(EventIncrementByte)
    dw lo16(EventIncrementWord)
    dw lo16(EventDecrementByte)
    dw lo16(EventUnusedCommand)
    dw lo16(EventSetByteToOne)
    dw lo16(EventSetWordToOne)
    dw lo16(EventSetByteToZero)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventJumpToTile)
    dw lo16(EventJumpBySpeed)
    dw lo16(EventShowOther)
    dw lo16(EventHideOther)
    dw lo16(EventHideObject80)
    dw lo16(EventRandom)
    dw lo16(EventLoadCharacter)
    dw lo16(EventLoadCharacterApart)
    dw lo16(EventLoadPerson)
    dw lo16(EventLoadEnemy)
    dw lo16(EventSetSolidity)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventSetScriptSpeed)
    dw lo16(EventObjectPaletteEffect)
    dw lo16(EventSetWalkSpeed)
    dw lo16(EventSetWalkSpeedByVariable)
    dw lo16(EventPlaceOnTile)
    dw lo16(EventPlaceOnTileByVariables)
    dw lo16(EventPlaceExactly)
    dw lo16(EventSetPriority)
    dw lo16(EventKeepNearMember)
    dw lo16(EventShowObject)
    dw lo16(EventHideObject)
    dw lo16(EventMoveInDirection)
    dw lo16(EventUnusedCommand)
    dw lo16(EventWalkToObject)
    dw lo16(EventWalkToMember)
    dw lo16(EventWalkToTile)
    dw lo16(EventWalkToTileByVariables)
    dw lo16(EventStepToObject)
    dw lo16(EventStepToMember)
    dw lo16(EventStepToTile)
    dw lo16(EventUnusedCommand)
    dw lo16(EventSlideInDirection)
    dw lo16(EventSlideByVariables)
    dw lo16(EventSlideToObject)
    dw lo16(EventSlideToMember)
    dw lo16(EventSlideToTile)
    dw lo16(EventSlideToTileByVariables)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventFace)
    dw lo16(EventFaceByVariable)
    dw lo16(EventFaceObject)
    dw lo16(EventFaceMember)
    dw lo16(EventLoopAnimation)
    dw lo16(EventPlayAnimation)
    dw lo16(EventShowStillPicture)
    dw lo16(EventWait)
    dw lo16(EventResetAnimation)
    dw lo16(EventControlOnce)
    dw lo16(EventControl)
    dw lo16(EventEndTurn)
    dw lo16(EventStayHere)
    dw lo16(EventLoopStanding)
    dw lo16(EventLoopWalking)
    dw lo16(EventFollowObject)
    dw lo16(EventFollowMember)
    dw lo16(EventPlayAnimationTimes)
    dw lo16(EventSetText)
    dw lo16(EventWait4)
    dw lo16(EventWait8)
    dw lo16(EventShowText)
    dw lo16(EventWait16)
    dw lo16(EventWait32)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventAsk)
    dw lo16(EventShowTextTop)
    dw lo16(EventShowTextBottom)
    dw lo16(EventAskTop)
    dw lo16(EventAskBottom)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventAddItemByVariable)
    dw lo16(EventOpenMenu)
    dw lo16(EventIfItem)
    dw lo16(EventAddItem)
    dw lo16(EventRemoveItem)
    dw lo16(EventIfMoney)
    dw lo16(EventAddMoney)
    dw lo16(EventRemoveMoney)
    dw lo16(EventIfAvailable)
    dw lo16(EventMakeAvailable)
    dw lo16(EventMakeUnavailable)
    dw lo16(EventIfInParty)
    dw lo16(EventJoinParty)
    dw lo16(EventLeaveParty)
    dw lo16(EventEquip)
    dw lo16(EventDropFromParty)
    dw lo16(EventCountItem)
    dw lo16(EventBattle)
    dw lo16(EventSendParty)
    dw lo16(EventGatherParty)
    dw lo16(EventUnusedCommand)
    dw lo16(EventSetPlaceAfter)
    dw lo16(EventSetPlace)
    dw lo16(EventSetPlaceNoFade)
    dw lo16(EventGoToPlaceNoFade)
    dw lo16(EventGoToPlace)
    dw lo16(EventGoToPlaceAtOnce)
    dw lo16(EventGoToPlaceByVariables)
    dw lo16(EventAllowExits)
    dw lo16(EventCopyMapPiece)
    dw lo16(EventCopyMapPieceLater)
    dw lo16(EventScrollLayers)
    dw lo16(EventScrollTo)
    dw lo16(EventPlayEffect)
    dw lo16(EventUnusedCommand)
    dw lo16(EventPlayMusic)
    dw lo16(EventMusicVolume)
    dw lo16(EventSoundCommand)
    dw lo16(EventWaitMusicFade)
    dw lo16(EventWaitMusic)
    dw lo16(EventUnusedCommand)
    dw lo16(EventScreenBrightness)
    dw lo16(EventTintScreen)
    dw lo16(EventWaitBrightness)
    dw lo16(EventWaitTint)
    dw lo16(EventShakeScreen)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventRestoreAll)
    dw lo16(EventRestoreHitPoints)
    dw lo16(EventRestoreMagicPoints)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventUnusedCommand)
    dw lo16(EventDrawPolygon)
    dw lo16(EventSpecialScene)
