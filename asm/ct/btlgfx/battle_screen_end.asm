; Opening and closing the battle's windows, and the end of the battle on the screen.

; @routine CD:0399 BattleGfxScreenLive
; WHAT IT DOES: Lets the frame routine do the battle's whole work from the next frame on.
; HOW: Sets the number that picks what the frame routine does to 1.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD0399, $CD0399)
BattleGfxScreenLive:
    lda.b #$01
    sta.b battle_frame_kind
    rtl

; @routine CD:039E BattleGfxFadeMusic
; WHAT IT DOES: Fades the battle music out.
; HOW: Orders sound command $81, a fade over $10 steps to silence, and lets 15 frames pass.
; WAITS: 15 frames.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD039E, $CD039E)
BattleGfxFadeMusic:
    lda.b #$81
    sta.w sound_command
    lda.b #$10
    sta.w sound_value_1
    stz.w sound_value_2
    jsl SoundDoorRequest
    lda.b #$0F
    jmp.w BattleGfxWaitFrames

; @routine CD:03B4 BattleGfxEndBattle
; WHAT IT DOES: Ends the battle on the screen: the tiles of the last effect are given back, the music fades
; unless it is to play on, the windows close, one of the two special endings plays if the battle asks for it,
; and the colours fade while the scene loader's part takes over.
; HOW: Marks from the field say whether the music stays (bit 6 of one) and which ending may play (bits 0 and
; 4 of the other); both also hang on a place of the story. For the last fade the frame routine is replaced by
; a shorter one, and it goes on until the sound program has nothing left to do.
; WAITS: for the windows, the ending and the sound program.
; Entry: a, of which only the high byte counts. Exit: nothing.
    %at($CD03B4, $CD03B4)
BattleGfxEndBattle:
    lda.w battle_scene_marks
    bpl .L1
    lda.w battle_options
    and.b #$BF
    sta.w battle_options
.L1:
    lda.w background_tiles_used
    beq .L2
    jsr.w BattleGfxRestoreLayers
.L2:
    stz.w effect_sound_wait
    lda.w battle_options
    and.b #$40
    bne .L3
    jsr.w BattleGfxFadeMusic
.L3:
    jsl BattleGfxCloseWindows
.L4:
    jsr.w BattleGfxEffectWaitFrame
    jsl BattleGfxWindowsStandStill
    bne .L4
    lda.b #$0E
    sta.w screen_layout
    inc.w load_line_tables
    jsr.w BattleGfxEffectWaitFrame
    lda.w battle_scene_marks
    and.b #$11
    beq .L7
    and.b #$01
    beq .L5
    lda.l story_battle_ending
    bne .L6
    jsr.w BattleGfxEndingWithEnemy
    bra .L7
.L5:
    lda.l story_battle_ending
    beq .L7
.L6:
    jsr.w BattleGfxEndingWithoutEnemy
.L7:
    lda.b #$08
    sta.w screen_layout
    inc.w load_line_tables
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$D1
    sta.w nmi_routine+2
    ldx.w #$F4C0
    stx.w nmi_routine
    lda.w battle_brightness
    sta.b screen_scratch
.L8:
    jsr.w BattleGfxWaitLeavingFrame
    lda.w battle_options
    and.b #$40
    bne .L9
    lda.l APUIO1
    bne .L8
.L9:
    stz.w battle_scene_marks
    phb
    phd
    php
    jsl FieldEnterMusicBack
    plp
    pld
    plb
    tdc
    jsr.w BattleGfxWaitLeavingFrame
    rtl

; @routine CD:044A BattleGfxWaitLeavingFrame
; WHAT IT DOES: Waits for one frame while the battle is being left.
; HOW: Sets a mark that the short frame routine clears.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($CD044A, $CD044A)
BattleGfxWaitLeavingFrame:
    lda.b #$01
    sta.b screen_scratch+2
.L1:
    lda.b screen_scratch+2
    bne .L1
    rts

