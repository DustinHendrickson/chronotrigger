; Music and sounds of the world map: script commands, the one waiting sound order, and the song
; that goes with a region.

; @routine C2:18C7 WorldScriptSound
; WHAT IT DOES: World script command 59: plays a sound effect.
; HOW: Order $18, with the command's two bytes, goes on into the shared end.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; carry set if the order was not taken.
    %at($C218C7, $C218C7)
WorldScriptSound:
    sep #$20
    lda.b #$18
    sta.w world_sound_order
    bra WorldScriptSoundOrder

; @routine C2:18D0 WorldScriptSoundOther
; WHAT IT DOES: World script command 60: plays a sound effect by the sound program's other order.
; HOW: Order $19, with the command's two bytes, goes on into the shared end.
; WAITS: no.
; Entry: the script at $58. Exit: a, 3 bytes on; carry set if the order was not taken.
    %at($C218D0, $C218D0)
WorldScriptSoundOther:
    sep #$20
    lda.b #$19
    sta.w world_sound_order

; @routine C2:18D7 WorldScriptSoundOrder
; WHAT IT DOES: The shared end of the two sound effect commands.
; HOW: The command's two bytes become the order's; its rank is 0, the most important.
; WAITS: no.
; Entry: the order at $1BE8, the script at $58. Exit: a, 3 bytes on; carry set if the order
; was not taken; zero clear.
    %at($C218D7, $C218D7)
WorldScriptSoundOrder:
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_sound_order_song
    iny
    lda.b [world_script],y
    sta.w world_sound_order_volume
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    rep #$20
    lda.w #$0003
    rts

; @routine C2:18F1 WorldScriptSongIfFree
; WHAT IT DOES: World script command 61: starts a song, unless the game keeps one playing.
; HOW: The flag for that comes with the save data; if it is set the command is stepped over.
; WAITS: no.
; Entry: the script at $58; c, handed on if nothing is played. Exit: a, 2 bytes on; carry
; set if the order was not taken; zero clear.
    %at($C218F1, $C218F1)
WorldScriptSongIfFree:
    sep #$20
    lda.l battle_song_off
    bne WorldScriptSongDone

; @routine C2:18F9 WorldScriptSong
; WHAT IT DOES: World script command 74: starts a song.
; HOW: The song's number is also kept as the one that plays, even if the order is not taken.
; WAITS: no.
; Entry: the script at $58. Exit: a, 2 bytes on; carry set if the order was not taken; zero
; clear.
    %at($C218F9, $C218F9)
WorldScriptSong:
    sep #$20
    lda.b #$10
    sta.w world_sound_order
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_sound_order_song
    sta.w world_song
    lda.b #$FF
    sta.w world_sound_order_volume
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound

; @routine C2:1919 WorldScriptSongDone
; WHAT IT DOES: The end of the two song commands: the script goes on behind them.
; HOW: Hands back their length.
; WAITS: no.
; Entry: nothing. Exit: a, 2 bytes on; zero clear.
    %at($C21919, $C21919)
WorldScriptSongDone:
    rep #$20
    lda.w #$0002
    rts

; @routine C2:191F WorldScriptSoundAny
; WHAT IT DOES: World script command 75: gives the sound program any order.
; HOW: The command holds the order's four bytes.
; WAITS: no.
; Entry: the script at $58. Exit: a, 5 bytes on; carry set if the order was not taken; zero
; clear.
    %at($C2191F, $C2191F)
WorldScriptSoundAny:
    sep #$20
    ldy.w #$0001
    lda.b [world_script],y
    sta.w world_sound_order
    iny
    lda.b [world_script],y
    sta.w world_sound_order_song
    iny
    lda.b [world_script],y
    sta.w world_sound_order_volume
    iny
    lda.b [world_script],y
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    rep #$20
    lda.w #$0005
    rts

; @routine C2:2ED9 WorldOrderSound
; WHAT IT DOES: Leaves an order for the sound program, which the main loop hands over after
; the vertical blank.
; HOW: There is room for one. While it is being handed over nothing is taken; one that still
; waits is replaced unless its rank is the lower number, the more important one.
; WAITS: no.
; Entry: the order's four bytes at $1BE8, its rank at $1BED. Exit: carry set if not taken.
    %at($C22ED9, $C22ED9)
