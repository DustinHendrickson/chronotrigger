; The bike race's bumps: how the two bikes throw each other forward, back and aside when they touch.

; @routine 7E:4C3F SceneRaceBumpPlayerAhead
; WHAT IT DOES: The player's bike, ahead of the rival's, was run into from behind: he is thrown on and the
; rival back, and they exchange speeds.
; HOW: The overlap of the two bikes in 32 bits is added to the player's place. The rival's place loses only
; the overlap's high word, from both of its words: an original bug, by which it hardly moves. Then
; SceneRaceSwapSpeeds. Carries run from sum to sum.
; WAITS: no.
; Entry: nothing. Exit: the last difference's carry.
    %ram_at($7E4C3F, $7E4C3F)
SceneRaceBumpPlayerAhead:
    lda.b player_place_or_figure_pose
    sec
    sbc.w #$0100
    sta.b scene_scratch
    lda.b figure_character+1
    sbc.w #$0000
    sta.b scene_scratch+2
    lda.b rival_place
    clc
    adc.w #$00C0
    sta.b scene_scratch+6
    lda.b light_corner_3_height+1
    adc.w #$0000
    sta.b scene_scratch+8
    lda.b scene_scratch+6
    sec
    sbc.b scene_scratch
    sta.b scene_scratch+6
    lda.b scene_scratch+8
    sbc.b scene_scratch+2
    sta.b scene_scratch+8
    lda.b player_place_or_figure_pose
    adc.b scene_scratch+6
    sta.b player_place_or_figure_pose
    lda.b figure_character+1
    adc.b scene_scratch+8
    sta.b figure_character+1
    lda.b rival_place
    sbc.b scene_scratch+8
    sta.b rival_place
    lda.b light_corner_3_height+1
    sbc.b scene_scratch+8
    sta.b light_corner_3_height+1
    bra SceneRaceSwapSpeeds

; @routine 7E:4C84 SceneRaceBumpPlayerBehind
; WHAT IT DOES: The player's bike, behind the rival's, has run into it: the rival is thrown on and the player
; back, and they exchange speeds.
; HOW: As SceneRaceBumpPlayerAhead with the bikes changed about, and with the same bug in the place of the
; one thrown back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4C84, $7E4C84)
SceneRaceBumpPlayerBehind:
    lda.b rival_place
    sec
    sbc.w #$00C0
    sta.b scene_scratch
    lda.b light_corner_3_height+1
    sbc.w #$0000
    sta.b scene_scratch+2
    lda.b player_place_or_figure_pose
    clc
    adc.w #$0100
    sta.b scene_scratch+6
    lda.b figure_character+1
    adc.w #$0000
    sta.b scene_scratch+8
    lda.b scene_scratch+6
    sec
    sbc.b scene_scratch
    sta.b scene_scratch+6
    lda.b scene_scratch+8
    sbc.b scene_scratch+2
    sta.b scene_scratch+8
    lda.b rival_place
    adc.b scene_scratch+6
    sta.b rival_place
    lda.b light_corner_3_height+1
    adc.b scene_scratch+8
    sta.b light_corner_3_height+1
    lda.b player_place_or_figure_pose
    sbc.b scene_scratch+8
    sta.b player_place_or_figure_pose
    lda.b figure_character+1
    sbc.b scene_scratch+8
    sta.b figure_character+1

; @routine 7E:4CC7 SceneRaceSwapSpeeds
; WHAT IT DOES: The two bikes of the race exchange their speeds.
; HOW: Reads both, writes both.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4CC7, $7E4CC7)
SceneRaceSwapSpeeds:
    ldx.b scene_work_4a
    lda.b rival_speed_or_sway_y
    sta.b scene_work_4a
    stx.b rival_speed_or_sway_y
    rts

; @routine 7E:4CD0 SceneRaceBumpPlayerLeft
; WHAT IT DOES: The bikes touch with the player's on the left: he is thrown to the left and the rival to the
; right, and they exchange their sideways pushes.
; HOW: Each is moved by the overlap of the two. The carry runs from sum to sum.
; WAITS: no.
; Entry: c the carry the first sum takes in. Exit: nothing.
    %ram_at($7E4CD0, $7E4CD0)
SceneRaceBumpPlayerLeft:
    lda.b scene_work_4e
    adc.w #$1000
    sbc.b rival_side_or_light_height
    sta.b scene_scratch
    lda.b scene_work_4e
    sbc.b scene_scratch
    sta.b scene_work_4e
    lda.b rival_side_or_light_height
    adc.b scene_scratch
    sta.b rival_side_or_light_height
    bra SceneRaceSwapPushes

; @routine 7E:4CE7 SceneRaceBumpPlayerRight
; WHAT IT DOES: The bikes touch with the player's on the right: he is thrown to the right and the rival to
; the left, and they exchange their sideways pushes.
; HOW: Each is moved by the overlap of the two. The carry runs from sum to sum.
; WAITS: no.
; Entry: c the carry the first sum takes in. Exit: nothing.
    %ram_at($7E4CE7, $7E4CE7)
SceneRaceBumpPlayerRight:
    lda.b rival_side_or_light_height
    adc.w #$1000
    sbc.b scene_work_4e
    sta.b scene_scratch
    lda.b scene_work_4e
    adc.b scene_scratch
    sta.b scene_work_4e
    lda.b rival_side_or_light_height
    sbc.b scene_scratch
    sta.b rival_side_or_light_height

; @routine 7E:4CFC SceneRaceSwapPushes
; WHAT IT DOES: The two bikes of the race exchange their sideways pushes, the left ones and the right ones.
; HOW: Reads both of a pair, writes both, twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E4CFC, $7E4CFC)
SceneRaceSwapPushes:
    ldx.b player_push_left
    lda.b rival_push_left
    sta.b player_push_left
    stx.b rival_push_left
    ldx.b scene_work_65
    lda.b rival_push_right
    sta.b scene_work_65
    stx.b rival_push_right
    rts
