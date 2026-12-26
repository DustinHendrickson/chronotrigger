; The screen for changing the party that the game opens outside the menu: its two steps, the song it
; plays, and the moving pattern behind it.

; @routine C2:C7AC MenuExchangeOpen
; WHAT IT DOES: First step of the screen for changing the party: draws it and lights it up.
; HOW: The song is changed first. The cursor goes to the first member who can be moved. When the task that
; changes the song is done, the pattern behind the screen starts to move.
; WAITS: for the task at $C0 to end.
; Entry: at $71 whether only the active members are shown. Exit: nothing.
    %at($C2C7AC, $C2C87E)
MenuExchangeOpen:
    lda.b member_row
    sta.w active_members_only
    lda.b member_row
    sta.w active_members_only+1
    jsr.w MenuExchangeSongStart
    jsr.w MenuOrderDraw
    sep #$30
    ldx.b #$00
    jsr.w MenuOrderFindPlace
    rep #$10
    jsr.w MenuOrderOpen
    jsr.w MenuExchangePatternLoad
.L1:
    lda.w menu_tasks+16
    beq .L2
    jsr.w MenuTaskPause
    bra .L1
.L2:
    lda.b #$17
    sta.w window_registers+9
    jsr.w MenuExchangePatternStart
    jmp.w MenuStartFadeIn

; @routine C2:C7E0 MenuExchangeStep
; WHAT IT DOES: Second step of the screen for changing the party: choosing the member to move.
; HOW: Confirm takes the member, unless the member has to stay; cancel brings the song back and leaves.
; WAITS: only in what it calls.
; Entry: Y is only handed on. Exit: nothing.
    %at($C2C7E0, $C2C8B2)
MenuExchangeStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L3
    jsr.w MenuOrderMove
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    bit.w gauge_chosen_or_order_place
    bvs .L1
    jmp.w MenuOrderTake
.L3:
    jsr.w MenuExchangeSongBack
    jmp.w MenuLeave

; @routine C2:CB8B MenuExchangeSongStart
; WHAT IT DOES: Turns the song that is playing down and has the screen's own song played after it.
; HOW: Nothing if the game forbids it by a flag or the song is on already. A task waits for the volume to
; be down.
; WAITS: no.
; Entry: nothing. Exit: the song that played at $0F0E; $0F0F is 1 if it was changed.
    %at($C2CB8B, $C2CC24)
MenuExchangeSongStart:
    stz.w colour_chosen_or_song_changed
    lda.l story_song_flags
    and.b #$40
    bne .L2
    lda.w world_song
    ldx.w not_on_world_map
    beq .L1
    lda.w song_playing
.L1:
    sta.w speed_chosen_or_song_before
    cmp.b #$3E
    beq .L2
    inc.w colour_chosen_or_song_changed
    ldx.w #$0108
    stx.b menu_work+2
    jsr.w MenuSongVolume
    rep #$30
    lda.w #lo16(MenuExchangeSongTask)
    ldx.w #$0010
    jsr.w MenuTaskStart
.L2:
    rts

; @routine C2:CBBF MenuExchangeSongTask
; WHAT IT DOES: Task: plays the screen's own song as soon as the old one has faded.
; HOW: Asks the sound program each frame. After the order it waits for the song to run, then the task ends.
; WAITS: for the sound program, first a frame at a time, then without letting go.
; Entry: nothing. Exit: it does not come back.
    %at($C2CBBF, $C2CC58)
MenuExchangeSongTask:
    sep #$20
    lda.l APUIO1
    beq .L1
    jsr.w MenuTaskPause
    bra MenuExchangeSongTask
.L1:
    sep #$20
    lda.b #$14
    sta.w sound_command
    lda.b #$3E
    sta.w sound_value_1
    ldx.w #$FF01
    stx.b menu_work+2
    jsr.w MenuSongPlay
.L2:
    lda.l APUIO3
    and.b #$0F
    beq .L2
    jmp.w MenuTaskEnd

; @routine C2:CBEB MenuSongPlay
; WHAT IT DOES: Sends an order for a song to the sound program, then the volume it goes to.
; HOW: Both sides get the same; goes on into the routine for the volume.
; WAITS: no.
; Entry: the order at $1E00 and $1E01, the time at $02, the volume at $03. Exit: nothing.
    %at($C2CBEB, $C2CC84)
