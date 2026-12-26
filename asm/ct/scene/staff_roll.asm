; The staff roll: scenes 12 and 13, where it runs over drifting stars, and the same roll at the end of the
; ending flight. The text lies in the program; line by line it goes into the map of the letters' layer.

; @routine 7E:8D56 SceneRollStartInFlight
; WHAT IT DOES: Starts the full staff roll at the end of the ending flight.
; HOW: Sends the letters' tiles that have waited in work RAM, empties the letters' map, sets the start of the
; text and the picture registers: mode 4, the letters as the second layer. The task then ends itself.
; WAITS: no; it runs in the vertical blank.
; Entry: task the offset in the list the loop had saved. Exit: true: the loop's return address is dropped.
    %ram_at($7E8D56, $7E8CE6)
SceneRollStartInFlight:
    ldx.w #$4000
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$0200
    stx.w A1T7L
    lda.b #$7F
    sta.w A1B7
    ldx.w #$0200
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    ldx.w #$4800
    stx.w VMADDL
    stz.w VMAIN
    ldx.w #$0400
    jsr.w SceneClearVideoLowBytes
    ldx.w #$4800
    stx.w VMADDL
    ldx.w #$0400
    stx.w DAS7L
    ldx.w #$1908
    stx.w DMAP7
    ldx.w #ver($9E7A,$9E0A)
    stx.w A1T7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    ldy.w #ver($9023,$8FB3)
    jsr.w SceneSetLineTransfers
    lda.b #$01
    sta.w line_table_channels
    ldx.w #ver($B099,$B029)
    stx.b scene_work_4a
    ldx.w #$FFE0
    stx.b player_screen_y_or_roll_line
    pea.w $2100
    pld
    tdc
    sta.b BG2HOFS
    sta.b BG2HOFS
    lda.b #$46
    sta.b BG12NBA
    lda.b #$00
    sta.b BG34NBA
    lda.b #$44
    sta.b BG1SC
    lda.b #$48
    sta.b BG2SC
    lda.b #$60
    sta.b BG3SC
    lda.b #$04
    sta.b BGMODE
    lda.b #$82
    sta.b CGADSUB
    ldx.w #$0013
    stx.b TM
    ldx.w #$0000
    stx.b TMW
    jmp.w SceneEndBlankTask

; @routine 7E:8E95 SceneRollStartSlow
; WHAT IT DOES: Begins scene 12, the staff roll over stars that drift slowly.
; HOW: Turns the branch in the text's routine round, so that the roll moves in the other half of the fields.
; Goes on into the part both staff rolls share.
; WAITS: no.
; Entry: carry goes into the first random number. Exit: nothing.
    %ram_at($7E8E95, $7E8E25)
SceneRollStartSlow:
    ldx.w #$FFFE
    stx.w object_b_work_00
    lda.b #$01
    sta.w SETINI
    lda.b #$B0
if !JP == 0
    sta.l roll_field_branch
else
    sta.l roll_field_branch_jp
endif
    bra SceneRollStart

; @routine 7E:8EA8 SceneRollStartFast
; WHAT IT DOES: Begins scene 13, the staff roll that runs eight dots a frame over fast stars.
; HOW: Sends the sound program a command first (246 with a 1), sets the mark for the fast roll and goes on
; into the part both staff rolls share.
; WAITS: for the sound program to take the command.
; Entry: nothing. Exit: nothing.
    %ram_at($7E8EA8, $7E8E38)
SceneRollStartFast:
    lda.b #$F6
    sta.w sound_command
    lda.b #$01
    sta.w sound_value_1
    jsr.w SceneSoundDirect
    inc.w figure_turn_or_roll_fast
    ldx.w #$FFF9
    stx.w object_b_work_00

; @routine 7E:8EBE SceneRollStart
; WHAT IT DOES: Sets up the staff roll over the stars: stars, letters, colors, script, registers and music.
; HOW: The stars are scattered at random. The letters are the third layer here, so the text's upload task is
; told, in its own instructions, to scroll that one.
; WAITS: no.
; Entry: a, carry what the first random number is mixed with. Exit: nothing.
    %ram_at($7E8EBE, $7E8E4E)
