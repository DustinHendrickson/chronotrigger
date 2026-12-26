; The scenes' way to the sound program: the start of a piece of music, and commands that wait for their
; answer.

; @routine 7E:375F SceneStartMusic
; WHAT IT DOES: Starts a piece of music when a scene is set up.
; HOW: Notes it both as wanted and as started, so that the frame's work does not start it again, and gives
; the command.
; WAITS: no.
; Entry: music the piece. Exit: nothing.
    %ram_at($7E375F, $7E375F)
SceneStartMusic:
    sep #$20
    sta.w scene_music
    sta.w scene_music_started
    sta.w sound_value_1
    lda.b #$10
    sta.w sound_command
    ldx.w #$FFFF
    stx.w sound_value_2
    jsl SoundDoorRequest
    rts

; @routine 7E:377A SceneSoundDirectEntry
; WHAT IT DOES: The door through which the pause gives its sound command.
; HOW: A call to the routine below.
; WAITS: for the sound program's answer.
; Entry: the command in work RAM. Exit: the last carry, always set.
    %ram_at($7E377A, $7E377A)
SceneSoundDirectEntry:
    jsr.w SceneSoundDirect
    rtl

; @routine 7E:377E SceneSoundDirect
; WHAT IT DOES: Gives a command straight to the sound program, past the sound system.
; HOW: Puts its four bytes on the ports, the order itself last, and looks until the first port shows it back;
; after 1024 looks it puts them there again.
; WAITS: for the sound program's answer.
; Entry: the command in work RAM. Exit: the order, carry set.
    %ram_at($7E377E, $7E377E)
SceneSoundDirect:
    sep #$20
.L1:
    ldx.w #$0400
    lda.w sound_value_3
    sta.w APUIO3
    lda.w sound_value_2
    sta.w APUIO2
    lda.w sound_value_1
    sta.w APUIO1
    lda.w sound_command
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    beq .L3
    dex
    bne .L2
    bra .L1
.L3:
    rts
