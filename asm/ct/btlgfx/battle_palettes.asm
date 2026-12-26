; Changes to whole palettes during a battle, and stopping the palettes' animations. There are two copies of
; the 256 colours: the one shown and the one kept back to return to. Eight animation records of twelve bytes
; work on them.

; @routine D1:E70A BattleGfxSwapSpritePalettes
; WHAT IT DOES: Exchanges the sprites' palettes 1 to 3 with 5 to 7, in both copies of the colours, and ends
; the time in which they stood exchanged.
; HOW: One of the battle's settings also turns over a bit in the animation record that works on those
; colours. The script's pointer goes back by one, because the command has no operand.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1E70A, $D1E70A)
BattleGfxSwapSpritePalettes:
    stz.w other_palettes_count
    lda.w battle_scene_marks
    and.b #$02
    beq .L1
    lda.w palette_animation_8_colour
    eor.b #$40
    sta.w palette_animation_8_colour
.L1:
    rep #$20
    ldx.w #$0000
.L2:
    ldy.w shown_sprite_palettes+32,x
    lda.w shown_sprite_palettes+160,x
    sta.w shown_sprite_palettes+32,x
    tya
    sta.w shown_sprite_palettes+160,x
    ldy.w shown_sprite_palettes+64,x
    lda.w shown_sprite_palettes+192,x
    sta.w shown_sprite_palettes+64,x
    tya
    sta.w shown_sprite_palettes+192,x
    ldy.w shown_sprite_palettes+96,x
    lda.w shown_sprite_palettes+224,x
    sta.w shown_sprite_palettes+96,x
    tya
    sta.w shown_sprite_palettes+224,x
    ldy.w sprite_palettes+32,x
    lda.w sprite_palettes+160,x
    sta.w sprite_palettes+32,x
    tya
    sta.w sprite_palettes+160,x
    ldy.w sprite_palettes+64,x
    lda.w sprite_palettes+192,x
    sta.w sprite_palettes+64,x
    tya
    sta.w sprite_palettes+192,x
    ldy.w sprite_palettes+96,x
    lda.w sprite_palettes+224,x
    sta.w sprite_palettes+96,x
    tya
    sta.w sprite_palettes+224,x
    inx
    inx
    cpx.w #$0020
    bne .L2
    dec.b screen_script_pointer
    tdc
    sep #$20
    rtl

; @routine D1:E899 BattleGfxWhiteScene
; WHAT IT DOES: Makes the scene white: the background's palettes 2 to 7 and the sprites' 1 to 3.
; HOW: In both copies of the colours, so nothing returns to what it was by itself.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1E899, $D1E899)
BattleGfxWhiteScene:
    tdc
    tax
    rep #$20
    lda.w #$7FFF
.L1:
    sta.w screen_palettes+64,x
    sta.w shown_palettes+64,x
    inx
    inx
    cpx.w #$00C0
    bne .L1
    ldx.w #$0000
.L2:
    sta.w sprite_palettes+32,x
    sta.w shown_sprite_palettes+32,x
    inx
    inx
    cpx.w #$0060
    bne .L2
    tdc
    sep #$20
    rtl

; @routine D1:E8C1 BattleGfxWhiteUpperSprites
; WHAT IT DOES: Makes the sprites' palettes 5 to 7 white.
; HOW: In both copies of the colours.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1E8C1, $D1E8C1)
BattleGfxWhiteUpperSprites:
    tdc
    tax
    rep #$20
    lda.w #$7FFF
.L1:
    sta.w sprite_palettes+160,x
    sta.w shown_sprite_palettes+160,x
    inx
    inx
    cpx.w #$0060
    bne .L1
    tdc
    sep #$20
    rtl

; @routine D1:E91A BattleGfxMoveScenePalettes
; WHAT IT DOES: Moves the background's palettes 2 to 4 up to 5 to 7, with their animations, and leaves black
; behind. This makes room for the next picture of the last battle.
; HOW: The colours kept back go to both copies. The three animation records from the second set come back to
; the first, working 48 colours higher. The noted states of the animations are changed to fit: the first
; three are on, the next three off.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1E91A, $D1E91A)
BattleGfxMoveScenePalettes:
    rep #$20
    tdc
    tax
.L1:
    lda.w screen_palettes+64,x
    sta.w screen_palettes+160,x
    sta.w shown_palettes+160,x
    stz.w screen_palettes+64,x
    stz.w shown_palettes+64,x
    inx
    inx
    cpx.w #$0060
    bne .L1
    tdc
    sep #$20
    tdc
    tax
