; The scene in which the future refused to change: its set-up, the lights that glimmer in it, the slow change
; of its colours, and how a button leaves it.

; @routine 7E:6248 SceneFutureSetUp
; WHAT IT DOES: Sets up the scene of the lost future: pictures, maps, several sets of colours, the object's
; script, the lights and the screen's layers.
; HOW: One scene number has a script of its own, the other numbers share one. The packed pieces are the same
; in both versions but stand elsewhere in the list of them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6248, $7E61D8)
SceneFutureSetUp:
    lda.b #$80
    sta.w VMAIN
    jsr.w SceneUnpackToHighRam
    ldx.w #$4000
    stx.w VMADDL
    ldx.w #ver($0063,$0066)
    jsr.w SceneUnpack
    ldx.w #$0080
    jsr.w SceneSendWidenedTiles
    ldx.w #$4800
    stx.w VMADDL
    ldx.w #ver($005D,$0060)
    jsr.w SceneUnpack
    lda.b #$01
    sta.w scene_scratch
    lda.b #$18
    sta.w scene_scratch+2
    jsl SceneSendUnpacked
    ldx.w #$00CF
    jsr.w SceneUnpack
    ldx.w #$5000
    stx.w VMADDL
    jsl SceneSendUnpacked
    ldx.w #$7000
    stx.w VMADDL
    ldx.w #ver($00B1,$0054)
    jsr.w SceneUnpack
    jsl SceneSendUnpacked
    stz.w unpack_target_high+1
    stz.b scene_scratch+1
    ldx.w #$2020
    stx.w unpack_target
    ldx.w #ver($0054,$0057)
    jsr.w SceneUnpack
    ldx.w #ver($B574,$B48C)
    stx.w unpack_target
    ldx.w #ver($0057,$005A)
    jsr.w SceneUnpack
    ldx.w #ver($B774,$B68C)
    stx.w unpack_target
    ldx.w #ver($005A,$005D)
    jsr.w SceneUnpack
    jsr.w SceneSetLetterColors
    ldx.w #$21C0
    stx.w unpack_target
    ldx.w #ver($0060,$0063)
    jsr.w SceneUnpack
    rep #$20
    phb
    ldx.w #ver($633D,$62CD)
    lda.w scene_number
    and.w #$000F
    cmp.w #$0008
    bne .L1
    ldx.w #ver($63A6,$6336)
.L1:
    stx.w object_a_script
    jsr.w SceneCopyColours
    rep #$20
    jsr.w SceneObjectA
    plb
    sep #$20
    pea.w $0000
    pld
    jsr.w SceneLightsStart
    jsl FieldClearPaletteSlotsEntry
    lda.b #$03
    sta.w BGMODE
    lda.b #$70
    sta.w BG1SC
    lda.b #$05
    sta.w BG12NBA
    lda.b #$B8
    sta.w BG1HOFS
    lda.b #$FF
    sta.w BG1HOFS
    lda.b #$CC
    sta.w BG1VOFS
    lda.b #$FF
    sta.w BG1VOFS
    ldx.w #$0102
    stx.w CGWSEL
    ldx.w #$1001
    stx.w TM
    ldx.w #$1F1F
    stx.w TMW
    ldx.w #$0080
    stx.w frames_until_restart
    rts

; @routine 7E:63D5 SceneFutureWaitForButton
; WHAT IT DOES: A frame task: any button ends the scene of the lost future.
; HOW: The music is told to fade, the picture's fade starts as a task of its own, and this task becomes the
; one that counts down to the game's restart.
; WAITS: only for the sound program to take the order.
; Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task became another.
    %ram_at($7E63D5, $7E6365)
SceneFutureWaitForButton:
    lda.b pad_buttons
    beq SceneFutureNothing
    lda.w #$0081
    sta.w sound_command
    ldx.w #$0040
    stx.w sound_value_1
    jsr.w SceneSoundDirect
    ldx.w #$3495
    jsr.w SceneAddFrameTask
    ldx.w #ver($63F5,$6385)
    jmp.w SceneReplaceFrameTask