WorldOrderSound:
    lda.w world_sound_waiting
    beq .L1
    bmi .L2
    lda.w world_sound_waiting_rank
    cmp.w world_sound_order_rank
    bcc .L2
.L1:
    lda.w world_sound_order
    sta.w sound_command
    lda.w world_sound_order_song
    sta.w sound_value_1
    lda.w world_sound_order_volume
    sta.w sound_value_2
    lda.w world_sound_order_balance
    sta.w sound_value_3
    lda.w world_sound_order_rank
    sta.w world_sound_waiting_rank
    lda.b #$01
    sta.w world_sound_waiting
    clc
    rts
.L2:
    sec
    rts

; @routine C2:2F0F WorldStartRegionSong
; WHAT IT DOES: Starts the song of the place where the party arrives, at once. World scripts
; run it as a routine.
; HOW: The region under the place of arrival picks one of the world's songs, unless the game
; keeps a song playing.
; WAITS: for the sound program to take the order.
; Entry: x and c, handed on if the kept song is played. Exit: x, the region, and the carry of
; looking it up, otherwise what came in.
    %at($C22F0F, $C22F0F)
WorldStartRegionSong:
    lda.l battle_song_off
    bne .L1
    lda.w party_tile_x
    lsr a
    sta.b world_argument_1
    lda.w party_tile_y
    lsr a
    sta.b world_argument_2
    jsr.w WorldReadArea
    tax
    lda.w world_region_songs,x
    sta.w sound_value_1
    sta.w world_song
    bra .L2
.L1:
    lda.l song_playing
    sta.w sound_value_1
    sta.w world_song
.L2:
    lda.b #$10
    sta.w sound_command
    lda.b #$FF
    sta.w sound_value_2
    lda.b #$80
    sta.w sound_value_3
    jsl SoundDoorRequest
    rts

; @routine C2:2F4E WorldOrderPictureSong
; WHAT IT DOES: Orders the song of the region in the middle of the picture.
; HOW: The middle is 8 big tiles to the right of the picture's edge and 7 below it. The song
; counts as playing only if the order is taken. The order's rank is whatever the last one had.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22F4E, $C22F4E)
WorldOrderPictureSong:
    lda.l battle_song_off
    bne .L1
    lda.b world_layer_columns
    lsr a
    clc
    adc.b #$08
    sta.b world_argument_1
    lda.b world_layer_rows
    lsr a
    clc
    adc.b #$07
    and.b #$3F
    sta.b world_argument_2
    jsr.w WorldReadArea
    tax
    lda.w world_region_songs,x
    sta.w world_sound_order_song
    bra .L2
.L1:
    lda.l song_playing
    sta.w world_sound_order_song
.L2:
    lda.b #$10
    sta.w world_sound_order
    lda.b #$FF
    sta.w world_sound_order_volume
    lda.b #$80
    sta.w world_sound_order_balance
    jsr.w WorldOrderSound
    bcs .L3
    lda.w world_sound_order_song
    sta.w world_song
.L3:
    rts

; @routine C2:2F94 WorldMusicRun
; WHAT IT DOES: The routine of the object that keeps the music right for the region the
; party walks in.
; HOW: Its state picks one of four routines: start, watch, fade out, fade in.
; WAITS: no.
; Entry: x, the object's slot. Exit: carry clear: the object stays.
    %at($C22F94, $C22F94)
WorldMusicRun:
    tdc
    lda.w world_object_state,x
    asl a
    tax
    jmp.w (WorldMusicState,x)

; @routine C2:2FA5 WorldMusicStart
; WHAT IT DOES: The music object's first frame: no region is known yet.
; HOW: Goes on into watching.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry clear: the object stays.
    %at($C22FA5, $C22FA5)
WorldMusicStart:
    ldx.b world_current_object
    inc.w world_object_state,x
    lda.b #$FF
    sta.b world_region