.L2:
    lda.w palette_animation_4,x
    sta.w palette_animations,x
    inx
    cpx.w #$0024
    bne .L2
    lda.w palette_animations+1
    clc
    adc.b #$30
    sta.w palette_animations+1
    lda.w palette_animation_2+1
    clc
    adc.b #$30
    sta.w palette_animation_2+1
    lda.w palette_animation_3+1
    clc
    adc.b #$30
    sta.w palette_animation_3+1
    lda.b #$30
    sta.w palette_animations
    sta.w palette_animation_2
    sta.w palette_animation_3
    sta.w kept_animation_kinds
    sta.w kept_animation_kinds+1
    sta.w kept_animation_kinds+2
    stz.w kept_animation_kinds+3
    stz.w kept_animation_kinds+4
    stz.w kept_animation_kinds+5
    stz.w scene_waves_off
    inc.w palette_animations_held
    rtl

; @routine D1:E984 BattleGfxLoadScenePalettes
; WHAT IT DOES: Gives the background's palettes 2 to 4 the colours of the last battle's other picture, and
; has their animations work there.
; HOW: Colours from a table to both copies. The first three animation records are copied to the next three,
; working 48 colours lower, with a new step count, and those are noted as on. The picture's waves are turned
; off.
; WAITS: no.
; Entry: nothing. Exit: a, high byte 0.
    %at($D1E984, $D1E984)
BattleGfxLoadScenePalettes:
    inc.w scene_waves_off
    inc.w long_transfer
    rep #$20
    tdc
    tax
.L1:
    lda.l scene_other_palettes,x
    sta.w screen_palettes+64,x
    sta.w shown_palettes+64,x
    inx
    inx
    cpx.w #$0060
    bne .L1
    tdc
    sep #$20
    tdc
    tax
.L2:
    lda.w palette_animations,x
    sta.w palette_animation_4,x
    inx
    cpx.w #$0024
    bne .L2
    lda.w palette_animation_4+1
    sec
    sbc.b #$30
    sta.w palette_animation_4+1
    lda.w colour_change_first
    sec
    sbc.b #$30
    sta.w colour_change_first
    lda.w palette_animation_6+1
    sec
    sbc.b #$30
    sta.w palette_animation_6+1
    ldx.w #$0100
    stx.w palette_animation_4+4
    stx.w colour_change_countdown
    stx.w palette_animation_6+4
    lda.b #$30
    sta.w palette_animation_4
    sta.w colour_change_kind
    sta.w palette_animation_6
    sta.w kept_animation_kinds+3
    sta.w kept_animation_kinds+4
    sta.w kept_animation_kinds+5
    inc.w palette_animations_held
    rtl

; @routine D1:F411 BattleGfxNotePaletteStates
; WHAT IT DOES: Notes the state of the eight palette animations, to go back to it.
; HOW: The first byte of each record.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1F411, $D1F411)
BattleGfxNotePaletteStates:
    tdc
    tax
    tay
.L1:
    lda.w palette_animations,x
    sta.w kept_animation_kinds,y
    txa
    clc
    adc.b #$0C
    tax
    iny
    cpy.w #$0008
    bne .L1
    rts

; @routine D1:F426 BattleGfxHoldPaletteAnimations
; WHAT IT DOES: Stops the palettes' animations while an effect asks for it, and lets them go on afterwards.
; HOW: Runs each frame and acts when the wish changes. Only records whose state has the top bit set or whose
; kind is 1 are emptied; the noted states bring them back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D1F426, $D1F426)
BattleGfxHoldPaletteAnimations:
    lda.w hold_colour_cycles
    beq .L1
    jmp.w .L2
.L1:
    jmp.w .L7
.L2:
    lda.w palette_animations_held
    bne .L6
    inc.w palette_animations_held
    jsr.w BattleGfxNotePaletteStates
    tdc
    tax
.L3:
    lda.w palette_animations,x
    bmi .L4
    and.b #$F0
    cmp.b #$10
    bne .L5
.L4:
    stz.w palette_animations,x
.L5:
    txa
    clc
    adc.b #$0C
    tax
    cpx.w #$0060
    bne .L3
.L6:
    rtl
.L7:
    lda.w palette_animations_held
    beq .L9
    stz.w palette_animations_held
    tdc
    tax
    tay
.L8:
    lda.w kept_animation_kinds,y
    sta.w palette_animations,x
    txa
    clc
    adc.b #$0C
    tax
    iny
    cpy.w #$0008
    bne .L8
.L9:
    rtl