; @routine CD:04FD BattleGfxOpenWindows
; WHAT IT DOES: Starts opening the battle windows from the edges of the picture, with its sound.
; HOW: Sound 8 in the middle; the number of frames and the mark $FF, which the frame routine takes as the
; order to load the layout and open.
; WAITS: two frames.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD04FD, $CD04FD)
BattleGfxOpenWindows:
    lda.b #$08
    ldx.w #$0080
    jsr.w BattleGfxPlaySound
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$17
    sta.w window_move_steps
    lda.b #$FF
    sta.w window_move
    jsr.w BattleGfxEffectWaitFrame
    rtl

; @routine CD:0516 BattleGfxCloseWindows
; WHAT IT DOES: Starts closing the battle windows.
; HOW: Marks the closing, loads the layout for it, then sets the number of frames and the direction.
; WAITS: two frames.
; Entry: a, of which only the high byte counts. Exit: A's high byte.
    %at($CD0516, $CD0516)
BattleGfxCloseWindows:
    lda.b #$01
    sta.w pause_locked
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$0C
    sta.w screen_layout
    inc.w load_line_tables
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$17
    sta.w window_move_steps
    lda.b #$80
    sta.w window_move
    rtl

; @routine CD:0534 BattleGfxWindowsStandStill
; WHAT IT DOES: Tells whether the windows have finished opening or closing.
; HOW: Looks whether frames are left.
; WAITS: no.
; Entry: nothing. Exit: true when no frames are left.
    %at($CD0534, $CD0534)
BattleGfxWindowsStandStill:
    lda.w window_move_steps
    beq .L1
    lda.b #$01
.L1:
    rtl

; @routine CD:053C BattleGfxOpenWindowsStep
; WHAT IT DOES: Opens the battle windows by one more line above and below.
; HOW: In each of the nine line tables the upper and lower band become a line smaller and the middle two
; larger; two scroll positions go 4 back so that the windows' picture slides in.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD053C, $CD053C)
BattleGfxOpenWindowsStep:
    tdc
    tax
.L1:
    dec.w line_table_maps+3,x
    lda.w line_table_maps+6,x
    clc
    adc.b #$02
    sta.w line_table_maps+6,x
    dec.w line_table_maps+9,x
    rep #$20
    txa
    clc
    adc.w #$002D
    tax
    tdc
    sep #$20
    cpx.w #$0195
    bne .L1
    rep #$20
    lda.w line_table_math+7
    sec
    sbc.w #$0004
    sta.w line_table_math+7
    lda.w line_table_bg3+7
    sec
    sbc.w #$0004
    sta.w line_table_bg3+7
    tdc
    sep #$20
    rts

; @routine CD:0577 BattleGfxCloseWindowsStep
; WHAT IT DOES: Closes the battle windows by one more line above and below.
; HOW: The opening's step the other way round.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD0577, $CD0577)
BattleGfxCloseWindowsStep:
    tdc
    tax
.L1:
    inc.w line_table_maps+3,x
    lda.w line_table_maps+6,x
    sec
    sbc.b #$02
    sta.w line_table_maps+6,x
    inc.w line_table_maps+9,x
    rep #$20
    txa
    clc
    adc.w #$002D
    tax
    tdc
    sep #$20
    cpx.w #$0195
    bne .L1
    rep #$20
    lda.w line_table_bg3+7
    clc
    adc.w #$0004
    sta.w line_table_bg3+7
    lda.w line_table_math+7
    clc
    adc.w #$0004
    sta.w line_table_math+7
    tdc
    sep #$20
    rts

; @routine CD:05B2 BattleGfxMoveWindows
; WHAT IT DOES: The frame routine's part in opening and closing the battle windows; it is called twice a
; frame.
; HOW: Order $FF loads the layout's line tables and turns into 1, opening. While opening or closing one step
; is done each time; when no frames are left the next layout is asked for, and a time later the order ends.
; WAITS: no.
; Entry: a, of which only the high byte counts, and y. Exit: both as the loading of the tables leaves them.
    %at($CD05B2, $CD05B2)
BattleGfxMoveWindows:
    lda.w window_move
    beq .L5
    bmi .L1
    lda.w window_move_steps
    beq .L3
    jsr.w BattleGfxOpenWindowsStep
    dec.w window_move_steps
    bne .L5
    lda.b #$02
    sta.w screen_layout
    inc.w load_line_tables
    bra .L5
