; How the parts of the equipment screen open and close: windows that glide in and out, with their shading.

; @routine C2:A4AF MenuEquipListIn
; WHAT IT DOES: Lets the window with the list of things glide in.
; HOW: The window is drawn where it cannot be seen, and its columns are shifted by four lines a frame, eight
; times; the shading goes along.
; WAITS: a frame after each step but the last.
; Entry: nothing. Exit: nothing.
    %at($C2A4AF, $C2A473)
MenuEquipListIn:
    php
    rep #$30
    ldx.w #ver($BEA4,$BCC8)
    jsr.w MenuCommandsRun
    lda.w #$60FF
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #$969A
    stx.w line_table_source
    ldx.w #$9300
    stx.w line_table_target
    ldx.w #$0010
    stx.w line_table_bytes
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    lda.w #$60FF
    sta.b menu_work_22
    lda.w #$402F
    sta.b glide_second_shift
    lda.w #$0004
    sta.b menu_work_26
    sep #$20
    lda.b #$70
    sta.w slide_table+6
    stz.w slide_table+9
    ldx.w #$01E0
    stx.w slide_table+10
.L1:
    jsr.w MenuEquipListStep
    lda.w slide_table+9
    cmp.b #$20
    bcs .L2
    jsr.w MenuTaskPause
    bra .L1
.L2:
    plp
    rts

; @routine C2:A518 MenuEquipListStep
; WHAT IT DOES: One step of the list's window gliding in or out.
; HOW: Both shifts change by the step at $26, and with them the heights of two strips in the line table of
; the shading.
; WAITS: no.
; Entry: the step and the shifts at $22 to $27. Exit: nothing.
    %at($C2A518, $C2A4DC)
MenuEquipListStep:
    rep #$20
    lda.b menu_work_22
    clc
    adc.b menu_work_26
    sta.b menu_work_22
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    lda.b glide_second_shift
    clc
    adc.b menu_work_26
    sta.b glide_second_shift
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0035
    mvn $7E,$7E
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    sep #$20
    lda.w slide_table+6
    sec
    sbc.b menu_work_26
    sta.w slide_table+6
    lda.w slide_table+9
    clc
    adc.b menu_work_26
    sta.w slide_table+9
    lda.b #$E5
    sta.w line_table_marks
    sta.w scroll_bar_off
    rts

; @routine C2:A64D MenuEquipCloseList
; WHAT IT DOES: Closes the list of things and goes back to the four places.
; HOW: The character's values are drawn as they are now, for he may wear something else; who wears the
; special accessories is noted again. Then the window glides out and the list is shown beside the places.
; WAITS: one frame, and those of the glide.
; Entry: nothing. Exit: the registers as they are left; nobody looks at them.
    %at($C2A64D, $C2A620)
MenuEquipCloseList:
    php
    rep #$30
    jsr.w MenuShowMemberValues
    jsr.w MenuCountLowHitPoints
    lda.w #$2E00
    sta.b tile_map_place
    jsr.w MenuDrawMemberWindow
    jsr.w MenuEquipMarkPlace
    jsr.w MenuTaskPause
    jsr.w MenuEquipListOut
    jsr.w MenuEquipPreviewList
    lda.w #$40FF
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #$9710
    stx.w line_table_source
    ldx.w #$9300
    stx.w line_table_target
    ldx.w #$0025
    stx.w line_table_bytes
    sep #$20
    lda.b #$C5
    sta.w line_table_marks
    plp
    rts

; @routine C2:A697 MenuEquipListOut
; WHAT IT DOES: Lets the window with the list of things glide out.
; HOW: The way it came in, with the step turned round, until the second strip of the shading has no lines
; left. Then the line table gets the heights for the screen without the window.
; WAITS: a frame after each step but the last.
; Entry: nothing. Exit: nothing.
    %at($C2A697, $C2A66A)
MenuEquipListOut:
    php
    rep #$30
    ldx.w #ver($BEBD,$BCE1)
    jsr.w MenuCommandsRun
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBFF,$FCDE)
    jsr.w MenuQueueTransfer
    ldx.w #$969A
    stx.w line_table_source
    ldx.w #$9300
    stx.w line_table_target
    ldx.w #$0010
    stx.w line_table_bytes
    lda.w #$611F
    sta.b menu_work_22
    lda.w #$404F
    sta.b glide_second_shift
    lda.w #$FFFC
    sta.b menu_work_26
    sep #$20
    inc.b menu_tasks+17
    dec.w scroll_bar_off
.L1:
    jsr.w MenuEquipListStep
    lda.w slide_table+9
    beq .L2
    jsr.w MenuTaskPause
    bra .L1
.L2:
    lda.b #$6F
    sta.w slide_table+6
    inc.w slide_table+9
    lda.b #$D0
    sta.w slide_table+10
    plp
    rts