; @routine 7E:63F4 SceneFutureNothing
; WHAT IT DOES: Nothing: the way out for two tasks that have nothing to do in this frame.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E63F4, $7E6384)
SceneFutureNothing:
    rts

; @routine 7E:63F5 SceneFutureRestart
; WHAT IT DOES: A frame task: counts down while the scene of the lost future fades, and then starts the game
; over.
; HOW: After 128 frames it jumps to the program's start and does not come back.
; WAITS: no.
; Entry: y is handed to the program's start. Exit: nothing.
    %ram_at($7E63F5, $7E6385)
SceneFutureRestart:
    dec.w frames_until_restart
    bne SceneFutureNothing
    jml mirror(SystemReset,0)

; @routine 7E:63FE SceneFutureColoursOne
; WHAT IT DOES: Called by the object's script: starts the slow change to the second set of the scene's
; colours.
; HOW: Hands their place on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E63FE, $7E638E)
SceneFutureColoursOne:
    lda.w #ver($B7B4,$B6CC)
    bra SceneFutureColoursStart

; @routine 7E:6403 SceneFutureColoursTwo
; WHAT IT DOES: Called by the object's script: starts the slow change to the first set of the scene's
; colours.
; HOW: Hands their place on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6403, $7E6393)
SceneFutureColoursTwo:
    lda.w #ver($B5B4,$B4CC)

; @routine 7E:6406 SceneFutureColoursStart
; WHAT IT DOES: Starts a slow change of 192 colours toward a set of new ones, and sets how fast fades go.
; HOW: 32 steps, which is every shade a colour has.
; WAITS: no.
; Entry: goal where the new colours lie. Exit: nothing.
    %ram_at($7E6406, $7E6396)
SceneFutureColoursStart:
    sta.w colours_goal
    lda.w #$0808
    sta.w scene_fade_frames
    lda.w #$2240
    sta.w colours_changing
    lda.w #$0020
    sta.w colours_steps_left
    lda.w #$00C0
    sta.w colours_changing_count
    rts

; @routine 7E:6422 SceneFutureColoursSlowly
; WHAT IT DOES: Called by the object's script: changes to the first set of the scene's colours at half the
; speed.
; HOW: The step comes every 32 frames instead of 16, by a change of the number in the task's test.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %ram_at($7E6422, $7E63B2)
SceneFutureColoursSlowly:
    lda.w #ver($B5B4,$B4CC)
    sta.w colours_goal
    lda.w #$0020
    sta.w colours_steps_left
    sep #$20
    lda.b #$1F
    sta.l colours_step_mask
    rep #$20
    rts

; @routine 7E:6439 SceneColoursApproach
; WHAT IT DOES: A frame task: brings a stretch of colours one shade nearer to a set of others, until all
; steps are done.
; HOW: Every 16th frame, or every 32nd when the test was written over. Red, green and blue each go up or down
; by one if they differ.
; WAITS: no.
; Entry: y is handed on. Exit: y, or the place after the last colour changed.
    %ram_at($7E6439, $7E63C9)
SceneColoursApproach:
    sep #$20
    lda.b frame_count
    and.b #$0F
    bne .L8
    pea.w $0300
    pld
    lda.b colours_steps_left
    beq .L8
    dec.b colours_steps_left
    phk
    plb
    rep #$20
    ldx.b colours_goal
    ldy.b colours_changing
    lda.b colours_changing_count
    sta.b colours_to_do
.L1:
    lda.w scene_over_or_bank_start,x
    and.w #$001F
    sta.b colour_part_goal
    lda.w scene_over_or_bank_start,y
    and.w #$001F
    cmp.b colour_part_goal
    beq .L3
    bpl .L2
    inc a
    bra .L3
.L2:
    dec a
.L3:
    sta.b colour_parts_done
    lda.w scene_over_or_bank_start,x
    and.w #$03E0
    sta.b colour_part_goal
    lda.w scene_over_or_bank_start,y
    and.w #$03E0
    cmp.b colour_part_goal
    beq .L5
    bpl .L4
    clc
    adc.w #$0020
    bra .L5
