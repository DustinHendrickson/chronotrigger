; The scene program's start and main loop.

; @routine 7E:3000 SceneRun
; WHAT IT DOES: Runs a scene from its first frame to its last and then goes back to the game.
; HOW: Clears what the scenes use, sets the scene up through a table of sixteen, waits for the vertical
; blank, does a first frame's work and lets the frame interrupt go. All the rest is done by the interrupt's
; tasks, while the loop here only calls the scene's own steady work, whose address the scene has written into
; the loop, until the end mark is set. Then the light goes off, the music is stopped and the field starts
; anew.
; WAITS: for the vertical blank at the start, and until the scene's tasks set the end mark.
; Entry: the scene's number and flags in work RAM. Exit: none.
    %ram_at($7E3000, $7E3000)
SceneRun:
    jsr.w SceneClearAll
    lda.w scene_number
    and.b #$1F
    asl a
    tax
    jsr.w (SceneSetUp,x)
    jsr.w SceneSendColours
    jsr.w SceneWaitForBlank
    jsl SceneFrameWork
    lda.b #$A1
    sta.w NMITIMEN
    rep #$20
    stz.b scene_over_or_bank_start
    stz.w scene_paused
.L1:
    jsr.w SceneDoNothing
    lda.b scene_over_or_bank_start
    beq .L1
    lda.w #$0080
    sep #$20
    stz.w NMITIMEN
    stz.w HDMAEN
    sta.w INIDISP
    jsr.w SceneStopSound
    ldx.w #$06FF
    txs
    jml FieldEnter

; @routine 7E:3063 SceneClearAll
; WHAT IT DOES: Puts work RAM and the picture registers in order before a scene is set up.
; HOW: Clears the scenes' marks one by one and the rest of low work RAM by transfers from the matrix product,
; which is made 0 for it. A scene that keeps the old picture standing stops there and leaves the list of
; sprites' high bits alone too. For the others the music is stopped, unless it is to stay, all sprites are
; moved off the screen, the light goes off and every register of the picture unit is set to 0.
; WAITS: for the sound program, by the routine that stops the music.
; Entry: the scene's number and flags in work RAM. Exit: 0.
    %ram_at($7E3063, $7E3063)
SceneClearAll:
    lda.b #$04
    sta.w scene_fade_frames
    sta.w scene_fade_frames+1
    stz.w scene_result
    stz.w scene_result_marks
    stz.w scene_can_pause
    stz.w scene_paused
    stz.w pause_button_down
    stz.w scene_can_pause+1
    stz.w scene_paused+1
    stz.w pause_button_down+1
    stz.w reset_by_buttons_off
    stz.w scene_without_sound
    stz.w screen_brightness
    stz.w line_table_channels
    stz.w colours_steps_left
    pea.w $4300
    pld
    sta.w M7A
    sta.w M7A
    tdc
    sta.w M7B
    sta.w M7B
    ldx.w #$3480
    stx.b DMAP7
    ldx.w #$0000
    stx.b A1T7L
    stz.b A1B7
    ldx.w #$0100
    stx.b DAS7L
    lda.b #$80
    sta.w MDMAEN
    pea.w $0000
    pld
    lda.w scene_number
    bit.b #$80
    beq .L1
    ldx.w #$0920
    stx.w A1T7L
    ldx.w #$14E0
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    tdc
    xba
    rts
.L1:
    ldx.w #$0900
    stx.w A1T7L
    ldx.w #$1500
    stx.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    lda.w scene_number
    bit.b #$20
    bne .L2
    stz.w scene_music
    jsr.w SceneStopSound