; @routine C2:A71E MenuEquipMemberUp
; WHAT IT DOES: Lets the chosen character's window glide up to the first place while the others leave.
; HOW: 24 frames. The lower the window stood the sooner it moves: for the eight frames of each row it has to
; go it is moved, the rest of the time it stands still and only the others go.
; WAITS: 24 frames.
; Entry: nothing. Exit: nothing.
    %at($C2A71E, $C2A6F1)
MenuEquipMemberUp:
    php
    rep #$30
    ldx.w #ver($BE26,$BC4A)
    jsr.w MenuCommandsRun
    lda.w #$969A
    sta.w line_table_source
    lda.w #$9303
    sta.w line_table_target
    lda.w #$0013
    sta.w line_table_bytes
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC06,$FCE5)
    jsr.w MenuQueueTransfer
    lda.w #$606F
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    stz.w slide_distance
    sep #$20
    lda.b #$08
    sta.l WRMPYA
    lda.b #$03
    sec
    sbc.w member_cursor
    sta.l WRMPYB
    dec.w scroll_bar_off
    lda.b #$90
    sta.b menu_work_22
    lda.b #$30
    sta.b glide_second_shift
    lda.b #$00
    sta.b menu_work_26
    lda.l RDMPYL
    sta.w glide_frame_change
    stz.w slide_frames
.L1:
    jsr.w MenuTaskPause
    inc.w cursor_hidden
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    jsr.w MenuEquipUpStep
    lda.b #$E5
    sta.w line_table_marks
    inc.w slide_frames
    lda.w slide_frames
    cmp.w glide_frame_change
    bcc .L1
    lda.w slide_distance
    bne .L2
    lda.b #$06
    sta.w slide_distance
.L2:
    lda.w slide_frames
    cmp.b #$18
    bcc .L1
    plp
    rts

; @routine C2:A7B7 MenuEquipUpStep
; WHAT IT DOES: One frame of the chosen window gliding up.
; HOW: The columns of both groups are shifted, and the line table of the shading is written anew: up to four
; strips whose heights are kept at $22, $24 and $26, and the rest of the screen.
; WAITS: no.
; Entry: the shift for the chosen window at $0DAB. Exit: nothing.
    %at($C2A7B7, $C2A78A)
MenuEquipUpStep:
    php
    rep #$30
    lda.w column_shifts_across
    clc
    adc.w #$0006
    and.w #$01FF
    ora.w #$6000
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    lda.w column_shifts_down
    clc
    adc.w slide_distance
    and.w #$01FF
    ora.w #$6000
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    lda.w #$969A
    sta.l WMADDL
    sep #$20
    lda.b #$7E
    sta.l WMADDH
    lda.b menu_work_26
    cmp.b #$90
    bcs .L1
    adc.b #$06
    sta.b menu_work_26
    lda.b glide_second_shift
    beq .L1
    sec
    sbc.b #$06
    sta.b glide_second_shift
    bra .L2
.L1:
    lda.b menu_work_22
    sec
    sbc.b #$06
    sta.b menu_work_22
.L2:
    ldx.w #$01E0
    stx.b menu_work
    lda.b menu_work_22
    jsr.w MenuAddStrip
    ldx.w #$01F0
    stx.b menu_work
    lda.b glide_second_shift
    beq .L3
    jsr.w MenuAddStrip
.L3:
    ldx.w #$01D0
    stx.b menu_work
    lda.b menu_work_26
    jsr.w MenuAddStrip
    ldx.w #$01F0
    stx.b menu_work
    lda.b menu_work_22
    clc
    adc.b glide_second_shift
    adc.b menu_work_26
    eor.b #$FF
    inc a
    clc
    adc.b #$D0
    bmi .L4
    jsr.w MenuAddStrip
.L4:
    lda.b #$00
    sta.l WMDATA
    plp
    rts

; @routine C2:A85C MenuEquipMemberDown
; WHAT IT DOES: Lets the character's window glide back to its row while the others come again.
; HOW: All three windows are drawn where they cannot be seen, shifted so that the chosen one still stands at
; the first place. Then the way up is gone backwards in 24 frames.
; WAITS: 26 frames.
; Entry: nothing. Exit: only the high byte counts, and only for a call it is handed on to.
    %at($C2A85C, $C2A82F)
