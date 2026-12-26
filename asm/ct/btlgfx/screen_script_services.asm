; Full-screen effects of battle, script opcodes: requests to other parts of the battle's picture,
; such as sounds, loading, colour changes and switches of the frame's work, and opcodes whose work is
; done by a routine elsewhere.
; 
; `kept` is the 16-bit accumulator a routine is entered with; only its high byte counts, which is
; part of the indexes made from operands.

; @routine CD:17DF BattleGfxScreenColorStage
; WHAT IT DOES: Screen script opcode: chooses the stage of the background colours that change in
; stages during a battle.
; HOW: With the top bit set the lower bits are the stage; without it the frame's work goes by a pair
; of numbers in the battle's records again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD17DF, $CD17DF)
BattleGfxScreenColorStage:
    lda.b [screen_script_pointer]
    sta.w scene_colours_order
    rts

; @routine CD:1805 BattleGfxScreenSwayingBeam
; WHAT IT DOES: Screen script opcode: draws a beam that sways from side to side.
; HOW: The work is done by a routine elsewhere.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD1805, $CD1805)
BattleGfxScreenSwayingBeam:
    jsl BattleGfxScreenSwingBeam
    rts

; @routine CD:180A BattleGfxScreenLoadGraphics
; WHAT IT DOES: Screen script opcode: asks for a set of graphics to be loaded.
; HOW: The operand is the set. The loading runs outside the frame's work; another opcode waits for
; the end of it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD180A, $CD180A)
BattleGfxScreenLoadGraphics:
    lda.b [screen_script_pointer]
    sta.w extra_tiles_number
    inc.w extra_tiles_wanted
    rts

; @routine CD:1834 BattleGfxScreenColorsCount
; WHAT IT DOES: Screen script opcode: counts up a byte, and ends the last four colour changes when it
; comes round to 0.
; HOW: The effect's start sets the byte to 0, so this comes at the 256th time only. No operand.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1834, $CD1834)
BattleGfxScreenColorsCount:
    inc.w effect_colour_count
    bne .L1
    stz.w colour_change_entries+36
    stz.w colour_change_entries+24
    stz.w colour_change_entries+12
    stz.w colour_change_entries
.L1:
    ldy.b screen_script_pointer
    dey
    sty.b screen_script_pointer
    rts

; @routine CD:184B BattleGfxScreenSwirlRunning
; WHAT IT DOES: Screen script opcode: distorts the layer's lines in a swirl whose waves run by a count
; of their own.
; HOW: The work is done by a routine elsewhere.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD184B, $CD184B)
BattleGfxScreenSwirlRunning:
    jsl BattleGfxWaveOwnClock
    rts

; @routine CD:1850 BattleGfxScreenCurtain
; WHAT IT DOES: Screen script opcode: opens a window from the first point of the action, first across
; and then down.
; HOW: The work is done by a routine elsewhere, which the operand tells the direction.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1850, $CD1850)
BattleGfxScreenCurtain:
    jsl BattleGfxScreenCrossBar
    rts

; @routine CD:1855 BattleGfxScreenDriftWave
; WHAT IT DOES: Screen script opcode: lets the layer's lines sway while each also drifts by itself.
; HOW: The work is done by a routine elsewhere; a special effect moves the lines.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD1855, $CD1855)
BattleGfxScreenDriftWave:
    jsl BattleGfxWaveOverLines
    rts

; @routine CD:185A BattleGfxScreenStretch
; WHAT IT DOES: Screen script opcode: draws the layer out over the upper lines of the screen, further
; at each call.
; HOW: The work is done by a routine elsewhere, which counts the calls.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD185A, $CD185A)
BattleGfxScreenStretch:
    jsl BattleGfxSmearLines
    rts

; @routine CD:185F BattleGfxScreenSwirl
; WHAT IT DOES: Screen script opcode: distorts the layer's lines in a swirl whose waves run with the
; frames.
; HOW: The work is done by a routine elsewhere.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD185F, $CD185F)
BattleGfxScreenSwirl:
    jsl BattleGfxWaveByFrame
    rts