.L2:
    jsr.w SceneHideSprites
    ldx.w #$0900
    stx.b sprite_bits_next
    sep #$20
    rep #$10
    pea.w $2100
    pld
    lda.b #$80
    sta.b INIDISP
    lda.b #$02
    sta.b OBSEL
    lda.b #$E0
    sta.b COLDATA
    ldx.w #$0000
    tdc
    xba
    txa
    stx.b OAMADDL
    sta.b BGMODE
    sta.b MOSAIC
    stx.b BG1SC
    stx.b BG3SC
    stx.b BG12NBA
    sta.b BG1HOFS
    sta.b BG1HOFS
    sta.b BG1VOFS
    sta.b BG1VOFS
    sta.b BG2HOFS
    sta.b BG2HOFS
    sta.b BG2VOFS
    sta.b BG2VOFS
    sta.b BG3HOFS
    sta.b BG3HOFS
    sta.b BG3VOFS
    sta.b BG3VOFS
    sta.b BG4HOFS
    sta.b BG4HOFS
    sta.b BG4VOFS
    sta.b BG4VOFS
    sta.b VMAIN
    sta.b M7SEL
    sta.b M7A
    sta.b M7A
    sta.b M7B
    sta.b M7B
    sta.b M7C
    sta.b M7C
    sta.b M7D
    sta.b M7D
    sta.b M7X
    sta.b M7X
    sta.b M7Y
    stx.b M7Y
    stx.b W12SEL
    sta.b WOBJSEL
    stx.b WH0
    stx.b WH2
    stx.b WBGLOG
    stx.b TM
    stx.b TMW
    stx.b CGWSEL
    stx.b COLDATA
    pea.w $0000
    pld

; @routine 7E:3176 SceneDoNothing
; WHAT IT DOES: Stands where a scene has no steady work of its own.
; HOW: It only returns. The main loop calls it until a scene writes another address there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E3176, $7E3176)
SceneDoNothing:
    rts

; @routine 7E:3177 SceneStopSound
; WHAT IT DOES: Silences music and sounds, unless the scene is to leave them alone.
; HOW: Five commands to the sound program, one after the other; the last sets the volume's fade back.
; WAITS: for the sound program to take each of them.
; Entry: carry handed through if nothing is done. Exit: the last carry.
    %ram_at($7E3177, $7E3177)
SceneStopSound:
    lda.w scene_number
    bit.b #$20
    bne SceneDoNothing
    stz.w sound_value_2
    ldx.w #$0085
    stx.w sound_command
    jsr.w SceneSoundDirect
    lda.b #$89
    sta.w sound_command
    jsr.w SceneSoundDirect
    lda.b #$F2
    sta.w sound_command
    jsr.w SceneSoundDirect
    lda.b #$01
    sta.w sound_value_1
    jsr.w SceneSoundDirect
    ldx.w #$FF00
    stx.w sound_value_1
    lda.b #$81
    sta.w sound_command
    jmp.w SceneSoundDirect

; @routine 7E:31B0 SceneWaitForBlank
; WHAT IT DOES: Waits for the start of a vertical blank.
; HOW: Lets one that is going on end first.
; WAITS: the vertical blank.
; Entry: nothing. Exit: nothing.
    %ram_at($7E31B0, $7E31B0)
SceneWaitForBlank:
    lda.w HVBJOY
    bit.b #$80
    bne SceneWaitForBlank
.L1:
    lda.w HVBJOY
    bit.b #$80
    beq .L1
    rts

; The jump table of SceneRun.
    %ram_at($7E3043, $7E3043)
SceneSetUp:
    dw lo16(SceneRaceLoad)
    dw lo16(SceneStaffPageSetUp)
    dw lo16(SceneTitleSetUp)
    dw lo16(SceneWarpSetUp)
    dw lo16(SceneTurningPictureSetUp)
    dw lo16(SceneWhirlStart)
    dw lo16(SceneCraftStart)
    dw lo16(SceneFutureSetUp)
    dw lo16(SceneFutureSetUp)
    dw lo16(SceneRaceLoad)
    dw lo16(SceneFlightStart)
    dw lo16(SceneFlightStart)
    dw lo16(SceneRollStartSlow)
    dw lo16(SceneRollStartFast)
    dw lo16(SceneFlightStart)
    dw lo16(SceneFlightStart)