MenuEquipMemberDown:
    php
    rep #$30
    jsr.w MenuTaskPause
    ldx.w #ver($BE5B,$BC7F)
    jsr.w MenuCommandsRun
    stz.w layer_1_map+580
    ldx.w #$3044
    ldy.w #$3046
    lda.w #$0015
    mvn $7E,$7E
    stz.w layer_1_map+644
    ldx.w #$3084
    ldy.w #$3086
    lda.w #$0015
    mvn $7E,$7E
    jsr.w MenuDrawMembers
    ldx.w #ver($FBEA,$FCC9)
    jsr.w MenuQueueTransfer
    jsr.w MenuTaskPause
    stz.w column_shifts_line
    ldx.w #$5D40
    ldy.w #$5D42
    lda.w #$007D
    mvn $7E,$7E
    jsr.w MenuMarkMember
    lda.w #$969A
    sta.w line_table_source
    lda.w #$9300
    sta.w line_table_target
    lda.w #$0013
    sta.w line_table_bytes
    ldx.w #ver($AA06,$A9D9)
    ldy.w #$969A
    lda.w #$0012
    mvn $7E,$C2
    lda.w #$60FF
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    lda.w main_choice
    and.w #$FF00
    lsr a
    lsr a
    lsr a
    pha
    lsr a
    adc.b 1,s
    dec a
    and.w #$01FF
    ora.w #$6000
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    pla
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    stz.w slide_distance
    stz.w slide_frames
    dec.w scroll_bar_off
    sep #$20
    lda.b #$E5
    sta.w line_table_marks
    lda.b #$30
    sta.b menu_work_22
    lda.b #$90
    sta.b glide_second_shift
    lda.b #$10
    sta.b menu_work_26
    lda.w member_cursor
    bne .L1
    lda.b #$18
    sta.w glide_frame_change
    bra .L2
.L1:
    lda.b #$08
    sta.l WRMPYA
    lda.w member_cursor
    sta.l WRMPYB
    lda.b #$06
    sta.w slide_distance
    lda.l RDMPYL
    sta.w glide_frame_change
.L2:
    jsr.w MenuTaskPause
    inc.w cursor_hidden
    ldx.w #ver($FC45,$FD24)
    jsr.w MenuQueueTransfer
    jsr.w MenuEquipDownStep
    lda.b #$E5
    sta.w line_table_marks
    inc.w slide_frames
    lda.w slide_frames
    cmp.w glide_frame_change
    bcc .L2
    stz.w slide_distance
    lda.w slide_frames
    cmp.b #$18
    bcc .L2
    plp
    rts

; @routine C2:A970 MenuEquipDownStep
; WHAT IT DOES: One frame of the window gliding back.
; HOW: The shifts and the strips' heights change the other way than on the way up; the line table has four
; strips.
; WAITS: no.
; Entry: the shift for the chosen window at $0DAB. Exit: only the high byte counts, and only for calls it is
; handed on to.
    %at($C2A970, $C2A943)
MenuEquipDownStep:
    php
    rep #$30
    lda.w column_shifts_across
    sec
    sbc.w #$0006
    and.w #$01FF
    ora.w #$6000
    sta.w column_shifts_across
    ldx.w #$5CC2
    ldy.w #$5CC4
    lda.w #$0015
    mvn $7E,$7E
    lda.w column_shifts_down
    sec
    sbc.w slide_distance
    and.w #$01FF
    ora.w #$6000
    sta.w column_shifts_down
    ldx.w #$5D42
    ldy.w #$5D44
    lda.w #$0015
    mvn $7E,$7E
    lda.w #$969A
    sta.l WMADDL
    sep #$20
    lda.b #$7E
    sta.l WMADDH
    lda.b menu_work_22
    clc
    adc.b #$06
    sta.b menu_work_22
    lda.b menu_work_26
    beq .L1
    sec
    sbc.b #$06
    sta.b menu_work_26
    bra .L2
.L1:
    lda.b glide_second_shift
    sec
    sbc.b #$06
    sta.b glide_second_shift
.L2:
    ldx.w #$01FF
    stx.b menu_work
    lda.b #$10
    jsr.w MenuAddStrip
    ldx.w #$01E0
    stx.b menu_work
    lda.b menu_work_22
    jsr.w MenuAddStrip
    ldx.w #$01D0
    stx.b menu_work
    lda.b #$C0
    sec
    sbc.b menu_work_22
    jsr.w MenuAddStrip
    ldx.w #$01F0
    stx.b menu_work
    lda.b #$10
    jsr.w MenuAddStrip
    lda.b #$00
    sta.l WMDATA
    plp
    rts

; @routine C2:AA19 MenuAddStrip
; WHAT IT DOES: Adds a strip of any height to the line table of the shading.
; HOW: A part of a line table can have 127 lines; a higher strip is written as two.
; WAITS: no.
; Entry: the lines, and whether they are 128 or more; the shade at $00. Exit: nothing.
    %at($C2AA19, $C2A9EC)
MenuAddStrip:
    bpl MenuAddStripPart
    inc a
    and.b #$7F
    jsr.w MenuAddStripPart
    lda.b #$7F

; @routine C2:AA23 MenuAddStripPart
; WHAT IT DOES: Writes one part of the line table: how many lines, and the word for them.
; HOW: Through the work RAM port, which goes on by itself.
; WAITS: no.
; Entry: the lines; the shade at $00. Exit: nothing.
    %at($C2AA23, $C2A9F6)
MenuAddStripPart:
    sta.l WMDATA
    lda.b menu_work
    sta.l WMDATA
    lda.b menu_work+1
    sta.l WMDATA
    rts
