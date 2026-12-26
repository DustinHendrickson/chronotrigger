; The whirl scene: a pattern that turns and swells behind four figures, seen through round windows. Here are
; its start, its small effects and its scripts' helpers.

; @routine 7E:7092 SceneWhirlStart
; WHAT IT DOES: Sets up the whirl scene, scene number 5: the turning pattern, the four figures and the round
; windows.
; HOW: Two copies of the pattern's tile map are made in low work RAM, one to turn and one that is also sent
; to video memory. The two objects get their scripts and the main loop the routine that turns the pattern.
; Then the picture registers are set.
; WAITS: for the start of the vertical blank, before the map is sent.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7092, $7E7022)
SceneWhirlStart:
    lda.b #$80
    sta.w window_shape_work_50
    lda.b #$70
    sta.w window_shape_work_52
    lda.b #$7E
    sta.w round_window_bank
    rep #$20
    ldx.w #$C800
    ldy.w #$0C00
    lda.w #$07FF
    mvn $00,$7E
    ldx.w #$C800
    ldy.w #$1400
    lda.w #$07FF
    mvn $00,$7E
    ldx.w #$0202
    stx.w scene_fade_frames
    lda.w #ver($71A5,$7135)
    sta.w object_b_script
    lda.w #ver($7157,$70E7)
    sta.w object_a_script
    phb
    jsr.w SceneObjectA
    jsr.w SceneObjectB
    lda.w #lo16(SceneWhirlTurnMap)
    sta.w main_loop_routine
    plb
    sep #$20
    ldy.w #ver($7354,$72E4)
    jsr.w SceneSetLineTransfers
    lda.b #$0F
    sta.w screen_brightness
    jsr.w SceneFigureStartAll
    pea.w $2100
    pld
    ldx.w #$1801
    stx.w DMAP7
    ldx.w #$0C00
    stx.w A1T7L
    ldx.w #$6800
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    stz.w A1B7
    ldx.w #$0800
    stx.w DAS7L
    jsr.w SceneWaitForBlank
    lda.b #$80
    sta.w MDMAEN
    lda.b #$70
    sta.b BG3SC
    lda.b #$60
    sta.b BG1SC
    ldx.w #$4202
    stx.b CGWSEL
    ldx.w #$0C8B
    stx.b W12SEL
    lda.b #$00
    sta.b WOBJSEL
    sta.b BG1HOFS
    sta.b BG1HOFS
    sta.b BG1VOFS
    sta.b BG1VOFS
    sta.b BG2HOFS
    sta.b BG2HOFS
    sta.b BG2VOFS
    sta.b BG2VOFS
    lda.b #$01
    sta.b BGMODE
    sta.w whirl_window_1_shown
    sta.w whirl_window_2_shown
    lda.b #$0F
    sta.w line_table_channels
    ldx.w #$0116
    stx.b TM
    ldx.w #$0117
    stx.b TMW
    rts

; @routine 7E:7193 SceneWhirlStepMosaic
; WHAT IT DOES: Lets the blocks of the picture grow step by step, and start again from the smallest after the
; eighth.
; HOW: Counts frames; the number of frames a step takes comes from the script.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7193, $7E7123)
SceneWhirlStepMosaic:
    sep #$20
    dec.b scene_work_4a
    bne .L1
    lda.b mosaic_step_frames
    sta.b scene_work_4a
    lda.b scene_work_4c
    inc a
    and.b #$07
    sta.b scene_work_4c
.L1:
    rts

; @routine 7E:7286 SceneWhirlPickScript
; WHAT IT DOES: Sends the pattern's object to one of four scripts, picked at random, once the scene allows
; it.
; HOW: Two random bits pick a word from a table, which goes into the object's place in its script.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7286, $7E7216)
SceneWhirlPickScript:
    lda.w whirl_scripts_allowed
    and.w #$00FF
    beq .L1
    jsr.w SceneRandomByte
    and.w #$0006
    tax
    lda.w whirl_scripts,x
    sta.w object_a_script
.L1:
    rts

; @routine 7E:72FF SceneWhirlDrawIn
; WHAT IT DOES: Draws all four figures in to the middle of the screen, a step a frame.
; HOW: The fourth is done by going on into the routine for one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E72FF, $7E728F)
SceneWhirlDrawIn:
    sep #$20
    ldx.w #$0000
    jsr.w SceneWhirlDrawInOne
    ldx.w #$0016
    jsr.w SceneWhirlDrawInOne
    ldx.w #$002C
    jsr.w SceneWhirlDrawInOne
    ldx.w #$0042