; @routine CD:1874 BattleGfxScreenBandHeight
; WHAT IT DOES: Screen script opcode: draws a window as a band of lines round the middle of the screen
; and changes how high it is.
; HOW: The work is done by a routine elsewhere; the operand is added to the height.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the same or 0, as that routine leaves it.
    %at($CD1874, $CD1874)
BattleGfxScreenBandHeight:
    jsl BattleGfxScreenMiddleBand
    rts

; @routine CD:1879 BattleGfxScreenBandWidth
; WHAT IT DOES: Screen script opcode: changes how far the band of lines leaves the sides free.
; HOW: A routine elsewhere adds the operand to the number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1879, $CD1879)
BattleGfxScreenBandWidth:
    jsl BattleGfxScreenNarrowBand
    rts

; @routine CD:18C2 BattleGfxScreenHoldColorCycles
; WHAT IT DOES: Screen script opcode: stops the cycling colours of the battle's background, or lets
; them go on.
; HOW: Any operand but 0 stops them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD18C2, $CD18C2)
BattleGfxScreenHoldColorCycles:
    lda.b [screen_script_pointer]
    sta.w hold_colour_cycles
    rts

; @routine CD:18CF BattleGfxScreenSoundAtPoint
; WHAT IT DOES: Screen script opcode: asks for a sound that comes from where the first point of the
; action is.
; HOW: The operand is the sound; the point's place across the screen is its place between the
; speakers. It is played outside the frame's work.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD18CF, $CD18CF)
BattleGfxScreenSoundAtPoint:
    lda.b [screen_script_pointer]
    sta.w effect_sound
    lda.w action_points
    tax
    stx.w effect_sound_place
    inc.w effect_sound_wait
    rts

; @routine CD:1907 BattleGfxScreenNoLineWait
; WHAT IT DOES: Screen script opcode: turns off the wait for raster line 64 before the effect's work,
; or turns it on again.
; HOW: Any operand but 0 turns it off.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1907, $CD1907)
BattleGfxScreenNoLineWait:
    lda.b [screen_script_pointer]
    sta.w effect_no_line_wait
    rts

; @routine CD:190D BattleGfxScreenKeepSprites
; WHAT IT DOES: Screen script opcode: turns off the hiding of all sprites at the start of a frame, or
; turns it on again.
; HOW: Any operand but 0 turns it off, so sprites stay as they were drawn last.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD190D, $CD190D)
BattleGfxScreenKeepSprites:
    lda.b [screen_script_pointer]
    sta.w effect_keeps_sprites
    rts

; @routine CD:1913 BattleGfxScreenPinAtRandom
; WHAT IT DOES: Screen script opcode: pins the layer to a place chosen at random within limits.
; HOW: The work is done by a routine elsewhere, which reads three operands.
; WAITS: no.
; Entry: only the high byte of the accumulator, and the carry, which goes into the random numbers.
; Exit: 0.
    %at($CD1913, $CD1913)
BattleGfxScreenPinAtRandom:
    jsl BattleGfxScreenJitter
    rts

; @routine CD:1918 BattleGfxScreenHoldFighters
; WHAT IT DOES: Screen script opcode: stops the fighters' animation and the drawing of them, or lets
; them go on.
; HOW: Any operand but 0 stops them. The frame's work copies the byte to where it is looked at, after
; the scripts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1918, $CD1918)
BattleGfxScreenHoldFighters:
    lda.b [screen_script_pointer]
    sta.w effect_holds_sprites
    rts

; @routine CD:191E BattleGfxScreenTriangleOnTargetsFar
; WHAT IT DOES: Screen script opcode: puts a triangle's corners on the first three points of the
; action.
; HOW: The same as another opcode, done by a routine elsewhere.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: nothing.
    %at($CD191E, $CD191E)
