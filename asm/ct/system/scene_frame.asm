; The vertical blank of the scene program: its interrupts, the joypads, the pause and the change of music.

; @routine C3:08B3 SceneFrameNmi
; WHAT IT DOES: The scenes' frame interrupt: runs the frame's work, then changes the music if another is
; wanted.
; HOW: Calls the two in turn; the original keeps all registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C308B3, $C308F4)
SceneFrameNmi:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    jsl SceneFrameWork
    jsr.w SceneChangeMusic
    rep #$30
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C3:08C9 SceneBusyNmi
; WHAT IT DOES: The frame interrupt while the work of the frame before still goes on: it lets this frame
; pass.
; HOW: Reading the register answers the interrupt.
; WAITS: no.
; Entry: anything, not used. Exit: nothing.
    %at($C308C9, $C3090A)
SceneBusyNmi:
    sep #$20
    cmp.l RDNMI
    rti

; @routine C3:08D0 SceneFrameWork
; WHAT IT DOES: The work of one frame of a scene: first what must happen in the vertical blank, then the
; moving things.
; HOW: With the light off it runs the list of vertical blank tasks, unless the scene is paused, then sets the
; line transfers and the light for the new frame (0 counts as off), counts the frame and copies the list of
; frame tasks to the one that is run, so that a task may change the list. After the joypads it runs that
; list; if paused, it halves the light instead. Meanwhile the frame interrupt points at a handler that does
; nothing. If the scene keeps interrupts on, they are let in again at the start.
; WAITS: for the joypads to be read, by the routine it calls.
; Entry: nothing. Exit: the last carry.
    %at($C308D0, $C30911)
SceneFrameWork:
    sep #$20
    pea.w $0000
    pld
    tdc
    pha
    plb
    cmp.w RDNMI
    stz.w HDMAEN
    ldx.w #ver($08C9,$090A)
    stx.w blank_interrupt_jump+1
    lda.w scene_number
    bit.b #$80
    beq .L1
    cli
.L1:
    lda.b #$80
    sta.w INIDISP
    lda.w scene_paused
    bne .L2
    jsl SceneRunBlankTasks
.L2:
    sep #$20
    lda.w line_table_channels
    sta.w HDMAEN
    lda.w screen_brightness
    bne .L3
    lda.b #$80
.L3:
    sta.w INIDISP
    rep #$20
    inc.b frame_count
    ldx.w #$0920
    ldy.w #$0950
    lda.w #$001F
    mvn $00,$00
    sep #$20
    jsr.w SceneReadPads
    lda.w scene_paused
    beq .L5
    sep #$20
    lda.w screen_brightness
    lsr a
    bne .L4
    lda.b #$80
.L4:
    sta.w INIDISP
    rep #$20
    bra .L6
.L5:
    jsl SceneRunFrameTasks
.L6:
    sep #$20
    ldx.w #ver($08B3,$08F4)
    stx.w blank_interrupt_jump+1
    rtl

; @routine C3:0945 SceneIdleIrq
; WHAT IT DOES: A line interrupt that does nothing. Nothing found points at it.
; HOW: Reading the register answers the interrupt.
; WAITS: no.
; Entry: anything, not used. Exit: nothing.
    %at($C30945, $C30986)
SceneIdleIrq:
    sep #$20
    cmp.l TIMEUP
    rti

; @routine C3:09A4 SceneChangeMusic
; WHAT IT DOES: Starts another piece of music when the scene has asked for one.
; HOW: Compares the piece wanted with the one last started. Nothing is done while a sound command is under
; way or in a scene that leaves the music alone.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C309A4, $C309E5)
SceneChangeMusic:
    sep #$20
    lda.w scene_without_sound
    bne .L1
    lda.w scene_number
    bit.b #$20
    bne .L1
    lda.w scene_music
    cmp.w scene_music_started
    beq .L1
    sta.w scene_music_started
    inc.w scene_without_sound
    lda.b #$10
    sta.w sound_command
    lda.w scene_music
    sta.w sound_value_1
    ldx.w #$FFFF
    stx.w sound_value_2
    jsl SoundDoorRequest
    stz.w scene_without_sound
.L1:
    rts

; @routine C3:0A8E SceneReadPads
; WHAT IT DOES: Reads the joypad, restarts the game on L, R, Start and Select, and pauses the race with
; Start.
; HOW: The restart needs exactly those four buttons and can be switched off by the scene. Where the scene
; allows a pause, each new press of Start turns it on or off, with a sound command for either; a mark keeps a
; held button from counting twice.
; WAITS: for the hardware to have read the joypads, and for the sound program to take a pause command.
; Entry: list the low byte of where the task list ends, handed on to the restart. Exit: the last carry.
    %at($C30A8E, $C30ACF)
SceneReadPads:
    sep #$20
.L1:
    lda.w HVBJOY
    bit.b #$01
    bne .L1
    rep #$20
    lda.w JOY1L
    sta.b pad_buttons
    cmp.w #$3030
    bne .L2
    sep #$20
    lda.w reset_by_buttons_off
    bne .L2
    lda.b #$80
    sta.w INIDISP
    stz.w NMITIMEN
    stz.w HDMAEN
    jml mirror(SystemReset,0)
.L2:
    rep #$20
    lda.w scene_can_pause
    beq .L5
    lda.b pad_buttons+1
    bit.w #$0010
    beq .L4
    lda.w pause_button_down
    bne .L5
    inc.w pause_button_down
    lda.w scene_paused
    inc a
    and.w #$0001
    sta.w scene_paused
    beq .L3
    lda.w #$00F2
    sta.w sound_command
    jsl SceneSoundDirectEntry
    bra .L5
.L3:
    lda.w #$4418
    sta.w sound_command
    lda.w #$0080
    sta.w sound_value_2
    jsl SceneSoundDirectEntry
    bra .L5
.L4:
    stz.w pause_button_down
.L5:
    rep #$20
    rts