.L1:
    cmp.b #$FF
    bne .L2
    stz.w screen_layout
    lda.w window_layout_shown
    jsl BattleGfxLoadLineTables
    lda.b #$01
    sta.w window_move
    bra .L5
.L2:
    jsr.w BattleGfxCloseWindowsStep
    dec.w window_move_steps
    bne .L5
    stz.w screen_layout
    inc.w load_line_tables
.L3:
    lda.w window_move
    bmi .L4
    stz.w pause_locked
.L4:
    stz.w window_move
.L5:
    rts

; @routine CD:0D62 BattleGfxStartEnding
; WHAT IT DOES: Starts the screen effect that ends a special battle, with music of its own.
; HOW: Sound command $80 with full strength at once, a frame, then command $10 with song $3A, and the effect.
; WAITS: one frame.
; Entry: x the effect. Exit: A's high byte.
    %at($CD0D62, $CD0D62)
BattleGfxStartEnding:
    phx
    lda.b #$80
    sta.w sound_command
    stz.w sound_value_1
    lda.b #$FF
    sta.w sound_value_2
    jsl SoundDoorRequest
    jsr.w BattleGfxEffectWaitFrame
    lda.b #$10
    sta.w sound_command
    lda.b #$3A
    sta.w sound_value_1
    jsl SoundDoorRequest
    plx
    jsr.w BattleGfxLoadScreenEffect
    stz.w effect_running
    jsr.w BattleGfxStartEffectScripts
    inc.w effect_running
    rts

; @routine CD:0D93 BattleGfxEndingWithoutEnemy
; WHAT IT DOES: The first special ending of a battle: the music fades and effect $87 plays to its end.
; HOW: The special enemy's mark is cleared first; the effect clears its own mark when it is over.
; WAITS: for the sound program, then for the effect.
; Entry: a, of which only the high byte counts. Exit: nothing.
    %at($CD0D93, $CD0D93)
BattleGfxEndingWithoutEnemy:
    stz.w special_enemy_kind
    jsr.w BattleGfxFadeMusic
.L1:
    jsr.w BattleGfxEffectWaitFrame
    lda.l APUIO1
    bne .L1
    ldx.w #$0087
    jsr.w BattleGfxStartEnding
.L2:
    jsr.w BattleGfxEffectWaitFrame
    lda.w effect_running
    bne .L2
    rts

; @routine CD:0DB1 BattleGfxEndingWithEnemy
; WHAT IT DOES: The second special ending: the music fades, the special enemy's scenery comes to rest, 128
; frames later effect $84 plays.
; HOW: Leaves marks for the scenery's own routine and waits for it before and after the effect.
; WAITS: for the sound program, the scenery, 128 frames and the effect.
; Entry: a, of which only the high byte counts. Exit: nothing.
    %at($CD0DB1, $CD0DB1)
BattleGfxEndingWithEnemy:
    jsr.w BattleGfxFadeMusic
.L1:
    jsr.w BattleGfxEffectWaitFrame
    lda.l APUIO1
    bne .L1
    lda.b #$03
    sta.w scene_colours_pace
    lda.b #$80
    sta.w scene_colours_order
    jsr.w BattleGfxWaitForScenery
    lda.b #$80
.L2:
    jsr.w BattleGfxEffectWaitFrame
    dec a
    bne .L2
    ldx.w #$0084
    jsr.w BattleGfxStartEnding

; @routine CD:0DD8 BattleGfxWaitForScenery
; WHAT IT DOES: Waits until the special enemy's scenery, the effect's tiles and the effect itself have come
; to rest.
; HOW: Each round takes two frames and does the screen's work between them.
; WAITS: for all of them.
; Entry: a, of which only the high byte counts. Exit: nothing.
    %at($CD0DD8, $CD0DD8)
BattleGfxWaitForScenery:
    jsr.w BattleGfxEffectWaitFrame
    jsr.w BattleGfxEffectWaitFrame
    jsl BattleGfxScreenWork
    lda.w scene_colours_step
    cmp.b #$02
    bcc .L1
    bra BattleGfxWaitForScenery
.L1:
    lda.w scene_colours_moving
    ora.w layers_to_restore
    ora.w action_playing
    ora.w effect_running
    bne BattleGfxWaitForScenery
    rts