BattleGfxScreenTriangleOnTargetsFar:
    jsl BattleGfxScreenKeepPoints
    rts

; @routine CD:1923 BattleGfxScreenSound
; WHAT IT DOES: Screen script opcode: asks for a sound from the middle.
; HOW: The operand is the sound. It is played outside the frame's work.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD1923, $CD1923)
BattleGfxScreenSound:
    lda.b [screen_script_pointer]
    sta.w effect_sound
    ldx.w #$0080
    stx.w effect_sound_place
    inc.w effect_sound_wait
    rts

; @routine CD:1932 BattleGfxScreenEchoWindow
; WHAT IT DOES: Screen script opcode: gives the second window the shape the first one had a frame ago.
; HOW: A routine elsewhere copies it from one of the two window tables to the other.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1932, $CD1932)
BattleGfxScreenEchoWindow:
    jsl BattleGfxEchoWindow
    rts

; @routine CD:1AB2 BattleGfxScreenColorsFromVariable
; WHAT IT DOES: Screen script opcode: loads the effect's colours, the set chosen by one of the shared
; variables.
; HOW: The variable is the number for both of the effect's palettes.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1AB2, $CD1AB2)
BattleGfxScreenColorsFromVariable:
    lda.w script_variables+10
    sta.w effect_colour_sets
    sta.w effect_colour_sets+1
    jmp.w BattleGfxLoadEffectColours

; @routine CD:1AE1 BattleGfxScreenEchoWindowOpposite
; WHAT IT DOES: Screen script opcode: gives a window the shape another had a frame ago, turned to the
; other side of the screen.
; HOW: A routine elsewhere copies it between the two window tables with the edges mirrored.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1AE1, $CD1AE1)
BattleGfxScreenEchoWindowOpposite:
    jsl BattleGfxScreenMirrorWindow
    rts

; @routine CD:1AE6 BattleGfxScreenSwingStep
; WHAT IT DOES: Screen script opcode: takes the layer one step on in its bobbing up and down.
; HOW: The work is done by a routine elsewhere; another opcode has got the numbers ready.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1AE6, $CD1AE6)
BattleGfxScreenSwingStep:
    jsl BattleGfxScreenSwayDown
    rts

; @routine CD:1B78 BattleGfxScreenFightersOtherPalettes
; WHAT IT DOES: Screen script opcode: gives all fighters the sprite palettes four places on, or gives
; them back their own.
; HOW: Turns one bit over in the sprite attributes of the 11 fighters, and in
; those of the cursor. A count is kept of it. No operand.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1B78, $CD1B78)
BattleGfxScreenFightersOtherPalettes:
    inc.w other_palettes_count
    tdc
    tax
.L1:
    lda.w battler_palettes,x
    eor.b #$08
    sta.w battler_palettes,x
    inx
    cpx.w #$000B
    bne .L1
    lda.w cursor_sprite_marks
    eor.b #$08
    sta.w cursor_sprite_marks
    rep #$20
    dec.b screen_script_pointer
    sep #$20
    rts

; @routine CD:1B9A BattleGfxScreenSwapSpritePalettes
; WHAT IT DOES: Screen script opcode: lets the fighters' sprite palettes and the ones four places on
; change places.
; HOW: The work is done by a routine elsewhere.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1B9A, $CD1B9A)
BattleGfxScreenSwapSpritePalettes:
    jsl BattleGfxSwapSpritePalettes
    rts

; @routine CD:1D93 BattleGfxScreenWaitLine
; WHAT IT DOES: Screen script opcode: waits until the picture is drawn down to a line.
; HOW: The operand is the line, so what follows changes only the part of the picture below it.
; WAITS: for the raster line.
; Entry: nothing. Exit: nothing.
    %at($CD1D93, $CD1D93)
BattleGfxScreenWaitLine:
    lda.b [screen_script_pointer]
    jmp.w BattleGfxWaitRasterLine