; @routine C2:2FAE WorldMusicWatch
; WHAT IT DOES: Watches whether the party has walked into a region with another song, and
; then fades the music out.
; HOW: Only on foot, while the main loop is in one of its quiet states; otherwise the region
; is unknown. The leader's feet, one big tile up, say the region. If the game keeps a song
; playing, that song is ordered every frame instead.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry clear: the object stays.
    %at($C22FAE, $C22FAE)
WorldMusicWatch:
    lda.l battle_song_off
    beq .L2
    lda.l song_playing
    sta.w world_sound_order_song
    lda.b #$10
    sta.w world_sound_order
    lda.b #$FF
    sta.w world_sound_order_volume
    lda.b #$80
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    bcs .L1
    lda.w world_sound_order_song
    sta.w world_song
.L1:
    clc
    rts
.L2:
    lda.w world_main_state
    beq .L3
    cmp.b #$01
    beq .L3
    cmp.b #$07
    bne .L5
.L3:
    lda.w world_travel_by
    bne .L5
    rep #$20
    lda.w world_walker_places
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b world_argument_1
    lda.w world_walker_places+2
    lsr a
    lsr a
    lsr a
    lsr a
    dec a
    sta.b world_argument_2
    jsr.w WorldReadArea
    sta.b world_region
    and.b #$FF
    tax
    lda.w world_region_songs,x
    cmp.w world_song
    beq .L4
    ldx.b world_current_object
    inc.w world_object_state,x
    stz.w world_object_frames,x
    stz.w world_sprite_x_or_work_word,x
    lda.b #$81
    sta.w world_sound_order
    lda.b #$0C
    sta.w world_sound_order_song
    stz.w world_sound_order_volume
    lda.b #$FF
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
.L4:
    clc
    rts
.L5:
    lda.b #$FF
    sta.b world_region
    clc
    rts

; @routine C2:303C WorldMusicFadeOut
; WHAT IT DOES: Gives the old song a second to fade, then orders the region's song.
; HOW: Counts the frames since the fade was ordered.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry clear: the object stays.
    %at($C2303C, $C2303C)
WorldMusicFadeOut:
    ldx.b world_current_object
    lda.w world_object_frames,x
    cmp.b #$3C
    bcc .L1
    lda.b #$03
    sta.w world_object_state,x
    jsr.w WorldOrderRegionSong
.L1:
    clc
    rts

; @routine C2:304F WorldMusicFadeIn
; WHAT IT DOES: Brings the music back to full loudness for the new song and goes on watching.
; HOW: Once no order is on its way to the sound program. If the order for the song still
; waits, this one, of the same rank, takes its place, and the song does not start; the main loop
; is quick enough for that not to happen.
; WAITS: no.
; Entry: the slot at $4E. Exit: carry clear: the object stays.
    %at($C2304F, $C2304F)
WorldMusicFadeIn:
    lda.w world_sound_waiting
    bmi .L1
    lda.b #$81
    sta.w world_sound_order
    tdc
    sta.w world_sound_order_song
    lda.b #$FF
    sta.w world_sound_order_volume
    lda.b #$FF
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    ldx.b world_current_object
    lda.b #$01
    sta.w world_object_state,x
.L1:
    clc
    rts

; @routine C2:3076 WorldOrderRegionSong
; WHAT IT DOES: Orders the song of the region the party was last seen in.
; HOW: The song counts as playing only if the order is taken.
; WAITS: no.
; Entry: the region at $EB. Exit: nothing.
    %at($C23076, $C23076)
WorldOrderRegionSong:
    tdc
    lda.b world_region
    tax
    lda.w world_region_songs,x
    sta.w world_sound_order_song
    lda.b #$10
    sta.w world_sound_order
    lda.b #$FF
    sta.w world_sound_order_volume
    lda.b #$80
    sta.w world_sound_order_balance
    stz.w world_sound_order_rank
    jsr.w WorldOrderSound
    bcs .L1
    lda.w world_sound_order_song
    sta.w world_song
.L1:
    rts

; The jump table of WorldMusicRun.
    %at($C22F9D, $C22F9D)
WorldMusicState:
    dw lo16(WorldMusicStart)
    dw lo16(WorldMusicWatch)
    dw lo16(WorldMusicFadeOut)
    dw lo16(WorldMusicFadeIn)