SceneRollStart:
    jsr.w SceneStarsScatter
    jsl FieldClearPaletteSlotsEntry
    ldx.w #$0000
    stx.w unpack_target_high
    ldx.w #$0020
    stx.b scene_scratch
    ldy.w #$2020
    ldx.w #ver($00A8,$00AE)
    jsr.w SceneCopyPiece
    jsr.w SceneUnpackToHighRam
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    lda.b #$80
    sta.w VMAIN
    ldx.w #$6000
    stx.w VMADDL
    ldx.w #$00D5
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$4600
    stx.w VMADDL
    ldx.w #$0033
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #ver($00AE,$00B4)
    jsr.w SceneUnpack
    ldx.w #$0200
    stx.w unpacked_size
    jsl SceneSendUnpacked
    ldx.w #$5000
    stx.w VMADDL
    ldx.w #ver($008D,$0093)
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    ldx.w #$0000
    stx.w unpack_target_high
    ldx.w #$0020
    stx.b scene_scratch
    ldy.w #$2120
    ldx.w #$0039
    jsr.w SceneCopyPiece
    jsr.w SceneSetTextColors
    jsr.w SceneCopyColours
    ldx.w #$4800
    stx.w VMADDL
    stz.w VMAIN
    ldx.w #$0400
    jsr.w SceneClearVideoLowBytes
    ldx.w #$4800
    stx.w VMADDL
    ldx.w #$0400
    stx.w DAS7L
    ldx.w #$1908
    stx.w DMAP7
    ldx.w #ver($9E7A,$9E0A)
    stx.w A1T7L
    lda.b #$80
    sta.w VMAIN
    sta.w MDMAEN
    ldy.w #ver($9023,$8FB3)
    jsr.w SceneSetLineTransfers
    lda.b #$01
    sta.w line_table_channels
    rep #$20
    pea.w $007E
    plb
    jsr.w ScenePictureNextScript
    ldx.w #ver($93E3,$9373)
    stx.w object_a_script
    jsr.w SceneObjectA
    sep #$20
    lda.b #$12
if !JP == 0
    sta.w roll_scroll_register_1
else
    sta.w roll_scroll_register_1_jp
endif
if !JP == 0
    sta.w roll_scroll_register_2
else
    sta.w roll_scroll_register_2_jp
endif
    plb
    pea.w $2100
    pld
    lda.b #$90
    sta.b BG1HOFS
    stz.b BG1HOFS
    lda.b #$48
    sta.b BG1VOFS
    stz.b BG1VOFS
    lda.b #$05
    sta.b BG12NBA
    lda.b #$04
    sta.b BG34NBA
    lda.b #$60
    sta.b BG1SC
    lda.b #$48
    sta.b BG3SC
    lda.b #$01
    sta.b BGMODE
    lda.b #$84
    sta.b CGADSUB
    ldx.w #$0014
    stx.b TM
    ldx.w #$0000
    stx.b TMW
    pea.w $0000
    pld
    ldx.w #ver($AB1A,$AAAA)
    stx.w scene_work_4a
    ldx.w #$FFE0
    stx.w player_screen_y_or_roll_line
    lda.b #$1B
    jsr.w SceneStartMusic
    rts

; @routine 7E:9897 SceneRollStartDrift
; WHAT IT DOES: Gives the drift of the stars its first times, one for each direction, and hands over to the
; task that keeps it going.
; HOW: Takes the task's own place in the list with the next one.
; WAITS: no.
; Entry: a, x registers and carry the random numbers are mixed with, y a register that is handed on, task the
; offset in the list the loop had saved. Exit: y as the rest of the loop left it; drop true: the loop's
; return address is dropped.
    %ram_at($7E9897, $7E9827)
SceneRollStartDrift:
    jsr.w SceneRollRandomDrift
    sta.b figure_tile_or_drift_x_frames
    jsr.w SceneRollRandomDrift
    sta.b figure_shown_or_drift_y_frames
    jsr.w SceneRollRandomDrift
    sta.b drift_depth_frames
    ldx.w #ver($98AC,$983C)
    jmp.w SceneReplaceFrameTask

; @routine 7E:98AC SceneRollDrift
; WHAT IT DOES: Lets the stars behind the staff roll change their course now and then.
; HOW: Across, down and towards the viewer each have a countdown; when one runs out a new speed and a new
; time are thrown. If all three speeds are zero the stars get one towards the viewer, so that they never
; stand still.
; WAITS: no.
; Entry: a, x registers and carry the random numbers are mixed with. Exit: nothing.
    %ram_at($7E98AC, $7E983C)
SceneRollDrift:
    dec.b figure_tile_or_drift_x_frames
    bne .L1
    jsr.w SceneRollRandomDrift
    stx.w object_b_work_02
    sta.b figure_tile_or_drift_x_frames
.L1:
    dec.b figure_shown_or_drift_y_frames
    bne .L2
    jsr.w SceneRollRandomDrift
    stx.w object_b_work_04
    sta.b figure_shown_or_drift_y_frames
.L2:
    dec.b drift_depth_frames
    bne .L3
    jsr.w SceneRollRandomDrift
    stx.w object_b_work_00
    sta.b drift_depth_frames
.L3:
    lda.w object_b_work_02
    bne .L4
    lda.w object_b_work_04
    bne .L4
    lda.w object_b_work_00
    bne .L4
    inc.w object_b_work_00
.L4:
    rts

; @routine 7E:98E3 SceneRollRandomDrift
; WHAT IT DOES: Throws a speed from -4 to 3 and a time from 1 to 1024 frames.
; HOW: Two random numbers of 16 bits, cut to size. The first goes into the second.
; WAITS: no.
; Entry: a, x registers and carry the random numbers are mixed with. Exit: a the time, x the speed, and the
; second random number's carry.
    %ram_at($7E98E3, $7E9873)