; @routine CD:1F3C BattleGfxScreenColors
; WHAT IT DOES: Screen script opcode: loads the effect's colours.
; HOW: The operand is the number for both of the effect's palettes.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD1F3C, $CD1F3C)
BattleGfxScreenColors:
    lda.b [screen_script_pointer]
    sta.w effect_colour_sets
    sta.w effect_colour_sets+1
    jmp.w BattleGfxLoadEffectColours

; @routine CD:20D3 BattleGfxScreenKeepWindow
; WHAT IT DOES: Screen script opcode: copies a window's shape of the last frame to this frame's table,
; so that it stays without being drawn again.
; HOW: The operand is the window. A routine elsewhere copies all lines.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($CD20D3, $CD20D3)
BattleGfxScreenKeepWindow:
    jsl BattleGfxRepeatWindow
    rts

; @routine CD:2687 BattleGfxScreenLayout
; WHAT IT DOES: Screen script opcode: asks for another layout of the screen, which decides what
; registers change on which lines.
; HOW: The operand is the layout; the frame's work changes it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CD2687, $CD2687)
BattleGfxScreenLayout:
    lda.b [screen_script_pointer]
    sta.w screen_layout
    inc.w load_line_tables
    rts

; @routine CD:2958 BattleGfxScreenSavePositions
; WHAT IT DOES: Screen script opcode: remembers where the two turning lines of the script stand.
; HOW: The operand is one of four places, and the index of the routine that copies to it.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2958, $CD2958)
BattleGfxScreenSavePositions:
    ldy.b screen_script_record
    lda.b [screen_script_pointer]
    asl a
    tax
    jmp.w (BattleGfxSavePositions,x)

; @routine CD:2969 BattleGfxSavePositions0
; WHAT IT DOES: Remembers the two lines' positions in the first place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD2969, $CD2969)
BattleGfxSavePositions0:
    rep #$20
    lda.w script_line_positions,y
    sta.w script_variables_kept,y
    tdc
    sep #$20
    rts

; @routine CD:2975 BattleGfxSavePositions1
; WHAT IT DOES: Remembers the two lines' positions in the second place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD2975, $CD2975)
BattleGfxSavePositions1:
    rep #$20
    lda.w script_line_positions,y
    sta.w script_variables_kept+2,y
    tdc
    sep #$20
    rts

; @routine CD:2981 BattleGfxSavePositions2
; WHAT IT DOES: Remembers the two lines' positions in the third place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD2981, $CD2981)
BattleGfxSavePositions2:
    rep #$20
    lda.w script_line_positions,y
    sta.w script_variables_kept+4,y
    tdc
    sep #$20
    rts

; @routine CD:298D BattleGfxSavePositions3
; WHAT IT DOES: Remembers the two lines' positions in the fourth place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD298D, $CD298D)
BattleGfxSavePositions3:
    rep #$20
    lda.w script_line_positions,y
    sta.w script_variables_kept+6,y
    tdc
    sep #$20
    rts

; @routine CD:2999 BattleGfxScreenLoadPositions
; WHAT IT DOES: Screen script opcode: puts the two turning lines of the script back where they were
; remembered.
; HOW: The operand is one of four places, and the index of the routine that copies from it.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD2999, $CD2999)
BattleGfxScreenLoadPositions:
    ldy.b screen_script_record
    lda.b [screen_script_pointer]
    asl a
    tax
    jmp.w (BattleGfxLoadPositions,x)

; @routine CD:29AA BattleGfxLoadPositions0
; WHAT IT DOES: Takes the two lines' positions from the first place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD29AA, $CD29AA)
BattleGfxLoadPositions0:
    rep #$20
    lda.w script_variables_kept,y
    sta.w script_line_positions,y
    tdc
    sep #$20
    rts

; @routine CD:29B6 BattleGfxLoadPositions1
; WHAT IT DOES: Takes the two lines' positions from the second place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD29B6, $CD29B6)
BattleGfxLoadPositions1:
    rep #$20
    lda.w script_variables_kept+2,y
    sta.w script_line_positions,y
    tdc
    sep #$20
    rts