; @routine 7E:7316 SceneWhirlDrawInOne
; WHAT IT DOES: Brings one figure a step nearer to the middle.
; HOW: The distance has a sign: a positive one falls and a negative one rises. $80 is left as it is, and a
; figure that has come to the middle goes to and fro between 0 and -1.
; WAITS: no.
; Entry: figure the offset of the record. Exit: nothing.
    %ram_at($7E7316, $7E72A6)
SceneWhirlDrawInOne:
    lda.b player_height_or_figure_distance,x
    cmp.b #$80
    beq .L2
    bmi .L1
    inc a
    bra .L2
.L1:
    dec a
.L2:
    sta.b player_height_or_figure_distance,x
    rts

; @routine 7E:7325 SceneWhirlSizeWindows
; WHAT IT DOES: Makes the line tables of the two round windows when the script has changed their sizes.
; HOW: Compares each size with the one shown; the circle routine does the rest.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E7325, $7E72B5)
SceneWhirlSizeWindows:
    lda.w object_b_work_0c
    cmp.b whirl_window_1_shown
    beq .L1
    sta.b whirl_window_1_shown
    sta.w window_shape_work_54
    ldx.w #$F000
    stx.w round_window_table
    tdc
    jsl SystemCircleWindow
.L1:
    lda.w object_b_work_00
    cmp.b whirl_window_2_shown
    beq .L2
    sta.b whirl_window_2_shown
    sta.w window_shape_work_54
    ldx.w #$F280
    stx.w round_window_table
    tdc
    jsl SystemCircleWindow
.L2:
    rts

; @routine 7E:737E SceneWhirlShowMosaic
; WHAT IT DOES: Shows the first layer in blocks: of the size the script asks for, or of sizes that jump
; about.
; HOW: In the second case a new size is drawn every fourth frame, one of four, and drawn again while it is
; the one that is there.
; WAITS: no.
; Entry: x a register the random numbers are mixed with. Exit: nothing.
    %ram_at($7E737E, $7E730E)
SceneWhirlShowMosaic:
    sep #$20
    lda.b scene_work_4c
    cmp.b #$FF
    beq .L1
    asl a
    asl a
    asl a
    asl a
    ora.b #$01
    sta.w MOSAIC
    bra .L3
.L1:
    lda.b frame_count
    and.b #$03
    bne .L3
.L2:
    jsr.w SceneRandom
    and.b #$30
    adc.b #$20
    cmp.b scene_work_4c+1
    beq .L2
    sta.b scene_work_4c+1
    ora.b #$01
    sta.w MOSAIC
.L3:
    rts

; @routine 7E:73AA SceneWhirlWave
; WHAT IT DOES: Lets a wave run up the picture: the scroll of every line takes that of the line below.
; HOW: The table of the lines' scroll values moves up a word and a new value, a quarter of a sine, comes in
; at its end. The windows' object gives the speed of the wave.
; WAITS: no.
; Entry: carry goes into the first sum. Exit: the Y register as the move left it, behind the table.
    %ram_at($7E73AA, $7E733A)
SceneWhirlWave:
    lda.w #$01BE
    ldx.w #$F502
    ldy.w #$F500
    mvn $7E,$7E
    lda.w object_b_speed
    adc.b whirl_wave_angle
    sta.b whirl_wave_angle
    jsr.w SceneSine
    lsr a
    lsr a
    sta.w wave_scrolls+446
    rts

; @routine 7E:78A8 SceneWhirlEndVblankTask
; WHAT IT DOES: Ends a task of the vertical blank. Nothing is known to reach it.
; HOW: Goes on in the loop over the tasks.
; WAITS: no.
; Entry: task the offset in the list the loop had saved. Exit: nothing.
    %ram_at($7E78A8, $7E7838)
SceneWhirlEndVblankTask:
    jmp.w SceneEndBlankTask

; @routine 7E:78AB SceneWhirlCycleColors
; WHAT IT DOES: Lets three colors of the picture run round, a step every eighth frame.
; HOW: Sends the three, then moves each one place on in work RAM.
; WAITS: no; it runs in the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E78AB, $7E783B)
SceneWhirlCycleColors:
    lda.b frame_count
    and.b #$07
    bne .L2
    lda.b #$15
    sta.w CGADD
    ldx.w #$0000
.L1:
    lda.l shown_palettes+42,x
    sta.w CGDATA
    inx
    cpx.w #$0006
    bne .L1
    rep #$20
    phk
    plb
    ldx.w shown_palettes+42
    lda.w shown_palettes+44
    sta.w shown_palettes+42
    lda.w shown_palettes+46
    sta.w shown_palettes+44
    stx.w shown_palettes+46
.L2:
    rts