.L4:
    sec
    sbc.w #$0020
.L5:
    ora.b colour_parts_done
    sta.b colour_parts_done
    lda.w scene_over_or_bank_start,x
    and.w #$7C00
    sta.b colour_part_goal
    lda.w scene_over_or_bank_start,y
    and.w #$7C00
    cmp.b colour_part_goal
    beq .L7
    bpl .L6
    clc
    adc.w #$0400
    bra .L7
.L6:
    sec
    sbc.w #$0400
.L7:
    ora.b colour_parts_done
    sta.w scene_over_or_bank_start,y
    inx
    inx
    iny
    iny
    dec.b colours_to_do
    bne .L1
.L8:
    rts

; @routine 7E:6598 SceneLightsStart
; WHAT IT DOES: Gives all 24 lights of the scene a place and a time by chance.
; HOW: Goes through their list.
; WAITS: no.
; Entry: c goes into the first sum. Exit: nothing.
    %ram_at($7E6598, $7E6528)
SceneLightsStart:
    ldx.w #$0C00
.L1:
    jsr.w SceneLightPlace
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    cpx.w #$0CC0
    bne .L1
    rts

; @routine 7E:65AE SceneLightPlace
; WHAT IT DOES: Gives one light a new place by chance, and a wait of 1 to 64 frames before it glimmers.
; HOW: The column is 64 to 191 and the line 48 to 175. While a certain flag is set, the line is 224, below
; the picture: no new light is seen then.
; WAITS: no.
; Entry: light its place in the list, c goes into the first sum. Exit: the flag.
    %ram_at($7E65AE, $7E653E)
SceneLightPlace:
    jsr.w SceneRandomByte
    and.b #$7F
    adc.b #$40
    sta.w scene_over_or_bank_start,x
    lda.b #$E0
    ldy.w scene_work_44
    bne .L1
    jsr.w SceneRandomByte
    and.b #$7F
    adc.b #$30
.L1:
    sta.w scene_over_or_bank_start+1,x
    jsr.w SceneRandomByte
    and.b #$3F
    inc a
    sta.w pad_buttons,x
    lda.b #$0A
    sta.w pad_buttons+1,x
    lda.b #$04
    sta.w pad_buttons_put_aside,x
    rts

; @routine 7E:65DD SceneLightsGlimmer
; WHAT IT DOES: A frame task: lets the scene's lights glimmer and draws them.
; HOW: A light waits, then goes through ten pictures of four frames each, and then starts at another place.
; The picture's number is written into the one sprite description they share.
; WAITS: no.
; Entry: y is handed on, c goes into the first light's sum. Exit: y, or what the last light that did
; something left.
    %ram_at($7E65DD, $7E656D)
SceneLightsGlimmer:
    sep #$20
    ldx.w #$0000
    stx.b sprite_offset_x
    stx.b sprite_offset_y
    ldx.w #$0C00
.L1:
    lda.w pad_buttons,x
    beq .L2
    dec.w pad_buttons,x
    bra .L4
.L2:
    dec.w pad_buttons_put_aside,x
    lda.w pad_buttons_put_aside,x
    bne .L3
    lda.b #$04
    sta.w pad_buttons_put_aside,x
    dec.w pad_buttons+1,x
    lda.w pad_buttons+1,x
    bne .L3
    jsr.w SceneLightPlace
    bra .L4
.L3:
    lda.w scene_over_or_bank_start,x
    sta.b sprite_offset_x
    lda.w scene_over_or_bank_start+1,x
    sta.b sprite_offset_y
    lda.b #$0A
    sec
    sbc.w pad_buttons+1,x
    ora.b #$80
    sta.l light_sprite
    rep #$20
    phx
    ldx.w #ver($6640,$65D0)
    jsl SceneDrawPart
    plx
    sep #$20
.L4:
    rep #$20
    txa
    clc
    adc.w #$0008
    tax
    sep #$20
    cpx.w #$0CC0
    bne .L1
    rts
