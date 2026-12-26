/* rom.h: the ROM's tables and data.
   Written by tools/ct/gen.py; do not edit. */
#ifndef CT_ROM_H
#define CT_ROM_H
#define own_script_gather_original       0xC05D37u  /* u8[25]: the little script in which a follower goes to the leader */
#define own_script_walk_original         0xC05D50u  /* u8[24]: the little script in which a member of the party walks to a tile and turns */
#define own_script_short_original        0xC05D68u  /* u8[6]: the last of the game's own little scripts */
#define window_frame_addresses           0xC06EA0u  /* u16[8]: where the frame tiles of the eight window designs lie */
#define slope_shifts                     0xC09BF5u  /* u8[22]: how flat each slanting wall is, as a shift; bit 7: it falls to the right */
#define slope_beginnings                 0xC09C0Bu  /* u8[22]: the height each slanting wall begins at, in quarters of a pixel */
#define slope_sides                      0xC09C21u  /* u8[22]: which side of each slanting wall is the second ground: 0 or $FF */
#define quarter_directions               0xC0F300u  /* u8[1024]: direction inside a quarter turn for two distances of 0 to 31 */
#define facing_of_angle                  0xC0F700u  /* u8[256]: direction to face, 0 to 3, for each angle */
#define sine_table                       0xC0F800u  /* s8[256]: a sine, 256 steps to the round, 127 at the highest */
#define fine_sine_table                  0xC0F900u  /* u8[1024]: the sine without its sign, 1024 steps to a full turn; the routines make one half negative */
#define mirrored_bytes                   0xC0FD00u  /* u8[256]: every byte with its bits in the opposite order */
#define random_numbers                   0xC0FE00u  /* u8[256]: every number from 0 to 255 in a mixed order */
#define random_numbers_next              0xC0FE01u  /* u8[255]: the same table from its second byte on */
#define bit_masks                        0xC0FF20u  /* u8[8]: the bits 0 to 7 */
#define bit_clear_table                  0xC0FF28u  /* u8[8]: the other seven bits for each of the bits 0 to 7 */
#define small_wave_offsets               0xC0FF30u  /* s16[64]: a sine of 6 dots, 32 steps, twice */
#define timer_mark_places                0xC1B947u  /* u16[13]: where the marks of each timer start */
#define test_button_switch               0xC1FFFFu  /* u8: not 0: a button of the second controller wins the battle, 0 in the game as sold */
#define menu_program_bank                0xC20000u  /* u8: start of the bank with the menus' program */
#define world_big_tile_tables            0xC20556u  /* u16[3]: where each layer's table of big tiles lies: four words a tile */
#define world_layer_maps                 0xC2055Cu  /* u16[3]: where each layer's stored map lies */
#define world_layer_screens              0xC20562u  /* u16[3]: where each layer's screen lies in video memory */
#define world_sprite_high_bits           0xC20E0Du  /* u8[16]: the two high bits of a sprite, moved to the place of each of four in a byte */
#define world_fade_from_half             0xC22062u  /* u8[64]: 0 for the first 32 counts of a colour fade, 1 for the others */
#define world_way_to_look                0xC22509u  /* u8[4]: the way the party looks when it comes back, for the way it went in */
#define world_walking_pictures           0xC2397Fu  /* u8[8]: a character's walking pictures: two for each way, by the foot */
#define world_standing_pictures          0xC239AAu  /* u8[4]: a character's standing picture for each way */
#define world_epoch_speeds               0xC24899u  /* u16[8]: the Epoch's speed for each way: across, down */
#define world_epoch_pictures_plain       0xC248C5u  /* u8[4]: the Epoch's picture for each way, without wings */
#define world_epoch_pictures_wings       0xC248C9u  /* u8[4]: the Epoch's picture for each way, with wings */
#define world_dactyl_speeds              0xC25037u  /* u16[8]: the leader's Dactyl's speed for each way: across, down */
#define world_dactyl_pictures            0xC25047u  /* u8[4]: the leader's Dactyl's picture for each way */
#define world_dactyl_shadow_places       0xC2508Fu  /* u16[4]: on the ground and in the air: pixels down from the Dactyl, picture */
#define world_wing_places                0xC2543Cu  /* u16[16]: where the followers' Dactyls fly, for each way and each of the two: across, down */
#define world_wing_pictures              0xC2548Cu  /* u8[8]: the followers' Dactyls' pictures for each of the two and each way */
#define world_place_name_sprites         VER(0xC257B0u, 0xC257B9u)  /* u8[9]: how many sprites a place's name takes, by its letters */
#define world_place_name_offsets         VER(0xC257B9u, 0xC257C2u)  /* u8[9]: how far left a place's name begins, by its letters */
#define world_place_name_picture_source  VER(0xC257C2u, 0xC257CBu)  /* u8[29]: animation and sprites of the place's name */
#define text_hex_digit_letters           VER(0xC25D03u, 0xC25CD8u)  /* u16[16]: letter for each of the sixteen digits */
#define text_character_names             VER(0xC25FD8u, 0xC25F91u)  /* u16[7]: where the seven characters' names lie */
#define text_columns_four_colours        VER(0xC25FE6u, 0xC25F9Fu)  /* u16: where each column of tiles begins in the letter room, for tiles of four colours */
#define text_columns_four_colours_next   VER(0xC25FE8u, 0xC25FA1u)  /* u16: the same table from the next column on */
#define text_columns_four_colours_after  VER(0xC25FEAu, 0xC25FA3u)  /* u16[62]: the same table from the second next column on */
#define text_columns_sixteen_colours     VER(0xC26066u, 0xC2601Fu)  /* u16: where each column of tiles begins in the letter room, for tiles of 16 colours */
#define text_columns_sixteen_colours_next VER(0xC26068u, 0xC26021u)  /* u16: the same table from the next column on */
#define text_columns_sixteen_colours_after VER(0xC2606Au, 0xC26023u)  /* u16[62]: the same table from the second next column on */
#define text_letter_widths               VER(0xC260E6u, 0xC2609Fu)  /* u8[96]: width of each letter from $A0 on, in dots */
#define era_map_name_places              VER(0xC268E4u, 0xC26838u)  /* u16[8]: where the era's name begins across, for each world */
#define era_map_names                    VER(0xC269F0u, 0xC26944u)  /* u8[8]: number of the era's name for each world */
#define epoch_dial_angles                VER(0xC26CB3u, 0xC26C07u)  /* u16[7]: the needle's angle for each era */
#define epoch_needle_shape               VER(0xC26F2Du, 0xC26E81u)  /* u8[6]: the needle's three corners before it is turned */
#define epoch_sign_places                VER(0xC271DDu, 0xC27131u)  /* u8: where each sign of the dial is: across, then down */
#define epoch_sign_places_down           VER(0xC271DEu, 0xC27132u)  /* u8[13]: the same table, the bytes for down */
#define epoch_sign_pictures              VER(0xC271EBu, 0xC2713Fu)  /* u8: for each sign the picture of it lighting up, then of it going dark */
#define epoch_sign_pictures_going_dark   VER(0xC271ECu, 0xC27140u)  /* u8[13]: the same table, the bytes for going dark */
#define epoch_dial_packed                VER(0xC27220u, 0xC27174u)  /* u16: where each packed part of the dial's screen lies, and where it goes */
#define epoch_dial_packed_targets        VER(0xC27222u, 0xC27176u)  /* u16[5]: the same table, the words for where it goes */
#define epoch_dial_map_copies            VER(0xC272B8u, 0xC2720Cu)  /* u16[16]: where in video memory each copy of the background's tiles begins */
#define world_dot_patterns               VER(0xC27C28u, 0xC27B7Cu)  /* u8[32]: four patterns of dots, thicker and thicker, eight rows each */
#define menu_code_screens                0xC2808Fu  /* u8[7]: which screen each code of the menu opens */
#define screen_step_lists                0xC28292u  /* u16[16]: the list of steps of each screen */
#define repeat_waits                     VER(0xC284D0u, 0xC284CCu)  /* u8[2]: how long a held button waits, by the stage */
#define play_time_limits                 VER(0xC285D0u, 0xC285CCu)  /* u8[6]: at which value each part of the playing time runs over */
#define shading_scale_values             VER(0xC28771u, 0xC2876Du)  /* u16[16]: the shades of a window */
#define item_class_begins                VER(0xC288A7u, 0xC288A3u)  /* u8[6]: first item of each class */
#define class_record_places              VER(0xC2894Fu, 0xC2894Bu)  /* u8[5]: where in a record each class is worn */
#define wearable_first_items             VER(0xC289DCu, 0xC289D8u)  /* u8: first item for each place of the equipment screen, two bytes a place */
#define wearable_end_items               VER(0xC289DDu, 0xC289D9u)  /* u8: the item after the last for each place */
#define nothing_worn_items               VER(0xC28DDFu, 0xC28DDCu)  /* u8[4]: the item that stands for nothing worn, for each class */
#define number_first_columns             VER(0xC290F8u, 0xC290F5u)  /* u8[4]: how far left a number begins, by its first digit */
#define member_elements                  VER(0xC2A2C6u, 0xC2A297u)  /* u8[7]: which picture of magic each character has */
#define equipment_record_places          VER(0xC2A4ABu, 0xC2A46Fu)  /* u8[4]: where in a record each place of the equipment screen lies */
#define equip_compared_values            VER(0xC2A642u, 0xC2A615u)  /* u8[9]: the values compared when a thing is tried on, as places in the record */
#define sort_first_items                 VER(0xC2AC12u, 0xC2ABE5u)  /* u8[5]: first item of each class, in the order of the sorted bag */
#define sort_item_counts                 VER(0xC2AC17u, 0xC2ABEAu)  /* u8[5]: items in each class */
#define strength_words                   VER(0xC2AF3Au, 0xC2AF5Au)  /* u16[4]: where the word for the strength of each class is */
#define item_figure_places               VER(0xC2B045u, 0xC2B06Bu)  /* u16[3]: the places of the three figures in the item window */
#define chance_limits                    VER(0xC2B13Du, 0xC2B140u)  /* u8[3]: below which of a hundred each effect is drawn */
#define ability_gain_places              VER(0xC2B315u, 0xC2B318u)  /* u8[7]: which count of gains belongs to the ability */
#define casting_pictures                 VER(0xC2B519u, 0xC2B526u)  /* u8[7]: the picture at which each character's pose for a technique is held */
#define tech_figure_lines                VER(0xC2BB1Au, 0xC2BB27u)  /* u8[3]: how far down the figures beside the three panels stand */
#define tech_group_first                 VER(0xC2BD40u, 0xC2BD4Du)  /* u8[38]: the first technique of each group, and one entry more as the end of the last */
#define tech_kind_groups                 VER(0xC2BD65u, 0xC2BD72u)  /* u8[6]: for each kind of technique the first group and how many there are */
#define tech_target_places               VER(0xC2BF2Fu, 0xC2C00Du)  /* u16[3]: where the figures of those to choose from stand on the screen */
#define layout_buttons                   VER(0xC2C207u, 0xC2C2E5u)  /* u8[8]: the bits of the seven buttons that can be chosen, FF hex at the end */
#define button_line_commands             VER(0xC2C2BDu, 0xC2C39Bu)  /* u8[8]: which action each line of the button settings is for */
#define button_rivals_lists              VER(0xC2C2C5u, 0xC2C3A3u)  /* u16[7]: for each action the list of those that may not share its button */
#define setting_mark_places              VER(0xC2C41Bu, 0xC2C4EDu)  /* u16[10]: where in the tile map each setting has its mark */
#define setting_mark_turned              VER(0xC2C42Fu, 0xC2C501u)  /* u8[10]: 1 for a setting whose mark is shown the other way round */
#define setting_of_line                  VER(0xC2C4F9u, 0xC2C5CBu)  /* u8[12]: which setting each line of the screen shows */
#define setting_first_texts              VER(0xC2C505u, 0xC2C5D7u)  /* u8[12]: the first text about each line's choices */
#define button_letter_places             VER(0xC2C5A7u, 0xC2C679u)  /* u16[6]: where in the tile map the letter of each action is */
#define order_panel_places               VER(0xC2CDCBu, 0xC2CE64u)  /* u16[12]: where in the tile map the panels on the screen for the order are */
#define order_figure_places              VER(0xC2CE6Eu, 0xC2CF07u)  /* u16[12]: where on the screen the figures beside them stand */
#define slot_number_pieces               VER(0xC2D2C7u, 0xC2D370u)  /* u8[21]: Japanese version: the seven pieces of a slot's number: address and bank of each */
#define slot_number_shifts               VER(0xC2D329u, 0xC2D3D2u)  /* u8[3]: how often the number of each slot is moved by a dot, to stand in the middle */
#define character_picture_tiles          VER(0xC2D4B4u, 0xC2D55Du)  /* u8[7]: first of the four tiles with each character's small picture */
#define shop_figure_places               VER(0xC2DC74u, 0xC2DD1Du)  /* u8[7]: how far to the right each figure stands in the shop */
#define item_class_worn_places           VER(0xC2DE1Du, 0xC2DEC8u)  /* u8[5]: which byte of a character's record each class of item is worn in */
#define item_class_windows               VER(0xC2DFC5u, 0xC2E070u)  /* u16[5]: the window list with the facts of each class of item */
#define shop_compared_values             VER(0xC2E1DCu, 0xC2E287u)  /* u8[7]: which values of a record the shop compares, by their place in it */
#define confirm_and_cancel_actions       VER(0xC2E9D9u, 0xC2EB0Bu)  /* u8[2]: which entries of the layout are confirm and cancel */
#define window_pattern                   VER(0xC2EEF5u, 0xC2F027u)  /* u8[16]: the four by four tiles that a window's inside is laid with */
#define text_code_routines               VER(0xC2EFD4u, 0xC2F102u)  /* u16[16]: the routine of each text code */
#define bit_values_decimal               VER(0xC2F17Au, 0xC2F2C4u)  /* u32[24]: what each bit of a number is worth, in decimal digits */
#define hex_digit_tiles                  VER(0xC2F27Du, 0xC2F3C7u)  /* u8[16]: tiles of the digits 0 to F */
#define figure_tile_words                VER(0xC2F548u, 0xC2F692u)  /* u16[8]: first tile, palette and priority of each figure's sprites */
#define figure_record_lists              VER(0xC2F55Cu, 0xC2F6A6u)  /* u16[3]: the three lists of figures' records */
#define figure_widths                    VER(0xC2F562u, 0xC2F6ACu)  /* u8[4]: widths of figures, four sprites each */
#define figure_layout_bytes              VER(0xC2F755u, 0xC2F89Fu)  /* u8[7]: length of a picture's layout by the figure's width */
#define copy_routine_rows                VER(0xC309D9u, 0xC30A1Au)  /* u16[8]: the order in which the copy routine takes the rows of tiles */
#define world_picture_scripts            0xC3E000u  /* u16[166]: addresses of the picture scripts of the world map */
#define world_ground_tilts               0xC6EB23u  /* u8[24]: how much the distance grows from line pair to line pair, for each tilt */
#define era_map_sprite_colours           0xC6F540u  /* u8[33]: the sprites' colours on the era's map */
#define era_map_sizes_across             0xC6F560u  /* u16[32]: the matrix number for the size across at each step of turning in */
#define era_map_sizes_down               0xC6F5A0u  /* u16[32]: the second word of each step of turning in */
#define world_chance_speeds              0xC6F640u  /* u16: sixteen speeds to pick by chance, four words each: across, down, fraction first */
#define world_chance_speeds_across       0xC6F642u  /* u16: the same table, whole dots across */
#define world_chance_speeds_down_fraction 0xC6F644u  /* u16: the same table, fraction down */
#define world_chance_speeds_down         0xC6F646u  /* u16[61]: the same table, whole dots down */
#define epoch_dial_background            0xC6F700u  /* u8[1024]: the dial's background, two dots a byte */
#define world_records                    0xC6FD00u  /* u16[8]: address of the record of each world */
#define world_packed_sprite_tiles        0xC6FDF0u  /* u24[16]: addresses of the packed sprite tiles */
#define world_packed_sprites_banks       0xC6FDF2u  /* u8: the banks in the same list */
#define world_packed_tiles               0xC6FE20u  /* u24[42]: addresses of the packed tiles for the layers */
#define world_packed_tiles_banks         0xC6FE22u  /* u8: the banks in the same list */
#define world_packed_colours             0xC6FEA0u  /* u16[32]: where each block of the worlds' packed colours lies, three bytes each */
#define world_packed_colours_banks       0xC6FEA2u  /* u8: the banks in the same list */
#define world_packed_big_tiles           0xC6FF00u  /* u24[10]: addresses of the packed tables of big tiles */
#define world_packed_maps                0xC6FF20u  /* u24[10]: addresses of the packed maps of layers 1 and 2 */
#define world_packed_layer_3             0xC6FF40u  /* u24[21]: addresses of the packed blocks for layer 3, and of others that scripts unpack */
#define world_packed_second_list_banks   0xC6FF42u  /* u8: the banks in the same list */
#define world_packed_tile_kinds          0xC6FF80u  /* u24[10]: addresses of the packed kinds of ground */
#define world_packed_regions             0xC6FFA0u  /* u24[10]: addresses of the packed maps of regions */
#define world_packed_places              0xC6FFC0u  /* u24[10]: addresses of the packed lists of exits, places and scripts */
#define world_packed_scripts             0xC6FFE0u  /* u24[10]: addresses of the packed scripts */
#define sound_boot_blocks                0xC70010u  /* u16[6]: addresses of the six blocks sent at reset */
#define sound_boot_targets               0xC7001Cu  /* u16[6]: where they go in the sound processor's memory */
#define sound_short_songs                0xC70A98u  /* u16[32]: the full requests for commands 30 to 3F hex, four bytes each */
#define sound_songs_keeping_other        0xC70AD8u  /* u8: songs before which the one playing is kept aside; the list is empty */
#define sound_song_count                 0xC70AE9u  /* u8: how many songs there are */
#define sound_sample_addresses           0xC70AEAu  /* u24[62]: where each sample is */
#define sound_sample_loops               0xC70BA4u  /* u16[62]: how far into each sample it goes on after its end */
#define sound_sample_tunings             0xC70C20u  /* u16[62]: tuning of each sample */
#define sound_sample_envelopes           0xC70C9Cu  /* u16[62]: envelope of each sample */
#define sound_song_addresses             0xC70D18u  /* u24[83]: where each song is */
#define sound_song_samples               VER(0xC70E11u, 0xC70E0Bu)  /* u16[1328]: the samples of each song, sixteen words a song */
#define sound_song_settings              VER(0xC7241Du, 0xC7238Fu)  /* u8[166]: echo delay and volume of each song */
#define sound_fixed_samples              VER(0xC740B4u, 0xC74022u)  /* u16: the samples that are always there; begins with their length */
#define sound_effects_one                VER(0xC74309u, 0xC74277u)  /* u16: the first set of effects; begins with its length */
#define sound_effects_two                VER(0xC75B0Bu, 0xC75A79u)  /* u16: the second set of effects; begins with its length */
#define battle_data_bank                 0xCC0000u  /* u8[560]: the seven characters' first records; also what whole addresses in the bank are counted from: scripts of enemies, items, pieces of equipment */
#define item_entry_1                     0xCC0001u  /* u8: second byte of an item's entry: price, or kind of effect */
#define item_entry_2                     0xCC0002u  /* u8: third byte of an item's entry */
#define item_entry_3                     0xCC0003u  /* u8: fourth byte: who can use it */
#define item_entry_4                     0xCC0004u  /* u8: fifth byte: extras to the abilities */
#define tech_name_last_letter            0xCC0007u  /* u8: Japanese version: read with the place of a technique's name, its last letter */
#define item_effects                     0xCC05CCu  /* u8[216]: what items do in battle: 4 bytes each, the state or points and their strength */
#define weapon_users                     0xCC06A7u  /* u8[540]: weapons' records of 6 bytes, from the byte that says who can use it, bit 7 the first character */
#define item_use_records                 0xCC0ABCu  /* u8[162]: records of 3 bytes of the items to use: bit 7 of the first in battle */
#define tech_reach                       VER(0xCC1ACBu, 0xCC1788u)  /* u8[234]: by tech: kind of reach and list of areas, 2 bytes */
#define item_reach                       VER(0xCC1BB5u, 0xCC1872u)  /* u8[54]: by item: kind of reach */
#define tech_data_records                VER(0xCC1BEBu, 0xCC18A8u)  /* u8[1287]: 117 techs of 11 bytes: group of characters, flags, steps, costs, effects */
#define attack_step_records              VER(0xCC213Fu, 0xCC1DFCu)  /* u8[864]: 72 steps of attacks, 12 bytes each */
#define tech_effect_amounts              VER(0xCC2140u, 0xCC1DFDu)  /* u8: twelve bytes for each technique: how many times the strength */
#define tech_effect_kinds                VER(0xCC2141u, 0xCC1DFEu)  /* u8: the byte behind: hit points, magic points */
#define tech_groups                      VER(0xCC249Fu, 0xCC215Cu)  /* u8[156]: 52 groups of three characters, $FF for nobody */
#define pair_members                     VER(0xCC24B3u, 0xCC2170u)  /* u8[45]: the two characters of each pair, after a byte FF hex */
#define tech_costs                       VER(0xCC253Bu, 0xCC21F8u)  /* u8[72]: the magic points each technique costs */
#define plain_attack_tech                VER(0xCC2583u, 0xCC2240u)  /* u8[7]: by character: the tech a plain attack counts as */
#define hit_point_growth                 VER(0xCC258Au, 0xCC2247u)  /* u8[56]: hit points gained by level: pairs of last level and points, four for each character */
#define magic_point_growth               VER(0xCC25C2u, 0xCC227Fu)  /* u8[56]: magic points gained by level in the same form */
#define experience_for_level             VER(0xCC2632u, 0xCC22EFu)  /* u16[100]: experience wanted for each level */
#define points_for_technique             VER(0xCC26FAu, 0xCC23B7u)  /* u16[56]: technique points wanted for each technique, 8 for each character */
#define first_technique_numbers          VER(0xCC276Au, 0xCC2427u)  /* u8[14]: number before each character's first technique, every second byte */
#define pair_tech_needs                  VER(0xCC28DBu, 0xCC2598u)  /* u8[90]: what each of a pair must know for each of their three techniques */
#define triple_tech_needs                VER(0xCC2935u, 0xCC25F2u)  /* u8[45]: what each of the three must know for each triple technique */
#define tech_group_members               VER(0xCC2963u, 0xCC2620u)  /* u8[37]: the characters of each group with techniques, a bit each */
#define ability_extras                   VER(0xCC29D7u, 0xCC2694u)  /* u16: bits of the abilities and what is added to them */
#define added_effect_records             VER(0xCC2A05u, 0xCC27F2u)  /* u8[192]: added effects, 3 bytes each: kind and two values */
#define area_lists                       VER(0xCC2AB0u, 0xCC291Eu)  /* u16: where each list of areas is */
#define two_member_waits                 VER(0xCC2BDCu, 0xCC2A4Au)  /* u8[15]: extra wait in tenths after a tech, for the first and second, a half of the byte each */
#define third_member_waits               VER(0xCC2BEBu, 0xCC2A59u)  /* u8[15]: extra wait in tenths after a tech, for the third */
#define shop_wares_lists                 VER(0xCC2C6Du, 0xCC2ADBu)  /* u16[24]: where the wares of each shop are */
#define bare_hand_attack                 VER(0xCC2D69u, 0xCC2C93u)  /* u16[99]: the attack without a weapon, by level */
#define wait_added_by_speed              VER(0xCC2E31u, 0xCC2D5Bu)  /* u8[128]: what is added to a wait: 16 speeds for each battle speed */
#define enemy_figure_records             VER(0xCC4700u, 0xCC4800u)  /* u8[5888]: figures of each kind of enemy, 23 bytes each */
#define enemy_loot_records               VER(0xCC5E00u, 0xCC6000u)  /* u8[1792]: what each kind leaves, 7 bytes: experience, money, item left, item to steal, technique points */
#define enemy_names                      VER(0xCC6500u, 0xCC66FCu)  /* u8[2816]: names of the enemies: 11 letters each */
#define enemy_technique_records          VER(0xCC6FCAu, 0xCC6F01u)  /* u8[2805]: the enemies' techniques, 11 bytes each */
#define enemy_technique_attacks          VER(0xCC7AC9u, 0xCC7A00u)  /* u8[3072]: attacks the enemies' techniques are made of, 12 bytes each */
#define enemy_tech_reach                 VER(0xCC86C9u, 0xCC8600u)  /* u8[512]: by enemy tech: kind of reach and list of areas, 2 bytes */
#define enemy_attack_records             VER(0xCC88CAu, 0xCC8801u)  /* u8[242]: the enemies' plain attacks, 11 bytes each */
#define enemy_plain_attacks              VER(0xCC89C6u, 0xCC8908u)  /* u8[264]: attacks the plain attacks are made of, 12 bytes each */
#define enemy_script_places              VER(0xCC8B08u, 0xCC8A58u)  /* u16[256]: where the script of each kind of enemy begins */
#define tech_part_first_rows             VER(0xCCF383u, 0xCCF398u)  /* u8[3]: the first row of each part the tech list is made in: Japanese version */
#define tech_part_end_rows               VER(0xCCF386u, 0xCCF39Bu)  /* u8[3]: the row each of those parts ends before */
#define tech_part_first_techs            VER(0xCCF389u, 0xCCF39Eu)  /* u8[3]: the first entry of each of those parts */
#define tech_list_starts                 VER(0xCCF38Cu, 0xCCF3A1u)  /* u8[3]: where each member's tech list begins */
#define tech_part_cells                  VER(0xCCF38Fu, 0xCCF3A4u)  /* u16[3]: where in the list's tile map each of those parts begins */
#define tech_record_starts               VER(0xCCF395u, 0xCCF3AAu)  /* u16[3]: where each member's tech records begin */
#define tech_line_cells                  VER(0xCCF39Bu, 0xCCF3B0u)  /* u16[3]: where each line of the tech window begins in its tile map */
#define tech_record_offsets              VER(0xCCF3A1u, 0xCCF3BCu)  /* u8[21]: places of 21 records of 7 bytes */
#define picture_row_sizes                VER(0xCCF3C2u, 0xCCF3DDu)  /* u8[72]: tiles in a row and rows of the parts of a picture, by its size class */
#define picture_list_sizes               VER(0xCCF40Au, 0xCCF425u)  /* u16[5]: bytes of the list of one picture, by its size class */
#define turn_way                         VER(0xCCF414u, 0xCCF42Fu)  /* u8[32]: by the turn's number: the way back that is closed after it */
#define turn_facing                      VER(0xCCF434u, 0xCCF44Fu)  /* u8[32]: by the turn's number: how the fighter faces */
#define turn_squares                     VER(0xCCF454u, 0xCCF46Fu)  /* u8[32]: for each of the four ways: the square straight on and the two aside */
#define needle_cut_corners               VER(0xCCF474u, 0xCCF48Fu)  /* u8[32]: for each of the four ways: the corners that are cut */
#define hop_way_x                        VER(0xCCF494u, 0xCCF4AFu)  /* u8[256]: way across of each step of a hop, eight steps a hop */
#define speed_dots                       VER(0xCCF4BCu, 0xCCF4D7u)  /* u8[8]: dots of a step for the eight speeds */
#define sprite_x_bit_by_place            VER(0xCCF4C4u, 0xCCF4DFu)  /* u8[4]: high x bit for each of the four sprites in a high table byte */
#define sprite_keep_bits_by_place        VER(0xCCF4CCu, 0xCCF4E7u)  /* u8[4]: the byte's other bits */
#define picture_sprite_counts            VER(0xCCF4FCu, 0xCCF517u)  /* u8[5]: how many sprites a picture has, by its size class */
#define first_place_marks_by_size        VER(0xCCF505u, 0xCCF520u)  /* u8[8]: first value of a place variable by the enemy's size */
#define figure_sprite_counts             VER(0xCCF50Au, 0xCCF525u)  /* u8: how many sprites a figure has by its size kind, every second byte */
#define walk_pause_by_speed              VER(0xCCF544u, 0xCCF55Fu)  /* u8[16]: frames an enemy rests by its step length and period */
#define hop_way_y                        VER(0xCCF594u, 0xCCF5AFu)  /* u8[256]: way down of each step of a hop, eight steps a hop */
#define speed_delays                     VER(0xCCF5BCu, 0xCCF5D7u)  /* u8[8]: frames between two steps for the eight speeds */
#define digit_columns                    VER(0xCCF5C4u, 0xCCF5DFu)  /* u8[16]: by the number of empty places: where the four digits stand */
#define state_mark_delays                VER(0xCCF5FDu, 0xCCF618u)  /* u8[7]: frames each picture stays, for the seven marks of a state */
#define member_marker_sprites            VER(0xCCF604u, 0xCCF61Fu)  /* u8[16]: the four sprites of the marker over the active member: place, tile and marks */
#define character_strikes_near           VER(0xCCF63Cu, 0xCCF657u)  /* u8[8]: not 0 for the characters who go up to the target to strike */
#define field_middle_squares             VER(0xCCF644u, 0xCCF65Fu)  /* u8[16]: one row of the battle field with its two edges */
#define path_map_offsets                 VER(0xCCF67Cu, 0xCCF697u)  /* u16[11]: where each fighter's path map begins */
#define field_edge_squares               VER(0xCCF694u, 0xCCF6AFu)  /* u8[48]: rows of the battle field that are all edge */
#define state_mark_sprites               VER(0xCCF6D4u, 0xCCF6EFu)  /* u8[128]: sprites of the marks for a battler's state: place, tile and attributes of each picture */
#define glow_colour_places               VER(0xCCF754u, 0xCCF76Fu)  /* u16[11]: where the colours of each state's glow begin */
#define state_figure_colours             VER(0xCCF77Bu, 0xCCF796u)  /* u16[2]: two colours a member's figure takes in one of its states */
#define state_looks                      VER(0xCCF77Fu, 0xCCF79Au)  /* u8[65]: which state shows how: the byte it is in, its bits, the way it shows, the pose; $80 or more ends it */
#define layout_offsets                   VER(0xCCF7C0u, 0xCCF7DBu)  /* u16[48]: where each layout of the effect sprites begins */
#define layout_cells                     VER(0xCCF820u, 0xCCF83Bu)  /* u8[8]: places of eight sprites in a row or column */
#define number_set_offsets               VER(0xCCF829u, 0xCCF844u)  /* u8[8]: where the numbers of each of six hits begin */
#define enemy_frame_places               VER(0xCCF82Fu, 0xCCF84Au)  /* u8[8]: where each enemy's 8 pictures and times begin */
#define name_row_offsets                 VER(0xCCF837u, 0xCCF852u)  /* u8[7]: offset of each name in the tile rows */
#define name_letter_offsets              VER(0xCCF83Fu, 0xCCF85Au)  /* u8[7]: offset of each name in the letters */
#define character_name_offsets           VER(0xCCF846u, 0xCCF861u)  /* u8[8]: offset of each character's name in the save data */
#define figure_tile_places               VER(0xCCF84Du, 0xCCF868u)  /* u16[23]: where each figure's sprite tiles are, counted from number 12 */
#define battler_record_places            VER(0xCCF8EDu, 0xCCF908u)  /* u16[11]: where each battler's record begins */
#define digit_tiles                      VER(0xCCF903u, 0xCCF91Eu)  /* u8[10]: the tiles of the digits 0 to 9 */
#define panel_digit_tiles                VER(0xCCF90Du, 0xCCF928u)  /* u8[10]: the tiles of the digits 0 to 9 for a number of four digits */
#define figure_offset_places             VER(0xCCF917u, 0xCCF932u)  /* u16[11]: where each figure's sprite offsets begin */
#define battler_pointer_places           VER(0xCCF92Du, 0xCCF948u)  /* u8[11]: where each battler's 24-bit pointers begin */
#define enemy_record_offsets             VER(0xCCF939u, 0xCCF954u)  /* u8[8]: offset of each enemy's record */
#define figure_build_places              VER(0xCCF941u, 0xCCF95Cu)  /* u16[11]: where in work RAM each figure's tiles are built */
#define figure_set_first_source          VER(0xCCF957u, 0xCCF972u)  /* u16[4]: the four sets of figure tiles: where the first piece is */
#define figure_set_second_source         VER(0xCCF95Fu, 0xCCF97Au)  /* u16[4]: where the second piece is */
#define figure_set_first_vram            VER(0xCCF967u, 0xCCF982u)  /* u16[4]: the first piece's place in video RAM */
#define figure_set_second_vram           VER(0xCCF96Fu, 0xCCF98Au)  /* u16[4]: the second piece's place in video RAM */
#define figure_set_first_size            VER(0xCCF977u, 0xCCF992u)  /* u16[4]: bytes of the first piece */
#define figure_set_second_size           VER(0xCCF97Fu, 0xCCF99Au)  /* u16[4]: bytes of the second piece or 0 */
#define picture_upper_buffer_table       VER(0xCCF987u, 0xCCF9A2u)  /* u16[11]: first value of the upper picture buffers */
#define picture_lower_buffer_table       VER(0xCCF99Du, 0xCCF9B8u)  /* u16[11]: first value of the lower picture buffers */
#define picture_upper_vram_table         VER(0xCCF9B3u, 0xCCF9CEu)  /* u16[11]: first value of the upper rows' places in video RAM */
#define picture_lower_vram_table         VER(0xCCF9C9u, 0xCCF9E4u)  /* u16[11]: first value of the lower rows' places in video RAM */
#define picture_upper_size_table         VER(0xCCF9DFu, 0xCCF9FAu)  /* u16[5]: bytes of the upper row by size class */
#define picture_lower_size_table         VER(0xCCF9E9u, 0xCCFA04u)  /* u16[5]: bytes of the lower row by size class */
#define member_bits                      VER(0xCCF9FBu, 0xCCFA16u)  /* u8[8]: a bit for each character, the first the highest */
#define name_cells_with_gauge            VER(0xCCFA23u, 0xCCFA3Eu)  /* u16[3]: where the members' names are written with the first way of showing gauges */
#define name_cells                       VER(0xCCFA29u, 0xCCFA44u)  /* u16[3]: where the members' names are written otherwise */
#define hit_point_cells                  VER(0xCCFA2Fu, 0xCCFA4Au)  /* u16[3]: where the members' hit points are written without a gauge */
#define hit_point_cells_with_gauge       VER(0xCCFA35u, 0xCCFA50u)  /* u16[3]: the same with the first way of showing gauges */
#define hit_point_cells_with_frame       VER(0xCCFA3Bu, 0xCCFA56u)  /* u16[3]: the same with the second way */
#define command_window_text              VER(0xCCFA41u, 0xCCFA5Cu)  /* u8[42]: the words of the command window */
#define command_window_combo_text        VER(0xCCFA6Bu, 0xCCFA86u)  /* u8[42]: the same with the word for combined techs */
#define tech_window_side                 VER(0xCCFA95u, 0xCCFAB0u)  /* u8[72]: the right side of the tech window */
#define command_hand_cells               VER(0xCCFADDu, 0xCCFAF8u)  /* u16[3]: where the hand stands for each command */
#define tech_hand_cells                  VER(0xCCFAE3u, 0xCCFAFEu)  /* u16[3]: where the hand stands for each line of the tech window */
#define item_hand_cells                  VER(0xCCFAE9u, 0xCCFB0Au)  /* u16[3]: where the hand stands for each line of the item window */
#define member_order_starts              VER(0xCCFAF0u, 0xCCFB17u)  /* u8[3]: where each member's order begins */
#define battler_sprite_tiles             VER(0xCCFAF3u, 0xCCFB1Au)  /* u8[88]: tile and marks of the four sprites of each battler */
#define tech_headings                    VER(0xCCFB4Bu, 0xCCFB72u)  /* u8[36]: the headings for double and triple techs */
#define small_squares                    VER(0xCCFB6Fu, 0xCCFB92u)  /* u8[16]: the squares of 0 to 15 */
#define point_shares                     VER(0xCCFB7Fu, 0xCCFBA2u)  /* u8[14]: pairs of shares in eighths for a point between two */
#define sprite_near_masks                VER(0xCCFB8Du, 0xCCFBB0u)  /* u8[4]: take the high position bit of one of the first four sprites away */
#define enemy_move_kinds                 VER(0xCCFB91u, 0xCCFBB4u)  /* u8[26]: which part of its animation an enemy shows for each way of moving */
#define enemy_move_routines              VER(0xCCFBABu, 0xCCFBCEu)  /* u8[26]: by the way of moving: which routine moves the enemy */
#define gauge_style_by_setting           VER(0xCCFBC5u, 0xCCFBE8u)  /* u8[3]: the kind of time gauge for each setting */
#define other_members                    VER(0xCCFBC8u, 0xCCFBEBu)  /* u8[6]: for each member the two others */
#define enemy_time_fifths                VER(0xCCFBCEu, 0xCCFBF1u)  /* u8[80]: a fifth of each time, for the enemies' animation */
#define character_record_places          VER(0xCCFC1Eu, 0xCCFC41u)  /* u16[7]: where each character's record begins */
#define enemy_animation_bank             0xCD0000u  /* u8[4]: what whole addresses in the bank are counted from: the enemies' animation scripts and the lists of colours */
#define message_times                    0xCD019Du  /* u8[8]: frames a message stays, by the player's setting */
#define effect_map_places                0xCD05FFu  /* u16[4]: where in video RAM a tile map can go */
#define empty_word                       0xCD06B2u  /* u8[2]: a 0 to fill the message band with */
#define tile_plane_masks                 0xCD1300u  /* u16[4]: masks for the bit planes a tile keeps */
#define sprite_set_addresses             0xCD1308u  /* u16[6]: where in video memory each sprite tile set goes */
#define path_circle_sizes                0xCD1C5Bu  /* u16[4]: two pairs of sizes for a layer that goes in a circle */
#define saved_triangle_offsets           0xCD26B0u  /* u16[8]: offsets of the eight places for saved triangles */
#define colour_change_offsets            0xCD2A42u  /* u8[8]: offsets of the records for colour changes, from the last to the first */
#define line_table_places                0xCD38AAu  /* u16[4]: where the line table of each frame and window lies */
#define full_brightness_in_effects       0xCD3FFFu  /* u8: 0: full screen effects show half the brightness */
#define attack_scripts_near              0xCD4000u  /* u8[7]: script of each character's attack on somebody he walks up to */
#define attack_scripts_far               0xCD4007u  /* u8[7]: script of each character's attack from where he stands */
#define critical_scripts                 0xCD400Eu  /* u8[7]: script of each character's critical hit */
#define weapon_looks                     0xCD4015u  /* u8[1425]: for 95 weapons three times five numbers: pictures and layouts and colours and frames */
#define party_tech_looks                 0xCD45A6u  /* u8[896]: for 128 techs: script and pictures and layouts and colours and frames and layer effect */
#define enemy_attack_looks               0xCD4926u  /* u8[1536]: for 256 kinds of enemy: script and look of the first attack */
#define enemy_second_attack_looks        0xCD4F26u  /* u8[1536]: the same for the second attack */
#define enemy_tech_looks                 0xCD5526u  /* u8[1792]: for 256 enemy techs: script and look and layer effect */
#define item_looks                       0xCD5C26u  /* u8[672]: for 96 items: script and look and layer effect */
#define attack_script_pointers           0xCD5EC6u  /* u16[21]: scripts of the characters' attacks */
#define party_tech_script_pointers       0xCD5EF0u  /* u16[128]: scripts of the party's techs */
#define enemy_attack_script_pointers     0xCD5FF0u  /* u16[256]: scripts of the enemies' attacks */
#define enemy_tech_script_pointers       0xCD61F0u  /* u16[256]: scripts of the enemies' techs */
#define item_script_pointers             0xCD63F0u  /* u16[96]: scripts of the items */
#define weapon_frame_pointers            0xCD64B0u  /* u16[95]: lists of frames for the weapons */
#define party_tech_frame_pointers        0xCD656Eu  /* u16[128]: lists of frames for the party's techs and items */
#define enemy_frame_pointers             0xCD666Eu  /* u16[256]: lists of frames for the enemies' acts */
#define weapon_colour_list_pointers      0xCD686Eu  /* u16[95]: lists of colours for the weapons */
#define party_tech_colour_list_pointers  0xCD692Cu  /* u16[128]: lists of colours for the party's techs */
#define enemy_colour_list_pointers       0xCD6A2Cu  /* u16[256]: lists of colours for the enemies' acts */
#define item_colour_list_pointers        0xCD6C2Cu  /* u16[96]: lists of colours for the items */
#define weapon_colour_sets               0xCD6CECu  /* u8[96]: colour set of each weapon */
#define weapon_first_sounds              0xCD6D4Cu  /* u8[96]: first sound of each weapon */
#define weapon_second_sounds             0xCD6DACu  /* u8[96]: second sound of each weapon */
#define party_animation_bank             0xCE0000u  /* u8[4]: the party's animation scripts and the lists of frames: at its beginning the pointers of the common pieces */
#define glow_colours                     0xCE0100u  /* u16[128]: colours of the members' glows */
#define dissolve_colour_change           VER(0xCEEFE0u, 0xCEEFA4u)  /* u8[10]: the colour change that goes with a dissolve */
#define dissolve_steps                   VER(0xCEEFEAu, 0xCEEFAEu)  /* u8[8]: distances between the points that vanish */
#define effect_tile_places               VER(0xCEEFF2u, 0xCEEFB6u)  /* u16[4]: where in video RAM the four tile sets go */
#define scene_fade_kinds                 VER(0xCEEFFAu, 0xCEEFBEu)  /* u8[4]: kind of the scene's fade */
#define scene_fades_out                  VER(0xCEEFFEu, 0xCEEFC2u)  /* u8[8]: fades that darken the scene; 16 bytes for each case */
#define scene_fades_back                 VER(0xCEF006u, 0xCEEFCAu)  /* u8[56]: fades that bring its colours back */
#define battle_bit_masks                 VER(0xCEF03Eu, 0xCEF002u)  /* u8[8]: the bits 0 to 7, as the battle's drawing has them once more */
#define map_columns                      VER(0xCEF046u, 0xCEF00Au)  /* u8[32]: offset of each column in a tile map's row, from left and from right */
#define flash_background                 VER(0xCEF0E6u, 0xCEF0AAu)  /* u8[64]: last eight bytes of the background's flash by its kind; 16 bytes a kind */
#define flash_sprites                    VER(0xCEF0EEu, 0xCEF0B2u)  /* u8[56]: last eight bytes of the sprites' flash by its kind; 16 bytes a kind */
#define flash_colour_ranges              VER(0xCEF126u, 0xCEF0EAu)  /* u8[32]: first colour and number of colours of a flash: two bytes for each of the two records */
#define flash_paces                      VER(0xCEF146u, 0xCEF10Au)  /* u8[16]: pace of a flash for each of the two records */
#define dissolve_picture_sizes           VER(0xCEF156u, 0xCEF11Au)  /* u16[8]: bytes of a picture by size class */
#define dissolve_picture_places          VER(0xCEF166u, 0xCEF12Au)  /* u16[11]: where each battler's picture lies in work RAM */
#define dissolve_picture_vram            VER(0xCEF17Cu, 0xCEF140u)  /* u16[11]: where it goes in video RAM */
#define dissolve_picture_pieces          VER(0xCEF192u, 0xCEF156u)  /* u16[24]: offset and tiles of the two pieces, by size class */
#define dissolve_masks                   VER(0xCEF1C2u, 0xCEF186u)  /* u16[8]: masks that clear one column of a tile's row */
#define fall_curve                       VER(0xCEF1D2u, 0xCEF196u)  /* s8[124]: steps of a fall or a bounce, frame by frame */
#define layout_record_places             VER(0xCEF24Eu, 0xCEF212u)  /* u16[32]: where each screen layout has its record */
#define screen_edge_points               VER(0xCEF28Eu, 0xCEF252u)  /* u16[256]: 256 points round the edge of the screen, across and down */
#define sine_sizes                       VER(0xCEF48Eu, 0xCEF452u)  /* u8[256]: a sine without its sign, 256 to the circle */
#define layout_records                   VER(0xCEF58Eu, 0xCEF552u)  /* u16[9]: places of a layout's nine line tables; records of ten words */
#define layout_scene_table               VER(0xCEF5A0u, 0xCEF564u)  /* u16: tenth word of a record: the second background's table for the last battle */
#define effect_tile_graphics             0xCF0000u  /* u8[57344]: tiles of the screen effects: 16 bytes each */
#define sprite_set_plane_fields          0xCFE000u  /* u16[256]: for each sprite tile set: which planes its four groups take */
#define effect_tile_colour_bits          0xCFE200u  /* u8[256]: a bit for each tile of the effects: takes the second colours */
#define test_plain_switch                0xCFFFFDu  /* u8: 0 in the game: not 0 would make every action a plain one */
#define test_second_script_switch        0xCFFFFEu  /* u8: 0 in the game: not 0 would show the second set of every script */
#define test_critical_switch             0xCFFFFFu  /* u8: 0 in the game: not 0 would make every action a critical hit */
#define effect_sprite_graphics           0xD00000u  /* u8[57344]: tiles of the effects' sprites, 16 bytes each */
#define scene_maps                       0xD0E000u  /* u24[32]: the packed tile maps of the last battle's pictures */
#define scene_palettes                   0xD0FA00u  /* u16[240]: palettes of the last battle's pictures */
#define scene_colour_sets                0xD0FBE2u  /* u16[126]: the sets of fourteen running colours */
#define scene_other_palettes             0xD0FD00u  /* u16[48]: palettes of the last battle's other picture */
#define weapon_layout_pointers           0xD10000u  /* u16[48]: packed sprite layouts for the weapons */
#define effect_layout_pointers           0xD10060u  /* u16[256]: packed sprite layouts for techs and items and the enemies' acts */
#define window_colours_a                 0xD138F2u  /* u8[6]: three colours for the sixth background palette half */
#define window_colours_b                 0xD138FAu  /* u8[6]: three colours for the seventh */
#define effect_tiles_whole               0xD13900u  /* u8[2048]: 64 sprite tiles every battle needs */
#define small_colour_sets                0xD14100u  /* u8[768]: sets of 3 colours */
#define large_colour_sets                0xD14400u  /* u8[1792]: sets of 7 colours */
#define weapon_colours                   0xD14B00u  /* u8[384]: sets of 3 colours by weapon */
#define effect_tiles_two_planes          0xD14C80u  /* u8[256]: 16 sprite tiles of two planes */
#define window_colour_source             0xD14D80u  /* u8[16]: colours for the windows */
#define fighter_colour_sets              0xD14D90u  /* u8[768]: sets of twelve colours a fighter takes on in an effect */
#define single_sprite_records            0xD150A2u  /* u8[96]: tile and attributes of sixteen single sprites: six bytes apart */
#define lower_window_map_source          0xD15800u  /* u8[384]: first tile map of the lower window */
#define pointer_colours                  0xD15980u  /* u16[62]: colours the pointer runs through */
#define command_window_frame             0xD159FCu  /* u8[84]: tile map of the frame of a command window */
#define tech_window_frame                0xD15A50u  /* u8[384]: tile map of the lower window with the frame of the techs */
#define item_window_frame                0xD15BD0u  /* u8[384]: tile map of the lower window with the frame of the items */
#define panel_window_map_source          0xD15D50u  /* u8[192]: first tile map of the panel */
#define number_bounce_steps              0xD15E10u  /* u8[57]: heights of the damage numbers' bounce, for a battler with its shadow off or on */
#define number_bounce_steps_other        0xD15E49u  /* u8[57]: heights of the damage numbers' other bounce */
#define panel_tiles_lower                0xD15E82u  /* u8[64]: four tiles of two planes for the panel */
#define panel_tiles_upper                0xD15EC2u  /* u8[64]: four more of them */
#define empty_tiles                      0xD15F02u  /* u8[64]: empty tiles */
#define fallen_pictures                  0xD15F42u  /* u8[28]: picture of a fallen member by character and the way he faces */
#define effect_colour_table              0xD16002u  /* u8[574]: colours of the screen effects, 8 bytes a set */
#define effect_table                     0xD16240u  /* u8[556]: for each screen effect: two scripts and two colour sets */
#define screen_script_addresses          0xD1646Cu  /* u16[148]: where each screen script begins */
#define effect_records                   0xD1A233u  /* u16[417]: three words for each screen effect: tile sets, tile maps, frames */
#define packed_map_pointers              0xD1A575u  /* u16[512]: where each packed tile map lies */
#define scene_colour_set_places          0xD1E9EFu  /* u16[9]: where each set of running colours begins */
#define scene_start_first                0xD1EA21u  /* u8[14]: where in the set the first palette begins, by the step */
#define scene_start_second               0xD1EA2Fu  /* u8[14]: where in the set the second palette begins, by the step */
#define scene_start_third                0xD1EA3Du  /* u8[14]: where in the set the third palette begins, by the step */
#define triangle_models                  0xD1EC5Fu  /* u8[112]: corners of models in space, four bytes each: across, down, depth */
#define scene_palette_places             0xD1ECCFu  /* u16[6]: where each picture's palettes begin */
#define scene_sheets                     0xD1ECDBu  /* u8[24]: four sheets of tiles for each picture, $FF for none */
#define message_sounds                   0xD1EE99u  /* u8[64]: sound that goes with a battle message, $FF for none */
#define shake_way_frames                 0xD1F69Cu  /* u8[8]: frames between two new ways of a shake */
#define shake_strength_frames            0xD1F6A4u  /* u8[8]: frames between two changes of its strength */
#define shake_layers_across              0xD1F6ACu  /* u8[4]: which layers shake sideways */
#define shake_layers_down                0xD1F6B0u  /* u8[4]: which layers shake up and down */
#define object_tiles_bank_1              0xD20000u  /* u8[32]: first of the four banks with tiles of objects; its first tile is empty and is copied to clear others */
#define object_tiles_bank_2              0xD30000u  /* u8[32]: second of the four banks with tiles of objects */
#define object_tiles_bank_3              0xD40000u  /* u8[32]: third of the four banks with tiles of objects */
#define object_tiles_bank_4              0xD50000u  /* u8[32]: last of the four banks with tiles of objects */
#define text_common_words                VER(0xDEFA00u, 0xF6A610u)  /* u16[128]: addresses of the common words in texts */
#define special_enemy_table              0xE1DE00u  /* u16[20]: pairs: enemy kind and what it asks of the battle's pictures */
#define enemy_named_by_figure            0xE1DE80u  /* u8[256]: not 0: the help line gets $FF for this enemy instead of its place */
#define pose_data                        0xE40000u  /* u8[8192]: times and pictures of the poses of all bodies */
#define figure_tiles_table               0xE42000u  /* u24[256]: where the tiles of each body lie */
#define figure_layouts_table             0xE42300u  /* u24[256]: where the layouts of tiles each body's poses are made of lie */
#define figure_movements_table           0xE42600u  /* u16[256]: where each body's animations begin: which pose at each step */
#define figure_durations_table           0xE42800u  /* u16[256]: where the times of those steps begin */
#define character_looks                  0xE4F000u  /* u8[35]: what the seven characters look like: tiles, poses, colours, animations, size */
#define person_looks                     0xE4F023u  /* u8[1280]: what the people and things look like: tiles, poses, colours, animations, size */
#define enemy_kind_records               0xE4F600u  /* u8[2560]: body and size and marks of each kind of enemy: 10 bytes each */
#define figure_tiles_list                0xE4FFE0u  /* u16: where the list of tiles is; the addresses of the other lists follow */
#define figure_layouts_list              0xE4FFE2u  /* u16: where the list of layouts is */
#define figure_movements_list            0xE4FFE4u  /* u16: where the list of movements is */
#define figure_durations_list            0xE4FFE6u  /* u16: where the list of durations is */
#define figure_colours_list              0xE4FFE8u  /* u16: where the list of colours is */
#define map_exit_records                 0xE50000u  /* u8: the exits: 512 offsets of each place's first, then records of 7 bytes: column */
#define exit_record_row                  0xE50001u  /* u8: row */
#define exit_record_size                 0xE50002u  /* u8: length less 1; bit 7: downwards */
#define exit_record_place                0xE50003u  /* u8: low byte of the place it leads to */
#define exit_record_facing               0xE50004u  /* u8: bit 0: the place's ninth bit; bits 1 to 4: facing; bit 7 */
#define exit_record_to_column            0xE50005u  /* u8: the column it leads to */
#define exit_record_to_row               0xE50006u  /* u8: the row */
#define break_trap_mark                  0xEBCDEFu  /* u8: a byte read over and over when the game has run into a software break */
#define chest_positions                  0xF50000u  /* u16: the chests: column and row, 4 bytes each; before them where each place's begin */
#define chest_contents                   0xF50002u  /* u16: the chests: item or money */
#define place_chest_offsets              0xF5F000u  /* u16[513]: where each place's treasures begin */
#define place_records                    0xF60000u  /* u8: a record of 14 bytes for each place: its song first; also what the pictures of moving colours in the bank are counted from */
#define place_tile_set_number            0xF60001u  /* u8: place records: number of the set of tiles; the low 6 bits also choose the moving tiles */
#define place_layer_3_set_number         0xF60002u  /* u8: place records: number of the set of tiles of layer 3; $FF: none */
#define place_colours_number             0xF60003u  /* u8: place records: number of the set of colours, which also chooses the script of moving colours */
#define place_record_layout              0xF60004u  /* u16: in a place's record: number of its tile layout */
#define place_script_number              0xF60008u  /* u16: place records: number of the event script */
#define place_limit_left                 0xF6000Au  /* u8: place records: first tile column that may be seen; bit 7: the whole of layer 1 */
#define place_limit_top                  0xF6000Bu  /* u8: place records: first tile row that may be seen */
#define place_limit_right                0xF6000Cu  /* u8: place records: last tile column that may be seen */
#define place_limit_bottom               0xF6000Du  /* u8: place records: last tile row that may be seen */
#define map_layout_pointers              0xF61E00u  /* u24: where each packed tile layout is, three bytes each */
#define tile_set_addresses               0xF62100u  /* u16: where the packed tile sets are, 3 bytes each */
#define tile_set_banks                   0xF62102u  /* u8: the bank of each */
#define layer_3_set_addresses            0xF621C0u  /* u16: where the packed tile sets of the third layer are, 3 bytes each */
#define layer_3_set_banks                0xF621C2u  /* u8: the bank of each */
#define packed_sheet_addresses           0xF62220u  /* u24[256]: where the packed sheets of background tiles are, 3 bytes each */
#define packed_sheet_banks               0xF62222u  /* u8: the bank of each */
#define place_colour_sets                0xF624C0u  /* u8[210]: sets of colours for places: seven palettes of 15 colours each */
#define scripts_address                  VER(0xFCF9F0u, 0xF6A000u)  /* u16: 3-byte pointers to the packed event scripts: the address */
#define scripts_bank                     VER(0xFCF9F2u, 0xF6A002u)  /* u8: 3-byte pointers to the packed event scripts: the bank */
#define extra_layer_3_tiles              0xFD0000u  /* u8: packed set of tiles that a script can put in place of layer 3's; also what whole addresses in the bank are counted from */
#define staff_names                      0xFDA000u  /* u8: the text of the credits; a slash ends a line */
#define fighter_record_places            0xFDA80Bu  /* u16[11]: where each fighter's record is */
#define member_order_places              0xFDA849u  /* u16[3]: where each member's order is */
#define member_tech_list_places          0xFDA84Fu  /* u16[3]: where each member's list of techs is */
#define character_tech_ranges            0xFDA89Du  /* u8[8]: by character: his first tech, the next one's ends it */
#define fixed_order_places               0xFDB957u  /* u16: where the ready orders of each numbered battle are */
#define show_party_lists                 0xFDB99Cu  /* u16[8]: where the party's hit and magic points for each show lie */
#define script_action_lengths            0xFDBA4Au  /* u8[23]: how many bytes each action of the scripts takes */
#define battle_random_numbers            0xFDBA61u  /* u8[256]: the battle's table of random numbers */
#define tunnel_window_sizes              0xFDDD96u  /* u8[31]: the round window's radius in each frame while it grows */
#define tunnel_star_sprites              0xFDDDB5u  /* u8[64]: the sixteen sprites of the star */
#define tunnel_flicker_levels            0xFDDDF5u  /* u8[32]: the brightness that the flickering flight goes round */
#define tunnel_dot_bits                  0xFDED79u  /* u8[8]: the bit of each of a line's eight dots */
#define tunnel_dot_masks                 0xFDED81u  /* u8[8]: all bits but that one */
#define tunnel_ground_reds               0xFDF001u  /* u16[64]: the red added to each of the ground's 64 colours */
#define tunnel_ground_blues              0xFDF081u  /* u16[64]: the blue of each of the ground's 64 colours */
#define tunnel_star_blues                0xFDF101u  /* u16[16]: the star's 16 steps of blue */
#define tunnel_tint_shades               0xFDF181u  /* u16[32]: how strong the tint is on 32 colours of the ground's waves */
#define moving_tile_script_offsets       0xFDF290u  /* u16[64]: for each set of tiles where its script of moving tiles begins */
#define moving_tile_scripts              0xFDF310u  /* u8[1719]: the scripts of moving tiles */
#define moving_colour_script_offsets     0xFDF9C7u  /* u16[88]: for each script of moving colours where it begins */
#define moving_colour_scripts            0xFDFA77u  /* u8[1390]: the scripts of moving colours */
#define scene_data_table                 0xFE0000u  /* u24[73]: addresses of the scenes' packed data; the second is the scene program's */
#define menu_data                        0xFF0000u  /* u8: start of the bank with the menus' data */
#define battle_font                      0xFF8C60u  /* u8[4096]: font and window tiles */
#define window_pointer_tiles             0xFF9260u  /* u8[64]: four small tiles that lie before the dialogue's letters */
#define window_palette_a                 0xFF9C68u  /* u8[8]: four colours of the windows */
#define window_palette_b                 0xFF9C70u  /* u8[8]: four more of them */
#define small_sprite_1_upper             0xFF9CF0u  /* u8[64]: tiles of the first small sprite, upper half */
#define small_sprite_1_lower             0xFF9D30u  /* u8[64]: tiles of the first small sprite, lower half */
#define small_sprite_2_upper             0xFF9D70u  /* u8[64]: tiles of the second small sprite, upper half */
#define small_sprite_2_lower             0xFF9DB0u  /* u8[64]: tiles of the second small sprite, lower half */
#define panel_colours                    0xFF9E0Au  /* u8[6]: three colours of the panel */
#define window_design_colours            0xFFB212u  /* u8[16]: colours of the eight window designs, 16 bytes each, without their first */
#define item_kind_words                  0xFFB310u  /* u16[256]: where the word for each item's kind is */
#define window_command_lengths           VER(0xFFBD18u, 0xFFBB3Cu)  /* u16[11]: length of each window command, less one */
#define choice_picture_tiles             VER(0xFFBD5Eu, 0xFFBB82u)  /* u8[22]: tiles of the pictures of the six choices, four bytes a sprite */
#define menu_texts                       VER(0xFFC457u, 0xFFC2A0u)  /* u16[64]: where each of the menus' fixed texts is */
#define name_letters                     VER(0xFFC9ACu, 0xFFC7D6u)  /* u8[192]: the letters of the table for a name; in the Japanese version two pages of 96 */
#define small_digits                     VER(0xFFCAFCu, 0xFFC996u)  /* u8[160]: the ten digits as the shop's numbers are made of them, 16 bytes each */
#define number_colours                   VER(0xFFCB9Cu, 0xFFCA36u)  /* u8[8]: colours of the numbers that jump up */
#define face_first_tiles                 VER(0xFFCE70u, 0xFFCCCAu)  /* u8[8]: first tile of each character's face */
#define face_colours                     VER(0xFFCE78u, 0xFFCCD2u)  /* u16[7]: where the colours of each character's face are */
#define element_tiles                    VER(0xFFCE88u, 0xFFCCE2u)  /* u16[5]: first tile of each picture of magic */
#define element_colours                  VER(0xFFCE92u, 0xFFCCECu)  /* u16[5]: where its colours are */
#define number_heights                   VER(0xFFCEBAu, 0xFFCD14u)  /* u8[74]: heights of the jumping numbers, a list for each kind */
#define item_general_tables              VER(0xFFCF0Eu, 0xFFCD68u)  /* u16[5]: where the table with price and users of each class is */
#define item_general_lengths             VER(0xFFCF18u, 0xFFCD72u)  /* u8[5]: how long its entries are */
#define item_effect_tables               VER(0xFFCF1Du, 0xFFCD77u)  /* u16[5]: where the table with the effects of each class is */
#define item_effect_lengths              VER(0xFFCF27u, 0xFFCD81u)  /* u8[5]: how long its entries are */
#define ability_numbers_base             VER(0xFFCF2Bu, 0xFFCD85u)  /* u8: the abilities in the order of the bits, counted from 1 */
#define ability_numbers                  VER(0xFFCF2Cu, 0xFFCD86u)  /* u8[7]: the abilities in the order of the bits of an extra */
#define ability_limits_base              VER(0xFFCF32u, 0xFFCD8Cu)  /* u8: the most each can be, counted from 1 */
#define number_limits                    VER(0xFFCF33u, 0xFFCD8Du)  /* u8[8]: from which value on two marks are written instead of a number */
#define chapter_story_starts             VER(0xFFD024u, 0xFFCE1Au)  /* u8[26]: how far the story has come when each chapter begins */
#define place_eras                       VER(0xFFD296u, 0xFFCF90u)  /* u8[256]: the era of each place, half a byte for one */
#define button_letter_tiles              VER(0xFFD554u, 0xFFD208u)  /* u16[7]: the tile with the letter of each button */
#define setting_picture_tiles            VER(0xFFD562u, 0xFFD216u)  /* u16[12]: first of the four tiles with the picture of each line of the settings */
#define save_band_tiles                  VER(0xFFF6F2u, 0xFFEF26u)  /* u16[6]: first tile of each band of the picture behind the save screen */
#define save_wave_table                  VER(0xFFF759u, 0xFFEF8Du)  /* u16[64]: a sine wave for the picture behind the save screen */
#define untaught_tech_limits             VER(0xFFF951u, 0xFFF185u)  /* u8[7]: how many techniques each character learns before he is taught magic */
#define bit_masks_high_first             VER(0xFFF9BBu, 0xFFF1EFu)  /* u8[9]: the bit of each character or technique, bit 7 first */
#define gear_places                      VER(0xFFFBCFu, 0xFFF403u)  /* u8[4]: where in a character's record his four pieces of gear are */
#define save_slot_addresses              VER(0xFFFBE1u, 0xFFF415u)  /* u16[3]: where each save slot begins */
#define name_screen_light                VER(0xFFFC57u, 0xFFF48Bu)  /* u8[16]: the light added or taken away from line to line on the screen for a name */
#endif