MenuSongPlay:
    lda.b #$80
    sta.w sound_value_2
    sta.w sound_value_3
    jsl SoundDoorRequest

; @routine C2:CBF7 MenuSongVolume
; WHAT IT DOES: Has the song go to another volume.
; HOW: The order with the time it takes and the volume, the same twice.
; WAITS: no.
; Entry: the time at $02, the volume at $03. Exit: nothing.
    %at($C2CBF7, $C2CC90)
MenuSongVolume:
    lda.b #$81
    sta.w sound_command
    lda.b menu_work+2
    sta.w sound_value_1
    lda.b menu_work+3
    sta.w sound_value_2
    sta.w sound_value_3
    jsl SoundDoorRequest
    rts

; @routine C2:CC0E MenuExchangeSongBack
; WHAT IT DOES: Fades the screen out and gives the game its song back.
; HOW: Only if the song was changed: it is turned down while the screen gets dark, then the old one is
; played and brought to the volume it had.
; WAITS: for the fading of screen and song.
; Entry: X and Y are only handed on; the old song at $0F0E, whether it was changed at $0F0F. Exit: nothing.
    %at($C2CC0E, $C2CCA7)
MenuExchangeSongBack:
    sep #$20
    lda.w colour_chosen_or_song_changed
    beq .L1
    lda.b #$08
    sta.b menu_work+2
    lda.b #$01
    sta.b menu_work+3
    jsr.w MenuSongVolume
.L1:
    jsr.w MenuFadeOut
    lda.w colour_chosen_or_song_changed
    beq .L5
.L2:
    lda.l APUIO1
    beq .L3
    jsr.w MenuTaskPause
    bra .L2
.L3:
    lda.w speed_chosen_or_song_before
    sta.w sound_value_1
    lda.b #$11
    sta.w sound_command
    lda.b #$10
    sta.b menu_work+2
    lda.w song_volume
    bne .L4
    lda.b #$FF
.L4:
    sta.b menu_work+3
    jsr.w MenuSongPlay
.L5:
    rts

; @routine C2:CE86 MenuExchangePatternLoad
; WHAT IT DOES: Loads the pattern that moves behind the screen.
; HOW: Another routine makes the tiles and their map; both are sent to video memory.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CE86, $C2CF1F)
MenuExchangePatternLoad:
    jsl MenuExchangeBackground
    ldx.w #ver($CE96,$CF2F)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC14,$FCF3)
    jmp.w MenuQueueTransfer

; @routine C2:CE9D MenuExchangePatternStart
; WHAT IT DOES: Shows the pattern behind the screen and starts the task that moves it.
; HOW: Points the third layer at the pattern's map and copies the line table for the movement, 12 bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2CE9D, $C2CF36)
MenuExchangePatternStart:
    php
    sep #$20
    lda.b #$68
    sta.l BG3SC
    rep #$30
    stz.w save_wave_place
    lda.w #lo16(MenuExchangePatternTask)
    ldx.w #$0010
    jsr.w MenuTaskStart
    ldx.w #ver($D57A,$D22E)
    ldy.w #$0F12
    lda.w #$000B
    mvn $7E,$FF
    plp
    rts

; @routine C2:CEC2 MenuExchangePatternWait
; WHAT IT DOES: The part of the task below that waits between two movements of the pattern.
; HOW: Switches the line table on and lets two frames go by, then goes on with the next movement.
; WAITS: two frames.
; Entry: X is only kept while it waits. Exit: it does not come back.
    %at($C2CEC2, $C2CF5B)
MenuExchangePatternWait:
    sep #$20
    lda.b #$10
    tsb.w line_table_marks
    lda.b #$02
    jsr.w MenuTaskPauseFrames

; @routine C2:CECE MenuExchangePatternTask
; WHAT IT DOES: Task: moves the pattern behind the screen for as long as the screen is open.
; HOW: Another routine works out the lines' places; then the wait above, which comes back here.
; WAITS: two frames each time.
; Entry: nothing. Exit: it does not come back.
    %at($C2CECE, $C2CF67)
MenuExchangePatternTask:
    jsl MenuExchangeWaves
    bra MenuExchangePatternWait