SceneRollRandomDrift:
    jsr.w SceneRandom
    and.w #$0007
    sec
    sbc.w #$0004
    tax
    jsr.w SceneRandom
    and.w #$03FF
    inc a
    rts

; @routine 7E:996F SceneRollWaitForEnd
; WHAT IT DOES: Sends the object to the script for what comes after the staff roll, once the text is at its
; end.
; HOW: Looks at the mark the text's routine makes and changes the object's place in its script.
; WAITS: no; the script calls it every frame.
; Entry: page the direct page of the object whose script asks. Exit: nothing.
    %ram_at($7E996F, $7E98FF)
SceneRollWaitForEnd:
    lda.w roll_over
    and.w #$00FF
    beq .L1
    lda.w #ver($9415,$93A5)
    sta.b object_a_script
.L1:
    rts

; @routine 7E:999C SceneFlightMoveStars
; WHAT IT DOES: Moves the stars of the ending flight and draws them behind the sprites that are there
; already.
; HOW: The stars take the sprites from the 65th on. If fewer are in use the open byte of the list's last part
; is finished first. Goes on into the routine for the stars.
; WAITS: no.
; Entry: x a register the random numbers are mixed with. Exit: the Y register as the stars' routine left it.
    %ram_at($7E999C, $7E992C)
SceneFlightMoveStars:
    lda.b sprite_list_next
    cmp.w #$0100
    bpl .L1
    jsr.w SceneFinishHighTable
    rep #$20
    lda.w #$0100
    sta.b sprite_list_next
    lda.w #$0910
    sta.b sprite_bits_next
.L1:
    jmp.w SceneStarsMove

; @routine 7E:9E7B SceneRollStep
; WHAT IT DOES: Moves the staff roll up and, every sixteenth frame, gets the next line of its text ready.
; HOW: A line is 32 bytes, cleared first; the text starts at the ninth. In the text 0 is followed by two
; bytes that are skipped, a slash ends the line and a backslash the whole text. A letter's tile is its code
; less 64, and a blank is tile 0. Normally the layer moves up a dot in every second field; which of the two
; is up to the branch the start of the scene has written into the routine. The fast roll moves eight dots and
; takes a line every frame. At the end of the text the mark for the script is made, the upload task is taken
; out of its list and this one ends itself.
; WAITS: no.
; Entry: y a register that is handed on, task the offset in the list the loop had saved. Exit: y, or what the
; clearing or the rest of the loop left in it; drop true at the end of the text: the loop's return address is
; dropped.
    %ram_at($7E9E7B, $7E9E0B)
SceneRollStep:
    lda.b figure_turn_or_roll_fast
    bne .L1
    lda.b frame_count
    and.w #$000F
    bne .L6
.L1:
    ldx.w #$0000
    ldy.w #$1414
    lda.w #$001F
    mvn $00,$D2
    sep #$20
    lda.b #$00
    sta.w WMADDH
    ldx.w #$141C
    stx.w WMADDL
    ldx.b scene_work_4a
.L2:
    lda.l scene_over_or_bank_start,x
    inx
    cmp.b #$2F
    beq .L5
    cmp.b #$5C
    beq .L9
    cmp.b #$00
    bne .L3
    inx
    inx
    bra .L2
.L3:
    cmp.b #$20
    bne .L4
    lda.b #$40
.L4:
    sec
    sbc.b #$40
    sta.w WMDATA
    bra .L2
.L5:
    stx.b scene_work_4a
    rep #$21
    lda.b player_screen_y_or_roll_line
    adc.w #$0020
    and.w #$03E0
    clc
    adc.w #$4800
    sta.b player_screen_y_or_roll_line
.L6:
    rep #$20
    lda.b figure_turn_or_roll_fast
    and.w #$00FF
    bne .L8
    lda.w STAT77
    asl a
    bcc .L7
    inc.b scene_work_46
.L7:
    rts
.L8:
    lda.b scene_work_46
    clc
    adc.w #$0008
    sta.b scene_work_46
    rts
.L9:
    inc.b roll_over
    ldx.w #ver($9EFC,$9E8C)
    jsr.w SceneRemoveBlankTask
    jmp.w SceneEndFrameTask

; @routine 7E:9EFC SceneRollUploadLine
; WHAT IT DOES: Sends the line of the staff roll that is ready to the letters' map and scrolls the layer.
; HOW: 32 bytes into the low halves of the map's words. Which layer is scrolled stands in the two
; instructions: the second in the ending flight, the third over the stars.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E9EFC, $7E9E8C)
SceneRollUploadLine:
    ldx.b player_screen_y_or_roll_line
    stx.w VMADDL
    ldx.w #$0020
    stx.w DAS7L
    ldx.w #$1800
    stx.w DMAP7
    ldx.w #$1414
    stx.w A1T7L
    lda.b #$00
    sta.w A1B7
    sta.w VMAIN
    lda.b #$80
    sta.w MDMAEN
    lda.b scene_work_46
    sta.w BG2VOFS
    lda.b scene_work_46+1
    sta.w BG2VOFS
    rts