; @routine CD:29C2 BattleGfxLoadPositions2
; WHAT IT DOES: Takes the two lines' positions from the third place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD29C2, $CD29C2)
BattleGfxLoadPositions2:
    rep #$20
    lda.w script_variables_kept+4,y
    sta.w script_line_positions,y
    tdc
    sep #$20
    rts

; @routine CD:29CE BattleGfxLoadPositions3
; WHAT IT DOES: Takes the two lines' positions from the fourth place.
; HOW: One word.
; WAITS: no.
; Entry: the script's record. Exit: 0.
    %at($CD29CE, $CD29CE)
BattleGfxLoadPositions3:
    rep #$20
    lda.w script_variables_kept+6,y
    sta.w script_line_positions,y
    tdc
    sep #$20
    rts

; @routine CD:29DA BattleGfxScreenClearWindow
; WHAT IT DOES: Screen script opcode: clears a window of this frame's table in one of four ways.
; HOW: The operand is the way, handed on as an index.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: the accumulator, of which only the high byte
; counts.
    %at($CD29DA, $CD29DA)
BattleGfxScreenClearWindow:
    lda.b [screen_script_pointer]
    asl a
    tax
    jsl BattleGfxFillWindows
    rts

; @routine CD:29E3 BattleGfxScreenColorChange
; WHAT IT DOES: Screen script opcode: starts a change of a run of colours, such as a fade, that goes
; on by itself.
; HOW: Fills one of the last eight of the game's records for colour changes. Operands: the kind and
; the step in one byte, the first colour, how many colours, the colour to go to as two bytes, a byte
; with the strength in the upper 5 bits and the record in the lower 3, and one with the time to the
; first step above and the time between steps below. A table turns the record's number into its
; place; they count from the last one down.
; WAITS: no.
; Entry: only the high byte of the accumulator. Exit: 0.
    %at($CD29E3, $CD29E3)
BattleGfxScreenColorChange:
    ldy.w #$0005
    lda.b [screen_script_pointer],y
    sta.b screen_scratch+2
    and.b #$07
    tax
    lda.l colour_change_offsets,x
    tax
    lda.b [screen_script_pointer]
    sta.b screen_scratch
    and.b #$F0
    sta.w colour_change_kind,x
    lda.b screen_scratch
    and.b #$0F
    sta.w colour_change_step,x
    ldy.w #$0001
    lda.b [screen_script_pointer],y
    sta.w colour_change_first,x
    iny
    lda.b [screen_script_pointer],y
    sta.w colour_change_count,x
    iny
    lda.b [screen_script_pointer],y
    sta.w colour_change_goal_low,x
    iny
    lda.b [screen_script_pointer],y
    sta.w colour_change_goal_high,x
    iny
    lda.b [screen_script_pointer],y
    and.b #$F8
    sta.w colour_change_strength,x
    iny
    lda.b [screen_script_pointer],y
    and.b #$0F
    sta.w colour_change_period,x
    lda.b [screen_script_pointer],y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w colour_change_countdown,x
    rep #$21
    lda.b screen_script_pointer
    adc.w #$0006
    sta.b screen_script_pointer
    tdc
    sep #$20
    rts

; The jump table of BattleGfxScreenSavePositions.
    %at($CD2961, $CD2961)
BattleGfxSavePositions:
    dw lo16(BattleGfxSavePositions0)
    dw lo16(BattleGfxSavePositions1)
    dw lo16(BattleGfxSavePositions2)
    dw lo16(BattleGfxSavePositions3)

; The jump table of BattleGfxScreenLoadPositions.
    %at($CD29A2, $CD29A2)
BattleGfxLoadPositions:
    dw lo16(BattleGfxLoadPositions0)
    dw lo16(BattleGfxLoadPositions1)
    dw lo16(BattleGfxLoadPositions2)
    dw lo16(BattleGfxLoadPositions3)
