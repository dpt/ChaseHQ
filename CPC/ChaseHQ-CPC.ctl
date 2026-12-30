> $0300 ; ChaseHQ-CPC.ctl
> $0300 ; This is a SkoolKit control file that disassembles the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $0300 ;
> $0300 ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $0300 ;
> $0300 ; MEMORY MAP
> $0300 ; ----------
> $0300 ; $0000..$02FF Unused by the game (firmware workspace while loading)
> $0300 ; $0300..$5307 Game code, with tables and messages between routines
> $0300 ; $5308..$59AA Tables, definitions and small bitmaps
> $0300 ; $59AB..$79AA Per-stage data, or the end screen
> $0300 ; $7A00..$7EFF Road drawing buffers
> $0300 ; $7F00..$7FFF Workspace and stack
> $0300 ; $8000..$BFFF Screen buffer 1
> $0300 ; $C000..$FFFF Screen buffer 2
> $0300 ;
> $0300 ; The display uses $600 bytes of each $800 byte block of screen. The $200 bytes left at the end of each block hold tables and graphics.
> $0300 ;
> $0300 ; 128K MEMORY MAP
> $0300 ; ---------------
> $0300 ; Bank 4 Speech samples
> $0300 ; Bank 5 Stages 1 and 2
> $0300 ; Bank 6 Stages 3 and 4
> $0300 ; Bank 7 Stage 5 and the end screen
> $0300 ;
> $0300 ; NOTES
> $0300 ; -----
> $0300 ; This is taken from a disc release compacted by Nich Campbell. The disc loading code at $0C52, and the way the files are packed, are not Ocean's work.
> $0300 ; The image disassembled is memory as it stands when the start-up code jumps to $0300 on a 128K machine. scripts/extract.py builds it.
> $0300 ; Labels and comments were carried over from the ZX Spectrum disassembly wherever the code was found to match, then extended by hand.
> $0300 ; Strings are ASCII with termination indicated by the top bit being set.
> $0300 ; The game supports English and French.
> $0300 ; There are no masks for sprites: a table at $8700 turns ink zero into transparency.
> $0300 ;
> $0300 ; TODO
> $0300 ; ----
> $0300 ; Search for "Not yet identified" and "Not yet traced".
c $0300 Game entry point
D $0300 The start-up code at #R$BA79 jumps here once everything is in place. Resets the score, credits and stage number then falls through to #R$031E.
@ $0300 label=bootstrap
@ $0300 start
@ $0300 org
C $0306,4 Reset overtake_bonus_bcd
N $030A Clear score_bcd and retry_count.
@ $030F label=bs_clear_loop
N $0313 Reset wanted_stage_number and credits.
C $0313,2 wanted_stage_number = 1
C $0315,4 credits = 2
c $031E Run the game
D $031E Used by the routines at #R$0300, #R$0324 and #R$0F8E.
D $031E Silences the audio and unflips the panel faces, then falls through to the main loop.
@ $031E label=run_game
c $0324 Main loop
@ $0324 label=main_loop
C $0324,3 Call load_stage
C $0327,7 Jump to #R$0339 if we're not on the end screen (stage 6)
@ $032E label=ml_run_end_screen
N $032E Run the end screen.
C $032E,3 Call the end screen animation routine
C $0331,5 Reset (wanted) stage to 1
@ $0339 label=ml_not_credits
N $0339 Run the main game loop.
C $0339,3 Call run_pregame_screen
C $033C,3 Load address of stage_set_up_data
C $033F,3 Call set_up_stage
C $0342,10 Cycle start_speech_cycle 3,2,1 then repeat
@ $034B label=ml_store_start_speech
N $034C Choose the startup speech sample.
C $034C,7 start_speech = (#REGa << 2) OR 2  -- The number of leading zeroes are used to encode a delay
C $0353,4 Test 128K mode flag
C $035C,3 Load address of start_stage_chatter
C $035F,3 Call start_chatter if not in 128K mode (priority $FF)
@ $0362 label=ml_loop
C $0362,3 Call drive_sfx
C $0365,3 Call keyscan
C $0368,3 Call check_time_up
C $036B,3 Call check_user_input
C $036E,3 Call read_map
C $0371,3 Call handle_perp_caught
C $0374,3 Call move_hero_car
C $0377,3 Call spawn_cars
C $037A,3 Call cycle_counters
C $037D,3 Call play_regular_sfx_hook
@ $03F4 label=ml_not_test_mode
C $03F4,3 Load transition_control
C $03F7,4 Jump to ml_loop if non-zero
N $03FB Play speech when we see a 1-bit shift out of start_speech.
C $03FB,3 Load address of start_speech
C $03FE,2 Shift the counter right
C $0400,2 Jump if no carry
C $0402,1 Load speech sample index
C $0403,2 Zero start_speech
C $0405,3 Call play_speech_hook
C $0408,3 Loop to ml_loop
@ $040B label=ml_check_quit
C $040B,7 Loop to ml_loop if quit_state is zero
N $0412 Quitting the game is in progress.
C $0412,1 Decrement quit_state
C $0413,3 Jump to escape_scene if non-zero
C $0416,5 quit_state = 2
C $041D,3 Call setup_transition
C $0420,3 Loop to ml_loop
b $0423 Escape scene setup data
D $0423 14 bytes of set_up_stage data used by escape_scene. Map data addresses are all a byte earlier than their actual start data.
@ $0423 label=escape_scene_data
W $0423,2,2 road_pos
W $0425,2,2 Set road_curvature_ptr to #R$5955 - 1
W $0427,2,2 Set road_height_ptr to #R$595A - 1
W $0429,2,2 Set road_lanes_ptr to #R$595F - 1
W $042B,2,2 Set road_rightside_ptr to #R$5955 - 1 (note: reuse of road curvature data)
W $042D,2,2 Set road_leftside_ptr to #R$5955 - 1 (note: reuse of road curvature data)
W $042F,2,2 Set road_hazard_ptr to #R$594F - 1
@ $0431 label=escape_scene_perp
N $0431 20 bytes copied to hazards[0]
B $0431,1,1 Hazard used flag (true)
B $0432,8,8 +1 distance (1), +2 to +4 zero, +5 road position ($4C), +6 and +7 zero, +8 collision width
W $043A,2,2 Car LOD
W $043C,2,2 Routine at #R$3564 (it's just a RET). Set to perp_behaviour in other places
W $043E,2,2 Speed
B $0440,5,5 +15 to +19 zero (flags, wobble, lane, target lane, plot mode)
c $0445 Escape scene
D $0445 Used by the routine at #R$0324.
D $0445 This runs the scene shown when the perp has escaped.
D $0445 It silences audio, loads the escape scene data, fixes the camera speed, respawns the perp as hazard 0, inhibits collision detection and starts the "failed" chatter. The loop at #R$0470 then runs the road, hazard and object pipeline until the tunnel has swallowed the perp and the chatter has finished. When the perp reaches distance 5 the three barriers at $16D3, $16E7 and $16FB are activated as a last obstacle.
@ $0445 label=escape_scene
C $0445,3 Call silence_audio_hook
C $0448,3 Load address of escape_scene_data
C $044B,3 Call set_up_stage
C $044E,6 Set speed to $FA [speed of the camera]
C $0465,5 inhibit_collision_detection = $FF  -- Stops #R$3478 from running
C $046A,3 Load address of failed_chatter ("wrong job" / "one more try" / "mediocre driver")
C $046D,3 Call start_chatter (priority $FF)
@ $0470 label=es_loop
N $0470 Print "GAME OVER" once the transition has completed.
C $0470,3 Load address of game_over_message
C $047B,3 Call read_map
C $047E,3 Call build_height_table
C $0481,3 Call scroll_horizon
C $0484,3 Call layout_road
C $0487,3 Call draw_road
C $048A,3 Call layout_objects
C $048D,3 Call prepare_tunnel
C $0490,3 Call spawn_hazards
C $0493,3 Call advance_hazards
C $0496,3 Call draw_scene_objects
C $049C,3 Call drive_chatter
C $049F,3 Call transition
C $04A2,3 Call send_playfield
C $04A5,6 Loop to es_loop unless the tunnel has appeared
N $04AB Tunnel has appeared.
C $04AB,3 reading from tunnel code [15 when tunnel is small, 6 when fills screen]
C $04AE,4 Loop to es_loop if tunnel code value >= 7
C $04B5,4 Jump if it != 5
C $04B9,11 Activate the three barriers
C $04C4,6 Set speed to zero [speed of camera]
C $04D0,6 Loop while chatter_state > 0 => chatter is still happening
C $04D6,5 Return if transition_control is zero
C $04DF,3 Call setup_transition if non-zero
C $04E2,3 Loop
c $04E5 Run the pre-game screen
D $04E5 Used by the routine at #R$0324.
D $04E5 Shows the "CHASE H.Q. MONITORING SYSTEM" screen while Nancy describes the target.
@ $04E5 label=run_pregame_screen
C $04ED,3 Call setup_transition
C $04F0,3 Call set_playfield_attrs
C $04F3,4 Reset the counter in #R$05A0 that reveals the perp's car
C $04F7,1 Set chatter priority to $FF
C $04F8,3 Load Nancy's report for this level
C $04FB,3 Call start_chatter (priority $FF)
@ $04FE label=run_pregame_screen_loop
C $04FE,3 Call draw_pregame
C $0501,3 Call drive_chatter
C $050A,3 Call transition
C $050D,3 Call send_playfield
C $0510,6 Loop to run_pregame_screen_loop while transition_control is non-zero
N $0516 transition_control is now zero.
C $0516,5 Return if chatter_state is idle (zero)
C $051B,4 Jump to rps_start_game if chatter_state is stopping (>= 3)
C $051F,3 Call keyscan
C $0522,4 Loop to run_pregame_screen_loop unless fire was hit
N $0526 Fire was hit.
C $0526,3 Call drive_chatter_stop
C $0529,3 Exit via play_start_noise (will RET for us)
@ $052C label=rps_start_game
N $052E Only reached by the JR NC at #R$051D, so carry is always clear and the conditional CALL always runs.
C $052E,3 If no carry (A was >= 3) call setup_transition
C $0531,2 Loop to run_pregame_screen_loop
c $053A Animate the signal meters
D $053A Used by the routine at #R$04E5.
@ $053A label=animate_meters
N $053A Update the first meter.
C $053A,3 Generate a random byte
C $053D,1 Set flags
C $053E,2 Self modified counter
N $0540 Use sign of the random value to enlarge or reduce the apparent meter level.
C $0540,3 Jump to enlarge case if random value is positive
C $0543,2 Decrement counter -- SUB, not DEC A, because JR NC below tests the carry flag DEC A wouldn't set
C $0545,2 Jump if >= 0
C $0547,2 Increment counter -- ADD mirrors the SUB above for symmetry; INC A would work equally well since carry isn't tested here
C $0549,4 Jump if < 8
C $054D,1 Decrement counter (max out at 7)
C $054E,3 Self modify counter in #R$053E
C $0554,3 Call am_set_attrs
N $0557 Update the second meter. Essentially duplicates the above code.
C $0557,3 Generate a random byte
C $055A,1 Set flags
C $055B,2 Self modified counter
N $055D Use sign of the random value to enlarge or reduce the apparent meter level.
C $055D,3 Jump to enlarge case if random value is positive
C $0560,2 Decrement counter -- SUB, not DEC A, because JR NC below tests the carry flag DEC A wouldn't set
C $0562,2 Jump if >= 0
C $0564,2 Increment counter -- ADD mirrors the SUB above for symmetry; INC A would work equally well since carry isn't tested here
C $0566,4 Jump if < 8
C $056A,1 Decrement counter (max out at 7)
C $056B,3 Self modify counter in #R$055B
@ $058C label=am_set_right_attrs
C $058C,3 A = 7 - A
C $058F,1 Return if zero
C $0590,1 Copy counter to loop counter
c $05A0 Reveals the perp's car on the pre-game screen
D $05A0 Used by the routine at #R$04E5.
D $05A0 Each call raises the reveal height by one row, capping at 50, then plots the perp's car with that height as a clip limit so that fewer rows show early on. The counter lives in the LD A,n operand at $05A7.
@ $05A0 label=reveal_perp_car
C $05A0,6 Return if wanted_stage_number is 5 (the perp's car is hidden on the pre-game screen for that stage)
N $05A6 The perp's car is revealed from the bottom-up.
C $05A6,2 Load height counter (self modified)
C $05A8,1 Increment it
C $05A9,5 Max height is 50
@ $05AE label=rpc_height_max_ok
C $05AE,3 Update height counter
C $05B1,3 Load address of perp's car LOD
C $05B4,3 Read lod.width_bytes
C $05B7,3 Read lod.height
C $05BA,4 If height counter < lod.height #REGb = height counter
@ $05BE label=rpc_height_lod_ok
C $05BE,5 Load address of bitmap data
C $05C3,1 Set #REGde to stride of bitmap data in bytes (#REGd is zero here)
C $05C4,1 Bank for plot_sprite entry
b $05CB Pre-game screen message
@ $05CB label=monitoring_message
c $05E9 Draw the pre-game screen
D $05E9 Used by the routine at #R$04E5.
@ $05E9 label=draw_pregame
c $067B Draw a horizontal line on the pre-game screen
D $067B Used by the routine at #R$05E9.
@ $067B label=draw_pregame_hline
c $0688 Draw a vertical line on the pre-game screen
D $0688 Used by the routine at #R$05E9.
@ $0688 label=draw_pregame_vline
c $068F Attract mode
D $068F Used by the routine at #R$0300.
D $068F Runs the game under the control of #R$08DC while alternating the credits and copyright messages. F1 and F2 select English or French. Escape redefines the keys.
@ $068F label=attract_mode
C $0692,3 Call set_up_stage
C $0695,4 Reset credits/copyright message blinker to show credits
C $0699,6 Set speed to 400
N $06F0 Blink "PRESS GEAR TO PLAY".
C $06F0,2 A = <initially $F0, self modified>
C $06F2,1 Rotate
C $06F3,3 Self modify above
C $06F6,2 If carry set the hide the final message
C $070B,6 Jump if transition_control > 0
N $0711 Alternate between credits and copyright messages.
C $0711,7 Blinking on/off self modified pattern
C $0718,3 #REGhl -> credits_messages
C $071B,2 Skip next LD HL based on blink above
C $071D,3 #REGhl -> copyright_messages
C $0720,3 Call setup_overlay_messages
b $0738 Attract mode messages
@ $0738 label=title_message
W $0738,2,2 Screen position (offset into either screen buffer)
T $073A,8,7:n1 "CHASE HQ"
@ $0742 label=press_gear_message
W $0742,2,2 Screen position (offset into either screen buffer)
T $0744,18,17:n1 "PRESS GEAR TO PLAY"
@ $0756 label=redefine_message
W $0756,2,2 Screen position (offset into either screen buffer)
T $0758,20,19:n1 "ESC TO REDEFINE KEYS"
@ $076C label=credits_messages
B $076C,1,1 Frame delay before the first message
B $076D,1,1 Frame delay before the next message
B $076E,1,1 Style (single height)
W $076F,2,2 Screen position (offset into either screen buffer)
T $0771,20,19:n1 "PROGRAM      JOBBEEE"
B $0785,1,1 Frame delay before the next message
B $0786,1,1 Style (single height)
W $0787,2,2 Screen position (offset into either screen buffer)
T $0789,20,19:n1 "GRAPHICS        BILL"
B $079D,1,1 Frame delay before the next message
B $079E,1,1 Style (single height)
W $079F,2,2 Screen position (offset into either screen buffer)
T $07A1,23,22:n1 "F1-ENGLISH  F2-FRANCAIS"
B $07B8,1,1 Frame delay before the next message
B $07B9,1,1 End of messages
@ $07BA label=copyright_messages
B $07BA,1,1 Frame delay before the first message
B $07BB,1,1 Frame delay before the next message
B $07BC,1,1 Style (single height)
W $07BD,2,2 Screen position (offset into either screen buffer)
T $07BF,21,20:n1 "C 1989 OCEAN SOFTWARE"
B $07D4,1,1 Frame delay before the next message
B $07D5,1,1 Style (single height)
W $07D6,2,2 Screen position (offset into either screen buffer)
T $07D8,24,23:n1 "C 1988 TAITO CORPORATION"
B $07F0,1,1 Frame delay before the next message
B $07F1,1,1 Style (single height)
W $07F2,2,2 Screen position (offset into either screen buffer)
T $07F4,19,18:n1 "ALL RIGHTS RESERVED"
B $0807,1,1 Frame delay before the next message
B $0808,1,1 End of messages
b $0809 Redefine keys prompts
@ $0809 label=redefine_messages
W $0809,2,2 Screen position (offset into either screen buffer)
T $080B,13,12:n1 "REDEFINE KEYS"
W $0818,2,2 Screen position (offset into either screen buffer)
T $081A,18,17:n1 "PRESS A KEY FOR..."
@ $082C label=key_names
W $082C,2,2 Screen position (offset into either screen buffer)
T $082E,4,3:n1 "GEAR"
W $0832,2,2 Screen position (offset into either screen buffer)
T $0834,10,9:n1 "ACCELERATE"
W $083E,2,2 Screen position (offset into either screen buffer)
T $0840,5,4:n1 "BRAKE"
W $0845,2,2 Screen position (offset into either screen buffer)
T $0847,4,3:n1 "LEFT"
W $084B,2,2 Screen position (offset into either screen buffer)
T $084D,5,4:n1 "RIGHT"
W $0852,2,2 Screen position (offset into either screen buffer)
T $0854,5,4:n1 "PAUSE"
W $0859,2,2 Screen position (offset into either screen buffer)
T $085B,5,4:n1 "TURBO"
b $0860 Test mode message
@ $0860 label=test_mode_message
W $0860,2,2 Screen position (offset into either screen buffer)
T $0862,4,3:n1 "TEST"
b $0866 Secret key combination
D $0866 Redefining the keys to exactly these seven keys toggles test mode. See #R$0872.
@ $0866 label=secret_keys
B $0866,7,7 Key numbers
g $086D Redefine keys state
@ $086D label=key_name_ptr
W $086D,2,2 Address of the current key name
W $086F,2,2 Address of the next key name
@ $0871 label=redefine_index
B $0871,1,1 Key being redefined (0 when idle)
c $0872 Redefine the keys
D $0872 Used by the routine at #R$068F.
D $0872 Prompts for each of the seven key actions in turn, one key per call. A key that is already in use is rejected. If the finished set matches #R$0866 then test mode is toggled.
@ $0872 label=redefine_keys
c $08DC CPU driver for attract mode
D $08DC Used by the routine at #R$068F.
D $08DC This runs the game loop while driving the car.
D $08DC The steering comes from the road position alone: right when it is at or above $0105, left when it is below $00F5, straight between the two. A gear change is requested whenever the gear does not match the speed. What follows is a cut-down frame tick — no user input, no scoring, no chatter, no helicopter and no smash bar.
@ $08DC label=drive_attract_demo
C $08DC,3 Get road position
N $08DF If we're on the left, go right.
C $08DF,7 Subtract centre-left edge. Carry flag will be set if we're on the right hand side of it
C $08E6,2 Set input ACCELERATE + RIGHT
C $08E8,2 Jump to cd_check_speed if we're on the left
N $08EA If we're on the right, go left.
C $08EA,5 Subtract centre-right edge. Carry flag will be set if we're on the right hand side of it
C $08EF,2 Set input ACCELERATE + LEFT
C $08F1,2 Jump to cd_check_speed if we're on the right
N $08F3 Otherwise we're in the centre zone.
C $08F3,2 Set input ACCELERATE
@ $08F5 label=cd_check_speed
C $08F5,1 Move input into #REGc for the moment
C $08F6,8 Calculate (speed - 150)
C $08FE,3 Load gear
C $0901,2 Set gear to low if speed < 150, otherwise high
C $0905,2 Set input GEAR
@ $0907 label=cd_set_input
C $0907,4 Set user input
C $090B,3 Call read_map
C $090E,3 Call spawn_cars
C $0911,3 Call cycle_counters
C $0914,3 Call build_height_table
C $0917,3 Call scroll_horizon
C $091A,3 Call layout_road
C $091D,3 Call draw_road
C $0920,3 Call layout_objects
c $0938 Starts a sound effect
D $0938 Used by the routines at #R$0324, #R$0949, #R$1FF0, #R$2C94, #R$2E8E, #R$3124, #R$33A7, #R$37DE and #R$3A8D.
D $0938 The request is accepted when no effect is currently playing (priority zero) or when the incoming priority is at least as high as the current one. A lower number means higher precedence, so 1 outranks everything.
R $0938 I:C Priority. Lower priority effects will take precedence.
@ $0938 label=start_sfx
C $0938,6 If current effect's priority is zero then assign
C $093E,2 Return if current effect's priority is lower than request
@ $0940 label=ss_assign
C $0940,4 Store sfx_index
C $0944,4 Store sfx_priority
C $0948,1 Return
c $0949 Drives sound effects
D $0949 Used by the routine at #R$0324.
@ $0949 label=drive_sfx
C $0949,6 Jump if tunnel_sfx
N $094F If trigger_right_hand_passed_object_sfx or trigger_left_hand_passed_object_sfx is set then play effect 7 ("tit").
C $094F,3 Load trigger_right_hand_passed_object_sfx
C $0952,3 Load address of trigger_left_hand_passed_object_sfx
C $0955,1 OR together vars and set flags
C $0956,3 Effect 7 (tit), Priority 4
C $0959,3 Call start_sfx if non-zero
C $0962,5 If sfx_index == 0 return
C $0967,3 #REGe = sfx_index * 4 -- stride of table
C $096A,4 sfx_index = 0
C $096E,3 sfx_priority = 0
C $0971,1 Make #REGde full offset
C $0972,3 #REGhl -> Base of table, but 4 bytes earlier
C $0975,1 Point at array element
C $0976,4 Load argument value into #REGde (note: big endian!)
C $097A,4 Load address of routine into #REGhl
b $097F Sound effect jump table
D $097F Indexed by sfx_index, counting from one. The two bytes are loaded into DE.
@ $097F label=sfx_jump_table
B $097F,2,2 Sound effect 1: parameters
W $0981,2,2 Routine
B $0983,2,2 Sound effect 2: parameters
W $0985,2,2 Routine
B $0987,2,2 Sound effect 3: parameters
W $0989,2,2 Routine
B $098B,2,2 Sound effect 4: parameters
W $098D,2,2 Routine
B $098F,2,2 Sound effect 5: parameters
W $0991,2,2 Routine
B $0993,2,2 Sound effect 6: parameters
W $0995,2,2 Routine
B $0997,2,2 Sound effect 7: parameters
W $0999,2,2 Routine
B $099B,2,2 Sound effect 8: parameters
W $099D,2,2 Routine
B $099F,2,2 Sound effect 9: parameters
W $09A1,2,2 Routine
c $09A3 Bit-sampled sound effect
@ $09A3 label=sfx_sampled
b $09BD Sound effect sample data
@ $09BD label=sfx_sample_data
B $09BD,93,8
c $0A1A Thud sound effect
@ $0A1A label=sfx_thud
c $0A20 Thud loop
@ $0A20 label=sfx_thud_loop
C $0A24,4 Delay/hold for #REGd iterations
@ $0A25 label=sfx_thud_delay
N $0A28 DJNZ jumps back to repeat the OUT with the same #REGa. Rewriting the port is harmless and keeps every pass the same length, so #REGb counts units of hold time.
C $0A28,2 Loop for #REGb iterations
C $0A2C,1 Advance to next effect data byte
C $0A2D,3 Loop until out of effect data
b $0A31 Thud sound effect data
@ $0A31 label=sfx_thud_data
B $0A31,32,8
c $0A51 Write the volume of AY channel A
D $0A51 Used by the routines at #R$0A20, #R$0A72 and #R$0A9B.
@ $0A51 label=ay_set_channel_a_volume
c $0A72 Cornering sound effect
@ $0A72 label=sfx_cornering
C $0A72,7 Toggle static flag
C $0A79,1 Return if flag became non-zero
@ $0A7A label=sfx_cornering_loop_outer
C $0A7A,1 Set inner loop counter
@ $0A7B label=sfx_cornering_loop_inner
C $0A7B,3 Generate a random byte
C $0A7E,2 Isolate bit 4
C $0A80,2 If zero goto sfx_cornering_continue
N $0A82 Delay for (24 - #REGd) iterations.
@ $0A86 label=sfx_cornering_delay1
N $0A88 Set both EAR (bit 4) and MIC (bit 3). MIC adds slightly to the speaker level on real hardware, so this pulse is a little louder than EAR alone.
@ $0A94 label=sfx_cornering_continue
C $0A94,3 Loop while inner loop counter > 0
C $0A97,3 Loop while duty factor > 0
C $0A9A,1 Return
c $0A9B "Bip" or "Bow" sound effect
D $0A9B Used by the routines at #R$068F and #R$0872.
@ $0A9B label=sfx_bipbow
C $0A9D,3 Inner loop counter. H is decremented and restored from L each loop.
@ $0AA0 label=sfx_bipbow_loop
N $0AA0 Delay for #REGd iterations.
C $0AA3,1 Restore #REGd
N $0AA4 Delay for (24 - #REGc) iterations.
C $0AB6,3 Loop while inner loop counter > 0
C $0AB9,1 Restore #REGh
C $0ABA,3 Loop while outer loop counter > 0
C $0ABD,1 Return
c $0ABE Silence the audio
D $0ABE Used by the routines at #R$031E, #R$0324, #R$0445, #R$0B75, #R$155D and #R$15B8.
D $0ABE Turns every channel off in the mixer shadow then falls through to #R$0AC3.
@ $0ABE label=silence_audio
c $0AC3 Write the AY register shadows to the sound chip
D $0AC3 Used by the routine at #R$0949.
D $0AC3 Sends the twelve shadow bytes from $1743 to AY registers 11 down to 0 via the PPI.
@ $0AC3 label=write_audio_registers
c $0AE9 Play the engine sound effect
D $0AE9 Used by the routine at #R$0B2D.
D $0AE9 This takes the current speed, halves it, then complements it, then quarters it (or eighths it if in high gear). It's then added to a base value to produce a divisor suitable for poking into the AY chip. If we're in a tunnel then an even lower base value is used. AY Channel C is used.
D $0AE9 Lives at $0AE9 when relocated. Used by the routine at #R$0B2D.
@ $0AE9 label=engine_sfx_from_speed
C $0AE9,3 Load speed into #REGhl
C $0AEC,2 Move bottom bit of #REGh to carry
N $0AEE #REGh is now zero since speed can never exceed 511.
C $0AEE,1 Get speed low byte
C $0AEF,1 Halve speed, shifting carry in as MSB
N $0AF0 This is now part of the pitch divisor that we'll set later.
C $0AF0,1 Invert the divisor (and the pitch)
C $0AF1,1 Widen to #REGhl
C $0AF2,6 Jump if in low gear
N $0AF8 We're in high gear.
C $0AF8,4 Double divisor in #REGhl to lower the pitch
@ $0AFC label=esfs_low_gear
C $0AFC,8 Quadruple divisor in #REGhl to lower the pitch more
C $0B04,3 Read tunnel_sfx
C $0B07,1 Set flags
C $0B0D,2 Jump if tunnel_sfx was zero (not in tunnel)
N $0B0F We're in the tunnel.
@ $0B14 label=esfs_tone_chosen
C $0B14,1 Add speed divisor to base divisor
C $0B15,3 Set Channel C pitch divisor (12-bit combined, fine and coarse registers)
C $0B18,3 Set Channel C volume
C $0B1B,8 Set mixer to enable Tone C
C $0B23,1 Return
c $0B24 Set up turbo sound effect
D $0B24 Used by the routine at #R$155D.
@ $0B24 label=setup_turbo_sfx
N $0B24 Note that this sets a 5-bit field to 60. The playing routine below uses this value to set the channel C pitch too.
C $0B24,2 Initial noise pitch value
C $0B26,3 Set the AY noise pitch soft copy; register 6 is five bits wide, so the chip sees 60 AND 31 = 28
C $0B29,3 Set turbo_sfx_noise_pitch to 60
C $0B2C,1 Return
c $0B2D Play turbo sound effect
D $0B2D Used by the routine at #R$0949.
D $0B2D Called once a frame. When turbo_sfx_noise_pitch is zero the turbo is not sounding and control passes straight to #R$0AE9; when it is 1 the routine returns without touching the AY. Otherwise the noise pitch soft copy at $1749 is decremented in place and echoed, plus 10, into the channel C pitch, with tone and noise C enabled at volume 13 -- a burst that descends in pitch as the counter falls. When it reaches zero pts_stop disables tone and noise C, clears turbo_sfx_noise_pitch and leaves through #R$0AE9 so that the engine takes the channel back.
@ $0B2D label=play_engine_or_turbo_sfx
C $0B2D,6 Jump to #R$0AE9 if turbo_sfx_noise_pitch is zero
C $0B33,1 Decrement noise pitch
C $0B34,1 Return if zero
C $0B35,3 Load address of AY noise pitch register soft copy
C $0B38,1 Decrement in-place
C $0B39,2 Jump to pts_stop if zero
C $0B3B,1 Load noise pitch register soft copy
C $0B3C,2 Increment by 10
C $0B3E,3 Widen result to #REGhl
C $0B41,3 Set Channel C pitch (both fine and coarse)
C $0B44,8 Set mixer to enable Tone C and Noise C
C $0B51,1 Return
@ $0B52 label=pts_stop
C $0B52,8 Set mixer to disable Tone C and Noise C
C $0B5A,4 Clear turbo_sfx_noise_pitch
b $0B61 Speech sample table
D $0B61 Lengths and addresses of the five samples in the speech bank.
@ $0B61 label=speech_table
W $0B61,2,2 Length
W $0B63,2,2 Address
W $0B65,2,2 Length
W $0B67,2,2 Address
W $0B69,2,2 Length
W $0B6B,2,2 Address
W $0B6D,2,2 Length
W $0B6F,2,2 Address
W $0B71,2,2 Length
W $0B73,2,2 Address
c $0B75 Play a speech sample
D $0B75 Used by the routines at #R$0324 and #R$1FF0.
D $0B75 Only the 128K game has speech. Pages in the speech bank at $4000 and plays 4-bit samples through the volume registers of AY channels A and B.
R $0B75 A Speech sample number (1..5)
@ $0B75 label=play_speech
C $0B83,1 Unbank input index
C $0B84,9 Compute address of speech_samples_table[#REGa] (accounting for relocation and being 1-indexed)
C $0B8D,4 Load length into #REGde and advance #REGhl
C $0B91,4 Load address into #REGhl
@ $0B95 label=plsp_1
N $0B95 There are two samples per byte so we iterate here.
C $0B95,2 Set nibble counter to 2
C $0B97,1 Read a byte of sample data
C $0B98,4 Use high nibble first
@ $0B9C label=plsp_2
C $0B9C,2 Isolate next sample
C $0BD7,1 Bank
N $0BD8 Delay for 19 DJNZ's.
@ $0BDA label=plsp_delay
C $0BDC,1 Load next sample (same byte, but next nibble)
C $0BDD,1 Decrement nibble counter
C $0BDE,2 Loop to plsp_2
C $0BE0,1 Advance to next byte of sample data
C $0BE1,1 Decrement sample data counter
C $0BE2,5 Loop to plsp_1 while sample data remains
c $0BED Load a stage from an extra RAM bank
D $0BED Used by the routine at #R$0C40.
D $0BED 128K only. Copies the 8K stage from its bank to $59AB by way of the back buffer.
@ $0BED label=load_stage_from_bank
b $0C34 Stage bank table
D $0C34 Where the 128K game keeps each stage.
@ $0C34 label=stage_bank_table
B $0C34,2,2 Stage 1: Gate Array bank selector, address high byte
B $0C36,2,2 Stage 2: Gate Array bank selector, address high byte
B $0C38,2,2 Stage 3: Gate Array bank selector, address high byte
B $0C3A,2,2 Stage 4: Gate Array bank selector, address high byte
B $0C3C,2,2 Stage 5: Gate Array bank selector, address high byte
B $0C3E,2,2 End screen: Gate Array bank selector, address high byte
c $0C40 Load a stage
D $0C40 Used by the routine at #R$0324.
D $0C40 Returns at once if the wanted stage is already in memory. The 128K game copies the stage from RAM; the 64K game loads it from disc.
@ $0C40 label=load_stage
C $0C40,3 Load wanted_stage_number
C $0C43,3 Point #REGhl at current_stage_number
C $0C46,2 Exit if they match
C $0C48,1 Set current_stage_number to wanted_stage_number
c $0C52 Load a stage from disc
D $0C52 64K only. This is the work of the disc release, not Ocean. It reinstates enough of the firmware to read CHASEHQn.BIN, saving and restoring the memory that this overwrites.
@ $0C52 label=load_stage_from_disc
c $0D4C Set the palette
D $0D4C Used by the routine at #R$0C52.
R $0D4C HL Address of 16 Gate Array colour bytes
@ $0D4C label=set_palette
b $0D5C Stage filename
D $0D5C The digit is patched with the stage number.
@ $0D5C label=stage_filename
T $0D5C,12
b $0D68 Black palette
@ $0D68 label=black_palette
B $0D68,16,8 Hides the screen while the disc loader borrows it
b $0D78 Game palette
@ $0D78 label=game_palette
B $0D78,16,8 Gate Array colour bytes
g $0D88 Disc loader workspace
@ $0D88 label=loader_workspace
W $0D88,2,2 Saved stack pointer
W $0D8A,2,2 Saved interrupt vector
b $0D8C Unidentified bytes
D $0D8C Not reached by the game. Belongs with the disc loader.
c $0DCD Show the back buffer
D $0DCD Used by the routines at #R$0324, #R$0445, #R$04E5, #R$068F, #R$15B8 and #R$BA79.
D $0DCD Waits for vertical sync, points the CRTC at the buffer that was just drawn, flips $1645 to the other buffer and then patches that address into every drawing routine that needs it.
@ $0DCD label=send_playfield
b $0E1C Operands patched with the back buffer address
D $0E1C #R$0DCD writes the high byte of the current back buffer to all sixteen addresses.
@ $0E1C label=back_buffer_patches
W $0E1C,32,2
b $0E3C Operands patched with a value per buffer
D $0E3C Records of an address then a two byte value for each buffer.
@ $0E3C label=back_buffer_patches_2
W $0E3C,2,2 Address to patch
W $0E3E,4,2 Values
W $0E42,2,2 Address to patch
W $0E44,4,2 Values
W $0E48,2,2 Address to patch
W $0E4A,4,2 Values
W $0E4E,2,2 Address to patch
W $0E50,4,2 Values
W $0E54,2,2 Address to patch
W $0E56,4,2 Values
W $0E5A,2,2 Address to patch
W $0E5C,4,2 Values
W $0E60,2,2 Address to patch
W $0E62,4,2 Values
W $0E66,2,2 Address to patch
W $0E68,4,2 Values
c $0E6C Clear the playfield in both buffers
D $0E6C Used by the routines at #R$04E5 and #R$15B8.
@ $0E6C label=clear_playfield
g $0E89 Input state and key bindings
@ $0E89 label=user_input
B $0E89,1,1 Current input
B $0E8B,5,5 Fixed keys
@ $0E90 label=key_bindings
B $0E90,5,5 Redefinable keys
B $0E95,3,3 Turbo, pause and quit keys
c $0E98 Scan the keyboard and joystick
D $0E98 Used by the routines at #R$0324, #R$04E5, #R$068F and #R$155D.
@ $0E98 label=keyscan
c $0ECB Test eight keys
D $0ECB Used by the routine at #R$0E98.
@ $0ECB label=test_keys
c $0EDC Cancel opposing directions
D $0EDC Used by the routine at #R$0E98.
@ $0EDC label=cancel_opposing
C $0EF3,1 Return
c $0EF4 Test a single key
D $0EF4 Used by the routines at #R$0324, #R$068F, #R$0872 and #R$0ECB.
D $0EF4 Returns with the Z flag set if the key is pressed.
R $0EF4 A Key number (0..79)
@ $0EF4 label=test_key
c $0F14 Read the keyboard matrix
D $0F14 Used by the routine at #R$0E98.
@ $0F14 label=scan_matrix
g $0F4B Keyboard matrix
@ $0F4B label=key_matrix
B $0F4B,10,10 One byte per matrix line
c $0F55 Swap the faces on the panel
D $0F55 Used by the routine at #R$3C47.
D $0F55 Exchanges the panel graphics with a mirrored copy.
@ $0F55 label=swap_panel_faces
c $0F8E Handle perp caught
D $0F8E Used by the routine at #R$0324.
D $0F8E This handles slowing cars down to a stop when the perp has been caught. It also calculates and displays the bonus score.
D $0F8E It is a state machine over perp_caught_phase, advancing at most one phase per frame:
D $0F8E 0 - not in the catch sequence; returns at once.
D $0F8E 1 - steers the perp to x=35 and closes on the hero car. When they are close enough both stop and the phase advances.
D $0F8E 2 - moves the hero car up and to the left so that it pulls in front of the perp, nudging fast_counter to keep the road scrolling. Advances once the car has reached its final position.
D $0F8E 3 - waits four frames, then shows the arrest overlay.
D $0F8E 4 - works out the stage bonus (stage number * 100,000, or a tenth of that on a retry) and the time-remaining bonus, formats them into the score messages and shows the score overlay.
D $0F8E 5 - starts a forward fade.
D $0F8E 6 - silences audio, increments wanted_stage_number and drops the return address so that control resumes at #R$0324 for the next stage.
@ $0F8E label=handle_perp_caught
C $0F8E,5 Return if perp_caught_phase is zero
C $0F93,4 Jump to #R$10B9 if it's currently one
C $0F97,3 Jump to #R$0FBC if it's currently two
C $0F9A,3 Jump to #R$0FF0 if it's currently three
C $0F9D,3 Jump to #R$100C if it's currently four
N $0FA0 Otherwise it's five or six.
C $0FA0,1 Bank
C $0FA1,5 Return if transition_control != 0
C $0FA6,1 Unbank
C $0FA7,3 Jump to #R$0FB2 if perp_caught_phase is currently five
N $0FAA Otherwise all of the perp caught phases are complete and we can move on to the next stage.
C $0FAA,1 Throw away the return address. This causes the remainder of main_loop to be bypassed
C $0FAB,4 Increment wanted_stage_number
@ $0FB2 label=hpc_phase5
C $0FB2,5 perp_caught_phase = 6
C $0FB9,3 Exit via setup_transition
@ $0FBC label=hpc_phase2
N $0FBC This phase moves the car upwards and makes it pull to the left so that it appears to pull in in front of the perp's car.
C $0FBC,3 Fetch car_y
C $0FBF,4 Jump to #R$0FE6 if car_y >= 16
N $0FC3 Move the car up and left.
C $0FC3,5 car_y += 4
C $0FC8,7 HL = road_pos + 12  -- move the car left by 12
C $0FCF,1 Preserve #REGhl
C $0FD0,5 HL -= $126 to test whether the car has reached road_pos $126
C $0FD5,1 Restore #REGhl
C $0FD6,2 Jump to #R$0FD9 if #REGhl < $126
N $0FD8 Otherwise the car's in the correct position now.
C $0FD8,1 Move $126 in #REGde to #REGhl
@ $0FD9 label=hpc_set_road_pos
C $0FD9,3 road_pos = #REGhl
N $0FDC Nudge fast_counter to keep the road scrolling while normal speed updates are paused for this cutscene.
C $0FDC,5 A = fast_counter + 32
C $0FE1,1 Return if result > 255
C $0FE2,3 fast_counter = A
C $0FE5,1 Return
@ $0FE6 label=hpc_start_phase_3
C $0FE6,5 perp_caught_phase = 3
C $0FEB,4 Self modify the 'LD A,x' at #R$0FF0 below to load 4
@ $0FF0 label=hpc_phase3
C $0FF0,2 Self modified by #R$0FEC above to the phase-3 counter (loaded with 4)
C $0FF2,1 A--
C $0FF3,3 Self modify 'LD A' at #R$0FF0 to load A
C $0FF6,1 Return if A != 0
C $0FF7,5 perp_caught_phase = 4
C $0FFC,3 Point #REGhl at addrof_arrest_messages
C $1011,5 perp_caught_phase = 5
N $1016 Calculate level clear bonus (<stage number> * 100,000 points for the first try, 10,000 on retries).
C $1016,2 '0' (second digit)
C $1018,4 D = wanted_stage_number
C $101C,2 L = wanted_stage_number + '0'
N $101E Completing the level on the first try awards <stage number> * 100,000 points.
C $101E,6 Jump to hpc_set_score if retry_count is zero
N $1024 Divide bonus by 10 if stage was retried.
C $1024,8 Neutralise the upcoming shift so bonus is divided by 10
C $102C,1 H = L    -- becomes second ASCII digit
C $102D,2 L = ' '  -- first ASCII digit replaced with space
@ $102F label=hpc_set_score
C $102F,3 Set first two digits of the clear bonus to #REGhl, "LH0,000"
N $1032 Set score increment to (<stage number> * 100,000).
C $1032,8 Move wanted_stage_number to first digit
C $103A,2 Zero other digits
C $103C,3 Call increment_score (with D,E,A)
N $103F Calculate time remaining bonus.
C $1042,3 Set A in "TIME BONUS   Ax X 5000" as a temporary location
C $1045,1 Copy time remaining (BCD)
C $1046,6 Extract high digit
C $104C,2 Jump if it's non-zero
@ $104E label=hpc_no_high_digit
N $104E Otherwise write out a space character.
C $104E,3 Put a space character in #REGa'
C $1051,2 Jump to store
@ $1053 label=hpc_have_high_digit
C $1053,1 Multiplier (high digit)
C $1054,2 Make it ASCII
C $1056,1 Bank it
C $1057,3 #REGde = $0500  (this is 50,000 here because we're doing the tens)
@ $105A label=hpc_increment_score_loop_1
C $105A,1 Clear #REGa since increment_score will corrupt it
C $105B,3 Call increment_score (with D,E,A)
C $105E,2 Loop while #REGb > 0
@ $1060 label=hpc_store_time_bonus_high
C $1060,1 Unbank ASCII of high digit
C $1061,3 Store as x in "TIME BONUS   xy X 5000"
C $1064,1 Copy time remaining (BCD)
C $1065,2 Extract low digit
C $1067,2 Jump if zero
@ $1069 label=hpc_have_low_digit
N $1069 Bug: This banks the low digit in #REGa which the LD B,A then expects to be able to use. To fix this transpose the next two instructions. (Credit: Russell Marks)
C $1069,1 Bank low digit
C $106A,1 Multiplier (should be low digit but bugged)
C $106B,3 #REGde = $0050  (this is 5,000 here because we're doing the ones)
@ $106E label=hpc_increment_score_loop_2
C $106E,1 Clear #REGa since increment_score will corrupt it
C $106F,3 Call increment_score (with D,E,A)
C $1072,2 Loop while #REGb > 0
@ $1074 label=hpc_store_time_bonus_low
C $1074,1 Unbank low digit
C $1075,2 Make it ASCII
C $1077,3 Store as y in "TIME BONUS   xy X 5000"
N $107A Display score.
C $107A,3 Iterations = 4; C = 0, the "seen a digit" flag that blanks leading zeros
C $107D,3 Point DE at last digit of score_bcd (big end)
C $1080,3 Point HL at x in "SCORE         x       ", the ten millions digit
@ $1083 label=hpc_score_loop
C $1083,1 Fetch a pair of digits from score_bcd
C $1084,6 Extract the high digit
C $108A,2 Jump if it's non-zero
@ $108C label=hpc_score_zero_high_digit
C $108C,2 Seen a digit yet?
C $108E,2 Jump if so
C $1090,2 Space
C $1092,2 Jump to store
@ $1094 label=hpc_score_have_high_digit
C $1094,2 Set "saw a digit" flag
C $1096,2 Make it ASCII
@ $1098 label=hpc_score_store_high
C $1098,2 Store ASCII high digit
C $109A,3 Extract the low digit
C $109D,2 Jump if it's non-zero
@ $109F label=hpc_score_zero_low_digit
C $109F,2 Seen a digit yet?
C $10A1,2 Jump if so
C $10A3,2 Space
C $10A5,2 Jump to store
@ $10A7 label=hpc_score_have_low_digit
C $10A7,2 Set "saw a digit" flag
C $10A9,2 Make it ASCII
@ $10AB label=hpc_score_store_low
C $10AB,2 Store ASCII low digit
C $10AD,1 Advance (backwards) to next digits of score_bcd
C $10AE,2 Loop hpc_score_loop while #REGb > 0
C $10B0,3 Terminate the string
C $10B3,3 Point at "CLEAR BONUS ..." "TIME BONUS ..." "SCORE ..." messages
C $10B6,3 Call setup_overlay_messages
@ $10B9 label=hpc_move_perp
N $10B9 This is phase 1 of the caught process. Set the perp's horizontal position.
C $10BC,3 Compare it to 35 (left hand side of road)
C $10BF,2 Change by 5
C $10C1,2 Jump if no change required
C $10C3,2 Jump to increase by 5 if pos < 35
C $10C5,2 Otherwise decrease by 5
@ $10C7 label=hpc_change_perp_pos
C $10C7,2 new pos = old pos + delta
@ $10C9 label=hpc_assign_perp_pos
N $10CD Now move the hero car. This section is similar to code in drive_attract_demo.
C $10CD,3 Get road position
N $10D0 If we're on the left, go right.
C $10D7,2 Set input ACCELERATE + RIGHT
C $10D9,2 Jump to #R$10E6 if we're on the left
N $10DB If we're on the right, go left.
C $10E0,2 Set input ACCELERATE + LEFT
C $10E2,2 Jump to #R$10E6 if we're on the right
N $10E4 Otherwise we're in the centre zone.
C $10E4,2 Set input ACCELERATE
@ $10E6 label=hpc_assign_hero_pos
C $10E6,1 Move input into #REGc for the moment
C $10E7,2 Isolate LEFT and RIGHT flags
C $10E9,2 Jump to #R$1111 if either is set
@ $10EB label=hpc_check_distance
N $10EB Not turning. Is the perp within 3 units?
C $10EE,4 Jump if distance >= 3
N $10F2 Count down while we're within distance of the perp.
C $10F2,4 Decrement perp_halt_counter
C $10F6,2 Jump if countdown is non-zero
N $10F8 Countdown hit zero: stop.
C $10F8,7 speed = 0
C $1106,4 Set perp_caught_phase to 2
C $110A,4 Set smoke to 3
C $110E,3 Jump to hpc_set_perp_speed (with #REGde = 0)
@ $1111 label=hpc_perp_too_far_away
N $1111 HL = 350 - (16 - <distance related>) * 20  -- compared to speed later Arrive here if we're turning or the perp is too far away.
C $1114,3 HL = 350  -- compared to speed later
C $1117,4 Jump if distance >= 15
C $111B,3 A = 16 - distance
N $111E Calculate 350 - A * 20.
C $111E,3 DE = 20
C $1121,1 B = A  -- iterations
@ $1122 label=hpc_subtract_loop
C $1122,2 HL -= DE
C $1124,2 Loop while #REGb > 0
@ $1126 label=hpc_perp_far
C $1126,1 Put result in DE
C $1127,3 Load speed
C $112A,1 Preserve speed
C $112B,4 Jump if speed < DE  -- DE is e.g. 350
N $112F Slow down to match the perp. #REGc is a user input here.
C $112F,2 Clear input ACCELERATE
C $1131,7 Jump if HL < 50
C $1138,2 Set input BRAKE
@ $113A label=hpc_set_gear
C $113A,1 Restore speed
C $113B,5 Calculate (speed - 150)
C $1140,3 Load gear
C $1143,2 Set gear to low if speed < 150, otherwise high
C $1147,2 Set input GEAR
@ $1149 label=hpc_assign_user_input
C $1149,4 Set user input
@ $114D label=hpc_check_perp_accel
C $1150,7 Compare it to 70
C $1157,4 Jump to hpc_set_perp_speed if result <= 70, with #REGde = 70
C $115B,6 Otherwise reduce it by 5 with result in #REGde
@ $1161 label=hpc_set_perp_speed
N $1161 This entry point is used by the routine at #R$1166.
C $1165,1 Return
c $1166 Fully smashed
D $1166 Used by the routine at #R$3C6E.
@ $1166 label=fully_smashed
C $1166,5 Start the pull over sequence (perp_caught_phase = 1)
C $116B,4 Show the "stop" hand (hand_flag = 2)
C $116F,5 Set smash_counter to 20. The only caller, #R$3C89, incremented a copy in #REGa and jumped here before storing it, so the counter still reads 19
C $1174,5 Set user input mask to (Quit+Pause) to inhibit player control
C $1179,3 Print the "OK! PULL OVER CREEP!" message
b $118D End of stage bonus/score messages
@ $118D label=score_messages
B $118D,1,1 Frame delay before the first message
B $118E,1,1 Frame delay before the next message
B $118F,1,1 Style (double height)
W $1190,2,2 Screen position (offset into either screen buffer)
T $1192,22,21:n1 "CLEAR BONUS      0,000"
B $11A8,1,1 Frame delay before the next message
B $11A9,1,1 Style (double height)
W $11AA,2,2 Screen position (offset into either screen buffer)
T $11AC,22,21:n1 "TIME BONUS      X 5000"
B $11C2,1,1 Frame delay before the next message
B $11C3,1,1 Style (double height)
W $11C4,2,2 Screen position (offset into either screen buffer)
T $11C6,22,21:n1 "SCORE                 "
B $11DC,1,1 Frame delay before the next message
B $11DD,1,1 End of messages
@ $11DE label=sighting_message
B $11DE,1,1 Frame delay before the first message
B $11DF,1,1 Frame delay before the next message
B $11E0,1,1 Style (single height)
W $11E1,2,2 Screen position (offset into either screen buffer)
T $11E3,26,25:n1 "SIGHTING OF TARGET VEHICLE"
B $11FD,1,1 Frame delay before the next message
B $11FE,1,1 End of messages
@ $11FF label=sighting_message_french
B $11FF,1,1 Frame delay before the first message
B $1200,1,1 Frame delay before the next message
B $1201,1,1 Style (single height)
W $1202,2,2 Screen position (offset into either screen buffer)
T $1204,28,27:n1 "EN VUE DU VEHICULE RECHERCHE"
B $1220,1,1 Frame delay before the next message
B $1221,1,1 End of messages
@ $1222 label=pull_over_message
B $1222,1,1 Frame delay before the first message
B $1223,1,1 Frame delay before the next message
B $1224,1,1 Style (single height)
W $1225,2,2 Screen position (offset into either screen buffer)
T $1227,20,19:n1 "OK! PULL OVER CREEP!"
B $123B,1,1 Frame delay before the next message
B $123C,1,1 End of messages
@ $123D label=pull_over_message_french
B $123D,1,1 Frame delay before the first message
B $123E,1,1 Frame delay before the next message
B $123F,1,1 Style (single height)
W $1240,2,2 Screen position (offset into either screen buffer)
T $1242,21,20:n1 "OK! GARES TOI,TRUAND!"
B $1257,1,1 Frame delay before the next message
B $1258,1,1 End of messages
@ $1259 label=game_over_message
B $1259,1,1 Frame delay before the first message
B $125A,1,1 Frame delay before the next message
B $125B,1,1 Style (double height)
W $125C,2,2 Screen position (offset into either screen buffer)
T $125E,9,8:n1 "GAME OVER"
B $1267,1,1 Frame delay before the next message
B $1268,1,1 End of messages
@ $1269 label=time_up_message
B $1269,1,1 Frame delay before the first message
B $126A,1,1 Frame delay before the next message
B $126B,1,1 Style (double height)
W $126C,2,2 Screen position (offset into either screen buffer)
T $126E,7,6:n1 "TIME UP"
B $1275,1,1 Frame delay before the next message
B $1276,1,1 End of messages
@ $1277 label=continue_messages
B $1277,1,1 Frame delay before the first message
B $1278,1,1 Frame delay before the next message
B $1279,1,1 Style (double height)
W $127A,2,2 Screen position (offset into either screen buffer)
T $127C,8,7:n1 "CONTINUE"
B $1284,1,1 Frame delay before the next message
B $1285,1,1 Style (double height)
W $1286,2,2 Screen position (offset into either screen buffer)
T $1288,12,11:n1 "THIS MISSION"
B $1294,1,1 Frame delay before the next message
B $1295,1,1 Style (single height)
W $1296,2,2 Screen position (offset into either screen buffer)
T $1298,16,15:n1 "PUSH GEAR BUTTON"
B $12A8,1,1 Frame delay before the next message
B $12A9,1,1 Style (single height)
W $12AA,2,2 Screen position (offset into either screen buffer)
T $12AC,22,21:n1 "BEFORE TIMER REACHES 0"
B $12C2,1,1 Frame delay before the next message
B $12C3,1,1 Style (single height)
W $12C4,2,2 Screen position (offset into either screen buffer)
T $12C6,7,6:n1 "TIME 10"
B $12CD,1,1 Frame delay before the next message
B $12CE,1,1 End of messages
c $12CF Drives transitions (the fade between scenes)
D $12CF Used by the routines at #R$0324, #R$0445, #R$04E5 and #R$068F.
@ $12CF label=transition
N $12D8 Otherwise transition_control was 4.
C $12D8,3 A = <self modified> - 1  -- Self modified by #R$1359, and below
C $12DB,3 Self modify above
C $12DE,2 Jump if non-zero
C $12E0,3 transition_control = A
C $12E3,2 Jump to t_draw_frame
@ $12E5 label=t_next_frame
C $12EB,1 Move to next frame
c $1337 Sets up a transition (the fade between scenes)
D $1337 Used by the routines at #R$0324, #R$0445, #R$04E5, #R$0F8E and #R$15B8.
R $1337 I:A $08 or $F8 to animate forwards or backwards respectively.
@ $1337 label=setup_transition
C $1337,1 Set flags from #REGa
C $1338,3 Widen #REGa to #REGbc
C $133E,3 Jump over if #REGa was +ve
C $1341,1 #REGb = $FF to make #REGbc properly negative
C $1342,3 Points to second half of table
@ $1345 label=st_set_offset
C $1345,4 Self modify "LD DE,x" at #R$12E8 to load BC
N $1349 Pick a random entry in the table.
C $1349,5 Get a random number 0..3
C $1358,1 Load first byte from entry
C $1359,3 Self modify "LD A,x" at #R$12D8 to load A
C $135C,4 DE = wordat(++HL)
C $1360,4 Set transition animation start address
C $1366,3 transition_control = A
C $1369,1 Return
c $136A Draw overlay messages
D $136A Used by the routine at #R$12CF.
@ $136A label=draw_overlay_messages
C $136D,2 B = 0 -- self modified by (#R$1380 increments it), (#R$13AE resets it to 1)
@ $136F label=dom_loop
C $136F,2 Decrement the message count and jump to dom_1 to print the next message if any remain
C $1371,2 A = <self modified> frame delay. Self modified by #R$1374, #R$1379, (#R$13A5 sets it)
C $1373,1 A--
C $1374,3 Self modify #R$1371 above
C $1377,1 Return if non-zero
C $1378,1 A = *HL
C $1379,3 Self modify #R$1371 above
C $137C,7 Increment operand of #R$136D, affects TIME UP state if disabled
C $1383,1 B++
@ $1384 label=dom_1
C $1384,2 A = *++HL
C $1386,3 Jump to dom_2 if A is zero
C $1389,3 Call print_message
C $138C,2 Loop to dom_loop
c $1393 Print a message
D $1393 Used by the routines at #R$05E9, #R$068F, #R$0872 and #R$136A.
R $1393 A Style: 1 for single height, otherwise double height
R $1393 HL Address of the byte before the message record
@ $1393 label=print_message
C $1396,4 Load back buffer address into #REGde
c $139F Set up overlay messages
D $139F Used by the routines at #R$0445, #R$068F, #R$0F8E, #R$1166, #R$1FF0 and #R$3C47.
D $139F The message list begins with a frame delay. Each message is then a delay, a style byte, a screen position and a string whose last character has its top bit set. A zero style byte ends the list.
R $139F I:HL Address of a message structure, e.g. credits_messages. [One beginning with a frame delay.]
@ $139F label=setup_overlay_messages
@ $13A1 label=setup_overlay_messages_with_transition
N $13A1 This entry point is used by the routine at #R$0F8E.
C $13A1,3 Set transition_control to #REGa
C $13A4,4 Modify 'LD A,x' @ #R$1371 with frame delay
N $13A8 Set the overlay message structure address.
C $13AC,5 Modify 'LD B,x' @ #R$136D to be 1
C $13B1,1 Return
c $1405 Draw the right edge of a message box
D $1405 Used by the routine at #R$139F.
@ $1405 label=draw_message_right_edge
c $1416 Copy glyph rows (1)
D $1416 Used by the routine at #R$139F.
@ $1416 label=message_glyph_rows_1
c $1424 Copy glyph rows (2)
D $1424 Used by the routine at #R$139F.
@ $1424 label=message_glyph_rows_2
c $144E Draw the left edge of a message box (1)
D $144E Used by the routine at #R$139F.
@ $144E label=message_left_edge_1
c $1460 Draw the left edge of a message box (2)
D $1460 Used by the routine at #R$139F.
@ $1460 label=message_left_edge_2
c $146B Print a single height message
D $146B Used by the routine at #R$139F.
@ $146B label=print_message_single
c $14EE Draw the smash bar
D $14EE Used by the routine at #R$0324.
@ $14EE label=draw_smash_bar
C $14EE,5 Return if the perp has not yet been sighted
C $14F3,6 Return if perp_caught_phase is >= 3 (car has stopped)
c $1542 Move HL up one screen line
D $1542 Used by the routines at #R$0688 and #R$14EE.
@ $1542 label=screen_line_up
b $1553 Smash bar colours
@ $1553 label=smash_bar_colours
B $1553,10,10
c $155D Handle quit, pause or turbo
D $155D Used by the routine at #R$0324.
D $155D Discards the user's input outright during a fade transition (transition_control 4). Otherwise it masks user_input with the stage's input mask and dispatches on the top three bits: quit starts the quit sequence at #R$1590, pause spins until the key is released and then waits for any key before debouncing, and turbo arms 60 ticks of boost and starts the turbo chatter — but only if no boost is running and boosts remain.
@ $155D label=check_user_input
C $155D,3 Load transition_control
C $1560,3 Load address of user_input
C $1567,2 Clear user_input
C $1569,1 Return
C $156A,5 AND user_input with user input mask
C $156F,3 AND with mask for (Quit+Pause+Turbo), return if none
C $1572,3 Quit bit set? Jump to check_user_input_quit_key if so
C $1575,3 Pause bit set? Jump to cui_pause_key if so
N $1578 Turbo was pressed
C $1578,3 Load address of boost timer
C $157B,3 Return if a turbo boost is in effect
C $157E,5 Return if no turbo boosts are left
C $1583,2 Set 60 ticks of boost
C $1585,3 HL -> Random choice of (WHOAAAAA! / GREAT! / ONE MORE TIME.)
C $1588,5 Call start_chatter (priority 2)
C $158D,3 Exit via setup_engine_sfx_hook
@ $1590 label=check_user_input_quit_key
N $1590 This entry point is used by the routine at #R$1FF0.
C $1590,5 If quit_state != 0 then return (quit in progress)
@ $159F label=cui_pause_key
C $159F,3 Call silence_audio_hook
C $15A2,7 Call keyscan while PAUSE is pressed
C $15A9,7 Call keyscan until keys are pressed (ignoring quit)
C $15B0,7 Call keyscan until keys are released (debounce)
C $15B7,1 Return
c $15B8 Sets up the stage
D $15B8 Used by the routines at #R$0324, #R$0445, #R$04E5 and #R$068F.
@ $15B8 label=set_up_stage
C $15B8,1 Preserve data pointer
C $15C8,1 A = 0
N $15C9 Copy 47 bytes of saved game state at #R$1652 to #R$168F.
N $15D4 Zero 208 bytes at $16CC onwards (hazard_1 up to start_speech).
C $15DD,1 Restore data pointer
N $15DE Copy the 14 bytes of set up data passed in to #R$17A0 (road_pos, road_curvature_ptr, etc.)
N $15E3 Disable the helicopter and tunnel drawing calls in draw_scene_objects.
C $15E3,5 $23A9 = NOP (instruction)
C $15E8,2 $23AA = NOP (instruction)
C $15EA,1 $23AB = NOP (instruction)
N $15EB NOP the 6 instruction bytes at $23C8: the helicopter and tunnel drawing calls.
N $15F4 Reset current hazard command.
C $15F4,3 Self modify "LD (HL),x" at #R$4476 to x = 0
N $15F7 Reset car jump counter.
C $15F7,3 Self modify "LD A,x" at #R$37DE to x = 0
N $160F Run the map reader 32 times.
C $160F,2 32 iterations
@ $1611 label=sus_loop
C $1611,1 Preserve BC
C $1612,3 HL = &fast_counter: rm_cycle_buffer_offset starts with INC HL to reach road_buffer_offset
C $1615,3 Call rm_cycle_buffer_offset
C $1618,1 Restore BC
C $1619,2 Loop
N $161B Disallow spawning.
C $161B,4 Clear allow_spawning
g $1644 Game state variables
@ $1644 label=language
B $1644,1,1 0 for English, 1 for French
@ $1645 label=back_buffer
B $1645,1,1 High byte of the current back buffer ($80 or $C0)
@ $1646 label=mode_128k
B $1646,1,1
@ $1647 label=test_mode
B $1647,1,1 Non-zero when test mode is on (see #R$0866)
@ $1648 label=score_bcd
B $1648,4,4 Score digits as BCD (4 bytes / 8 digits, little endian)
@ $164C label=retry_count
B $164C,1,1 0 for first attempt, 1 if second, 2 if final. Used only to cut the level-clear and "Break?" bonuses to a tenth on a retry.
@ $164D label=wanted_stage_number
B $164D,1,1 Stage number we're loading (1..5 or 6 for the end screen)
@ $164E label=current_stage_number
B $164E,1,1 Current stage number
@ $164F label=start_speech_cycle
B $164F,1,1 Used by #R$0342. Starts at 4 and cycles 3, 2, 1 with each restart of the game, varying the speech sample played at stage start
@ $1650 label=overtake_bonus_bcd
B $1650,1,1 Overtake combo bonus counter. BCD. This increases by 2 for each overtake and is reset on a crash.
@ $1651 label=credits
B $1651,1,1 Number of credits remaining (2 for a new game)
@ $1652 label=saved_game_state
N $1652 Data copied to $168F+.
B $1652,1,1 Copied to spawn_accumulator
B $1653,1,1 Copied to idle_timer
B $1654,1,1 Copied to user_input_mask
B $1655,1,1 Copied to turbos
W $1656,2,2 Copied to horizon_level
B $1658,1,1 Copied to perp_halt_counter
B $1659,1,1 Copied to displayed_gear
B $165A,8,8 Copied to score_digits
B $1672,2,2 Copies to time_digits
B $1674,4,4 Copied to distance_digits
B $1678,1,1 Copied to no_objects_counter
W $1679,2,2 Copied to horizon_attribute
B $167B,1,1 Copied to hazards[0].0
B $167C,1,1 Copied to hazards[0].1 (distance low byte)
B $167D,1,1 Copied to hazards[0].2
B $167E,1,1 Copied to hazards[0].3
B $167F,1,1 Copied to hazards[0].4
B $1680,1,1 Copied to hazards[0].5
B $1681,1,1 Copied to hazards[0].6
B $1682,1,1 Copied to hazards[0].7
B $1683,1,1 Copied to hazards[0].8
W $1684,2,2 Copied to hazards[0].9 (car LOD)
W $1686,2,2 Copied to hazards[0].11 (== perp_behaviour)
W $1688,2,2 Copied to hazards[0].13 (horz pos)
B $168A,1,1 Copied to hazards[0].15
B $168B,1,1 Copied to hazards[0].16
B $168C,1,1 Copied to hazards[0].17 (distance high byte)
B $168D,1,1 Copied to hazards[0].18
B $168E,1,1 Copied to hazards[0].19
@ $168F label=spawn_accumulator
N $168F Usually 1. Oscillates 0/1 when the road forks. Adjusts horizontal position of the untaken road.
B $168F,1,1 Used by #R$4211
@ $1690 label=idle_timer
B $1690,1,1 Idle timer. Counts down from 100. Recommences whenever the hero car is stopped. When it hits zero Raymond will say "LET'S GET MOVIN' MAN!" and it will be reset to 100.
@ $1691 label=user_input_mask
B $1691,1,1 User input mask, set to $C0 (Quit+Pause) when perp is fully smashed, or $FF otherwise
@ $1692 label=turbos
B $1692,1,1 Number of turbo boosts remaining (3 for a new game)
@ $1693 label=horizon_level
W $1693,2,2 Height of the horizon, accumulated by #R$3E23 from the road's incline and signed by the direction of travel. Read a byte at a time: the high byte is the horizon's row, the low byte its sub-row phase.
@ $1695 label=perp_halt_counter
B $1695,1,1 A counter decremented while slowing down the caught perp. This is set to 20 by #$15C9 then decremented by #R$10F2.
@ $1696 label=displayed_gear
B $1696,1,1 Low/high gear flag.
@ $1697 label=score_digits
B $1697,8,8 Score digits. One digit per byte, least significant first. A cache of what is on screen, so that unchanged digits are not replotted.
@ $169F label=time_sixteenths
B $169F,1,1 Frames left in the current second of the countdown. Counts from $F to $0, and #R$16A0 is decremented when it hits zero.
@ $16A0 label=time_bcd
B $16A0,1,1 Time remaining. Stored as BCD.
@ $16A1 label=time_digits
B $16A1,2,2 Time remaining as displayed. Stored as one digit per byte.
@ $16A3 label=distance_digits
B $16A3,4,4 Distance as displayed. Stored as one digit per byte.
@ $16A7 label=no_objects_counter
B $16A7,1,1 If set causes no objects or hazards to be emitted.
@ $16A8 label=horizon_attribute
W $16A8,2,2
@ $16AA label=hazard_0
N $16AA Table of spawned vehicles and/or objects
N $16AA A hazard is anything on the road: a moving object like the perp or an NPC car, or a fixed one like a barrier or a tumbleweed. Six slots of 20 bytes each. Slot 0 is always the perp car; #R$304A and #R$3305 allocate from slots 1 to 5 by scanning for the first with +0 clear. The Z80 always reaches these fields as (IX+n), never by absolute address, which is why the layout is given as byte offsets.
N $16AA +0 (byte) Slot allocation flag: $FF when used, $00 when free. #R$3529 clears it once the object has passed the camera.
N $16AA +1 (byte) Approach counter, running 21 down to 0 as the object nears. Advanced by the whole-units part of +13 each frame. #R$3529 retires the slot once it reaches 23 and only draws the object below 20. It doubles as the low byte of the road-buffer column while the object is drawn, and #R$2E8E reads the perp's copy as a road-buffer offset when comparing hazard positions.
N $16AA +2 (byte) Horizontal screen position: the low byte of the computed road X.
N $16AA +3 (byte) Horizontal clip flag: the high byte of that same X. Zero means on screen, negative clipped off the left edge, positive clipped off the right. #R$34BC rejects any hazard whose clip byte is non-zero, and the plot routine picks its entry point from the sign.
N $16AA +4 (byte) Fractional part of the approach distance. Decremented each frame by the low byte of +13, and each borrow carries into +1. It is also the multiplicand for the perspective column at +6, so it doubles as the sub-row depth within the current distance step.
N $16AA +5 (byte) Position across the road, 0 to 255 left to right (observed values 5..216). #R$3124 slides it five units a frame toward the lane position at +18, which is what makes a traffic car drift between lanes rather than jump.
N $16AA +6 (byte) Perspective-scaled column, (+4 * height delta) >> 8, recomputed each frame by #R$3529. It selects the sprite's column and the road-edge row the object is drawn against, less the wobble at +16.
N $16AA +7 (byte) Hit sequence timer. Zero when nothing is happening, positive while a vehicle hit is in progress, negative for the perp's post-hit cooldown: #R$2E8E sets it to $FC (-4) and counts back up to zero, ignoring input meanwhile.
N $16AA +8 (byte) Collision box width, used for the bounding-box overlap test in #R$34BC.
N $16AA +9 (word) Address of the object's bitmap table (the LOD). #R$304A overwrites it with a random vehicle from the stage's table.
N $16AA +11 (word) Address of the hit handler called once per frame by #R$3529 after the object is drawn: #R$2E8E for the perp, #R$3124 for traffic and #R$33A7 for barriers and tumbleweeds.
N $16AA +13 (word) Fixed-point approach rate. The high byte is whole distance units per frame, added to +1; the low byte is fractional units per frame, subtracted from +4, where each borrow carries a further unit into +1. #R$33A7 decays it by 1/32 a frame while an object wobbles away from a collision.
N $16AA +15 (byte) What kind of object this is, and how far through a hit it is. $80 marks a spawned vehicle and $FF the perp, so bit 7 set means "is a vehicle", which is how #R$304A counts the traffic already on screen. For a static hazard it is the hit state machine instead: 0 untouched, 2 wobbling, 1 finished.
N $16AA +16 (byte) Horizontal wobble offset during a hit, indexed out of #R$3446 by #R$33A7 and subtracted from +6 as the object is drawn, so a struck barrier shudders and settles.
N $16AA +17 (byte) Lane index, or for the perp the high byte of +1. For a traffic car it is the lane currently occupied, which #R$2E8E compares against its own lane to decide whether to swerve. While a static hazard is being hit it is reused again, as the running index into #R$3446.
N $16AA +18 (byte) Target lane, or the wobble countdown. #R$3124 slides +5 toward this lane's position until the two agree; for a hazard mid-wobble it is instead the frame countdown, and the effect ends when it reaches zero.
N $16AA +19 (byte) Sprite plot mode: 0 normal, 1 inverted. #R$33A7 toggles it every frame of the wobble, flipping the sprite vertically to fake a barrier tumbling.
S $16AA,120,$14
@ $16CC label=hazard_1
@ $16E0 label=hazard_2
@ $16F4 label=hazard_3
@ $1747 label=ay_chan_c_pitch
W $1747,2,2 4,5: Channel C pitch (fine,coarse=lo,hi) - used for engine tone/drone
@ $1749 label=ay_noise_pitch
B $1749,1,1 6: Noise pitch
@ $174A label=ay_mixer
B $174A,1,1 7: Mixer
@ $174B label=ay_chan_a_vol
B $174B,1,1 8: Channel A volume
@ $174C label=ay_chan_b_vol
B $174C,1,1 9: Channel B volume
@ $174D label=ay_chan_c_vol
B $174D,1,1 10: Channel C volume
@ $1756 label=inhibit_collision_detection
N $1756 Affects collision detection on the left hand side.
B $1756,1,1 #R$3339, #R$3478 reads
@ $1757 label=n_hazards
B $1757,1,1 Number of hazard slots currently in use.
@ $1758 label=displayed_stage
B $1758,1,1 Stage number as shown on the scoreboard. Stored as ASCII.
@ $1759 label=helicopter_control
N $1759 0 => no helicopter 1 => moves to left 2 => bobs around in the air 3/4 => moves from left 5 => bobs around in the air
B $1759,1,1 Set to 1 -> helicopter moves out to the left, gets set to zero. Set to 3/4 -> Helicopter moves in from left, gets set to five. #R$3231, #R$329E reads #R$3301, #R$4431 writes
@ $175A label=dont_spawn_cars
B $175A,1,1 Inhibits cars from spawning.
@ $175B label=correct_fork
B $175B,1,1 Holds the correct direction to take at forks (1 => left, 2 => right).
@ $175C label=floating_arrow
B $175C,1,1 Shows the floating left/right arrow (0 => off, 1 => left, 2 => right).
@ $175D label=cherry_light
B $175D,1,1 Shows the flashing cherry light on top of the car (0 => off, else on).
@ $175E label=time_up_state
B $175E,1,1 1 => out of time; 2 => "TIME UP" message is printed; 3 => "CONTINUE THIS MISSION" message is printed and a countdown runs; 4 => countdown elapsed; 0 otherwise
@ $175F label=car_y
B $175F,1,1 Car Y offset. Usually zero. Higher values move the car upwards. Used when the car pulls in after catching a perp. Used by #R$3DF9 and others
@ $1760 label=overtake_bonus_counter
B $1760,1,1 Number of cars overtaken since a bonus was last awarded. Used by #R$2148 and others.
@ $1761 label=trigger_bonus_flag
B $1761,1,1 Bonus flag (1 triggers the effect)
@ $1762 label=bonus_counter
B $1762,1,1 Counter for bonus flash effect (counts 8..0)
@ $1763 label=sighted_flag
B $1763,1,1 Set to 1 when the perp has been sighted. Enables flashing lights and the smash bar.
@ $1764 label=hand_flag
B $1764,1,1 Set to 1 by start_chase. This starts the anim where the cherry light is put on the roof. Set to 2 by fully_smashed. This shows the "stop" hand.
@ $1765 label=perp_caught_phase
B $1765,1,1 Set to > 0 by fully_smashed when the perp has been caught. #R$0F8E progresses this through stages 1..6 until the cars are slowed to a halt and the bonuses are printed. Used by send_playfield. Inhibits car spawning.
@ $1766 label=transition_control
B $1766,1,1 Transition/fade control/counter. Set to zero when fill_attributes has run. Set to 4 while transitioning. Also 2 sometimes. Set to 1 when the perp has been caught and we're drawing mugshots.
@ $1767 label=smash_level
B $1767,1,1 Set to 0..6 if (0..3, 4..6, 7..10, 11..13, 14..16, 17+) smashes
@ $1768 label=smash_counter
B $1768,1,1 Smash counter (0..20)
@ $1769 label=counter_A
B $1769,1,1 Cycles 0-1-2-3 as the game runs. Used to animate turbo smoke and helicopter blades.
@ $176A label=counter_B
B $176A,1,1 Cycles 0-1 as the game runs (used to flash the red/blue lights)
@ $176B label=counter_C
B $176B,1,1 Cycles 0-1-2-3 as the game runs - at half rate
@ $176C label=sfx_index
N $176C Sound effect request state. #R$0938 writes the index and priority on every request and #R$0949 clears them the next frame, so they change whether or not the hooks produce any sound.
B $176C,1,1 Current sound effect index
@ $176D label=sfx_priority
B $176D,1,1 Current sound effect priority
@ $176E label=siren_enabled
B $176E,1,1
@ $176F label=turbo_sfx_noise_pitch
B $176F,1,1 Copy of noise pitch. Used by #R$0B29 [128K]
@ $1770 label=tunnel_sfx
B $1770,1,1 Set to 5 when we're in a tunnel. Used to modulate sfx.
@ $1771 label=trigger_right_hand_passed_object_sfx
B $1771,1,1 #R$094F, #R$4246 reads. #R$2CF5, #R$421D, #R$424A writes.
@ $1772 label=trigger_left_hand_passed_object_sfx
B $1772,1,1 Set whenever an object passes the hero's car. #R$4251 reads. #R$0955, #R$2CCD, #R$421A, #R$4255 writes.
@ $1773 label=off_road
B $1773,1,1 0 => Fully on-road, 1 => One wheel off-road, 2 => Both wheels off-road [samples: #R$387F, #R$3B85 reads  #R$2CF8, #R$2E2B, #R$37F8, #R$3A97, #R$3B7D, #R$3BBC writes]
@ $1774 label=fast_counter
B $1774,1,1 This is a very fast counter that increments only when the car is in motion. Typically the top three bits are masked off and used to index other tables. When this rolls over the road_buffer_offset increments so it's really the lowest byte of the road offset.
@ $1775 label=road_buffer_offset
W $1775,2,2
@ $1777 label=curvature_byte
B $1777,1,1 Current curvature byte (minus 16) [#R$425C reads #R$41F2,#R$429B writes]
@ $1778 label=height_byte
B $1778,1,1 Current height byte (minus 16) [#R$42AE reads #R$41F5,#R$42ED writes]
@ $1779 label=leftside_byte
B $1779,1,1 [#R$43BC reads #R$41F8,#R$43FB writes]
@ $177A label=rightside_byte
B $177A,1,1 Current rightside byte [#R$4373 reads #R$41FB,#R$43B2 writes]
@ $177B label=hazards_byte
B $177B,1,1 Current hazards byte (minus one) [#R$4405 reads #R$41FE,#R$4473 writes]
@ $177C label=lanes_counter_byte
B $177C,1,1 [#R$42F9 reads #R$4201,#R$4333,#R$4347 writes]
@ $177D label=fork_taken
B $177D,1,1 Set to 0 if no fork, or the left fork was taken, or 1 if the right fork was taken. [$2E3A,$3F63,$40BB,$4149 reads #R$4064,#R$4207 writes]
@ $177E label=speed
W $177E,2,2 Speed (0..511). Max when in low gear =~ $E6 (230), high gear =~ $168 (360), turbo =~ $1FF (511). In practice I see maximums of 188 / 295 / 419 (82% of original value...)
@ $1780 label=inclined_counter
B $1780,1,1 Counts 3/2/1/0 when the hero car is ascending or descending. #R$3932 reads  #R$395F writes
@ $1781 label=cornering
B $1781,1,1 Set while cornering hard enough to squeal. Gates the tyre-squeal SFX and whether turbo smoke is drawn this frame. #R$3B29, #R$3BAB reads  #R$3A5A, #R$3A89, #R$3A9F writes
@ $1782 label=boost
B $1782,1,1 Turbo boost time remaining (60..0)
@ $1783 label=smoke
B $1783,1,1 Smoke time remaining. This is set to 4 on low-to-high gear changes and to 3 when the hero car lands after a jump. This isn't set for turbo boosts however.
@ $1784 label=turn_speed
B $1784,1,1 Turn speed (0/1/2 => straight/turn/turn hard) ignoring direction
@ $1785 label=flip_car
B $1785,1,1 1 => Horizontally flip the hero car, 0 => Don't
@ $1786 label=gear_lockout
B $1786,1,1 Locks out repeated gear changes. Counts down 3-2-1-0
@ $1787 label=gear
B $1787,1,1 0 => Low gear, 1 => High gear
@ $1788 label=allow_spawning
B $1788,1,1 If non-zero this permits cars, hazards and dust/stones to spawn. It can be 0, 1 or 2, depending on the hero car's speed. Reset to zero when the hero car is stopped.
@ $1789 label=distance_bcd
B $1789,2,2 Distance as BCD (2 bytes / 4 digits, little endian)
@ $178B label=unused_byte
B $178B,1,1 Unused
@ $178C label=incline
B $178C,1,1 Road incline $FF/$FE/$FD if the road is climbing, $00 if level, $01/$02/$03 if the road is descending
@ $178D label=prev_road_height
B $178D,1,1 Previous frame's road height, which #R$3F06 subtracts to get the incline
@ $178E label=horizon_y_accum
B $178E,1,1 Horizon movement accumulated from changes in incline; goes 0, 1, 2
@ $178F label=horizon_y_step
B $178F,1,1 Amount the horizon moves vertically each frame
@ $1790 label=current_curvature
B $1790,1,1 This holds the road curvature byte at the position of the hero car. -ve when curving left or +ve when curving right. $FA..$06 in multiples of two.
@ $1791 label=horizon_curve_index
B $1791,1,1 Index into #R$3E03 for the horizon. Saw: 8/16/24
@ $1792 label=horizon_x_scroll
B $1792,1,1 Horizon scroll phase, counting down 4-3-2-1 / 3-2-1 / 2-1 while the road curves. Reloaded from #R$3E03 by #R$3E23.
@ $1793 label=horizontal_adjust
W $1793,2,2 Repeatedly set to zero in mhc_straight_road. If altered this changes the car's position on the road. It's mainly zero but occasionally gets set to one. +ve shifts the hero car left, -ve shifts it right.
@ $1795 label=horizon_scroll_sub
B $1795,1,1 Fractional part of the horizon's horizontal scroll, used by #R$3A0C. 0 when there is no motion
@ $1796 label=curvature_ticks
B $1796,1,1 Frames elapsed on the current curve, pacing the horizon scroll in #R$39F9. 0 when there is no motion
@ $1797 label=right_turn
B $1797,1,1 Right turning force (0..36)
@ $1798 label=left_turn
B $1798,1,1 Left turning force (0..36)
@ $1799 label=fork_visible
B $1799,1,1 Used by #R$4207 -- set to $60 when the forked road becomes visible, zero otherwise
@ $179A label=fork_countdown
B $179A,1,1 Used by #R$2CA1 -- counts down from 21 when the forked road approaches, zero when the fork actually starts or otherwise
@ $179B label=fork_distance
W $179B,2,2 Counts 0..255 during road forks
@ $179D label=fork_in_progress
B $179D,1,1 Used by #R$4204. Set to 1 while the road forks.
@ $179E label=quit_state
B $179E,1,1 0 if not quitting, or 1/2 depending on quit state
@ $179F label=start_speech
B $179F,1,1 Index of speech sample to play preceded by N zero bits and a one bit.
@ $17A0 label=road_pos
W $17A0,2,2 Road position of car. Left..Right = $1E2...$03A. ~$109 is centre.
@ $17A2 label=road_curvature_ptr
W $17A2,2,2 Address of the previous curvature data byte
@ $17A4 label=road_height_ptr
W $17A4,2,2 Address of the previous height data byte
@ $17A6 label=road_lanes_ptr
W $17A6,2,2 Address of the previous lane data byte
@ $17A8 label=road_rightside_ptr
W $17A8,2,2 Address of the previous right object data byte
@ $17AA label=road_leftside_ptr
W $17AA,2,2 Address of the previous left object data byte
@ $17AE label=portrait_ptrs
W $17AE,4,2 Addresses of the fixed character portraits
@ $17B2 label=next_character
W $17B2,2,2 Address of the next character in the current message
@ $17B4 label=chatterblk_ptr
W $17B4,2,2 Address of current chatter block byte
@ $17B6 label=message_x
B $17B6,1,1 Index of next character in the message bar
@ $17B7 label=chatter_delay
B $17B7,1,1 Counted down while waiting to display the next line of chatter
@ $17C0 label=noise_counter
B $17C0,1,1 Noise effect counter (4..0)
@ $17C1 label=chatter_state
B $17C1,1,1 0 => idle, 1 => starting, 2 => displaying, 3 => stopping
@ $17C2 label=chatter_priority
B $17C2,1,1 read by $1DBF, set by $1DC5
b $17C3 In-game chatter messages (English)
@ $17C3 label=chatter_messages
T $17C3,27,26:n1 "THIS IS NANCY AT CHASE H.Q."
T $17DE,24,23:n1 "THIS IS AIRBORNE PATROL,"
T $17F6,29,28:n1 "THE TARGET VEHICLE HAS TURNED"
T $1813,23,22:n1 "RIGHT UP AHEAD... OVER."
T $182A,22,21:n1 "LEFT UP AHEAD... OVER."
T $1840,29,28:n1 "WE READ LOUD AND CLEAR! OVER."
T $185D,6,5:n1 "ROGER!"
T $1863,19,18:n1 "GOTCHA, NANCY BABY!"
T $1876,31,30:n1 "WHAT ARE YOU DOING MAN! THE BAD"
T $1895,29,28:n1 "GUYS ARE GOING THE OTHER WAY."
T $18B2,26,25:n1 "IF YOU KEEP MESSIN' AROUND"
T $18CC,30,29:n1 "YOUR TIME IS GOING TO RUN OUT."
T $18EA,21,20:n1 "LET'S GET MOVIN' MAN!"
T $18FF,7,6:n1 "OH, NO!"
T $1906,7,6:n1 "PLEASE!"
T $190D,6,5:n1 "GREAT!"
T $1913,5,4:n1 "OUCH!"
T $1918,13,12:n1 "GIDDY UP BOY!"
T $1925,11,10:n1 "HOLD ON MAN"
T $1930,21,20:n1 "LET'S GO. MR. DRIVER."
T $1945,9,8:n1 "YAOOOOOW!"
T $194E,10,9:n1 "BEAR DOWN."
T $1958,19,18:n1 "MORE, PUSH IT MORE!"
T $196B,14,13:n1 "ONE MORE TIME."
T $1979,7,6:n1 "OH MAN."
T $1980,9,8:n1 "WHOAAAAA!"
T $1989,7,6:n1 "HARDER!"
T $1990,27,26:n1 "YOU'VE PICKED THE WRONG JOB"
T $19AB,31,30:n1 "BETTER CHECK THE CLASSIFIED ADS"
T $19CA,1,n1 " "
T $19CB,13,12:n1 "ONE MORE TRY,"
T $19D8,21,20:n1 "FOR BEING A GOOD BOY!"
T $19ED,25,24:n1 "YOU'RE A MEDIOCRE DRIVER,"
T $1A06,14,13:n1 "SEE YOU LATER."
b $1A14 In-game chatter structures
D $1A14 Each block starts with a speaker byte -- 0 Pilot, 1 Nancy, 2 Raymond, 3 Tony -- followed by a pair of address words, English then French, per line of speech. $FF stops and $FE continues with another block. $FC instead makes a random choice from three blocks.
@ $1A14 label=pilot_turn_left_chatter
B $1A14,1,1 Pilot ($00)
W $1A15,2,2 -> English "THIS IS AIRBORNE PATROL,"
W $1A17,2,2 -> French "ICI LA PATRAUILLE HELIPORTEE"
W $1A19,2,2 -> English "THE TARGET VEHICLE HAS TURNED"
W $1A1B,2,2 -> French "LE VEHICULE RECHERCHE A TOURNE"
W $1A1D,2,2 -> English "LEFT UP AHEAD... OVER."
W $1A1F,2,2 -> French "A GAUCHE UN PEU PLUS LAIN..."
B $1A21,1,1 Pause then run the block named by the next word
W $1A22,2,2 -> Raymond: "WE READ LOUD AND CLEAR! OVER."
@ $1A24 label=pilot_turn_right_chatter
B $1A24,1,1 Pilot ($00)
W $1A25,2,2 -> English "THIS IS AIRBORNE PATROL,"
W $1A27,2,2 -> French "ICI LA PATRAUILLE HELIPORTEE"
W $1A29,2,2 -> English "THE TARGET VEHICLE HAS TURNED"
W $1A2B,2,2 -> French "LE VEHICULE RECHERCHE A TOURNE"
W $1A2D,2,2 -> English "RIGHT UP AHEAD... OVER."
W $1A2F,2,2 -> French "A DROITE UN PEU PLUS LAIN..."
B $1A31,1,1 Pause then run the block named by the next word
W $1A32,2,2 -> Raymond: "WE READ LOUD AND CLEAR! OVER."
@ $1A34 label=acknowledge_chatter
B $1A34,1,1 Three-way random choice
W $1A35,2,2 -> Raymond: "WE READ LOUD AND CLEAR! OVER."
W $1A37,2,2 -> Raymond: "ROGER!"
W $1A39,2,2 -> Raymond: "GOTCHA, NANCY BABY!"
@ $1A3B label=loud_and_clear_chatter
B $1A3B,1,1 Raymond ($02)
W $1A3C,2,2 -> English "WE READ LOUD AND CLEAR! OVER."
W $1A3E,2,2 -> French "NOUS VOUS RECEVONS 5 SUR 5 !"
B $1A40,1,1 Stop
@ $1A41 label=roger_chatter
B $1A41,1,1 Raymond ($02)
W $1A42,2,2 -> English "ROGER!"
W $1A44,2,2 -> French "ROGER!"
B $1A46,1,1 Stop
@ $1A47 label=gotcha_chatter
B $1A47,1,1 Raymond ($02)
W $1A48,2,2 -> English "GOTCHA, NANCY BABY!"
W $1A4A,2,2 -> French "FAIS NOUS CONFIANCE,NANCY CHER!"
B $1A4C,1,1 Stop
@ $1A4D label=raymond_says_wrong_way_chatter
B $1A4D,1,1 Raymond ($02)
W $1A4E,2,2 -> English "WHAT ARE YOU DOING MAN! THE BAD"
W $1A50,2,2 -> French "OU VAS-TU,MEC! LES BANDITS ONT"
W $1A52,2,2 -> English "GUYS ARE GOING THE OTHER WAY."
W $1A54,2,2 -> French "PRIS L'AUTRE DIRECTION."
B $1A56,1,1 Stop
@ $1A57 label=smash_chatter
B $1A57,1,1 Three-way random choice
W $1A58,2,2 -> Raymond: "BEAR DOWN."
W $1A5A,2,2 -> Three-way random choice
W $1A5C,2,2 -> Raymond: "MORE, PUSH IT MORE!"
B $1A5E,1,1 Raymond ($02)
W $1A5F,2,2 -> English "BEAR DOWN."
W $1A61,2,2 -> French "APPUIE SUR LE CHAMPION!"
B $1A63,1,1 Stop
B $1A64,1,1 Raymond ($02)
W $1A65,2,2 -> English "MORE, PUSH IT MORE!"
W $1A67,2,2 -> French "ACCELERE PLUS FORT!"
B $1A69,1,1 Stop
B $1A6A,1,1 Raymond ($02)
W $1A6B,2,2 -> English "HARDER!"
W $1A6D,2,2 -> French "ATTRAPONS-LES!"
B $1A6F,1,1 Stop
B $1A70,1,1 Raymond ($02)
W $1A71,2,2 -> English "OH MAN."
W $1A73,2,2 -> French "OH MEC!"
B $1A75,1,1 Stop
B $1A76,1,1 Three-way random choice
W $1A77,2,2 -> Raymond: "OH MAN."
W $1A79,2,2 -> Raymond: "HARDER!"
W $1A7B,2,2 -> Raymond: "PLEASE!"
B $1A7D,1,1 Raymond ($02)
W $1A7E,2,2 -> English "PLEASE!"
W $1A80,2,2 -> French "PLEASE!"
B $1A82,1,1 Stop
@ $1A83 label=get_moving_chatter
B $1A83,1,1 Raymond ($02)
W $1A84,2,2 -> English "LET'S GET MOVIN' MAN!"
W $1A86,2,2 -> French "IL FAUT Y ALLER, MON POTE!"
B $1A88,1,1 Stop
@ $1A89 label=time_running_out_chatter
B $1A89,1,1 Nancy ($01)
W $1A8A,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $1A8C,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $1A8E,2,2 -> English "IF YOU KEEP MESSIN' AROUND"
W $1A90,2,2 -> French "SI VAIS CONTINUEZ A TAUT"
W $1A92,2,2 -> English "YOUR TIME IS GOING TO RUN OUT."
W $1A94,2,2 -> French "MANAFUER,VOTRE TEMP VA SECOULER"
B $1A96,1,1 Stop
@ $1A97 label=ouch_chatter
B $1A97,1,1 Three-way random choice
W $1A98,2,2 -> Raymond: "OH, NO!"
W $1A9A,2,2 -> Raymond: "OUCH!"
W $1A9C,2,2 -> Raymond: "YAOOOOOW!"
B $1A9E,1,1 Raymond ($02)
W $1A9F,2,2 -> English "OH, NO!"
W $1AA1,2,2 -> French "OH, NON!"
B $1AA3,1,1 Stop
B $1AA4,1,1 Raymond ($02)
W $1AA5,2,2 -> English "OUCH!"
W $1AA7,2,2 -> French "OUW!"
B $1AA9,1,1 Stop
B $1AAA,1,1 Raymond ($02)
W $1AAB,2,2 -> English "YAOOOOOW!"
W $1AAD,2,2 -> French "YAOOOOOW!"
B $1AAF,1,1 Stop
@ $1AB0 label=turbo_chatter
B $1AB0,1,1 Three-way random choice
W $1AB1,2,2 -> Raymond: "WHOAAAAA!"
W $1AB3,2,2 -> Raymond: "GREAT!"
W $1AB5,2,2 -> Raymond: "WHOAAAAA!"
B $1AB7,1,1 Raymond ($02)
W $1AB8,2,2 -> English "WHOAAAAA!"
W $1ABA,2,2 -> French "WHOAAAAA!"
B $1ABC,1,1 Stop
B $1ABD,1,1 Raymond ($02)
W $1ABE,2,2 -> English "GREAT!"
W $1AC0,2,2 -> French "SUPERRRRR!"
B $1AC2,1,1 Stop
@ $1AC3 label=raymond_says_one_more_time
B $1AC3,1,1 Raymond ($02)
W $1AC4,2,2 -> English "ONE MORE TIME."
W $1AC6,2,2 -> French "ENCORE UNE FAS!"
B $1AC8,1,1 Stop
@ $1AC9 label=failed_chatter
B $1AC9,1,1 Three-way random choice
W $1ACA,2,2 -> Nancy: "YOU'VE PICKED THE WRONG JOB" "BETTER CHECK THE CLASSIFIED ADS" " "
W $1ACC,2,2 -> Nancy: "ONE MORE TRY," "FOR BEING A GOOD BOY!"
W $1ACE,2,2 -> Nancy: "YOU'RE A MEDIOCRE DRIVER," "SEE YOU LATER."
B $1AD0,1,1 Nancy ($01)
W $1AD1,2,2 -> English "YOU'VE PICKED THE WRONG JOB"
W $1AD3,2,2 -> French "VOUS ETES UN MAUVAIS JOB,VOUS "
W $1AD5,2,2 -> English "BETTER CHECK THE CLASSIFIED ADS"
W $1AD7,2,2 -> French "FERIEZ NUIEUS DE"
W $1AD9,2,2 -> English " "
W $1ADB,2,2 -> French "CLASSER DES DOSSIERS."
B $1ADD,1,1 Stop
B $1ADE,1,1 Nancy ($01)
W $1ADF,2,2 -> English "ONE MORE TRY,"
W $1AE1,2,2 -> French "ETANT UN BRAVE GARS,"
W $1AE3,2,2 -> English "FOR BEING A GOOD BOY!"
W $1AE5,2,2 -> French "TU AS UNE CHANCE SUPPLEMENTAIRE"
B $1AE7,1,1 Stop
B $1AE8,1,1 Nancy ($01)
W $1AE9,2,2 -> English "YOU'RE A MEDIOCRE DRIVER,"
W $1AEB,2,2 -> French "VOUS ETES UN MAUVAIS CONDUCTEUR"
W $1AED,2,2 -> English "SEE YOU LATER."
W $1AEF,2,2 -> French "A PLUS TARD."
B $1AF1,1,1 Stop
@ $1AF2 label=tony_says_lets_go_mr_driver
B $1AF2,1,1 Raymond ($02)
W $1AF3,2,2 -> English "LET'S GO. MR. DRIVER."
W $1AF5,2,2 -> French "ALLONS-Y, CHAUFFER."
B $1AF7,1,1 Stop
@ $1AF8 label=start_stage_chatter
B $1AF8,1,1 Three-way random choice
W $1AF9,2,2 -> Raymond: "GIDDY UP BOY!"
W $1AFB,2,2 -> Raymond: "HOLD ON MAN"
W $1AFD,2,2 -> Raymond: "LET'S GO. MR. DRIVER."
B $1AFF,1,1 Raymond ($02)
W $1B00,2,2 -> English "GIDDY UP BOY!"
W $1B02,2,2 -> French "REMETS-TOI, MEC!"
B $1B04,1,1 Stop
B $1B05,1,1 Raymond ($02)
W $1B06,2,2 -> English "HOLD ON MAN"
W $1B08,2,2 -> French "ACCROCHE-TOI, MEC!"
B $1B0A,1,1 Stop
b $1B0B In-game chatter messages (French)
@ $1B0B label=chatter_messages_french
T $1B0B,29,28:n1 "ICI NANCY DU Q.G., CHASE H.Q."
T $1B28,28,27:n1 "ICI LA PATRAUILLE HELIPORTEE"
T $1B44,30,29:n1 "LE VEHICULE RECHERCHE A TOURNE"
T $1B62,28,27:n1 "A DROITE UN PEU PLUS LAIN..."
T $1B7E,28,27:n1 "A GAUCHE UN PEU PLUS LAIN..."
T $1B9A,28,27:n1 "NOUS VOUS RECEVONS 5 SUR 5 !"
T $1BB6,6,5:n1 "ROGER!"
T $1BBC,31,30:n1 "FAIS NOUS CONFIANCE,NANCY CHER!"
T $1BDB,30,29:n1 "OU VAS-TU,MEC! LES BANDITS ONT"
T $1BF9,23,22:n1 "PRIS L'AUTRE DIRECTION."
T $1C10,24,23:n1 "SI VAIS CONTINUEZ A TAUT"
T $1C28,31,30:n1 "MANAFUER,VOTRE TEMP VA SECOULER"
T $1C47,26,25:n1 "IL FAUT Y ALLER, MON POTE!"
T $1C61,8,7:n1 "OH, NON!"
T $1C69,7,6:n1 "PLEASE!"
T $1C70,10,9:n1 "SUPERRRRR!"
T $1C7A,4,3:n1 "OUW!"
T $1C7E,16,15:n1 "REMETS-TOI, MEC!"
T $1C8E,18,17:n1 "ACCROCHE-TOI, MEC!"
T $1CA0,19,18:n1 "ALLONS-Y, CHAUFFER."
T $1CB3,9,8:n1 "YAOOOOOW!"
T $1CBC,23,22:n1 "APPUIE SUR LE CHAMPION!"
T $1CD3,19,18:n1 "ACCELERE PLUS FORT!"
T $1CE6,15,14:n1 "ENCORE UNE FAS!"
T $1CF5,7,6:n1 "OH MEC!"
T $1CFC,9,8:n1 "WHOAAAAA!"
T $1D05,14,13:n1 "ATTRAPONS-LES!"
T $1D13,30,29:n1 "VOUS ETES UN MAUVAIS JOB,VOUS "
T $1D31,16,15:n1 "FERIEZ NUIEUS DE"
T $1D41,21,20:n1 "CLASSER DES DOSSIERS."
T $1D56,20,19:n1 "ETANT UN BRAVE GARS,"
T $1D6A,31,30:n1 "TU AS UNE CHANCE SUPPLEMENTAIRE"
T $1D89,31,30:n1 "VOUS ETES UN MAUVAIS CONDUCTEUR"
T $1DA8,12,11:n1 "A PLUS TARD."
c $1DB4 Start chatter
D $1DB4 Used by the routines at #R$0324, #R$0445, #R$04E5, #R$155D, #R$1FF0, #R$2E8E, #R$3124, #R$329E, #R$37DE, #R$3C6E and #R$3FCF.
D $1DB4 If chatter is already running and its priority is at least as high as the one asked for, the request is dropped without a word. Otherwise the new block pointer is stored and the state machine is reset to its starting state.
R $1DB4 I:A Message priority: must be higher than the stored priority for the message to take effect
R $1DB4 I:HL Address of message set
@ $1DB4 label=start_chatter
C $1DB4,1 Copy priority value to #REGb
C $1DB5,3 Load chatter_state into #REGa
C $1DB8,3 If chatter_state == 0 (chatter idle) jump forward to #R$1DC4
C $1DBB,4 If chatter_state >= 3 (chatter end) jump forward to #R$1DC4
C $1DBF,5 If the current chatter_priority >= priority given then return
@ $1DC4 label=chatter_set
C $1DC4,4 Update chatter_priority
C $1DC8,3 Set chatter block pointer
C $1DCB,4 chatter_delay = 0
C $1DCF,4 chatter_state = 1 (start chatter)
C $1DD3,1 Return
c $1DD4 Runs chatter, mugshots and noise effect
D $1DD4 Used by the routines at #R$0324, #R$0445 and #R$04E5.
@ $1DD4 label=drive_chatter
C $1DD4,3 Load chatter_state
C $1DD7,4 If chatter_state was 1 (starting) then jump to drive_chatter_starting
C $1DDB,3 If chatter_state was 2 (displaying) then jump to drive_chatter_do_noise_effect
C $1DF6,6 If chatter_delay is zero jump to drive_chatter_clear_line
C $1DFC,4 Otherwise decrement chatter_delay
@ $1E03 label=drive_chatter_clear_line
C $1E03,7 If message_x != 0 exit via pc_clear_line
@ $1E0A label=drive_chatter_read_message
C $1E0A,3 Load current chatter block pointer
C $1E0D,1 Read a byte
C $1E0E,4 Is it a message set terminator? Jump to drive_chatter_stop if so
N $1E12 An $FE byte means the next two bytes are the address of another message set.
C $1E12,2 Is it introducing a message set address?
C $1E14,2 Exit via pc_chatter_message if not
N $1E16 The next two bytes hold a message set address.
C $1E16,1 Step over the $FE byte
C $1E17,7 Set chatter block pointer to wordat(HL)
C $1E1E,2 Jump to drive_chatter_clear
@ $1E20 label=drive_chatter_stop
N $1E20 This entry point is used by the routines at #R$04E5 and #R$155D.
C $1E20,5 Set noise_counter to 4
C $1E25,4 Set chatter_state to 3 (stopping)
C $1E2C,3 Exit via clear_message_line
@ $1E2F label=drive_chatter_starting
C $1E2F,5 chatter_state = 2 (displaying)
@ $1E34 label=drive_chatter_clear
C $1E34,3 Call clear_message_line
C $1E37,2 Set noise effect counter to 4
c $1E3F Shows the chatter - the alerts and remarks from the game's characters
D $1E3F Used by the routine at #R$1DD4.
@ $1E3F label=print_chatter
C $1E3F,3 Load current chatter block pointer
@ $1E42 label=pc_loop
C $1E42,2 Read a byte and advance
N $1E44 $FC indicates a three-way random choice. Otherwise it's the index of the speaking character (1/2/3 for Nancy/Raymond/Tony) or 0 for the helicopter pilot.
C $1E44,4 If byte != $FC then jump to pc_plot_character
@ $1E48 label=pc_random_choice
N $1E48 We have a three-way choice here.
C $1E48,1 Preserve message data address
C $1E49,3 Generate a random byte
C $1E4C,1 Restore message data address
C $1E4D,4 If random value < $55 jump to pc_load_message_ptr -- a 33.3% chance
C $1E51,2 Skip first option message
C $1E53,4 If random value < $AA jump to pc_load_message_ptr -- a 66.6% chance
C $1E57,2 Skip second option message
@ $1E59 label=pc_load_message_ptr
C $1E59,4 Load the address of the chosen chatter block
C $1E5D,2 Loop back and process the pointed-to chatter block
@ $1E5F label=pc_plot_character
N $1E5F #REGa is the index of the face to show.
C $1E5F,1 Is it zero? (=> the pilot character's face)
C $1E60,1 Preserve message pointer
C $1E8C,3 Save current chatter block pointer
C $1E8F,4 Save next character address
C $1E93,1 Cause a clear_message_line and fall through
@ $1E94 label=pc_clear_line
N $1E94 This entry point is used by the routine at #R$1DD4. #REGa is message_x.
C $1E94,6 If (A == 0) clear_message_line
C $1E9A,3 Load next_character
C $1E9D,1 Load the character itself
C $1E9E,2 Clear any string terminator bit
C $1EA0,1 Preserve message_x
C $1EA1,1 Preserve string address
C $1EA2,3 Call plot_mini_font_cursor_on, with #REGd as ASCII character to plot
C $1EA5,1 Restore string address
C $1EA6,2 Test string terminator bit
C $1EA8,1 Move to the next character in the string
C $1EA9,2 If not terminated then jump over
C $1EAB,5 Set chatter_delay to 10
@ $1EB0 label=pc_exit
C $1EB0,1 Restore message_x
C $1EB1,4 Increment and store message_x
C $1EB5,3 Update next_character
C $1EB8,1 Return
c $1EB9 Draw the noise effect over the character portrait
D $1EB9 Used by the routine at #R$1DD4.
@ $1EB9 label=draw_noise_effect
c $1EE2 Clear the character portrait
D $1EE2 Used by the routines at #R$15B8 and #R$1DD4.
@ $1EE2 label=clear_portrait
c $1F00 Plot a character portrait
D $1F00 Used by the routine at #R$1E3F.
D $1F00 Copies 40 rows of 8 bytes to the same place in both buffers.
R $1F00 HL Address of the bitmap
R $1F00 DE Screen position
@ $1F00 label=plot_face
c $1F23 Plot a mini font character
D $1F23 Used by the routine at #R$1E3F.
@ $1F23 label=plot_mini_font
c $1F61 Get the address of a mini font glyph
D $1F61 Used by the routines at #R$139F, #R$146B and #R$1F23.
@ $1F61 label=get_mini_font_glyph
C $1F6D,5 Is it ','? glyph ID = 27; goto pmf_have_glyph_id
C $1F72,5 Is it '!'? glyph ID = 28; goto pmf_have_glyph_id
c $1FA6 Clear the whole message line
D $1FA6 Used by the routines at #R$15B8, #R$1DD4 and #R$1E3F.
@ $1FA6 label=clear_message_line
c $1FE1 Move to the next screen line
D $1FE1 Used by the routines at #R$1EB9, #R$1EE2, #R$1F00, #R$21F2 and #R$235C.
@ $1FE1 label=screen_line_down
c $1FF0 Handle "time up", countdown and continue
D $1FF0 Used by the routine at #R$0324.
D $1FF0 This function handles timed events. When 15s or less remain then Nancy warns that our heroes are running of time. When they do run out of time, and sufficient credits remain, a 10s coundown timer and restart query are presented along with a tick-tock sound effect. If restart is initiated the game is part reset and continues.
D $1FF0 It is a five state machine. 0: count the time down every 15 frames, warn at 15 seconds left, and at zero suppress the player's input and move to state 1. 1: wait for the hero car to stop, then move to state 2. 2: if there are credits left, take one, show the 10 second continue countdown and move to state 3. 3: tick the countdown with the bip-bow effect twice a second; FIRE resets the mission and restarts, and running out quits. 4: the quit is already under way, so do nothing.
@ $1FF0 label=check_time_up
C $1FF0,5 Return if perp_caught_phase > 0
C $1FFE,6 Jump to #R$202E if time_up_state was 1 - out of time
C $2004,3 Jump to #R$2052 if time_up_state was 2 - show "TIME UP" message
C $2007,3 Jump to #R$206C if time_up_state was 3 - show "CONTINUE" message & run countdown
C $200A,2 Return if it was 4 - countdown elapsed
N $200C Otherwise time_up_state is 0: the clock is running.
C $200C,1 A = time_bcd
C $200D,1 Set flags
C $200E,2 Jump to tick_update_remaining_time if non-zero
N $2010 Out of time.
C $2010,4 time_up_state = 1
C $2014,5 user_input_mask = $93 (allow only Quit, Fire, Left, Right to force stop)
C $2019,1 Return
@ $201A label=tick_update_remaining_time
C $201A,2 Decrement the 1/16th sec counter
C $201C,1 Return if not zero
C $201D,2 Reset time_sixteenths to 15
C $201F,6 Decrement time_bcd [POKE $2022 for Infinite time]
C $2025,3 Return if <> 15s remain
C $2028,3 Nancy berating us running out of time message
C $202B,3 Exit via start_chatter. #REGa still holds the BCD time $15, so the priority is 21
@ $202E label=tick_check_time_up
C $202E,4 Is time_bcd zero? Jump to tick_time_is_up if so
C $2032,4 time_up_state = 0
C $2036,4 user_input_mask = $FF (allow all keys)
C $203A,2 Loop back to #R$201A
@ $203C label=tick_time_is_up
C $203C,3 Point at "TIME UP" message
C $203F,3 Call setup_overlay_messages
C $2042,6 Return if speed > 0
C $2048,5 time_up_state = 2
C $204D,2 Index of "Your time's up" speech sample
C $204F,3 Exit via play_speech_hook
@ $2052 label=tick_check_credits
C $2052,5 Return if transition_control is non-zero
C $2057,8 Exit via check_user_input_quit_key if no credits remain
C $205F,1 Decrement credits [POKE $205F for Infinite credits]
C $2060,5 time_up_state = 3
C $2065,3 HL = $0115
C $2068,3 Self modify 'LD HL' @ #R$20A0 to load HL
C $206B,1 Return
@ $206C label=tick_check_restart
C $206C,5 Is fire pressed?
C $2071,2 Jump if not
N $2073 Resetting mission code.
C $2073,4 Reset time_up_state to zero
C $207A,5 Reset smash_level to zero
C $207F,2 Reset smash_counter to zero
C $2081,5 Set user input mask to allow everything through
C $2089,3 turbos = 3
C $2091,4 Increment retry_count
@ $2095 label=play_start_noise
C $2095,2 Index of start noise sample
C $2097,3 Exit via play_speech_hook
@ $209A label=tick_print_continue
C $209A,3 Print "CONTINUE THIS MISSION" messages
C $209D,3 Call setup_overlay_messages
C $20A0,3 <self modified>
C $20A3,1 H--
C $20A8,1 L--
C $20A9,1 A = L
C $20AA,1 Set carry to even/odd seconds
C $20AB,3 Effect 8 (bip), Priority 1
C $20AE,2 Jump if carry clear (even seconds)
C $20B0,1 Effect 9 (bow)
@ $20B1 label=tick_play_sfx
C $20B1,3 Call start_sfx
C $20B4,1 A = L
C $20B5,1 Set flags
C $20B8,1 A++
C $20B9,3 quit_state = A  (A is 1)
C $20BC,5 time_up_state = 4
@ $20C1 label=tick_set_digits
C $20C1,3 Self modify 'LD HL' @ #R$20A0 to load HL
C $20C4,1 A = L
C $20C5,2 A >>= 1
C $20C7,3 Load address of nn in "TIME nn"
C $20CA,2 CP 10
C $20CE,2 A = '1'
C $20D0,2 L = $00
C $20D2,2 Write the digits out
@ $20D4 label=tick_less_than_10
C $20D4,1 L = A
C $20D5,2 A = ' '
@ $20D7 label=tick_write_digits
C $20D7,1 *DE = A
C $20D8,3 A = L + $B0
C $20DB,1 DE++
C $20DC,1 *DE = A
C $20DD,1 Return
c $20DE Increments score in proportion to current speed
D $20DE Used by the routine at #R$0324.
D $20DE The low byte of speed is rotated using the carry out of the high byte, halved twice, then BCD corrected with any remaining carry folded in. What comes out is the low pair of BCD digits of the increment; the higher pairs are zero.
@ $20DE label=speed_score
C $20DE,3 Load speed into #REGhl
N $20E1 The increment is ((speed low byte << 1 | bit 0 of the high byte) & $FF) / 4, rounded. Bit 7 of the low byte is lost, so the increment is about (speed mod 128) / 2 rather than speed / 8.
C $20E1,1 Speed low byte
C $20E2,2 Bottom bit of #REGh moves to carry (#REGh now unused)
C $20E4,1 Rotate the carry in at bit 0; bit 7 of the speed low byte falls out
C $20E5,4 Divide by four
C $20E9,1 [Needless move]
C $20EA,2 Add carry in -- the bit shifted out by the second SRL, which rounds the divide by four to nearest
C $20EC,1 BCD correction
C $20ED,3 Zero high part of score increment
C $20F0,2 Exit via increment_score
c $20F2 Add a bonus
D $20F2 Used by the routines at #R$2148, #R$2E8E and #R$3FCF.
D $20F2 The bonus value is passed as five BCD digits in #REGde and #REGa like: 0bDDDDddddEEEEeeeeAAAAxxxxx, where x is not used.
D $20F2 The bonus value must have a single sequence of zeroes, e.g. "55000" is okay, but "50500" is not.
R $20F2 I:A Low nibble of bonus
R $20F2 I:DE High four nibbles of bonus
@ $20F2 label=add_bonus
C $20F2,1 Preserve #REGa
C $20F3,3 -> Byte after bonus digits buffer
C $20F6,2 Flag, set to $FF while digits are zero
C $20F8,1 Needless move
C $20F9,3 Call bonus_digit  -- final digit first
C $20FC,2 Top-bit terminate the bonus string
C $20FE,1 Load lowest digit
C $20FF,3 Call ab_high_nibble
C $2102,1 Load middle digits
C $2103,3 Call bonus_digit
C $2106,1 Load middle digits
C $2107,3 Call ab_high_nibble
C $210A,1 Load high digits
C $210B,3 Call bonus_digit
C $210E,1 Load high digits
C $210F,3 Call ab_high_nibble
C $2112,2 Exit via ab_exit
@ $2114 label=ab_high_nibble
C $2114,4 Shift the high digit down
@ $2118 label=bonus_digit
C $2118,2 Isolate low nibble
C $211A,2 If #REGa is not zero goto ab_non_zero
N $211C Digit is zero.
C $211C,4 Jump if the flag in #REGc is set
N $2120 We saw a non-zero-to-zero transition, so terminate.
C $2120,1 Discard return address
C $2121,2 Exit via ab_exit
@ $2123 label=ab_non_zero
C $2123,2 Set flag to zero now we've seen a non-zero digit
C $2125,2 Write digit out in reverse
C $2127,1 Return
@ $2128 label=ab_exit
C $212B,5 Set the trigger_bonus_flag
C $2130,1 A = B, then fall into increment_score with the bonus preserved
c $2131 Increments the score by (D,E,A)
D $2131 Used by the routines at #R$0F8E and #R$20DE.
R $2131 I:A Low byte of increment (low two digits)
R $2131 I:E Middle byte of increment (middle two digits)
R $2131 I:D High byte of increment (high two digits)
R $2131 O:A Corrupted
R $2131 O:HL Corrupted
@ $2131 label=increment_score
C $2131,3 HL = &score_bcd
C $2134,1 A += *HL
C $2135,1 BCD correct A
C $2136,2 *HL++ = A
C $2138,2 A = E + *HL + carry
C $213A,1 BCD correct A
C $213B,2 *HL++ = A
C $213D,2 A = D + *HL + carry
C $213F,1 BCD correct A
C $2140,2 *HL++ = A
C $2142,3 A = *HL + carry
C $2145,1 BCD correct A
C $2146,1 *HL = A
C $2147,1 Return
c $2148 Calculate overtake bonus
D $2148 Used by the routine at #R$0324.
D $2148 The bonus is 200 for each overtaken car and is reset on crashes.
D $2148 One iteration runs per pending overtake. Each advances the BCD accumulator by 2, up to a limit of $80, and passes it to #R$20F2 as the middle digit pair, so the bonus awarded is the accumulator times 100: $02 gives 200, $04 gives 400 and so on. The counter is cleared once they have all been paid.
@ $2148 label=calc_overtake_bonus
C $2148,5 If overtake_bonus_counter is zero then return
C $214D,1 Set iterations to no. of overtakes
C $214E,3 Point #REGhl at overtake_bonus_bcd
@ $2151 label=cob_loop
N $2151 Increment bonus by 2 up to a max of 128.
C $2151,3 Increment overtake_bonus_bcd by 2
C $2154,1 Perform BCD correction
C $2155,6 If A >= 128 then A = 128 (80 in BCD)
@ $215B label=cob_store_bcd
C $215B,1 Store new overtake_bonus_bcd
C $215C,1 Bank
N $215D Set bonus to N * 100.
C $215D,1 Set middle digits, in effect multiplying the bonus by 100
C $215E,1 Clear low digit
C $215F,1 Clear top two digits
C $2160,3 Call add_bonus
C $2163,1 Unbank
C $2164,2 Loop while #REGb > 0
C $2166,4 Clear overtake_bonus_counter
c $216B Update the turbo icons and scoreboard
D $216B Used by the routines at #R$0324 and #R$0445.
@ $216B label=update_turbos_and_scoreboard
@ $21A1 label=update_scoreboard
N $21A1 This entry point is used by the routines at #R$0324, #R$0445 and #R$15B8.
C $21A1,3 Check if stage has changed. #R$15B8 zeroes this when it initialises a stage, forcing a redraw
C $21A4,3 Avoid work if previously updated
C $21A7,3 Load <wanted_stage_number>
@ $21C2 label=us_bonus_start
C $21C2,3 Load <trigger_bonus_flag>
C $21C8,4 Clear it
c $21F2 Clear the bonus message area
D $21F2 Used by the routines at #R$0E6C and #R$216B.
@ $21F2 label=clear_bonus_area
@ $2246 label=plot_speed_only
C $2249,1 Bank
C $224A,4 Load speed into #REGde
N $224E Scale internal speed (0..511) to displayed speed by multiplying by 82 then discarding the bottom two digits.
C $224E,3 Initialise counter
C $2251,2 Do 7 digits / iterations
C $2253,2 Multiplier of 82 (a percentage: speed * multiplier / 100 = displayed speed)
@ $2255 label=ptad_speed_multiply_loop
C $2255,1 Shift one bit out
C $2256,2 Jump if not adding
C $2258,1 Add
C $2259,1 Double
C $225A,2 Loop
N $225C Count 10,000s.
C $225C,3 10000
C $225F,3 Initialise #REGd and #REGe counters to -1
C $2262,1 Clear carry for the SBC below
@ $2263 label=ptad_speed_10000s_loop
C $2263,1 Increment counter
C $2264,2 Decrease total by 10,000
C $2266,2 Loop until #REGhl goes negative
C $2268,1 Correct for overshoot
N $2269 Count 1,000s.
C $2269,1 Clear carry: the overshoot correction can set it
C $226A,3 1000
@ $226D label=plot_speed_1000s_loop
C $226D,1 Increment counter
C $226E,2 Decrease total by 1,000
C $2270,2 Loop until total goes negative
C $2272,1 Correct for overshoot
N $2273 Count 100s.
C $2273,1 Initialise counter (to zero not -1 as in previous cases)
C $2274,3 100
@ $2277 label=ptad_speed_100s_loop
C $2277,1 Increment counter
C $2278,2 Decrease total by 100
C $227A,2 Loop until total goes negative
C $227C,1 Correct for starting early
N $227D Plot speed digits.
N $227D We divide by 100 here by throwing away the bottom two digits.
C $227D,1 Stack 100s counter
C $227E,2 Stack 1,000s counter
C $2280,1 Get 10,000s counter
C $2281,4 Plot a digit for 10,000s
C $2285,4 Plot a digit for 1,000s
C $2289,3 Plot a digit for 100s
N $228C Time.
C $228F,1 Bank
C $2296,2 One pair of digits
C $2298,3 Call ptad_led_digits
N $229B Distance.
C $229B,3 Point #REGde at distance_bcd + 1 (the second of two BCD bytes)
C $22A2,4 H = High byte of distance
N $22A7 Count 1000s (no loop here - it's not required)
C $22A7,3 1,000
C $22AA,2 Decrease total by 1,000
C $22AC,2 BCD "10"
C $22AE,2 Jump if distance >= 1,000
C $22B0,1 Otherwise correct for overshoot
C $22B1,1 BCD "00"
N $22B2 Count 100s
C $22B2,3 100
@ $22B5 label=ptad_scores_distance_100s_loop
C $22B5,1 Increment counter
C $22B6,2 Decrease total by 100
C $22B8,3 Loop until total goes negative
C $22BB,1 Correct for overshoot
C $22BC,1 Correct for starting early
C $22BD,1 distance_bcd[1] = counter
N $22BE Count 10s
C $22BE,2 10 (#REGb's already zero)
C $22C0,1 Clear carry for the SBC below
C $22C1,2 #REGa = $F0 (BCD)
@ $22C3 label=ptad_scores_distance_10s_loop
C $22C3,2 Increment counter
C $22C5,1 Clear carry: ADD A,$10 sets it on the first pass
C $22C6,2 Decrease total by 10
C $22C8,3 Loop until total goes negative
C $22CB,1 Correct for overshoot
C $22CC,1 OR in the remainder
C $22CD,2 distance_bcd[0] = #REGa
C $22D2,1 Bank
C $22D3,3 Point #REGde at distance_bcd + 1 (two BCD bytes)
C $22D9,2 Two pairs of digits (4 digits)
C $22DB,3 Call ptad_led_digits
C $22E1,1 Bank
C $22E2,3 Point #REGde at score (four BCD bytes)
C $22E8,2 B = 4
@ $22EA label=ptad_led_digits
N $22EA Plots scoreboard digits (#REGde -> BCD) only if different than recorded values (#REGhl -> byte per digit). #REGb is the count.
C $22EA,1 Read a pair of digits (BCD)
C $22EB,1 Save digits for later
C $22EC,6 Unpack a BCD digit
C $22F2,3 If different than stored then plot
@ $22F9 label=ptad_led_next_half
C $22F9,1 Move to next recorded value
C $22FA,3 Examine next digit
C $22FD,3 If different than stored then plot
@ $2304 label=ptad_led_next_whole
C $2304,1 Move to next recorded value
C $2305,1 Move to next digits
C $2306,2 Loop until B is zero
C $2308,1 Return
@ $2309 label=ptad_led_plot_1st
C $2309,1 Update drawn digit
C $230A,3 Plot the digit
C $230D,2 Jump back to handle next digit (second half of a pair)
@ $230F label=ptad_led_plot_2nd
C $230F,1 Update drawn digit
C $2310,3 Plot the digit
C $2313,2 Jump back to handle hext digit (next whole pair)
c $2315 Get the address of an LED font digit
D $2315 Used by the routines at #R$2328 and #R$235C.
@ $2315 label=get_led_glyph
c $2328 Plot an LED font digit
D $2328 Used by the routine at #R$21F2.
@ $2328 label=ledfont_plot
c $2344 Copy one row of an LED font digit to both buffers
D $2344 Used by the routine at #R$2328.
@ $2344 label=ledfont_row
c $235C Plot a single height LED font character
D $235C Used by the routine at #R$216B.
@ $235C label=ledfont_plot_small
c $238C Draws anything that's not the road or the hero car
D $238C Used by the routines at #R$0324, #R$0445 and #R$08DC.
@ $238C label=draw_scene_objects
C $238C,6 Self modify 'LD HL' @ #R$363A to load $7B00
N $2392 Add 32 to the first 21 entries of tables $8E01 and $8E36. If meddled with this affects the height of elements.
C $2392,3 HL = $8E01
C $2395,3 DE = $8E36
C $2398,3 B = 21 iterations, C = 32 (added to table entries)
@ $239B label=dee_first_loop
C $239B,3 *HL += 32
C $239E,3 *DE += 32
C $23A1,1 DE++ (no wrapping since only 21 iterations)
C $23A2,1 HL++
C $23A3,2 Loop while #REGb > 0
N $23A5 Draw tunnel, if configured.
C $23A5,4 IY = $8E15
C $23A9,3 Self modified: either CALL draw_tunnel, or NOPs
C $23AC,2 IY--
C $23AE,3 Load road_buffer_offset.lo into #REGa
C $23B1,2 Add 115 so it's the right side objects data offset + 19
C $23B6,4 IX = $7CB0
C $23BA,3 Counter #REGb = 20, Stride #REGc = 32
@ $23BD label=dee_second_loop
C $23BD,4 Preserve IX, HL, BC
C $23C1,7 Call draw_hazard_sprites if n_hazards is set
C $23C8,3 Self modified: either CALL draw_helicopter, or NOPs
C $23CB,3 Self modified: either CALL draw_tunnel, or NOPs
C $23D2,1 Fetch from right side objs data
C $23D3,3 Jump to right hand stuff if non-zero -- a JR because dee_right_hand_stuff exits via JP, not RET, so CALL would leave a stale return address on the stack
@ $23D6 label=dee_continue_after_right_hand_done
N $23D6 ...
C $23D6,4 Advance #REGix by 2
C $23DA,3 Advance #REGhl by 32 (wrapping!)
C $23DE,1 Set flags
C $23DF,2 Jump to #R$2445 if non-zero -- left hand stuff, which jumps back here via JP, not RET, so CALL would leave a stale return address on the stack
@ $23E1 label=dee_continue_after_left_hand_done
C $23E1,4 Advance #REGix by 2
C $23E5,4 Advance #REGhl by -33 (wrapping!)
C $23E9,2 IY--
C $23EB,2 Loop to #R$23BD while #REGb > 0
N $23ED ..
C $23ED,3 Load self modified instructions from earlier
C $23F0,2 Return if drawing the helicopter
C $23F2,5 Return if floating_arrow is zero => no arrow
@ $23F7 label=dee_draw_floating_arrow
N $23F7 Draw the floating arrow.
C $23F7,3 Point #REGhl at floating_arrow_left_defn
C $23FC,3 Jump if floating_arrow is 1 => left facing arrow
C $23FF,3 Point #REGhl at floating_arrow_right_defn
@ $2404 label=dee_floating_arrow_chosen
C $2404,2 Set vertical position to 48
C $2406,1 Load width bytes
C $2407,1 Advance to flags
C $2408,1 Load flags
C $2409,3 BC' = BC
C $240C,1 E' = C (width bytes)
C $240D,2 C' = 0
C $240F,1 Unbank
C $2410,1 Advance to height
C $2411,2 Load height into #REGb
C $2413,4 Load bitmap address into #REGhl
C $2417,3 Exit via #R$2860 (plotting)
@ $241A label=dee_right_hand_stuff
N $241A Right hand object handling.
C $241A,1 E = A
C $241B,3 A = IX[1]  -- buffer offset/distance
C $241E,1 Set flags
C $241F,2 Back to dee_continue_after_right_hand_done if non-zero
C $2421,4 Preserve IX, HL, BC
C $2425,8 DE = E * 7
C $242D,4 Set return address to #R$243E (below)
C $2431,3 Load addrof_right_hand_handlers
C $2434,1 Index right_hand_handlers
C $2435,4 Read argument for routine into #REGde & advance
C $2439,4 Read address of routine into #REGhl
C $243D,1 Indirect jump
@ $243E label=dee_right__return
C $243E,4 Restore IX, HL, BC
C $2442,3 Continue
@ $2445 label=dee_left_hand_stuff
N $2445 Left hand object handling.
C $2445,1 E = A, the non-zero left side object type read at #R$23DD
C $2446,4 Jump if A == 2  -- this test not present for RHS
@ $244A label=dee_left__a_isnt_2
N $244A A != 2
C $244A,3 A = IX[1]  -- buffer offset/distance
C $244D,1 Set flags
C $244E,2 Back to dee_continue_after_left_hand_done if non-zero
@ $2450 label=dee_left__a_is_2
C $2450,4 Preserve IX, HL, BC
C $2454,8 DE = E * 7
C $245C,4 Set return address to #R$246D (below)
C $2460,3 Load addrof_left_hand_handlers
C $2463,1 Index left_hand_handlers
C $2464,4 Read argument for routine into #REGde & advance
C $2468,4 Read address of routine into #REGhl
N $246C #REGb still holds the dee_second_loop counter (20 down to 1), which the handlers use as the depth of this slot.
C $246C,1 Indirect jump  -- Call #R$25D4 #R$25D9 #R$26B5 #R$26BA #R$2723 etc.
@ $246D label=dee_left__return
C $246D,4 Restore IX, HL, BC
C $2471,3 Continue
c $2474 Draws overhead graphics
D $2474 This gets used on stage 3 when drawing the overhead structure graphics.
D $2474 #R$25D4 is called first if the second x-position entry is zero. The perspective y-scale for the current row gives the vertical offset, and the depth set pair index is the depth less one, capped at 9. The x-position entries either side of the current position then say whether the object is visible and how far it is clipped. The deck itself is drawn a row at a time: each depth has a row count and one solid fill byte per row, and every row is a single colour fill across the clipped width.
R $2474 I:B Depth scale index, which also picks the pair entry, 0 to 9
R $2474 I:DE Address of the stretchy object descriptors
R $2474 I:IX Pointer into the centre x-position table for this object slot
R $2474 I:IY Pointer into the height table for this object slot
@ $2474 label=draw_overhead
C $2474,4 Preserve
C $2478,3 A = IX[1]  -- buffer offset/distance
C $247B,1 Set flags
C $247F,4 Restore (restore DE to HL)
C $2483,1 HL++
C $2484,3 DE = wordat(HL); HL++
C $2487,2 DE += 2
C $2489,5 A = fast_counter & $E0
C $248E,1 L = A
C $2493,1 A -= L
C $2498,1 A -= L
C $2499,1 A += B
C $249A,1 L = A
C $249D,6 A = IY[0] - IY[$35]
C $24A3,1 C = A
C $24A4,1 A = *HL
C $24A5,1 L = A
C $24A6,2 SRL A
C $24A8,1 A += L
C $24A9,1 A -= C
C $24AA,3 Self modify 'SUB x' at $250B
C $24AD,2 A = B - 1
C $24B3,2 A = $09
@ $24B5 label=do_size_clamped
C $24B5,1 B = A
C $24B6,5 HL = A * 2 + DE
C $24BB,1 C = *HL
C $24BC,1 A = B
C $24BD,8 HL = (A * 3 + 20) + DE
C $24C7,3 A = IX[1]  -- buffer offset/distance
C $24CA,1 Set flags
C $24D7,2 A -= 8
C $24DF,1 D = A
@ $24E0 label=do_prev_entry
C $24E0,4 IX -= 2
C $24E6,3 A = IX[1]  -- buffer offset/distance
C $24E9,1 Set flags
C $24ED,4 A = IX[0] + C
C $24FD,1 E = A
@ $24FE label=do_set_fill_width
C $24FE,1 C = D
C $24FF,3 A = (E - C) * 2;
C $2505,3 *$253C = A   -- Self modify jump table target
C $2508,3 A = IY[$35]
C $250B,2 A -= <self modified>  -- self modified by $24AA
C $250F,1 A++
C $2510,1 B = *HL
C $2511,1 A -= B
C $2514,1 A += B
C $2515,1 B = A
@ $2516 label=do_read_next_ptr
C $2516,1 HL++
C $2517,3 DE = wordat(HL); HL++
@ $2535 label=do_continue
C $2535,1 DE++
C $2538,1 Return
@ $2539 label=do_draw
C $2539,1 A = *DE
C $253A,1 C = L
@ $253B label=do_fill_jump
C $253B,2 Self modified
C $253D,58 Store #REGa to #REGhl and advance, 29 times
C $2577,1 Store #REGa to #REGhl
C $25CD,3 Continue if it didn't roll over
c $25D4 Draws stretchy objects, such as trees
D $25D4 Used by the routine at #R$2474.
D $25D4 The entry point for left hand objects whose width grows as they get nearer. It picks #R$26FB as the per-segment drawing callback - that is what the #REGhl loaded here is for, and it is planted by self modification at #R$2635 and #R$26AB - then drops into the common stretchy object code.
D $25D4 Entry point for left hand objects.
R $25D4 I:B Depth index of the object
R $25D4 I:IX X-position table pointer
R $25D4 I:IY Height table pointer
@ $25D4 label=draw_stretchy_object_left
C $25D4,3 HL = $26FB  -- callback address
@ $25D9 label=draw_stretchy_object_right
N $25D9 Entry point for right hand objects.
C $25D9,3 HL = $273E  -- callback address
@ $25DC label=draw_stretchy_object_common
C $25DC,3 Self modify CALL at $2635 to call #REGhl
C $25DF,3 Self modify CALL at $26AB to call #REGhl
N $25E2 build A - an index into the road drawing tables.
N $25E2 See similar code at #R$5273.
C $25E2,5 A = fast_counter & $E0  -- top three bits
N $25E7 Scale 0..223 (in steps of 16) to 0..153, reducing A by 31.25%, mapping the incoming value to the 7x22 byte tables. So fast_counter indexes the rows of the table.
C $25E7,1 Copy for reducing
C $25E8,5 Divide A by 4 and subtract  -- nothing will rotate out due to AND $E0
C $25ED,5 Divide A by 16 and subtract
C $25F2,1 B here must be an additional table offset
N $25F3 Look up that value in the vertical table.
C $25F6,1 A = *HL
C $25F7,3 Self modify 'LD A,x' at #R$2643 to load A
C $25FA,1 Swap
C $25FB,7 A = min(B,10)
C $2602,5 DE = A * 2 - 1  -- the -1 accounts for later pointer position
C $2607,1 C = 0
C $2608,4 Self modify 'LD BC,xxxx' at #R$2622 to load DE
@ $260C label=dso_loop
C $260C,3 A = -C
C $260F,3 Self modify 'LD D,x' @ #R$276C to load A
C $2612,2 B = *HL - 1  -- read count byte from graphic stream, e.g. stretchy_shortpole + 0
C $2614,1 Return if count byte was 1 (terminator)
C $2615,1 Advance past count byte
C $2616,4 Read address of the depth set to #REGde, e.g. shortpole_bottom
C $261A,4 Preserve HL, IX, BC
C $261E,1 Swap
C $261F,3 DE = wordat(HL); HL++  -- this is the LOD pointer e.g. streetlampbody_bitmaps
N $2622 The self modified value is the byte offset of one (depth, offset) pair within the depth set's table of ten, computed at #R$2602 as min(depth, 10) * 2 - 1.
C $2622,4 HL += <self modified>  -- by $2608, this is the table offset from earlier
N $2626 #REGhl now points at this depth's pair: a byte kept for the dispatch at #R$2642, then an offset into the bitmaps #REGde points at.
C $2626,2 A = *HL++  -- e.g. 0
C $2628,3 HL = *HL  -- e.g. $56
C $262B,1 HL += DE  -- so HL's an offset from streetlampbody_bitmaps
C $262C,1 Restore BC
C $262D,1 B--   -- e.g. cmd byte 2 would be 0 after this
C $262E,2 Jump to dispatch for cmd bytes 3+
N $2630 Zero path => command byte was 2
C $2630,1 B = *HL
C $2631,2 HL -= 2
C $2633,1 Preserve BC
C $2634,1 B = A
C $2635,3 Call <self modified>  -- callback
@ $2638 label=dso_next_object
C $2638,1 Restore BC
C $2639,3 C += B
C $263C,3 Restore IX, HL
C $263F,3 Loop dso_loop
@ $2642 label=dso_dispatch
N $2642 Non-zero path
C $2642,1 Bank <byte[0] of table entry, loaded at #R$2626>
C $2643,2 A = <self modified>
N $2645 Dispatch ladder
C $2645,3 Jump if 3
C $2648,3 Jump if 4
C $264B,3 Jump if 5
C $264E,3 Jump if 6
C $2651,3 Jump if 7
C $2654,3 Jump if 8
C $2657,3 Jump to continue if 9
C $265A,1 A += A
C $265B,2 Continue
@ $265D label=dso_case_8
C $265D,4 A >>= 2
C $2661,2 Continue
@ $2663 label=dso_case_7
C $2663,2 A/2
C $2666,2 A/4
C $2668,1 A/2 + A/4
C $2669,2 Continue
@ $266B label=dso_case_6
C $266D,1 B = A
C $266E,4 B >>= 2
C $2672,1 A -= B
C $2673,2 Continue
@ $2675 label=dso_case_5
C $2675,1 B = A
C $2676,6 B >>= 3
C $267C,1 A += B
C $267D,2 Continue
@ $267F label=dso_case_4
C $2681,2 Continue
@ $2683 label=dso_case_3
C $2683,1 B = A
C $2686,1 A += B
@ $2687 label=dso_continue
C $2687,1 A -= C
C $268A,2 C was >= A
C $268C,2 A = 1
C $268E,1 B = A
C $2690,6 A = IY[$35] + 1 - C - B
C $2698,2 B += A
C $269A,1 A = B
C $269B,3 *$282D = A
C $269E,1 A = *HL
C $269F,2 HL -= 2
C $26A1,3 *$283E = A
C $26A4,2 A = $02
C $26A6,3 Self modify 'LD A,x' @ #R$27F4 to load 2
C $26AA,1 B = A
C $26AB,3 Call <self modified>
C $26AE,4 Self modify 'LD A,x' @ #R$27F4 to load 0
C $26B2,3 Loop to dso_next_object
c $26B5 Draws tunnel lights via the shared draw_object_left/right drawing code
D $26B5 The entry point for lights on the left hand side of the tunnel. It loads #R$26E1 (draw_object_left_entrypt) as the drawing callback and dispatches to the common object-drawing code with PUSH HL / RET.
R $26B5 I:B Depth index of the light, 0 being nearest. Offset added to the $E6xx address; the routine is skipped if it's >= 16
R $26B5 I:DE Depth set pointer for the light object
R $26B5 I:IX X-position table pointer
R $26B5 I:IY Height table pointer
@ $26B5 label=draw_tunnel_light_left
C $26B5,3 HL = $26E1
@ $26BA label=draw_tunnel_light_right
C $26BA,3 HL = $2724
@ $26BD label=draw_tunnel_light_common
C $26BD,4 Return if B >= 16
C $26C1,1 Push return address
C $26C2,5 A = fast_counter & $E0
N $26C7 Reduces A by 31.25%
C $26C7,1 L = A
C $26C8,4 L >>= 2
C $26CC,1 A -= L
C $26CD,4 L >>= 2
C $26D1,1 A -= L
C $26D2,1 A += B   -- B was passed in
C $26D3,1 L = A
C $26D6,1 A = *HL
C $26D7,8 A = (A>>2) - A
C $26DF,1 Return via earlier PUSH
c $26E0 Draws objects (left hand version)
@ $26E0 label=draw_object_left
C $26E0,1 A = 0
@ $26E1 label=draw_object_left_entrypt
C $26E1,3 Self modify 'LD D,x' @ #R$276C to load #REGa
C $26E4,7 A = min(B,10)
C $26EB,1 Put arg address in HL
C $26EC,3 DE = wordat(HL); HL++   -- loads address of turn_sign_lods
C $26EF,6 HL += A * 2 - 1   -- index the table
C $26F7,4 HL = *HL + DE   -- read as byte
@ $26FB label=*draw_object_left_stretchy_entrypt
N $26FB This entry point is used by the routine at #R$25D4.
C $2703,2 C = 0
C $2705,1 E = *HL
C $270D,1 E = *HL
C $270E,2 A &= $FC
C $2712,1 B = A
C $2716,2 Return if carry or zero
C $2718,1 D = A
C $2719,4 C = E - A
C $271D,1 A = D
c $2723 Draws objects (right hand version)
@ $2723 label=draw_object_right
C $2723,1 A = 0
@ $2724 label=draw_object_right_entrypt
C $2724,3 Self modify 'LD D,x' @ #R$276C to load #REGa
C $2727,7 A = min(B,10)
C $272E,1 Put arg address in HL
C $272F,3 DE = wordat(HL); HL++   -- loads address of turn_sign_lods
C $2732,6 HL += A * 2 - 1   -- index the table
C $2738,2 B = *HL++
C $273A,4 HL = *HL + DE   -- read as byte
@ $273E label=*draw_object_right_stretchy_entrypt
C $273E,3 A = IX[0]
C $2741,2 Test B's sign
C $2743,2 Jump if +ve
C $2745,1 A += B
C $2746,2 Jump
C $2748,1 A += B
C $2749,1 Return if carry
C $274A,1 Return if zero
C $274B,2 C = 0
@ $274D label=*draw_object_perspective_entrypt
N $274D This entry point is used by the routine at #R$26E0.
C $274D,4 A = (A & $FC) >> 2
C $2751,1 B = A
C $2752,1 E = *HL
C $2756,1 Is E < A?
C $276A,1 Bank width_bytes and carry (masked flag)
C $276B,1 Advance bitmap to height field
@ $276C label=doc_loop
C $276C,2 Load <self modified> {D=col_pos}
C $276E,6 A = IY[0] - IY[$35] {A=y_range}
@ $2776 label=doc_equal_heights
N $2776 Otherwise heights equal.
C $2776,4 A = IY[$35] + D {A=clip_rows}
C $277C,1 A++
C $277D,1 Load bitmap.height {D=bitmap_height}
C $277E,1 A -= D (height)
C $2781,1 A = 0, so the add below gives D: the row count is MIN(A + 1, height)
@ $2782 label=doc_potato
C $2782,1 A += D
C $2783,1 HL++
C $2784,2 D = 1 {D=bitmap_height}
@ $2788 label=doc_y_range_nonzero
C $2788,4 Jump if D is -ve
C $278C,1 A -= D
C $2790,1 A += D
C $2791,1 D = A
C $2798,3 A = IY[$35]
C $279C,3 A = *HL - 1 - D
C $279F,3 Jump if no carry
C $27A2,1 Discard the saved AF (rebalance the stack only; not reused)
C $27A3,3 Read A from 'LD A,x' @ #R$27F4 below
C $27A6,1 Set flags
C $27A7,1 Return if zero
C $27A8,3 Read A from 'LD D,x' @ #R$276C above
C $27AB,1 Read bitmap.height
C $27AC,1 A -= D
C $27AD,1 Return if positive
C $27AE,3 *$276D = A
C $27B1,4 A = *$282D - D
C $27B5,2 Return if carry or zero
C $27B7,3 *$282D = A
C $27BA,2 Loop
@ $27BC label=doc_loop_exit
C $27BC,1 A++
C $27BD,1 D++
C $27BE,1 HL++
@ $27BF label=doc_compute_bitmap
C $27C1,1 D = A
C $27C2,2 BC = C
C $27C4,4 HL = wordat(HL) + BC (padding)
C $27C9,3 Self modify 'LD HL,xxxx' @ #R$283A to load HL (bitmap ptr)
C $27CC,1 C = E
C $27CD,1 AF = DE (from $27C0 PUSH)
C $27CE,1 A--
@ $27D1 label=doc_multiplier
C $27D1,1 HL += BC
C $27D2,1 A--
C $27D6,1 B = D
C $27D7,2 D = 0  -- not self modified AFAICT
C $27F4,2 A = <self modified> inverted flag
C $27F6,1 Set flags
C $27FA,1 A--
c $2809 Sprite plotter: no mask, no flip
@ $2809 label=plot_sprite
C $2809,2 A >>= 1
C $280E,4 #REGix = Base of jump table
C $2820,3 BC = &plot_sprite_even
@ $2823 label=do_set_callbacks
C $2823,4 Self modify CALL at $2837
C $2827,4 Self modify JP at $2845
C $282C,3 A = <self modified> - B
C $2833,3 Self modify 'LD A,x' @ #R$282C
C $283A,3 HL = <self modified by $27C9>
C $283D,2 B = <self modified by $26A1>
C $2842,1 A += B
C $2843,1 B = A
@ $2848 label=plot_sprite_xxx_odd
C $2848,1 Increment #REGa for upcoming calculation
C $2849,4 Point #REGix at start of plot instructions
C $2855,4 Move result to #REGbc
C $2859,2 Add it to #REGix to complete the jump target
C $285B,3 BC = $294E
c $2860 Draw a masked sprite
D $2860 Used by the routines at #R$05E9, #R$216B, #R$238C, #R$3CC7 and #R$3DF9.
D $2860 There are no separate masks. The table at $8700 yields a mask for each pair of Mode 0 pixels: pixels of ink zero are transparent.
@ $2860 label=draw_masked_sprite
C $289D,3 Move result to #REGbc
C $28A0,2 Add it to #REGix to complete the jump target
@ $28A2 label=*plot_sprite_even
N $28A2 This entry point is used by the routine at #R$2723.
C $28A2,4 Save #REGsp to restore on exit (self modify)
@ $28AE label=ps_even_unbank_continue
C $28AE,1 Bank
C $28AE,1 Unbank
C $28AF,2 Next scanline
C $28AF,2 Decrement rows, jump if +ve
C $28B1,3 Restore original #REGsp (self modified)
C $28B4,1 Return (banked...)
C $28B4,1 Return
@ $28B5 label=ps_even_next
C $28B5,1 Calculate address of next bitmap scanline
C $28B5,1 Advance to start of next row
@ $28B6 label=plot_sprite_even_start
C $28B6,1 Put it in #REGsp (so we can use PUSH for speed)
C $28B6,1 Point #REGsp at the source data
C $28B7,1 Unbank
C $28B7,1 Bank
C $28B8,1 Preserve row start address
C $2934,3 Continue if it didn't roll over
C $2938,3 Continue
c $293B Continue plotting on odd columns
D $293B Used by the routine at #R$2860.
@ $293B label=plot_masked_odd
C $293B,1 Increment #REGa for upcoming calculation
C $293C,4 Point #REGix at start of plot instructions
C $2949,3 Move result to #REGbc
C $294C,2 Add it to #REGix to complete the jump target
@ $294E label=plot_sprite_odd_entrypt
C $294E,4 Save #REGsp to restore on exit (self modify)
@ $295A label=ps_odd_loop
C $295A,1 Bank
@ $295B label=ps_odd_continue
C $295B,2 Next scanline
C $295D,3 Restore original #REGsp (self modified)
C $2960,1 Return
@ $2961 label=ps_odd_next
C $2961,1 Calculate address of next bitmap scanline
@ $2962 label=plot_sprite_odd_start
C $2962,1 Put it in #REGsp (so we can use PUSH for speed)
C $2963,1 Unbank
C $2964,1 Preserve row start address
c $29E1 Plot flipped sprites (even columns)
D $29E1 Used by the routines at #R$2723 and #R$2860.
@ $29E1 label=plot_flipped_even
c $2AC8 Plot flipped sprites (odd columns)
D $2AC8 Used by the routine at #R$29E1.
@ $2AC8 label=plot_flipped_odd
c $2B9D Plot a sprite upside down
D $2B9D Used by the routine at #R$2723.
@ $2B9D label=plot_upside_down
c $2BEA Lays out roadside objects
D $2BEA Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $2BEA Two passes over up to 21 road slots. The first walks object_positions and turns the run of per-slot sizes into running totals, so each entry ends up holding where that slot's strip of objects starts.
D $2BEA The second reads the lanes byte for each slot from the road buffer and pushes a left and right pair of 16-bit x positions onto a stack growing down from $7D00. Bits 1 and 0 of the lane offset choose the table the left boundary comes from and bits 7 to 2 choose the one for the right; fork slots use the centre and centre right tables directly.
@ $2BEA label=layout_objects
C $2BEA,3 Load address of object_positions
C $2BED,2 21 iterations, one per road slot
N $2BEF object_positions is individual sizes. Turn them into positions.
C $2BEF,1 Initialise total to zero
@ $2BF0 label=lo_loop1
C $2BF0,1 Increment total by (HL)
C $2BF1,2 Write total back in place
C $2BF3,2 Loop lo_loop1 while #REGb > 0
N $2BF5 Setup addresses.
C $2BF5,4 Save #REGsp to restore on exit (self modify)
C $2BF9,3 Load #REGsp with $7D00 - where results will be stored (end of - stack is descending)
C $2BFE,3 Load road_buffer_offset.lo into #REGa
C $2C01,2 Add 64 so it's the lanes data offset
C $2C03,1 Finalised #REGde now points into lanes data
C $2C04,4 Load address of object_positions
C $2C08,2 21 iterations
C $2C0A,3 Load fork_visible
C $2C0D,1 Set flags
C $2C0E,3 Jump to lo_positions_loop if zero (passing iterations in #REGb)
@ $2C11 label=lo_fork_visible
N $2C11 Otherwise the road fork is visible.
C $2C11,3 Load fork_countdown
C $2C14,1 Set flags
C $2C15,2 Jump to lo_forking if forking
N $2C17 Fork is visible but not forking as yet.
C $2C17,1 Set iterations to fork_countdown
@ $2C18 label=lo_positions_loop
C $2C18,1 Read a lanes byte
C $2C19,1 Bank
C $2C1A,1 Copy lanes byte to #REGe
N $2C1B L = ~(IY[0] * 2). The doubling is the 16-bit stride of the x-position tables and the complement reverses the direction of travel through them: for a slot depth of N the pair of bytes read is the word at index 127 - N, counting back from the far end of the 128-entry table. ~(2N) is always odd, which is why the reads below take the high byte first and step down to the low one.
C $2C1B,3 Read from current index in object_positions array
C $2C1E,1 Double it for the 16-bit table stride
C $2C1F,1 Complement to index back from the end of the table
C $2C20,1 Move result to #REGl
N $2C21 Read left hand offset bits (0+1).
C $2C21,1 Copy lanes byte to #REGa
C $2C22,2 Isolate left hand offset bits
C $2C24,2 Jump if there's a left hand offset
N $2C26 Otherwise no left hand offset is set.
C $2C28,3 Load #REGbc from the table
C $2C2B,1 Store left hand value - then fallthrough
@ $2C2C label=lo_set_right_hand
C $2C2E,2 Jump to lo_load_and_store_right
@ $2C30 label=lo_left_offset
N $2C30 The left hand position of the road in #REGa is 1/2/3 here. Use that to select table $E8xx/$E9xx/$EAxx.
C $2C33,3 Load #REGbc from the table
C $2C36,1 Store left hand value
C $2C37,2 Shift bit 7 of lanes byte into carry (checked later)
C $2C39,2 Test former bit 6; set if tunnel, dirt track or fork (carry preserved)
C $2C3B,3 Jump to lo_normal_road if clear
C $2C3E,2 Jump to lo_set_right_hand if carry (dirt track or fork)
N $2C40 Otherwise it's a tunnel piece.
C $2C40,2 Set lane shift amount for 3 lanes
C $2C42,2 Jump to lo_set_table_right
@ $2C44 label=lo_normal_road
C $2C44,2 Set lane shift amount for 3 lanes
C $2C46,2 Jump to lo_set_table_right if 3 lane or 3/4 lane widening/narrowing
N $2C48 Otherwise it's 2 lane or 2/3 lane widening/narrowing.
C $2C48,1 Set lane shift amount for 2 lanes
@ $2C49 label=lo_set_table_right
C $2C49,2 Add #REGa to table high byte
@ $2C4B label=lo_load_and_store_right
C $2C4B,3 Load #REGbc from the table
C $2C4E,1 Store right hand value
C $2C4F,1 Unbank
C $2C50,2 Advance object_positions pointer
C $2C52,1 Advance lanes pointer
C $2C53,2 Loop to lo_positions_loop while #REGb > 0
N $2C55 $7D00 now contains pairs of 16-bit left,right object positions.
C $2C55,3 Load fork_countdown
C $2C58,1 Set flags
C $2C59,3 Jump to lo_return if zero (no fork)
@ $2C5C label=lo_forking
N $2C5C Otherwise we're about to fork.
C $2C5C,6 Calculate (21 - fork_countdown)
C $2C62,2 Jump to lo_return if zero: the fork is still 21 slots away, so no slot lies past it
C $2C64,1 Set iterations to above
@ $2C67 label=lo_fork_loop
C $2C67,6 L = ~(IY[0] * 2), the same reversed word index as #R$2C18 forms
C $2C6D,1 Step back by 256 to read from $EAxx (centre table)
C $2C6E,3 Load #REGde from table (reading high byte first)
C $2C71,1 Store left hand value
C $2C72,1 Restore pointer to read from $EBxx (centre right)
C $2C73,3 Load #REGde from table (reading low byte first)
C $2C76,1 Store right hand value
C $2C77,2 Advance object_positions pointer
C $2C79,2 Loop lo_fork_loop while #REGb > 0
@ $2C7B label=lo_return
C $2C7B,3 Restore original stack pointer (self modified above)
C $2C7E,1 Return
c $2C7F Cycles the three frame counters
D $2C7F Used by the routines at #R$0324 and #R$08DC.
D $2C7F Called once a frame. anim_counter cycles 0 to 3 every frame and frame_toggle alternates 0 and 1. The RET Z after the XOR bails out on the frames where frame_toggle becomes zero, so slow_anim_counter only cycles 0 to 3 on every other frame.
@ $2C7F label=cycle_counters
C $2C7F,8 Cycle #R$1769 0-1-2-3
C $2C87,5 Cycle #R$176A 0-1
C $2C8C,1 Return if it's zero
C $2C8D,6 Cycle #R$176B 0-1-2-3 at half rate
c $2C94 Checks for scenery collisions
D $2C94 Used by the routines at #R$0324 and #R$08DC.
D $2C94 Called every frame to see whether the hero car has left the road or hit something at the roadside.
D $2C94 If the fork is visible and the fork countdown has reached zero the whole job is handed to #R$2DF7. Otherwise the last two entries of the centre x-position table say whether the car is on the road, half off it or fully off, and that becomes off_road and the crash spin. Inside a tunnel going off the road means hitting a wall, and the high byte of road_pos picks which one.
D $2C94 Last, the right and then the left object IDs are read from the road buffer, their collision widths looked up, and #R$2DB9 is called if the car's horizontal position falls inside the object's zone.
@ $2C94 label=check_scenery_collisions
C $2C94,3 HL = 72, the default road_pos lower limit for animate_hero_car
C $2C97,3 DE = 472, the default road_pos upper limit
C $2C9A,1 Bank
C $2C9B,3 Load fork_visible
C $2C9E,1 Set flags
C $2C9F,2 Jump to csc_fork_not_visible_or_fork_in_progress if zero
N $2CA1 The fork is visible.
C $2CA1,3 Load fork_countdown
C $2CA4,1 Set flags
C $2CA5,3 Exit via check_fork_scenery_collisions if zero
N $2CA8 Currently forking.
C $2CA8,1 Decrement the fork_countdown value
C $2CA9,1 Return if fork_countdown is 1: no collision checks on the frame before the fork takes over
@ $2CAA label=csc_fork_not_visible_or_fork_in_progress
N $2CAA Check left hand side of car. $7CFE and $7CFC are the last two words of the page #R$2BEA fills: the left and right hand x-positions for the nearest road slice, pushed in that order from $7D00 downwards. They are rewritten every frame, which is why they vibrate in the debugger. They say where a roadside object on each side would stand, not that one is there.
C $2CAA,3 Read signed word at $7CFE
N $2CAD When car off road left       ~  176 When car half off road left  ~  133 When car in lane 1           ~  85 When car in lane 2           ~  38 When car in lane 3           ~ -36 When car in lane 4           ~ -84 When car half off road right ~ -153 When car off road right      ~ -186
C $2CAD,2 Set flags from sign of word: 0 when hero car on left side, 255 if right
C $2CAF,2 Jump to #R$2CCC if non-zero  -- right side
N $2CB1 Otherwise left side.
C $2CB1,9 Jump to #R$2CCC if HL < 64
C $2CBA,8 Jump to #R$2CD0 if HL < 106
C $2CC2,4 HL -= 133
C $2CC6,1 A++  -- A == 1 => partially off-road (note: A is zero here)
C $2CC7,2 Jump to csc_store_off_road if HL < 133 (note: INC A doesn't affect carry)
C $2CC9,1 A++  -- A == 2 => fully off-road
C $2CCA,2 Jump to csc_store_off_road
@ $2CCC label=csc_clear_trigger_lane_change_sfx
C $2CCC,4 trigger_left_hand_passed_object_sfx = 0. Reached only when the car is alongside the left hand object, which stops the passed-object sound effect from firing
@ $2CD0 label=csc_check_right_hand
N $2CD0 Check right hand side of car. Car off road left       ~ (not hit!) Car half off road left  ~ 0x170 ish Car in lane 1           ~ 0x164 Car in lane 2 ~ 0x117 Car in lane 3           ~ 0xe0 Car in lane 4           ~ 0x98 Car half off road right ~ 0x4e Car off road right      ~ 0x4b
C $2CD0,3 Read signed word at $7CFC -- the right hand x-position for the nearest slice, where #R$2CAA read the left
C $2CD3,2 Set flags from sign of word: 1 when hero car on left side, 0 if right
C $2CD5,2 Init value for trigger_right_hand_passed_object_sfx  -- this must stop the passed object sfx from playing
C $2CD7,2 Jump to #R$2CF5 if non-zero
C $2CD9,9 Jump to #R$2CF5 if HL >= 190
C $2CE2,9 Jump to #R$2CF8 if HL >= 142
C $2CEB,4 HL -= 124
C $2CEF,1 A++  -- A == 1 => partially off-road
C $2CF0,2 Jump to csc_store_off_road if no carry
C $2CF2,1 A++  -- A == 2 => fully off-road
C $2CF3,2 Jump to csc_store_off_road
@ $2CF5 label=csc_store_sfx_trigger
C $2CF5,3 trigger_right_hand_passed_object_sfx = A
@ $2CF8 label=csc_store_off_road
C $2CF8,3 off_road = A  -- 0/1/2 => on-road/one wheel off-road/both wheels off-road
C $2CFB,1 Set flags
C $2CFC,2 C = 0  (not self modified)
C $2CFE,2 Jump if not off road
N $2D00 Otherwise we're off-road.
C $2D00,3 Load road_buffer_offset.lo into #REGa
C $2D03,2 Add 64 so it's the lanes data offset
C $2D08,1 Read lane data byte
C $2D09,2 Test bit 6 -- clear for plain road, set for a tunnel,
C $2D0B,2 a fork or a dirt track. Jump if clear
C $2D0D,1 Test bit 7
C $2D0E,2 Jump if set
N $2D10 We arrive here if we're far into the tunnel.
C $2D10,2 Test bit 3 (was bit 2 before RLA)
C $2D12,3 Load road_pos high byte
C $2D15,2 Jump if bit 3 clear
C $2D17,1 C = A
C $2D18,2 A = 20
C $2D1A,1 Bank it
C $2D1B,3 A = C & 1
C $2D1E,3 Exit via scenery_hit
@ $2D21 label=csc_pick_tunnel_wall
C $2D21,3 HL = 209
C $2D24,3 DE = 405
C $2D27,1 Unbank from #R$2C9A
C $2D28,1 Set flags -- A is still road_pos high byte, loaded before the jump in; EXX doesn't touch AF
C $2D29,2 C = 1
C $2D2D,1 C = 2
@ $2D2E label=csc_hit_tunnel_wall
C $2D2E,1 Preserve BC
C $2D3B,1 Restore BC
@ $2D3C label=csc_store_crash_spin
C $2D3C,1 A = C
C $2D3D,3 ($3B51) = A
C $2D41,3 ($3B0B) = HL
C $2D44,4 ($3B19) = DE
C $2D48,1 Set flags from A (was C)
C $2D49,1 Return if non-zero
N $2D4A -- RIGHT SIDE OBJECT HIT CHECKING --
C $2D4A,3 Load road_buffer_offset.lo into #REGa
C $2D4D,2 Add 96 so it's the right side objects data offset
C $2D4F,1 Point #REGhl at road buffer right side objects data
C $2D50,1 Bank road buffer offset
C $2D53,3 Load road_buffer_offset.lo into #REGa
C $2D56,1 Top bit -> carry
C $2D57,1 Read a right side object data byte
C $2D58,2 Jump if top bit was clear
C $2D5A,1 L++ so the next entry is ORed in too
@ $2D5B label=csc_read_right_obj
C $2D5B,1 OR in the (next) byte
C $2D5C,2 Jump if it's zero -- no object
N $2D5E Build a graphics_defs address.
C $2D5E,12 HL = (*#R$5BD0)[A * 7]
N $2D6A Read collision values.
C $2D6F,1 DE = E, BC = C  -- #REGb is zero from #R$2D64 above
N $2D70 Check for collisions with scenery (right hand side).
C $2D70,3 HL = *$7CFC  -- near end of road drawing words (centre)... must be position of car
C $2D73,6 Jump to csc_check_left if HL >= BC
C $2D79,4 Jump to csc_check_left if HL < DE
C $2D7D,1 Bank speed cap
C $2D7E,1 Set flip flag to 0
C $2D7F,2 Jump to csc_hit_scenery
@ $2D81 label=csc_check_left
C $2D81,1 Unbank road buffer offset or/and bank mystery value in A
N $2D82 -- LEFT SIDE OBJECT HIT CHECKING --
C $2D82,2 Add 32 so it's the left side objects data offset
C $2D87,3 Load road_buffer_offset.lo into #REGa
C $2D8A,1 Top bit -> carry
C $2D8B,1 Read a left side object data byte
C $2D8C,2 Jump if top bit of road_buffer_offset.lo was clear
C $2D8E,1 Advance to next data byte
@ $2D8F label=csc_read_left_obj
C $2D8F,1 OR in the (next) byte
C $2D90,1 Return if combined value is zero -- no object
C $2D91,12 HL = (*#R$5BD6)[A * 7]  -- indexing left hand objects
N $2D9D Read collision values.
C $2D9D,2 C = *HL++  -- must be min/left hit coord
C $2D9F,2 E = *HL++  -- must be max/right hit coord
C $2DA1,1 A = *HL  -- a speed cap
C $2DA2,1 DE = E, BC = C  -- #REGb is zero from #R$2D97 above
N $2DA3 Check for collisions with scenery (left hand side).
C $2DA3,3 HL = *$7CFE  -- suspected position of car/road
C $2DA6,5 Return if HL < BC
C $2DAB,3 Return if HL >= DE
C $2DAE,1 Bank speed cap
C $2DAF,2 Set flip flag to 1
@ $2DB1 label=csc_hit_scenery
N $2DB1 Arrive here if hit scenery, e.g. drove into a tree or a lamp post.
C $2DB1,1 Preserve AF  -- suspected left hand flag
C $2DB2,3 Effect 4 (scenery crash), Priority 3
C $2DB5,3 Call start_sfx
C $2DB8,1 Restore AF
c $2DB9 Scenery was hit
D $2DB9 Used by the routines at #R$2C94, #R$2E8E and #R$3124.
D $2DB9 Sets up the crash state after hitting scenery or a tunnel wall. It returns at once if the car is already crashed, so a second hit during the spin does nothing. The spin speed starts at the greater of 24 and speed/16 + 16, and the speed the car decays to is the lesser of the current speed and the cap passed in #REGa'. The crash flags, the flip direction, the delay counter, the spin speed and that speed cap are then written out, the last two by self modifying #R$3ACB and #R$3AA3.
R $2DB9 I:A Flip flag: 0 for the right hand side, 1 for the left
R $2DB9 I:A' Speed cap: the crash starts at the lower of this and the current speed
@ $2DB9 label=scenery_hit
C $2DB9,3 Load address of the x in 'LD A,x' @ #R$3A9A (crashed flag)
C $2DBC,2 Set flags
C $2DBE,1 Return if already crashed
@ $2DBF label=sch_new_crash
C $2DBF,2 Set crashed flag
C $2DC1,3 *$3AE4 = A  -- set flip flag (0/1 = right/left)
C $2DC4,4 *$3B03 = A + 1
C $2DC8,5 *$3AFA = 5
C $2DCD,3 Load speed into #REGhl
C $2DD0,1 Preserve speed
C $2DD1,5 A = HL >> 1
C $2DD6,8 A = (A >> 3) + 16
C $2DDE,6 L = MAX(24, A)
@ $2DE4 label=sch_set_drift
C $2DE4,3 Self modify 'LD HL,$xxxx' @ #R$3ACB
C $2DE8,3 HL = A'
C $2DEB,1 Restore speed
C $2DED,2 HL -= DE
@ $2DF3 label=sch_exit
C $2DF3,3 Self modify 'LD BC' @ #R$3AA3 to load HL
C $2DF6,1 Return
c $2DF7 Checks for scenery collisions at a road fork
D $2DF7 Used by the routine at #R$2C94.
D $2DF7 The variant of #R$2C94 used once the fork is visible and the fork countdown has reached zero. Off-road is judged from the left and fork-right x-position tables rather than the centre ones, and the only object tested is the short pole on the side of the fork the player did not take.
R $2DF7 I:HL' Road position minimum, inherited from #R$2C94 and stored as is
R $2DF7 I:DE' Road position maximum, inherited from #R$2C94 and stored as is
@ $2DF7 label=check_fork_scenery_collisions
C $2DF7,3 HL = *$7AFE  -- checking the final word of the road drawing (left) table
C $2DFA,1 A = H  (0 or 255)
C $2DFB,1 Set flags
C $2DFC,2 Jump to fc_check_right_side if A isn't zero
C $2DFE,9 Jump to #R$2E11 if HL < $6A
C $2E07,4 HL -= $85
C $2E0B,1 A++  -- A == 1 => partially off-road
C $2E0C,2 Jump to fc_not_fork_set if HL < $85
C $2E0E,1 A++  -- A == 2 => fully off-road
C $2E0F,2 Jump to fc_not_fork_set
@ $2E11 label=fc_check_right_side
C $2E11,3 HL = *$7FFC
C $2E14,1 A = H
C $2E15,1 Set flags
C $2E16,2 A = 0
C $2E18,2 JR NZ,fc_not_fork_set
C $2E1A,9 Jump to fc_not_fork_set if HL >= $8E
C $2E23,4 HL -= $7C
C $2E27,1 A++  -- A == 1 => partially off-road
C $2E28,2 Jump to fc_not_fork_set if HL >= $7C
C $2E2A,1 A++  -- A == 2 => fully off-road
@ $2E2B label=fc_not_fork_set
N $2E2B Set the off-road flag etc.
C $2E2B,3 off_road = A
C $2E2E,4 *$3B51 = 0
C $2E33,3 *$3B0B = HL
C $2E36,4 *$3B19 = DE
C $2E3A,6 Jump to #R$2E5D if fork_taken was 1 (right fork taken)
C $2E40,3 Get address of right hand short pole object
C $2E43,2 C = *HL++  -- max object boundary
C $2E45,2 E = *HL++  -- min object boundary
C $2E47,1 A = *HL  -- unused
C $2E48,2 B = 0
C $2E4A,1 D = B
C $2E4B,3 HL = *$7CFE
C $2E4E,5 Return if HL >= BC
C $2E53,3 Return if HL < DE
C $2E56,2 A = $8C  -- the speed cap #R$2DB9 takes in #REGa'
C $2E58,1 Bank
C $2E59,1 A = 0  -- flip right, per #R$2DB9's #REGa
C $2E5A,3 Exit via csc_hit_scenery
@ $2E5D label=fc_check_left_pole
C $2E5D,3 HL = *$5BD8
C $2E60,2 C = *HL++
C $2E62,2 E = *HL++
C $2E64,2 B = 0
C $2E66,1 D = B
C $2E67,3 HL = *$7CFC
C $2E6A,5 Return if HL < BC
C $2E6F,3 Return if HL >= DE
C $2E72,2 A = $8C  -- the speed cap #R$2DB9 takes in #REGa'
C $2E74,1 Bank
C $2E75,2 A = 1  -- flip left, per #R$2DB9's #REGa
C $2E77,3 Exit via csc_hit_scenery
b $2E7A Hazard template
D $2E7A $309C copies these 20 bytes to hazards array.
@ $2E7A label=hazard_template
B $2E7A,1,1 Used flag
B $2E7B,8,8 +1 distance (21), +2 to +7 zero (position, clip, fraction, road position, column, hit timer), +8 collision width
W $2E83,2,2
W $2E85,2,2 Routine at #R$3124
W $2E87,2,2
B $2E89,5,5 +15 flags ($80), +16 to +19 zero (wobble, lane, target lane, plot mode)
c $2E8E Perp car behaviour
D $2E8E This gets called whenever the perp is within sight of the hero car. It moves the perp to avoid other vehicles etc.
D $2E8E IX[7], the hit timer, picks one of three paths on entry. Positive means the perp has just been hit: apply the crash penalty, add the bonus and set the timer to $FC. Negative means the post-hit cooldown is still running: count it up towards zero and return, ignoring input. Zero is the normal frame.
D $2E8E A normal frame first walks the five non-perp slots for an active vehicle in the perp's lane and within range, which forces a random lane change. It then picks a lane by a random +/-1 walk biased by the road width, clamps that to the spawn lane bounds, slides the horizontal position toward it and finally scales the perp's approach speed by the distance remaining.
D $2E8E Exit if we've caught the perp.
R $2E8E I:IX Address of hazard[0] (the perp)
@ $2E8E label=perp_behaviour
C $2E8E,5 Return if perp_caught_phase > 0
N $2E93 Start the chase if required (enables flashing lights, smash bar, sirens, etc.)
C $2E93,7 Call start_chase if sighted_flag is zero
N $2E9A IX[7] is the hit timer. #R$2FE1 sets it to $FC after a smash and the INC below counts it back up, so the four frames it takes to reach zero are the perp's post-hit cooldown, during which the rest of this routine is skipped.
C $2E9A,3 Read IX[7] e.g. $16B1  -- the hit timer
C $2E9D,1 Set flags
C $2E9E,2 Jump if zero  -- cooldown finished
C $2EA0,3 Jump to set delay if positive
N $2EA3 Otherwise #REGa is negative.
N $2EA3 This line gets hit 4 times when we smash into the perp's car - matching the $FC value it's reset to.
C $2EA3,3 IX[7]++
C $2EA6,1 Return if non-zero
@ $2EA7 label=pb_is_zero
N $2EA7 IX[7] must be zero to arrive here. We now iterate over all non-perp hazards.
C $2EA7,2 Preserve #REGiy
C $2EA9,3 Read perp's distance (buffer offset) into #REGc
C $2EAC,2 5 iterations
C $2EAE,4 Point #REGiy at hazards[1]
C $2EB2,3 Stride of hazards is 20 bytes
@ $2EB5 label=pb_find_unused_hazard_loop
C $2EB5,6 If the hazard is active then jump to #R$2EC3
@ $2EBB label=pb_find_unused_hazard_continue
C $2EBB,2 Move to next hazard
C $2EBD,2 Loop while #REGb
C $2EBF,2 Restore #REGiy
C $2EC1,2 Jump to #R$2EE6
@ $2EC3 label=pb_ensure_vehicle
C $2EC3,3 Read IY[15]. It's $80 for vehicles, 0+ for hazards or $FF if unused
C $2EC6,4 If the top bit is clear then it's not a vehicle, continue to next hazard
N $2ECA Calculate distance between current hazard and the perp.
C $2ECA,4 A = IY[1] - <perp distance>
C $2ECE,3 Jump to pb_check_range if car/hazard further than perp
N $2ED1 Otherwise car is behind perp...
C $2ED1,2 Carry if the vehicle is at most 2 steps nearer than the perp
C $2ED3,2 Jump to pb_range_test
@ $2ED5 label=pb_check_range
C $2ED5,2 Carry if the vehicle is 0-2 steps further than the perp
@ $2ED7 label=pb_range_test
C $2ED7,2 Continue to next hazard unless the vehicle is within 2 steps of the perp
C $2ED9,3 A = IY[17]  -- lane
C $2EDC,3 Compare to IX[18]  -- compare to perp's lane
C $2EDF,3 Jump if not equal - continue to next hazard
N $2EE2 So the lanes match.
C $2EE2,2 Restore #REGiy pushed at #R$2EA7
C $2EE4,2 Jump to pb_random_move_left_or_right
@ $2EE6 label=pb_check_changing_lane_flag
C $2EE6,2 A = <self modified>  -- "changing lane" flag, written at #R$2F92: 1 while the perp is still sliding towards its target lane, 0 once it has arrived
C $2EE8,3 Jump to pb_check_lane if non-zero
N $2EEB Not mid lane-change, so a new one may be started -- but only once the perp is within 7 slots of the player.
C $2EEB,3 A = perp's distance (IX+1)
C $2EEE,4 Jump to pb_check_lane if A >= 7
N $2EF2 Delay between perp lane changes: lane_change_timer counts down; on zero it resets to perp_lane_change_base + (rng() & 31).
N $2EF2 In-place decrementing counter.
C $2EF2,3 A = <self modified> - 1  -- Self modified below
C $2EF5,2 Jump to pb_update_counter if non-zero
N $2EF7 When it hits zero we pick a random number...
C $2EF7,1 C incremented but immediately overwritten by rng() below -- no effect
C $2EF8,6 C = rng() & 31
N $2EFE Timer hit zero: reload it from perp_lane_change_base + C
C $2EFE,4 A = perp_lane_change_base + C
@ $2F02 label=pb_update_counter
C $2F02,3 Self modify 'LD A,x' at #R$2EF2 (above) to load A
N $2F05 This smells like it's detecting position and turning that into lanes. The values are like those used by get_spawn_lanes.
C $2F05,8 HL = road_pos - 164
C $2F0D,3 BC = $0404
C $2F10,2 Jump to #R$2F26 if HL < 164
C $2F12,2 DE = $0046
C $2F14,1 BC = $0304
C $2F15,2 HL -= DE  -- includes previous
C $2F17,2 Jump to #R$2F26 if HL < 70
C $2F19,2 BC = $0203
C $2F1B,2 HL -= DE  -- includes previous
C $2F1D,2 Jump to #R$2F26 if HL < 70
C $2F1F,2 BC = $0102
C $2F21,2 HL -= DE  -- includes previous
C $2F23,2 Jump to #R$2F26 if HL < 70
C $2F25,1 BC = $0101
@ $2F26 label=pb_check_lane_bounds
C $2F26,3 Read current_lane
C $2F29,3 Jump to pb_random_move_left_or_right if A == C
C $2F2C,3 Jump to pb_check_lane if A != B
@ $2F2F label=pb_random_move_left_or_right
C $2F2F,3 Read current_lane
C $2F32,3 Generate a random byte
C $2F35,1 Increment current_lane
C $2F36,4 Jump if random value is positive
C $2F3A,2 Otherwise decrement current_lane (twice to counter earlier increment)
@ $2F3C label=pb_clamping
C $2F3C,1 Copy current_lane
C $2F3D,1 Set flags
C $2F3E,2 Delta = 2
C $2F40,3 Jump if current_lane is zero  -- new current_lane will be 2
C $2F43,4 Jump if current_lane < 5: lanes 1-4 need no change
N $2F47 Arrive here if the updated current_lane is >= 5.
C $2F47,2 Delta = -2  -- new current_lane will be 3+
@ $2F49 label=pb_change_lane_by_delta
C $2F49,1 Change A by delta
@ $2F4A label=pb_set_current_lane
C $2F4A,3 Update current_lane
@ $2F4D label=pb_check_lane
C $2F4D,3 Read buffer offset/distance
C $2F50,3 Call get_spawn_lanes
C $2F53,3 Read current_lane from IX[18]
C $2F56,3 Jump to pb_min_lane_set/#R$2F5E if current_lane >= min_lane
N $2F59 Otherwise the perp needs to move right to stay on the road.
C $2F59,2 Move right by two lanes: stepping two lands the perp inside the legal band rather than on its boundary, where the next random walk could step straight back out
C $2F5B,3 Update current_lane
@ $2F5E label=pb_min_lane_set
C $2F5E,5 Jump to pb_reread_current_lane/#R$2F68 if current_lane <= max_lane
N $2F63 Otherwise the perp needs to move left to stay on the road.
C $2F63,2 Move left by two lanes
C $2F65,3 Update current_lane
@ $2F68 label=pb_reread_current_lane
N $2F68 current_lane is 1/2/3/4
C $2F68,3 Re-read current_lane. Redundant: #REGa already holds it on every path here
C $2F6B,5 Load address of hazard_pos_speed[current_lane]
C $2F70,4 Compare horizontal position IX[5] with table value
N $2F74 #REGc is the changing-lane flag: 1 while the perp is still moving toward its target lane, 0 once it has arrived. The position is bumped by +/-10 a frame until it does.
C $2F74,2 Set flag indicating we're changing lane
@ $2F76 label=pb_check_low
C $2F76,4 Jump with C==1 if horizontal position <= table value Carry means horizontal position < table value, i.e. we're left of target; A72E checks moving right
C $2F7A,4 Move 10 left, but snap to the table value if that would underflow
C $2F7E,1 Compare with table value (again)
C $2F7F,2 Jump with C==1 if (horizontal position - 10) was >= table value
@ $2F81 label=pb_set_lane_from_table_1
N $2F81 Redundant code path; jump to pb_set_lane_from_table_2 instead.
C $2F81,1 Decrement 1 to 0 so we're not changing lane
C $2F82,1 Read table value
C $2F83,2 Jump to pb_set_horz_pos
@ $2F85 label=pb_check_high
C $2F85,4 Move 10 right, but snap to the table value if that would overflow
C $2F89,1 Compare with table value
C $2F8A,2 Jump with C==1 if (horizontal position + 10) was < table value
@ $2F8C label=pb_set_lane_from_table_2
C $2F8C,1 Decrement 1 to 0 so we're not changing lane
C $2F8D,1 Read table value
@ $2F8E label=pb_set_horz_pos
C $2F8E,3 Set horizontal position
C $2F91,4 Self modify 'LD A' @ #R$2EE6 to load #REGc  -- changing lane flag will be 0 or 1
C $2F95,2 A = <self modified>  -- delay counter
C $2F97,1 Set flags
C $2F98,3 DE = 30  -- the step added per unit of distance still to close
C $2F9B,3 HL = 230  -- the perp's base approach rate
C $2F9E,2 Jump pb_bypass if non-zero  -- bypasses all the delay stuff
N $2FA0 Countdown+rng stuff again... as at #R$2EF2
N $2FA0 In-place decrementing counter.
C $2FA0,3 A = <self modified> - 1  -- Self modified below
C $2FA3,3 Self modify 'LD A,x' @ #R$2FA0 (above) to load A
C $2FA6,2 Jump to pb_close_range if non-zero
N $2FA8 When it hits zero we pick a random number...
C $2FA8,1 Preserve the accumulator, still $00E6 here
C $2FA9,3 Generate a random byte
C $2FAC,1 Restore HL
C $2FAD,7 A = perp_approach_base + (random value & 15), the inner approach timer reloaded from the per-stage base delay at #R$5BF2 plus a random 0 to 15
C $2FB4,3 Self modify 'LD A,x' @ #R$2FA0 (above) to load A
C $2FB7,2 A = 10  -- reset the delay loop
@ $2FB9 label=pb_bypass
N $2FB9 Count down outer delay loop.
C $2FB9,1 A--
C $2FBA,3 Self modify 'LD A,x' @ #R$2F95 (above) to load A
C $2FBD,2 Jump to pb_close_range if zero
N $2FBF #REGix still points at the perp's slot, hazard[0] at $16AA.
C $2FBF,3 A = IX[1], the perp's distance
C $2FC2,4 Jump if A >= 13 -- too far
N $2FC6 Distance to perp is 12 or less.
N $2FC6 HL += (13 - A) * DE    HL is 230, DE is 30
N $2FC6 The nearer the perp is, the more of these steps run, so its approach rate climbs as the gap closes.
C $2FC6,4 B = (13 - A)  -- iterations
@ $2FCA label=pb_mult_loop
C $2FCA,1 HL += 30
C $2FCB,2 Loop while #REGb > 0
@ $2FCD label=pb_close_range
C $2FCD,5 A = IX[1] - 6  -- load hazard_1 distance byte / buffer offset again
C $2FD2,2 Jump to pb_store_exit if A >= 6
N $2FD4 Distance to perp is 5 or less.
C $2FD4,2 Put back most of what we just subtracted
C $2FD6,3 Multiply by 8
N $2FD9 #REGa is then discarded - the three shifts are dead. Only the extra step below has any effect, giving the perp one more increment when it is very close.
C $2FD9,1 HL += DE
@ $2FDA label=pb_store_exit
C $2FDA,6 wordat(IX + 13) = HL  -- store the perp's approach rate, whole units in the high byte and fractional in the low
C $2FE0,1 Return
@ $2FE1 label=pb_set_delay
C $2FE1,4 IX[7] = $FC  -- four frames of post-hit cooldown, read back at the top of #R$2E8E. Raise it and the perp gets away
C $2FE5,5 Jump if A < 3  -- preserve A
C $2FEA,2 A -= 3  -- 0..
@ $2FEC label=pb_check_boost
C $2FEC,1 Bank
C $2FED,3 Load turbo boost time remaining (60..0)
C $2FF0,1 Set flags
C $2FF1,2 200 when not boosting
C $2FF3,2 Jump if not boosting
C $2FF5,2 230 when boosting
@ $2FF7 label=pb_not_boosting
C $2FF7,1 Bank the chosen value (200 or 230) for later; A now holds whatever was banked before this exchange, not the chosen value
C $2FF8,3 Call scenery_hit
C $2FFB,3 Read #REGhl from 'LD BC,x' @ #R$3AA3  -- a value set when crashed
C $2FFE,4 Add 40 to it
C $3002,3 Self modify 'LD BC,x' @ #R$3AA3
C $3005,2 Zero bonus high digit
C $3007,1 Restore #REGa which holds IX[7] and flags from earlier
C $3008,4 Put a call to 'smash' on the stack
C $300C,2 Jump if no carry
C $300E,4 Jump if A == 2
C $3012,1 Put another call to smash on the stack
N $3013 Otherwise queue a second smash and use 4 for the bonus high digit.
C $3013,2 Set bonus high digit to 4
@ $3015 label=pb_add_stage_bonus
C $3015,5 Add wanted_stage_number to #REGd (could be 0 or 4)
C $301A,2 Zero bonus middle digit(s)
C $301C,6 Jump if retry_count is zero
C $3022,1 High digit(s) of bonus
C $3023,1 Set top two digits of bonus
C $3024,4 Move digit into position
C $3028,1 Set middle digits of bonus
@ $3029 label=pb_retry_was_zero
C $3029,1 Clear low digits of bonus
C $302A,3 Call add_bonus
C $302D,2 Make the next 5 calls skip the approach countdown at #R$2FA0
C $302F,3 Self modify 'LD A' @ #R$2F95 to load A  -- delay counter
C $3032,3 Point #REGhl at smash_chatter ("BEAR DOWN" / "OH MAN" / etc.)
C $3035,3 Call start_chatter (priority 5)
C $3038,3 Effect 3 (car crash), Priority 1
b $303E Horizontal positions and speeds of hazard vehicles
D $303E Three groups of four horizontal position values. Indexed by lane number [0..3]. Offset +4 is used when spawning cars before the perp is sighted. Offset +8 is used when sighted.
@ $303E label=hazard_pos_speed
B $303E,4,4 positions the hazard will align with
B $3042,4,4 used when perp has not been sighted
B $3046,4,4 used when perp is sighted
c $304A Spawns cars
D $304A Used by the routines at #R$0324 and #R$08DC.
D $304A A new traffic car goes into an empty hazard slot each time the self modified spawn counter reaches zero. Nothing happens while perp_caught_phase or dont_spawn_cars is set, or while allow_spawning is zero. The counter comes down by allow_spawning, 1 or 2, per call; when it fires the next delay is taken from car_spawn_delay plus a random 0 to 15, and 25 more once the perp has been sighted.
D $304A The five non-perp hazard slots are then walked for a free one. If three or more vehicles are already out it gives up. Otherwise the template is copied into the slot, a random lane is picked and clamped to the road, the starting horizontal position and speed come from hazard_pos_speed, and a random car bitmap is assigned - avoiding the one that looks like the perp once the perp has been sighted.
@ $304A label=spawn_cars
N $304A Return without spawning anything if perp_caught_phase is non-zero or the dont_spawn_cars flag is set.
C $304A,4 Load perp_caught_phase as #REGc
C $304E,3 Load dont_spawn_cars as #REGa
C $3051,1 Merge them together
C $3052,1 Return if either has set bits
N $3053 Return without spawning anything if allow_spawning is zero.
C $3053,3 Load allow_spawning
C $3056,2 Return if it's zero
N $3058 Reduce inline spawn delay counter by the value of allow_spawning (1 or 2 here).
C $3058,4 Calculate <self modified counter> - allow_spawning
C $305C,3 Self modify above ADD instruction
C $305F,1 Return unless counter hits zero (adding positive delay counter to negative #REGa will normally carry)
N $3060 Start spawning cars.
C $3060,3 Generate a random byte
C $3063,2 Take the bottom four bits of the result
C $3065,1 Put it in #REGc
C $3066,4 Load and test sighted_flag
C $306A,3 Load the current stage's car_spawn_delay
C $306D,2 Jump if sighted_flag was zero (don't increase the spawn delay)
@ $306F label=sc_increase_spawn_delay
N $306F Perp was sighted so increase the spawn delay by 25.
C $306F,2 Increase spawn delay by 25
@ $3071 label=sc_set_spawn_delay
C $3071,1 Add random factor (0..15) in #REGc to delay
C $3072,3 Self modify spawn delay counter above
N $3075 Now walk the hazards array to find an unused slot.
C $3075,3 #REGb = 5 iterations; #REGc = is-a-vehicle flags initialised to zero
C $3078,4 Point #REGix at hazards[1]
C $307C,3 Stride of hazards is 20 bytes
@ $307F label=sc_find_unused_hazard_loop
C $307F,6 If hazard is unused jump to sc_fill_in
C $3085,3 Read IX[15]. Top bit is set for vehicles
C $3088,4 If the top bit is clear then it's not a vehicle, continue to next hazard
C $308C,2 Shift is-a-vehicle flag into #REGc
@ $308E label=sc_continue
C $308E,2 Advance to next hazard
C $3090,2 Loop to sc_find_unused_hazard_loop while #REGb > 0
C $3092,1 Return
@ $3093 label=sc_fill_in
N $3093 Don't spawn if there are three or more cars already spawned.
C $3093,3 Return if bit 2 of flags is set
N $3096 Copy template hazard to unused slot.
C $3096,3 Copy destination address to #REGde so we can LDIR
C $3099,3 Size of hazard is 20 bytes
C $309C,3 Point #REGhl at hazard_template
C $309F,2 Copy hazard_template
N $30A1 Select a random lane in which to spawn the hazard.
C $30A1,2 Buffer offset of 20 for get_spawn_lanes
C $30A3,3 Call get_spawn_lanes to get valid spawning range (#REGb,#REGc = min,max)
C $30A6,3 Generate a random byte
C $30A9,2 Take the bottom two bits of the result
N $30AB Clamp new lane to valid range.
C $30AB,1 Add to minimum lane, result is new lane
C $30AC,1 Compare new lane to maximum lane
C $30AD,2 Jump if less than or equal
C $30AF,1 Otherwise set to maximum lane
@ $30B0 label=sc_set_lane
C $30B0,3 Set IX[17] (current lane) to the new lane
C $30B3,3 Set IX[18] (target lane) to the new lane too, so a fresh spawn has nothing to slide towards
N $30B6 Copy hazard_pos_speed values to hazard position and speed.
C $30B6,3 Load address of #R$303E table (but start a byte earlier so it's 1-indexed)
C $30B9,4 Index the table
C $30BD,1 Load horizontal position from table
C $30BE,3 Set new horizontal position
C $30C1,4 Load and test sighted_flag
C $30C5,2 Set offset to 4 by default
C $30C7,2 Jump if not sighted
C $30C9,1 Double offset to 8 if sighted
@ $30CA label=sc_have_offset
C $30CA,2 Add offset to previously computed table address (#REGb is zero)
C $30CC,4 Set speed from table
N $30D0 Now pick a random car LOD to show.
C $30D0,3 Generate a random byte with which we shall select a LOD
C $30D3,2 Isolate two bits, shifted up by one (giving a valid array byte offset of 0/2/4/6)
C $30D5,1 Copy to #REGc
N $30D6 If we've sighted the perp then don't spawn any generic cars (offset 6) since they look just like the perp's. Instead use offset 4.
C $30D6,4 Load and test sighted_flag
C $30DA,2 Jump if not sighted - use random offset
C $30DC,2 If sighted set #REGa to 6 (LOD offset of generic car)
C $30DE,1 Compare with random LOD offset
C $30DF,2 Jump to sc_set_lod if different
C $30E1,2 Decrement offset from 6 to 4
@ $30E3 label=sc_set_lod
C $30E3,2 Clear #REGb so we can use full offset as #REGbc
C $30E5,3 Load address of lods_vehicles (first of generic car LODs)
C $30E8,1 Index array
C $30E9,9 Set hazard's LOD address to #REGhl (IX+9)
C $30F2,1 Return
c $30F3 Returns the range of lanes that cars or hazards should spawn within
D $30F3 Used by the routines at #R$2E8E, #R$304A and #R$3124.
D $30F3 Returning (1,1) means that cars will only spawn in the leftmost lane; returning (3,4) makes them spawn in the third or fourth lane; and so on.
D $30F3 The lanes byte at the given road buffer offset decides. (1,4) is a four lane road, a dirt track or a fork; (1,3) a three lane road or a tunnel; (2,4) a three lane road biased right; (1,2) a two lane road biased left; and (3,4) a two lane road biased right.
R $30F3 I:C Additional lanes buffer offset (e.g. 20)
R $30F3 O:B Lowest lane
R $30F3 O:C Highest lane
@ $30F3 label=get_spawn_lanes
C $30F3,6 Calculate [current buffer offset] + [lanes offset of 64] + 2 bytes + [additional buffer offset] (wrapping around)
C $30FC,1 Read lanes_byte
C $30FD,1 Set flags
C $30FE,3 Set lowest lane = 1, highest lane = 4
C $3101,1 Return if lanes_byte was zero (4 lanes)
C $3102,1 Preserve lanes_byte
C $3103,5 Return if ((lanes_byte & $C1) == $C1) (4 lane dirt track) [would also choose 2 lane dirt track but that's nonstandard]
C $3108,2 Test for tunnel (three lanes)
C $310A,3 Set lowest = 1, highest = 3
C $310D,1 Return if tunnel
C $310E,3 Compute (lanes_byte & $82)
C $3111,1 Set carry from top bit while discarding it
C $3112,2 Jump to #R$311C if top bit not set
@ $3114 label=gsl_three_lanes
C $3114,3 Set lowest = 2, highest = 4
C $3117,1 Return if non-zero (3 lanes right aligned)
C $3118,3 Set lowest = 1, highest = 3
C $311B,1 Return (3 lanes left aligned)
@ $311C label=gsl_two_lanes
C $311C,3 Set lowest = 1, highest = 2
C $311F,1 Return if zero (2 lanes left aligned)
C $3120,3 Set lowest = 3, highest = 4
C $3123,1 Return
c $3124 Update one traffic hazard
D $3124 Called once a frame for each traffic car: it clamps the car's target lane to the lanes the road offers at its position, slides the car toward that lane and deals with a collision against the hero car.
D $3124 If perp_caught_phase or dont_spawn_cars is set the car is pushed off screen instead, by setting its speed word to $01FF.
D $3124 The two lane bytes are distinct: IX[17] is the lane the car occupies now and IX[18] the lane it is heading for. #R$30F3 returns the lowest and highest lanes in use at the car's road position -- the range narrows at a fork -- and it is IX[18] that gets clamped to it. While the two disagree, IX[5] slides +/-5 a frame toward the lane's column in #R$303E; on arrival IX[17] is set to IX[18] and the car has changed lane.
D $3124 If IX[7] is non-zero the collision engine has hit this car: the slot is freed, the overtake bonus is cleared and #R$2DB9 is called to apply the crash penalty.
R $3124 I:IX Hazard slot to update
@ $3124 label=hazard_handler
C $3124,6 Jump if perp_caught_phase > 0
C $312A,6 Check dont_spawn_cars flag
@ $3130 label=hzh_perp_caught_or_no_car_spawning
C $3130,4 IX[14] = $01  -- approach rate, whole units
C $3134,4 IX[13] = $FF  -- approach rate, fraction: $01FF in all
@ $3138 label=hzh_clamp_lanes
C $3138,3 Load buffer offset (distance from camera) required for next call
C $313B,3 Call get_spawn_lanes
C $313E,3 Read the lane the car occupies now
C $3141,6 If A < B IX[18] = B  -- clamp the target lane up to get_spawn_lanes' minimum. IX[18] is the target lane, which is why IX[17] is left alone here
@ $3147 label=hzh_clamp_max_lane
C $3147,8 If A > C IX[18] = C  -- clamp the target lane down to get_spawn_lanes' maximum
@ $314F label=hzh_test_chosen_lane
C $314F,3 Read back the target lane
C $3152,5 Jump to #R$317D if A == IX[17]  -- already in the target lane, nothing to slide
C $3157,2 Stash this comparison's carry in #REGb's bottom bit. #REGb's own value (the minimum lane) is finished with
C $3159,3 HL = $303D -> #R$303E table (1-indexed)
C $315C,1 C = A  -- copy chosen lane to C
C $315D,2 Compute HL[A]
N $315F Slide the horizontal position 5 units towards the target lane's table position. Once within 5 it snaps to that position and the target lane becomes the current lane.
C $315F,3 A = IX[5]  e.g. $16CC[5]
C $3162,2 Recover the carry stashed at #R$3157: set when the target lane is left of the current one
C $3164,2 Jump to slide right if it is to the right
C $3166,2 A -= 5
C $3168,1 CP *HL   -- comparing (IX[5] - 5) to entry from A7E7 table
C $3169,2 jump if (IX[5] - 5) > entry
C $316B,1 load entry
C $316C,3 IX[17] = C  -- set chosen lane
C $316F,2 Jump to #R$317A
@ $3171 label=hzh_check_max
C $3171,2 compute (IX[5] + 5)
C $3173,1 compare to (same) entry from A7E7 table
C $3174,2 jump if (IX[5] + 5) < entry
C $3176,1 load entry
C $3177,3 IX[17] = C  -- set chosen lane
@ $317A label=hzh_set_ix_5
C $317A,3 IX[5] = A  -- set entry from table
@ $317D label=hzh_7
C $317D,3 A = IX[7]
C $3180,1 Set flags
C $3181,1 Return if zero
C $3182,1 Preserve AF
C $3183,4 IX[7] = 0
C $3187,5 Return if crashed flag set
N $318C #REGa is zero.
C $318C,3 IX[0] = 0  -- unused hazard
C $318F,3 overtake_bonus_bcd = 0
C $3192,2 A = $96
C $3194,1 Restore AF
C $3195,4 Jump if A < 3
C $3199,2 A -= 3
@ $319B label=hzh_crashed
C $319B,3 Call scenery_hit
C $319E,3 Load address of ouch_chatter
C $31A1,5 Call start_chatter (priority 3)
C $31A6,3 Effect 3 (car crash), Priority 2
C $31A9,3 Call start_sfx
c $31AC Draw the helicopter
@ $31AC label=draw_helicopter
C $31AC,4 Return if counter isn't 3
C $31B6,2 D = 0
C $31B8,2 HL = 0
C $31BA,1 E = A => DE = A  -- DE is now the delta from above, widened
C $31BB,3 Load fast_counter
C $31BE,2 B = 8
C $31C0,2 fast_counter & $E0
@ $31C2 label=dhl_loop1
N $31C2 Multiplier
C $31C2,1 Shift top bit out
C $31C3,3 If it was set then HL += DE
@ $31C6 label=dhl_mul_shift
C $31C6,1 HL <<= 1
C $31C7,2 Loop #R$31C2 while #REGb > 0
C $31C9,2 A = H / 2, undoing the extra doubling after the last loop pass: delta * (fast_counter >> 5) / 8
C $31CB,3 Self modify 'LD A' @ #R$31F9 (below)
C $31CE,2 A = <self modified>  -- Self modified by #R$3259 (in move_helicopter)
C $31D6,2 5 iterations
C $31D8,5 A = counter_A & 1  -- counter used for turbo smoke and helicopter blades
C $31DD,3 Load addrof_helicopter_stuff_1
C $31E0,2 Jump if A was zero
C $31E2,3 Kiad addrof_helicopter_stuff_2
@ $31E5 label=dhl_part_loop
C $31E5,4 DE = wordat(HL); HL += 2
C $31F7,2 Preserve IY
C $31F9,2 A = <self modified> -- Self modified by #R$31CB (above)
C $31FB,3 Call draw_helicoper_part
C $31FE,2 Restore IY
C $3200,1 Return
@ $3201 label=draw_helicoper_part
C $3201,3 BC = <self modified> -- Self modified by #R$326B, #R$329A + others
C $3204,2 A = -A
C $3206,3 Self modify 'LD D,x' @ #R$276C to load A
C $3209,5 HL = *DE++
C $320E,5 Make widened value negative
@ $3213 label=dhl_widened
C $3213,1 HL += BC
C $3215,1 B = *HL
C $321A,1 A = D
C $321B,1 Set flags
C $321C,1 A = E
C $321D,2 C = 0
C $3222,1 Return if non-zero
C $3223,5 Jump to draw_object_right_width_entrypt if A >= 128
C $3228,1 A += B
C $3229,3 Exit via draw_object_left_width_entrypt
@ $322C label=dhl_draw_left_clipped
C $322C,1 A += B
C $322D,1 Return if no carry
C $322E,3 Exit via draw_object_left_width_entrypt
c $3231 Move the helicopter
D $3231 Used by the routine at #R$0324.
D $3231 Advances the helicopter's position and animation, or returns at once when helicopter_control is zero. The height descends 2 pixels a frame towards 97. The animation frame cycles 0 to 3 and the horizontal swing direction is negated each time it wraps, the direction accumulating into an offset which, added to the height, is the vertical base the drawing routine uses.
D $3231 The horizontal position moves by however far road_pos has moved since last frame, then steps 8 pixels a frame towards the centre target - normally 112, the middle of the screen, though #R$329E sets it to -56 to fly the helicopter off the side of the screen - clamping rather than overshooting.
@ $3231 label=move_helicopter
C $3231,5 Return if helicopter_control is zero
N $3236 Helicopter descends while moving to height 97 (smaller = lower).
C $3236,2 A = <self modified>  -- Self modified by #R$323E below; current vertical position, descending 2px per call toward the target height of 97
C $3238,4 Jump to #R$3241 if A == 97
C $323C,2 Descend by 2 pixels
C $323E,3 Self modify #R$3236 above
@ $3241 label=mh_descended
C $3241,1 C = A
C $3242,2 A = <self modified>  -- Self modified below [counts 0..3]
C $3244,3 A = (A + 1) & 3
C $3247,3 Self modify #R$3242 above
C $324A,2 A = <self modified> -- Self modified by #R$3250 below [direction 1 or $FF]
C $324C,2 Jump unless the frame counter just wrapped to 0 (flags from the AND above); on a wrap the swing direction reverses
C $324E,2 A = -A
C $3250,3 Self modify #R$324A above
C $3253,2 A += <self modified>  -- Increment by old amount -- Self modified below
C $3255,3 Self modify above with new value of A
C $3258,1 A += C
C $3259,3 Self modify 'LD A' @ #R$31CE
C $325C,3 HL = road_pos
C $325F,2 DE = HL
C $3261,3 BC = last frame's road_pos <self modified> by #R$3267 below and #R$32CB
C $3264,1 Set flags
C $3265,2 HL -= BC
C $3267,4 Self modify 'LD BC' above to load DE
C $326B,4 Load DE from 'LD BC' @ #R$3201
C $326F,1 HL += DE
C $3270,1 Preserve HL
C $3271,3 Set #REGde to <self modified>
C $3274,2 Clear top of #REGbc
C $3276,1 Clear carry
C $3277,2 HL -= DE
C $3279,1 Restore HL
C $327C,2 A = 8
C $327E,1 Preserve AF
C $3282,1 B--
C $3283,2 A = -A
C $3285,1 C = A
C $3286,1 HL += BC
C $3287,1 Preserve HL
C $3288,1 Clear carry
C $3289,2 HL -= DE
C $328B,1 Restore HL
C $328F,1 Restore AF
C $3295,1 Restore AF
C $3299,1 Put #REGde centre value into #REGhl
C $329A,3 Self modify 'LD BC' @ #R$3201
C $329D,1 Return
c $329E Drives the helicopter event sequence
D $329E Used by the routine at #R$0324.
D $329E A state machine on helicopter_control, which returns at once when zero.
D $329E 1: point the centre target at -56, off the side of the screen, so #R$3231 flies the helicopter away, and move to state 2. 2: departing - wait while the horizontal position is still on screen, then switch the helicopter off once it has gone negative. 3: turning left - initialise the self modified fields, play the pilot's chatter, set the centre target to 112 and move to state 5. 4: turning right, as state 3 but with the other chatter. 5 and above are not used yet and return at once.
D $329E While the helicopter is on, #R$23C8 is self modified into a CALL to #R$31AC; when it goes off, that is patched back to NOPs.
@ $329E label=drive_helicopter
C $329E,5 Return if helicopter_control is zero
C $32A3,3 Jump to hc_1 if helicopter_control is one
C $32A6,3 Jump to hc_pick_direction if helicopter_control >= 3
N $32A9 Otherwise helicopter_control is 2.
C $32A9,3 Read from 'LD BC' @ #R$3201
C $32AC,1 Set flags
C $32AD,1 Return if zero
C $32AE,1 New value for helicopter_control is 0
C $32AF,2 DE = 0  -- NOPs
C $32B1,1 Bank A
C $32B2,1 A = 0  -- NOP
C $32B3,2 Jump to hc_exit
@ $32B5 label=hc_1
C $32B8,2 New value for helicopter_control is 2
C $32BA,2 Jump to hc_set_draw
@ $32BC label=hc_pick_direction
C $32BC,1 A--
C $32BD,3 Point #REGhl at pilot "turn left" messages
C $32C0,2 Jump to hc_chatter if A now zero (helicopter_control == 3)
C $32C2,1 A--
C $32C3,1 Return if A now non-zero
C $32C4,3 Point #REGhl at pilot "turn right" messages (helicopter_control == 4)
@ $32C7 label=hc_chatter
C $32C7,8 Self modify 'LD BC' @ #R$3261 to load road_pos
C $32D6,4 Self modify 'LD A' @ #R$3242 to load zero
C $32DA,3 Self modify 'ADD A' @ #R$3253 to load zero
C $32DD,4 Self modify 'LD A' @ #R$324A to load one
C $32E1,5 Call start_chatter (priority 15)
C $32E6,3 HL = $0070
N $32E9 Set starting vertical position of the helicopter.
C $32E9,5 Self modify 'LD A' @ #R$3236 to load 133
C $32EE,2 New value for helicopter_control is 5
@ $32F0 label=hc_set_draw
C $32F0,1 Preserve new value for helicopter_control
C $32F4,3 Load address of draw_helicopter
C $32F7,2 Opcode for CALL
@ $32F9 label=hc_exit
C $32F9,7 Self modify #R$23C8 to be CALL draw_helicopter, or NOPs
C $3300,1 Restore new value for helicopter_control
C $3301,3 helicopter_control = A
C $3304,1 Return
c $3305 Spawn hazards
D $3305 Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $3305 Spawns hittable hazards in the road, like barriers and tumbleweeds.
D $3305 Nothing happens while allow_spawning is zero. The spawning distance is 20 minus allow_spawning, so 18 or 19, and if the road buffer's hazard byte at that offset is zero nothing is spawned.
D $3305 That byte is the map command less 3, so it reads: 0 stop, 1/2/3 tumbleweeds left/right/both, 4/5/6 barriers left/right/both. Four or more therefore means a barrier: the heavier hittable variant is selected and 3 subtracted, folding the barrier codes onto the same three placements as the tumbleweeds.
D $3305 What is left decides count and placement. 1 puts one obstacle at x=50, 2 puts one at x=220 and 3 puts a pair, at x=70 and 180 for tumbleweeds or x=80 and 160 for barriers. Barriers become a triple at x=32, 86 and 140 when inhibit_collision_detection is set. That flag is raised at #R$0465 when the perp escapes, and it makes #R$3478 return at once, so the triple only ever appears where nothing can be hit.
@ $3305 label=spawn_hazards
C $3305,5 Return if allow_spawning is zero
N $330A Calculate a spawning distance.
C $330A,4 #REGc = 20 - allow_spawning (can be 1 or 2 here)
N $330E Point #REGhl at hazards data.
C $330E,3 Load road_buffer_offset.lo into #REGa
C $3311,2 Add 160 for the hazards data offset
C $3313,1 Add spawn distance
N $3317 Do we have a hazard?
C $3317,1 Load the hazard byte: 0 none, 1-3 tumbleweeds, 4-6 barriers
C $3318,1 Set flags
C $3319,1 Return if zero: no hazard
C $331A,2 Barrier codes are 4 or more
C $331C,3 DE = 0: tumbleweed. D stays zero for clearing hazard bytes below
C $331F,2 Jump if < 4: a tumbleweed code
C $3321,2 DE = 3: barrier (the hittable offset)
C $3323,1 A -= 3, folding barrier codes onto the tumbleweed placements
@ $3324 label=sh_select_hazard
N $3324 A is 1, 2 or 3 here: left, right or both.
C $3324,2 X coordinate = 50
C $3326,3 If #REGa was 1 exit via sh_add_hazards_done, adding one obstacle on the left
C $3329,2 X coordinate = 220
C $332B,3 If #REGa was 2 exit via sh_add_hazards_done, adding one obstacle on the right
C $332E,2 L += 2 to the next hazard byte to clear
C $3330,1 *HL = 0  -- D is zero here
C $3331,2 L += 2
C $3333,1 *HL = 0  -- D is zero here
C $3334,1 A = E
C $3335,2 Is it a barrier?
C $3337,2 Jump if non-zero
N $3339 Three barriers rather than two whenever collision detection is switched off. $0465 sets inhibit_collision_detection for the perp escape sequence, so the three-barrier arrangement is only ever placed when none of them can be driven into.
C $3339,3 Load inhibit_collision_detection
C $333C,1 Set flags
C $333D,2 Jump to sh_add_two_barriers if zero, otherwise add three
@ $333F label=sh_add_three_barriers
N $333F Flag was set.
N $333F Populate hazards with three barriers (e.g. for perp escape screen).
C $333F,2 X coordinate = 32
C $3341,3 Add barrier
C $3344,2 X coordinate = 86
C $3346,3 Add barrier
C $3349,2 X coordinate = 140
C $334B,2 Exit via sh_add_hazards_done
@ $334D label=sh_add_two_barriers
N $334D Populate hazards with two barriers (e.g. for dirt track).
C $334D,2 X coordinate = 80
C $334F,3 Add barrier
C $3352,2 X coordinate = 160
C $3354,2 Exit via sh_add_hazards_done
@ $3356 label=sh_add_two_tumbleweeds
N $3356 Populate hazards with two tumbleweeds (e.g. for dirt track).
C $3356,2 X coordinate = 70
C $3358,3 Add barrier
C $335B,2 X coordinate = 180
@ $335D label=sh_add_hazards_done
C $335D,3 Add barrier
C $3360,1 Return
@ $3361 label=sh_find_free
N $3361 Adds a barrier.
N $3361 I:B Stored at entry+5  e.g. $20/$46/$56/$50/$B4
N $3361 I:C Stored at entry+1  e.g. $13
C $3361,1 Bank entry registers
C $3362,2 6 iterations
C $3367,3 Stride of 20 bytes
@ $336A label=sh_ff_loop
C $336A,2 Check the flag byte to see if the entry is used (it's either $00 if empty, or $FF if used, so rotating it in place does not affect its value)
C $336C,2 Jump to sh_found_free if it didn't carry
C $336E,1 Move to the next entry
C $336F,2 Loop while iterations remain
C $3371,2 No iterations remain so discard the return address and exit spawn_hazards
@ $3373 label=sh_found_free
N $3373 #REGhl points to the unused entry.
C $3373,3 #REGix = #REGhl
C $3376,10 Zero 20 bytes at #REGhl
C $3380,1 Restore entry registers
C $3381,3 Load address of #R$33A7 routine
C $3384,6 Store to #REGix+11
N $338A #REGde is the hazard type offset chosen at #R$331C: 0 for a tumbleweed, 3 for a barrier.
C $338E,5 Copy the collision box width, IX[8], used by the bounding box overlap test in check_collision
C $3393,9 Copy lod address (e.g. tumbleweed_lods)
C $339C,3 IX[5] = position across the road, 0 (left) to 255 (right) -- passed in, set up before sh_find_free calls
C $339F,3 IX[1] = C  -- buffer offset/distance
C $33A2,4 Mark the entry as used
C $33A6,1 Return
c $33A7 Test for collision with hazard
D $33A7 The hit handler for the static hazards, the barriers and tumbleweeds, hooked into every slot that #R$3305 spawns.
D $33A7 IX[15] is a three-state machine. 0 is the untouched state: return unless IX[7] shows a hit, otherwise look the wobble parameters up by hero speed, stash them in IX[17] and IX[18], scale the approach speed, play the hit effect and move to state 2. 2 is the wobble itself: each call steps IX[16] through the amplitude table, decays the speed by a thirty-second, toggles the inverted flag and counts IX[18] down, and at zero it clears the speed and the flag and drops to state 1. 1 is finished, and returns at once.
D $33A7 If IX[15] is non-zero then jump forward.
R $33A7 I:IX Address of hazard structure ($16AA+)
@ $33A7 label=hazard_hit
C $33A7,3 IX[15] is the hit state: 0 untouched, 2 wobbling, 1 finished
C $33AA,3 If IX[15] != 0 then goto hh_dec_test
N $33AD IX[15] is zero.
C $33AD,5 If IX[7] (hit counter) == 0 then return
N $33B2 If we arrive here then a hit has occurred.
C $33B2,4 Load speed
C $33B6,6 If IX[7] (hit counter) < 0 then #REGde = 280
@ $33BC label=hh_wobble_from_speed
C $33BC,2 #REGbc = #REGde
C $33BE,3 Point #REGhl at #R$346E table
N $33C1 This must be mapping the speed into the 5-entry array.
C $33C1,1 A = D  -- top part of speed
C $33C2,2 E ROL 1  -- double speed
C $33C4,1 A ROL 1
C $33C5,2 A &= 3  -- mask top part to 3 (for ref. turbo speed = $1FF)
C $33C7,2 RR D  -- bit 0 of the speed's high byte into carry, added below
C $33C9,2 D = 0
C $33CB,2 A = (A + D + carry) * 2  -- scale for element size of 2
C $33CD,1 E = A  -- it's now an offset into #R$346E
C $33CE,1 HL += DE
N $33CF Copy two bytes to IX+17 from table
C $33D5,3 -- IX[18] is the wobble countdown during a hit
C $33D8,4 BC = speed * 2
C $33DC,8 If that is $200 or more cap it at 350
@ $33E4 label=hh_set_horz_pos
C $33E4,3 Set the approach rate's low byte
C $33E7,3 Increment hit counter
C $33EA,2 If counter is zero then don't store it
C $33EC,3 Set the approach rate's high byte
@ $33EF label=hh_start_sfx
C $33EF,3 Increment IX[1]  -- distance/buffer offset
C $33F2,3 Effect 5 (hazard hit), Priority 3
C $33F5,3 Call start_sfx
C $33F8,2 A = 2        [set this to 1 and the hazard drives off like a car]
C $33FA,3 Set IX[15] to 2  -- hit state: wobbling
@ $33FD label=hh_dec_test
C $33FD,2 If --A == 0 return
@ $33FF label=hh_set_wobble_amplitude
C $33FF,13 IX[16] = #R$3446[IX[17]]
C $340C,3 Increment IX[17]
C $340F,6 Load the approach rate into #REGhl
C $3415,2 #REGde = #REGhl
C $3417,4 Divide the approach rate by 2
C $341B,8 Then by 16 once it's 8 bits
C $3423,2 Then subtract from the previous position
C $3425,6 Set horizontal position
C $342B,8 Toggle the bottom bit of IX[19]
C $3433,3 Decrement IX[18]
C $3436,1 If IX[19] != 0 then return
C $3437,7 Zero the horizontal position
C $343E,4 Set IX[19] to 1
C $3442,3 Set IX[15] to 1
b $3446 Wobble tables
@ $3446 label=wobble_amplitudes
B $3446,40,8 #R$33FF uses this
@ $346E label=wobble_params_by_speed
W $346E,10,2 #R$33BE uses this
c $3478 Checks for hazard collisions
D $3478 Used by the routine at #R$4219.
D $3478 Called continuously.
D $3478 All six hazard slots are walked, skipping unused ones. A slot whose flags are $FF is also skipped while the high byte of its lateral distance is non-zero, meaning it is too far to the side to be hit this frame. Otherwise, if the hazard is within a distance of 20 and #R$34BC says it was hit, the slot's own hit handler is called - though not if the flags have already been set to $FF by an earlier hit.
@ $3478 label=check_hazard_collisions
C $3478,5 Return if the inhibit_collision_detection flag is set
N $347D Iterate over all hazards.
C $3481,3 Stride of hazards is 20 bytes
C $3484,2 6 iterations
@ $3486 label=chc_loop
C $3486,6 If the hazard is not active continue to next one
C $348C,1 Bank
N $348D Push address of the end of the loop on the stack so any RETs below will return there.
C $348D,3 Load address of #R$34B6
C $3490,1 Stack it
C $3491,4 A = IX[15] + 1  -- zero only for the perp ($FF)
C $3495,2 Jump if non-zero
N $3497 Otherwise it's the perp.
C $3497,3 A = IX[17]  -- the perp's distance high byte
C $349A,1 Set flags
C $349B,1 End this iteration if non-zero
@ $349C label=chc_check_distance
C $349C,3 A = IX[1]  -- buffer offset/distance
C $349F,3 End this iteration if distance >= 20: not drawn, so it cannot be hit
N $34A2 Distance is < 20.
C $34A2,2 Initialise #REGd
C $34A4,3 Call check_collision (returns #REGd)
C $34A7,3 End this iteration if no collision
N $34AA There was a collision.
C $34AA,4 A = IX[15] + 1  -- zero only for the perp
C $34AE,1 End this iteration if zero
C $34AF,6 Load address of hit handler into #REGhl
C $34B5,1 Jump to it (it will return to the next instr)
@ $34B6 label=chc_unbank_continue
C $34B6,1 Unbank
@ $34B7 label=chc_continue
C $34B7,2 Move to next hazard
C $34B9,2 Loop
C $34BB,1 Return
c $34BC Hazard collision
D $34BC Used by the routines at #R$3478 and #R$350B.
D $34BC Returns 1, and arms the hazard's hit timer, only if all of these hold: the hit timer is zero, so this hazard is not still in its cooldown; the horizontal clip is zero, so the hazard is fully on screen; the distance is under the threshold, 2 or 3 depending on the hazard's flags; the sign of fast_counter passes the speed gate for that distance; and the horizontal position overlaps the car's zone, $68 to $8F.
D $34BC The hit timer written is the severity: 1 for a glancing blow at close range, up to 4 for a strike dead centre.
R $34BC I:D Returned unchanged when there is no collision, so #R$34A2 sets it to zero first
R $34BC I:IX Address of a hazard structure
R $34BC O:D 1 if there was a collision, otherwise unchanged
R $34BC O:L Hazard[2]. #R$35E5, the only caller that could use it, discards it: it writes horz_pos and horz_clip before the CALL and never reads them back
R $34BC O:H Hazard[3]. Discarded likewise
@ $34BC label=check_collision
C $34BC,5 Return if hit counter is non-zero
N $34C1 No hit in progress.
C $34C1,6 HL = horizontal screen position; H is the clip flag
C $34C7,3 Return if top byte of #REGhl was non-zero
C $34CA,4 A = IX[15] + 1 and set flags  -- zero only for the perp
C $34CE,3 A = IX[1]  -- buffer offset/distance
C $34D1,2 C = 3
C $34D3,2 Jump if (IX[15] + 1) was non-zero
C $34D5,2 C = 2
@ $34D7 label=ccl_1
C $34D7,2 Return if distance >= C
C $34D9,2 E = 4
C $34DB,1 Reduce distance by 1
C $34DC,3 Load fast_counter
C $34DF,2 Jump if A-- was non-zero
C $34E1,1 Set flags for fast_counter
C $34E2,3 Jump if positive
N $34E5 fast_counter's bit 7 is set.
C $34E5,2 E = 1
C $34E7,2 Jump
@ $34E9 label=ccl_2
C $34E9,1 Set flags for fast_counter
C $34EA,1 Return if positive
@ $34EB label=ccl_check_horz_pos
C $34F1,3 A += IX[8]  -- from hazard data table
C $34F7,3 A -= IX[8]
C $34FE,1 E--
C $3503,2 E += 2
@ $3505 label=ccl_exit
C $3505,3 IX[7] (hit_timer) = E -- 1 for a glancing blow, 2 normal, 4 for a dead centre strike
C $3508,2 D = 1  -- the collision return value. #REGd doubles as the no-hit value the caller preloads and as the hit flag set here
C $350A,1 Return
c $350B Draws all hazards
D $350B Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $350B This includes all cars, barriers, tumbleweeds, etc.
D $350B n_hazards is zeroed, then all six slots are walked and the active ones passed to #R$3529, which advances the hazard's distance, projects it into perspective, inserts it into the depth sorted draw list and fires its hit handler.
@ $350B label=advance_hazards
C $350B,4 n_hazards = 0
C $3516,3 Stride of hazards is 20 bytes
C $3519,2 6 iterations
@ $351B label=ah_loop
C $351B,4 Set carry if the hazard is active
C $351F,1 Bank
C $3520,3 Call advance_hazard if hazard active
C $3523,1 Unbank
C $3524,2 Advance to next hazard
C $3526,2 Loop while iterations remain -- #REGb > 0
C $3528,1 Return
@ $3529 label=advance_hazard
C $3529,3 C = IX[14]  -- approach rate, whole units
N $352C IX[4] is the fractional byte of the distance and IX[13] the fractional byte of the approach rate. A borrow adds one to the whole-unit step in #REGc. For the perp these are $16AE and $16B7, its speed. Without this fractional step the perp cannot be caught.
C $352C,9 IX[4] -= IX[13]  -- bottom byte of speed
C $3535,3 If IX[4] was < IX[13] then C++
@ $3538 label=ah_add_distance
C $3538,5 C += IX[1]  -- buffer offset/distance
C $353D,4 A = IX[15] + 1  -- zero only for the perp
C $3541,2 Jump to ah_check_visible if non-zero
C $3543,3 A = IX[17]  -- byte that indexes #R$3446
C $3546,2 Jump if no carry (carry not set by INC A, but ADD A,C)
C $3548,5 Jump if ++A < 4
C $354D,1 A--
C $354E,2 C = $FF  -- gets put in distance related field
C $3550,3 IX[17] = A  -- the perp's distance high byte, capped at 3
C $3553,1 Set flags
C $3554,1 A = C
C $3555,2 Jump if zero
C $3557,3 IX[1] = A  -- buffer offset/distance
C $355A,1 Return
@ $355B label=ah_check_visible
C $355B,1 A = C
C $355C,4 Jump if A < 23; otherwise the object has passed the camera
N $3560 Wipe the hazard
C $3560,4 IX[0] = 0  -- hazard slot now spare
@ $3564 label=no_op
C $3564,1 Return (used as just a RET elsewhere)
@ $3565 label=ah_store_distance
C $3565,3 IX[1] = A  -- buffer offset/distance
C $3568,3 Return if A >= 20
C $356B,1 A--
C $356C,2 Jump if non-zero
C $356E,6 A = ~(fast_counter & $E0)
C $3574,5 Jump if A >= IX[4]
C $3579,4 B = IX[15] + 1
C $357D,2 Jump if zero
N $357F Not the perp: the object has passed the camera, so free its slot. A vehicle ($80, so B = $81) also counts as overtaken.
C $357F,4 IX[0] = 0  -- hazard slot now spare
C $3585,1 Return if no carry
C $3586,4 Increment overtake_bonus_counter
C $358A,1 Return
@ $358B label=ah_store_dist_frac
C $358B,3 IX[4] = A
@ $358E label=ah_zero_offset
C $358E,1 A = 0
@ $358F label=ah_index_positions
N $3591 $8E00..$8E16 is regularly accessed. $8E00 is always $60, $8E16 is always $A0
C $3591,2 IY.low = A  -- i.e. $8E00 | A
C $3593,3 A = IY[1]
C $3596,1 C = A
C $3597,3 A -= IY[0]  -- A is now the delta between adjacent elements
N $359A Multiplier. DE = multiplier. A = multiplicand. HL = result.
C $359A,5 DE = A; HL = 0
C $359F,3 A = IX[4]
C $35A2,2 B = 8  -- iterations of multiply loop
@ $35A4 label=ah_multiply_loop_1
C $35A4,1 Test top bit
C $35A5,3 If it carried out then add
@ $35A8 label=ah_not_set
C $35A8,1 Double
C $35A9,2 Loop
C $35AB,1 A = H  -- high part of result
C $35AD,3 IX[6] = A
C $35B0,5 A = ~((C - A) << 1)
C $35B8,1 D = *HL
C $35B9,1 HL--
C $35BA,1 E = *HL
C $35BD,1 A = *HL
C $35BE,1 L++
C $35BF,1 H = *HL
C $35C0,1 L = A
C $35C1,1 Clear carry
C $35C2,4 Self modify 'LD HL,xxxx' @ #R$35DB
C $35C6,2 HL -= DE
C $35C8,1 Swap
C $35C9,3 HL = 0
C $35CC,3 A = IX[5]
N $35CF Another multiplier.
C $35CF,2 B = 8
@ $35D1 label=ah_multiply_loop_2
C $35D1,1 A <<= 1
C $35D2,3 If it carried out then add
@ $35D5 label=ah_multiply_shift_2
C $35D5,1 Double
C $35D6,2 Loop
C $35D8,1 A = H
C $35DA,1 C = A
C $35DB,4 HL = <self modified> + BC
C $35DF,6 wordat(IX + 2) = HL
C $35E5,3 Call check_collision (result ignored)
C $35E8,3 D = IX[1]  -- buffer offset/distance
C $35EB,3 E = IX[4]  -- fractional distance
C $35EE,3 Load address of n_hazards
C $35F1,1 Load n_hazards
C $35F2,1 Increment n_hazards
C $35F3,3 Point HL at the depth-sorted draw list at $7B00 (4 bytes per entry: distance word, hazard address)
C $35F6,3 Jump to ah_no_hazards if n_hazards was zero
C $35F9,1 Iterations
@ $35FA label=ah_sort_loop
N $35FA Loop starts (loop for all hazards)
C $35FA,1 A = D
C $35FB,1 Compare to *HL
C $35FC,1 L++
C $35FD,2 Jump if A < *HL
C $35FF,2 Jump if A != *HL
C $3601,1 A = E
C $3602,1 Compare to *HL
C $3603,2 Jump if A < *HL
@ $3605 label=ah_sort_next
C $3605,3 L += 3
C $3608,2 Loop
@ $360A label=ah_no_hazards
C $360A,4 wordat(HL) = DE; HL += 2
C $360E,3 DE = IX
C $3611,3 wordat(HL) = DE; HL++
C $3614,2 Jump
@ $3616 label=ah_insert
C $3616,1 Preserve DE
C $3617,3 A = B * 4
C $361A,3 BC = A
C $361D,3 A += 2 + L
C $3620,1 E = A
C $3621,2 A -= 4
C $3623,1 L = A
C $3624,1 D = H
C $3625,2 Do *HL-- = *DE-- until BC == 0
C $3628,3 DE = IX
C $362B,4 wordat(HL) = DE; HL -= 2
C $362F,1 Restore DE
C $3630,1 *HL = E
C $3631,1 L--
C $3632,1 *HL = D
@ $3633 label=ah_call_handler
C $3633,6 HL = wordat(IX + 11)
C $3639,1 Jump there
c $363A Draws the hazard sprites at one depth
D $363A Used by the routine at #R$238C.
D $363A Called once per depth as #R$238C walks the depth sorted draw list, and returns at once unless the first word of the draw table matches the current distance. For each hazard at that depth the bitmap comes from the level of detail table, the screen x position is worked out from the hazard's horizontal position and clip, and the sprite is drawn by the left or right hand object plotter.
D $363A A hazard whose flags are $FF is the perp car. Its position is also saved into the self modified fields #R$3783 uses, and then the floating "HERE!" arrow is drawn while smash_level is under 5, the fire overlays once smash_level reaches 4, and trailing smoke for smash_level 1 to 3.
R $363A I:B Current draw depth; must match the draw table entry
R $363A I:IY Pointer into the height table
@ $363A label=draw_hazard_sprites
C $363A,3 HL = <self modified>
C $363D,1 A = B
C $363E,2 Return if A != *HL
C $3640,1 A--
C $3641,4 Jump if A < 11
C $3645,2 A = 10
@ $3647 label=dhs_depth_clamped
C $3647,2 A >>= 1
C $3649,3 Self modify 'LD A,x' @ #R$3763  -- halved depth, also the smoke's base frame
C $364C,1 E = A
C $3650,3 DE = A
@ $3653 label=dhs_equal
C $3653,2 L += 2
C $3655,8 IX = wordat(HL); HL += 2
C $365D,3 Preserve HL, BC, DE
C $3660,6 HL = wordat(IX + 9)
C $3666,1 HL += DE
C $3667,1 E = *HL
C $366C,6 A = IX[6] - IX[16]
C $3672,3 Self modify 'LD D,x' @ #R$276C to load A
C $3675,3 A = IX[19]
C $3678,3 Self modify 'LD A,x' @ #R$27F4 to load A
C $367B,4 A = IX[15] + 1
C $367F,2 Jump if zero
C $3681,3 A = IX[3]
C $3684,1 Set flags
C $3685,3 A = IX[2]
C $3688,3 Jump if negative
C $368B,3 Jump if non-zero
C $368E,5 Jump if A >= 128
C $3693,1 A += E
C $3694,3 Jump
@ $3697 label=dhs_clip_left_1
C $3697,1 A += E
C $3698,2 Jump if no carry
@ $369A label=dhs_draw_left_1
C $369A,3 Call draw_object_left_width_entrypt
C $369D,3 Jump over next CALL
@ $36A0 label=dhs_draw_right_1
C $36A0,3 Call draw_object_right_width_entrypt
@ $36A3 label=dhs_draw_done_1
C $36A3,2 Restore DE, BC
C $36A5,4 Self modify 'LD A,x' @ #R$27F4 to load 0
C $36A9,3 Load address of n_hazards
C $36AC,1 Decrement n_hazards
C $36AD,1 Restore HL, the draw list pointer pushed at #R$365D
C $36AE,1 Return if zero
C $36AF,1 A = *HL
C $36B0,4 Jump if A == B
C $36B4,3 Self modify 'LD HL' @ #R$363A to load HL
C $36B7,1 Return
@ $36B8 label=dhs_draw_perp
C $36B8,3 A = IX[3]
C $36BB,3 Self modify 'LD A,x' @ #R$378E to load A
C $36BE,1 Set flags
C $36BF,3 A = IX[2]
C $36C2,3 Self modify 'LD A,x' @ #R$3791 to load A
C $36C5,3 Jump if negative
C $36C8,3 Jump if non-zero
C $36CB,5 Jump if A >= 128
C $36D0,1 A = E
C $36D1,3 Jump
@ $36D4 label=dhs_clip_left_2
C $36D4,1 A = E
C $36D5,2 Skip drawing unless the sprite reaches back on screen (carry)
@ $36D7 label=dhs_draw_left_2
C $36D7,3 Call draw_object_left_width_entrypt
C $36DA,3 Jump
@ $36DD label=dhs_draw_right_2
C $36DD,3 Call draw_object_right_width_entrypt
@ $36E0 label=dhs_done_draw_object
C $36E0,3 Read A from 'LD D,x' @ #R$276C
C $36E3,3 Self modify 'LD A,x' @ #R$3788
C $36E6,3 Get smash_level
C $36E9,4 Jump if A >= 5
C $36ED,3 A = x in 'LD A,x' @ #R$3763
C $36F0,5 Jump if A >= 4
C $36F5,1 Double A to make it an index
C $36F6,3 BC = A
C $36F9,4 HL = #R$531A + BC
N $36FD Reached only for the perp while smash_level is under 5 and the halved depth is under 4, so the "HERE!" arrow marks a nearby perp.
C $36FD,1 Load x offset
C $36FE,1 Advance
C $36FF,1 Load y offset
C $3703,3 Call dhs_draw_bitmap
@ $3706 label=dhs_smash_level
C $3706,3 Get smash_level
C $3709,4 Jump if it's < 4
C $370D,4 Compute (smash_level - 4) * 4
C $3711,1 Bank scaled smash level
C $3712,3 A = x in 'LD A,x' @ #R$3763
C $3715,1 *= 2
C $3716,3 DE = A
C $3719,4 HL = #R$532E + DE  -- index smoke_offsets
C $371D,3 BC = wordat(HL); HL++
C $3720,1 Unbank scaled smash level
C $3721,1 E = A
C $3722,3 Load address of table of car-on-fire LODs (six entries long)
C $3725,5 Take half-rate counter_C (counts 0/1/2/3) and make it 0/1/0/1 (this is the animation frame)
C $372A,3 Double it so it's a table offset
C $372D,1 Form table entry pointer
C $372E,4 HL = wordat(HL)   Load table entry (a pointer) into #REGhl
C $3732,2 Retrieve #REGde from stack
N $3734 DE is offset, HL is base of graphic defns, B/C is x/y
C $3734,3 Draw
@ $3737 label=dhs_check_smash_level
C $3737,3 Get smash_level (should be 0..6)
C $373A,1 Is smash_level 0?
C $373B,3 Jump if so (draw nothing, continue)
C $373E,1 Is smash_level 1?
C $373F,2 Jump if so (draw 1 lot)
C $3741,1 Is smash_level 2?
C $3742,2 Jump if so (draw 2 lots)
N $3744 Otherwise draw all 3 lots.
C $3744,3 Smoke data
C $3747,3 Call #R$3759
@ $374A label=dhs_draw_smoke_2
C $374A,3 Smoke data
C $374D,3 Call #R$3759
@ $3750 label=dhs_draw_smoke_3
C $3750,3 Smoke data
C $3753,3 Call #R$3759
C $3756,3 Continue
@ $3759 label=dhs_smoke
N $3759 Step one smoke particle's frame counter, cycling 5 down to 0, then draw it unless its frame index is past 5.
C $3759,2 Load counter and decrement it
C $375B,3 Jump if +ve
C $375E,2 It became zero, reset to 5
@ $3760 label=dhs_smoke_frame
C $3760,1 *HL = A
C $3761,1 Copy counter to #REGe
C $3762,1 HL++
N $3763 The self modified byte is the smoke burst's base frame, added to the counter to give the animation index. An index above 5 means this particle is not visible yet.
C $3763,2 A = <self modified by #R$3649>
C $3765,1 C = A
C $3766,1 D = A
C $3767,1 A += E  -- add counter
C $3768,3 Return if A >= 6
C $376B,1 E = A  -- smoke animation index
C $376C,2 D = A - D
C $376E,2 Double self mod value from earlier
C $3770,2 Widen to 16-bit
C $3772,1 Add to #REGhl
C $3773,3 B = *HL - D
C $3776,1 HL++
C $3777,1 C = *HL
N $3778 #REGe = SMOKE animation index
N $3778 Select the frame.
C $377F,3 Point #REGhl at smoke_defns
@ $3782 label=dhs_draw
C $3782,1 HL += DE  -- find graphic definition entry
@ $3783 label=dhs_draw_bitmap
N $3783 #REGb is added to the draw position read back from #R$276C and #REGc to the horizontal screen position. #REGhl points at the graphic definition.
C $3783,1 Fetch byte width
C $3788,3 A = <self modified by #R$36E3> + B
C $378B,3 Self modify 'LD D,x' @ #R$276C to load A
C $378E,2 A = <self modified>
C $3790,1 Set flags
C $3791,2 A = <self modified>
C $3793,3 Jump to #R$37A2 if negative
C $3796,1 Return if non-zero
C $3797,1 A += C
C $3798,1 Return if carry
C $3799,5 Exit via draw_object_right_width_entrypt if A >= 128
@ $379E label=dhs_exit_1
C $379E,1 Add pixel width
C $379F,3 Exit via draw_object_left_width_entrypt
@ $37A2 label=dhs_exit_2
C $37A2,1 A += C
C $37A3,2 Jump if carry
C $37A5,1 Add pixel width
C $37A6,3 Exit via draw_object_left_width_entrypt if carry
c $37AD Random number generator
D $37AD Used by the routines at #R$053A, #R$0A72, #R$1337, #R$1E3F, #R$1EB9, #R$2E8E and #R$304A.
@ $37AD label=rng
C $37AD,3 Point at rng_seed / state bytes
C $37B0,4 rng_seed[0] -= 141
C $37B4,4 rng_seed[1] += 3
C $37B8,2 A = rng_seed[0] + rng_seed[1]
C $37BA,1 Rotate A by 1 through carry
C $37BB,2 Rotate rng_seed[2] by 1 through carry
C $37BD,2 rng_seed[2] += A
b $37C0 Hero car's jump table
D $37C0 This is a table of 10 values used when the hero car jumps. The first byte of each entry is used to change the pitch of the car, where level/up/down = 0/3/6 (by self modifying #R$3D30). The second byte of the entry is a delta used to make the car move vertically (by self modifying #R$3D1C). Used by #R$3F43.
@ $37C0 label=hero_car_jump_table
B $37C0,2,2 Pitch Up,    Delta  13
B $37C2,2,2 Pitch Up,    Delta  10
B $37C4,2,2 Pitch Up,    Delta   7
B $37C6,2,2 Pitch Up,    Delta   4
B $37C8,2,2 Pitch Level, Delta   2
B $37CA,2,2 Pitch Level, Delta  -2
B $37CC,2,2 Pitch Down,  Delta  -4
B $37CE,2,2 Pitch Down,  Delta  -7
B $37D0,2,2 Pitch Down,  Delta -10
B $37D2,2,2 Pitch Down,  Delta -13
b $37D4 Car jump parameters: five (jump_arc_offset, y_height) pairs
D $37D4 Note: $37D2 is used to refer to this table
@ $37D4 label=car_jump_params
W $37D4,10,2
c $37DE Hero car jumps; gear changing; turbos; off road checks; speed adjustment; turning
D $37DE Used by the routines at #R$0324 and #R$08DC.
D $37DE Called every frame to advance the hero car's physical state. While the car is airborne the jump counter feeds the pitch and the vertical position from the jump table. The boost timer, the smoke counter and the gear change lockout are counted down here too.
D $37DE The speed limit is computed from the gear, the boost and whether the car is off road, corrected by the pitch when the car is inclined, then the speed is clamped to 0..511. Left and right turning forces accumulate from the user's input and are capped against the current speed. Curvature scroll ticks become a road_pos delta. The last two things written are turn_speed (0/1/2) and flip_car, which the sprite renderer reads.
@ $37DE label=move_hero_car
C $37DE,2 Load jump counter. Self modified by #R$15F7 and #R$3F40. Highest is 8.
C $37E0,3 Jump to mhc_set_jump_offset if the jump counter is zero
@ $37E3 label=mhc_jumping
N $37E3 Hero car is jumping.
C $37E3,4 Decrement the jump counter in (self modified) #R$37DE
C $37E7,2 Jump to mhc_midair if we're still jumping
@ $37E9 label=mhc_landed
N $37E9 Hero car has landed.
C $37E9,5 smoke = 3
C $37EE,3 Effect 2 (car landing), Priority 3
C $37F1,3 Call start_sfx
@ $37F4 label=mhc_midair
N $37F4 Hero car is in mid-air, or has just landed.
C $37F4,3 Point #REGhl at entry in jump(ing) table. Self modified by #R$3F47 and #R$380D. Default is $37D0.
C $37F7,4 off_road = 0
C $37FB,8 Clear up/down/left/right bits of user input (stop the player from turning when in mid-air)
N $3803 The low bytes of the hero_car_jump_table entries are the car's pitch (0/3/6).
C $3803,5 Self modify the 'ADD A,x' at #$3D30 to load the car's pitch
N $3808 The high bytes of the entries are the car's jump offset (-13..13).
C $3808,5 A = *$3D1D + *HL++  -- Self modified value in draw_hero_car
C $380D,3 Update #REGhl jump table entry address above @ #R$37F4
@ $3810 label=mhc_set_jump_offset
C $3810,3 Self modify 'SUB x' @ #R$3D1C to be the new car jump offset
C $3813,3 Load address of boost timer
C $3816,4 Jump to mhc_smoke if a turbo boost is not in effect
C $381A,1 Decrement boost timer
C $381B,2 Jump to mhc_smoke if boost timer is non-zero
C $381D,7 Decrement turbo boost count [POKE $3820,0 for Infinite turbos]
@ $3824 label=mhc_smoke
N $3824 Handle smoke effect.
C $3824,1 #REGhl now points at smoke
C $3825,4 Jump if smoke is zero
C $3829,1 Decrement smoke
@ $382A label=mhc_gear_change
N $382A Handle gear changes.
C $382A,3 Read user input
C $382D,1 Preserve it in #REGc
C $382E,3 Read from the 'LD A,x' @ #R$3A9A (crashed flag)
C $3831,3 Jump if zero
N $3834 Otherwise the crashed flag is set.
C $3834,4 Change user input to be ONLY the fire/gear flag (if set)
@ $3838 label=mhc_check_gear
C $3838,1 A = C
C $3839,1 Preserve the modified user input for later
C $383A,2 Test fire/gear flag
C $383C,3 Load address of gear flag
C $383F,3 Load gear_lockout
C $3842,2 Jump if fire/gear is unset
N $3844 Fire/gear was set.
C $3844,3 Jump if gear_lockout is set  -- lock out gear changes while set
C $3847,4 Toggle gear flag
C $384B,2 Smoke time remaining
C $384D,2 Jump if low gear
C $384F,3 Set smoke counter
@ $3852 label=mhc_dec_gear_lockout
C $3852,2 Decrement A -- SUB, not DEC A, because JR C below tests the carry flag DEC A wouldn't set
C $3854,2 Jump if negative result
C $3856,3 gear_lockout = A
@ $3859 label=mhc_read_gear
C $3859,1 Read current gear flag
C $385A,1 Bank it
C $385B,3 Read current speed
C $385E,1 Stack current speed
C $385F,7 Jump if speed >= 120
@ $3866 label=mhc_going_slow
N $3866 Going slowly here (<120).
C $3866,6 Jump if perp_caught_phase > 0  -- Don't do idle handling if we're slowing while catching the perp
@ $386C label=mhc_idle_timer
N $386C Handle idle timer.
C $386C,3 Load address of idle timer
C $386F,1 Decrement idle timer
C $3870,2 Jump if non-zero
@ $3872 label=mhc_reset_idle_timer
C $3872,2 Reset idle timer to 100
C $3874,2 Set priority to 10
C $3876,3 Point #REGhl at get_moving_chatter (Raymond: "LET'S GET MOVIN' MAN!")
C $3879,3 Call start_chatter (priority 10)
@ $387C label=mhc_done_idle
C $387C,1 Pop current speed
C $387D,2 Save current speed in #REGde for later
C $387F,3 Load the off-road flag
C $3882,3 Jump if zero (fully on-road)
@ $3885 label=mhc_offroad
N $3885 Handle off-road (#REGa can be 1 or 2 here).
C $3885,3 Set max speed for when one wheel off-road (120, displayed as 98)
C $3888,3 Jump if off-road was one
C $388B,3 Set max speed for when both wheels off-road (110, displayed as 90)
@ $388E label=mhc_chose_offroad_speed
C $388E,1 Clear carry
C $388F,2 16-bit subtract only for result in flags
C $3891,2 Restore current speed saved earlier
C $3893,2 Jump if current speed (HL) < max speed (DE)  -- already within the off-road cap, so nothing to shed
@ $3895 label=mhc_offroad_reduce_speed
N $3895 Decelerate in proportion to speed while off-road: the delta is speed / 32, kept to four bits and forced to at least 1, then negated. If it's NOPped out then going offroad will cause max speed.
C $3895,1 Current speed low byte
C $3896,2 Bottom bit of #REGh moves to carry
C $3898,4 A <<= 4  -- 9 bit rotate left through carry
C $389C,6 A = -((A & $0F) | 1)  -- top four bits of speed... at least one
C $38A5,3 Jump to mhc_check_brake
@ $38A8 label=mhc_done_offroad
C $38A8,3 Load turbo boost time remaining (60..0)
C $38AB,1 Test
C $38AC,1 Bank with flags
C $38AD,1 Test previously banked copy of gear flag
C $38AE,2 Jump if in high gear
@ $38B0 label=mhc_low_gear
C $38B0,3 BC = 470 (displayed 385)  -- low gear target speed with turbo
C $38B3,1 Unbank turbo boost with flags
C $38B4,2 Jump if turbo boost in effect -- Uses banked flags
N $38B6 No turbo boost.
C $38B6,3 BC = 230 (displayed 188)  -- low gear target speed
@ $38B9 label=mhc_low_gear_slowing
C $38B9,2 HL -= BC
C $38BB,3 Jump if HL was >= BC  -- speed > limit value
C $38BE,7 BC = ~HL + 1 = -HL
C $38C5,1 A = C
C $38C6,3 BC >>= 2, the low byte landing in #REGa
C $38C9,3 and again  -- B must now be zero
C $38CC,2 Two more shifts: with the mask below, C = ((gap >> 4) & $3F) | 1
C $38CE,5 C = (A & $3F) | 1
C $38D3,2 Jump to mhc_check_brake
@ $38D5 label=mhc_low_gear_accelerating
C $38D5,1 A = L
C $38D6,8 A = HL >> 4
C $38DE,6 A = -((A & $1F) | 1)
C $38E7,2 Jump to mhc_check_brake
@ $38E9 label=mhc_high_gear
C $38E9,3 BC = 220 (displayed 180)  -- below this high gear pulls weakly
C $38EC,2 16-bit subtract only for result in flags
C $38EE,2 Restore current speed saved earlier
C $38F0,2 Jump if current speed (HL) < max speed (DE)
@ $38F2 label=mhc_high_gear_slowing
C $38F2,3 BC = 470 (displayed 385)  -- high gear target speed with turbo below 220
C $38F5,1 Unbank turbo boost with flags
C $38F6,2 Jump if turbo boost in effect -- Uses banked flags
C $38F8,10 A = DE >> 4
C $3902,5 C = (A | 1) & $1F
C $3907,2 Jump to mhc_check_brake
@ $3909 label=mhc_high_gear_accelerating
C $3909,3 BC = 695 (displayed 569)  -- high gear target speed with turbo
C $390C,1 Unbank turbo boost with flags
C $390D,2 Jump if turbo boost in effect -- Uses banked flags
C $390F,3 BC = 360 (displayed 295)  -- high gear target speed
C $3912,3 Use mhc_low_gear_slowing
@ $3915 label=mhc_check_brake
C $3915,2 Get modified user input (stored by #R$3839)
C $3917,3 Is BRAKE pressed? (bit 2 / down)
C $391A,2 Jump to mhc_not_braking if not pressed
N $391C Braking
C $391C,3 Speed delta is -20 to slow down
C $391F,2 Jump to mhc_calc_speed
@ $3921 label=mhc_not_braking
C $3921,1 Is ACCELERATE pressed? (bit 3 / up)
C $3922,2 Jump if so, keeping the speed delta computed above in #REGbc
N $3924 Not accelerating
C $3924,3 Speed delta is -10 to gradually slow
@ $3927 label=mhc_calc_speed
C $3927,2 Copy speed from #REGde
C $3929,1 Clear carry
C $392A,2 Change speed
C $392C,3 Jump if still positive or zero
N $392F Cope with speed going negative
C $392F,3 HL = $0000
@ $3932 label=mhc_speed_set
N $3932 HL = new speed
C $3932,5 A = inclined_counter - 1  (SUB, not DEC A, because the JR NC below tests the carry flag DEC A wouldn't set)
C $3937,2 Jump if A is now >= 0
N $3939 "inclined" counter went -ve
C $3939,3 A = $3D31  -- read self modified value in draw_hero_car that sets the car's pitch (0/3/6)
C $393C,3 Jump if zero (pitch is level)
C $393F,1 C = A  -- temp save A
C $3940,4 Jump if HL (new speed) is zero
N $3944 new speed is non-zero
C $3944,8 BC = (C - 5) | 1  -- 0/3/6 in C => -5/-1/1 in BC
C $394C,3 Jump if result is positive
@ $3950 label=mhc_positive
C $3950,2 Copy speed from HL to DE
C $3952,1 Add the pitch adjustment: -1 nose up (climbing), +1 nose down
C $3953,3 Speed threshold 695
C $3956,1 Save it
C $3957,2 Reduce speed by threshold
C $3959,1 Restore it
C $395A,2 Jump if speed < 695, which it always is. #R$3967 caps the stored speed at 511, the largest acceleration any path above adds is 63 and the pitch term here adds at most 1, so the speed cannot exceed 575 by this point
C $395C,1 Unreachable: restore the pre-increment speed
@ $395D label=mhc_inclined_3
C $395D,2 Set inclined to 3
@ $395F label=mhc_set_inclined
C $395F,3 inclined_counter = A
C $3962,1 A = H
C $3963,2 CP 2
C $3967,3 Cap speed to $1FF
@ $396A label=mhc_store_speed
C $396A,3 Set speed to #REGhl
C $396D,1 Restore HL -- the user input flags, popped earlier
C $396E,4 B = right_turn
C $3972,4 C = left_turn
C $3976,3 A = *$37DF  -- Read jump counter [self modified]
C $3979,4 Jump to mhc_curvature if non-zero
N $397D Testing the user input flags in H: steering is ignored while the car is airborne (jump counter non-zero, checked above)
C $397D,2 Shift LSB out of H
C $397F,2 Jump to mhc_turn_right if set
C $3981,2 Shift new LSB out of H
C $3983,2 Jump to mhc_turn_left if set
N $3985 Reduce left turning force A = ((C >= 9) ? C - 9 : 0) = MAX(C - 9, 0) This instr is hit continuously
C $3985,3 A = C - 9  -- left turning force from earlier
C $3988,2 Jump if C >= 9
C $398A,1 A = 0  -- clamp
@ $398B label=mhc_store_left_turning_force
C $398B,1 C = A
N $398C Reduce right turning force A = ((B >= 9) ? B - 9 : 0) = MAX(B - 9, 0)
C $398C,3 A = B - 9  -- right turning force from earlier
C $398F,2 Jump to mhc_store_right_turning_force if B >= 9
C $3991,1 A = 0  -- clamp
@ $3992 label=mhc_store_right_turning_force
C $3992,1 B = A
C $3993,2 Jump to mhc_handle_speed
@ $3995 label=mhc_turn_right
N $3995 B = ((B + 4 >= 36) ? 36 : B + 4) = MIN(36, B + 4) -- 36 is the max turning force
C $3995,3 A = B + 4
C $3998,5 Jump if A >= 36
C $399D,1 B = A
@ $399E label=mhc_apply_right
N $399E C = ((C >= B) ? C - B : 0) = MAX(C - B, 0)
C $399E,3 C -= B
C $39A1,2 Jump to mhc_handle_speed if C >= B
C $39A3,2 C = 0
C $39A5,2 Jump to mhc_handle_speed
@ $39A7 label=mhc_turn_left
N $39A7 C = ((C + 4 >= 36) ? 36 : C + 4) = MIN(36, C + 4)
C $39A7,3 A = C + 4
C $39AA,2 C = 36
C $39AC,3 Jump to mhc_apply_left if A >= 36
C $39AF,1 C = A
@ $39B0 label=mhc_apply_left
N $39B0 B = ((B >= C) ? B - C : 0) = MAX(B - C, 0)
C $39B0,3 B -= C
C $39B3,2 Jump to mhc_handle_speed if B >= C
C $39B5,2 B = 0
@ $39B7 label=mhc_handle_speed
C $39B7,3 Load speed into #REGhl
C $39BA,1 Speed low byte
C $39BB,2 Bottom bit of #REGh moves to carry (#REGh now unused)
C $39BD,1 Halve speed, shifting carry in as MSB
N $39BE Turning force limit: speed / 8 + speed / 16 = speed * 3 / 16
C $39C0,3 Jump if A >= B
C $39C3,1 B = A
@ $39C4 label=mhc_clamp_turn
C $39C4,3 Jump if A >= C
C $39C7,1 C = A
@ $39C8 label=mhc_curvature
C $39C8,1 Store turning forces for later #R$3A22
C $39C9,3 BC = $0000
C $39CC,1 E = B, i.e. zero
C $39CD,3 Load current_curvature
C $39D0,1 Set flags
C $39D1,3 Jump to mhc_straight_road if zero
C $39D4,3 Jump to mhc_scroll_horizon if positive
@ $39D7 label=mhc_scroll_right
N $39D7 Negative scroll => scroll horizon right.
C $39D7,1 E++  -- i.e. 1
C $39D8,2 A = -A
@ $39DA label=mhc_scroll_horizon
N $39DA Positive scroll => scroll horizon left.
C $39DA,3 #R$3E03 - 1: the curvature magnitude added next is 1-based, so curvature 1 selects the first byte
C $39DD,1 BC = A  -- B is zero at this point
C $39DE,1 HL += BC
C $39DF,3 A = horizon_scroll_sub
C $39E2,1 C = A
C $39E4,4 A = fast_counter - C
C $39E8,1 Set flags
C $39E9,2 Jump if zero
C $39EB,1 C = *HL
@ $39EC label=mhc_divide_loop
C $39EC,1 A -= C
C $39ED,2 Jump if carry
C $39EF,1 B++
C $39F1,1 A += C
C $39F3,2 Jump to mhc_divide_loop (above)
@ $39F5 label=mhc_add_ticks
C $39F5,1 A = B
C $39F6,3 Jump to mhc_bank_scroll if A is zero
C $39F9,3 HL = curvature_ticks
C $39FC,1 A += *HL
C $39FD,1 *HL = A
C $39FE,3 A = B * 3
C $3A01,2 B = 0
C $3A03,2 Bottom bit of E moves to carry
C $3A05,2 Jump if clear
C $3A07,1 B--
C $3A08,2 A = -A
@ $3A0A label=mhc_bank_scroll
C $3A0A,1 C = A
C $3A0B,1 Bank the scroll amount just copied to #REGc into #REGa'. #R$3E2F in scroll_horizon reads it back; nothing between here and there executes EX AF,AF', so it survives. Only written when this path is reached, i.e. curvature is non-zero and ticks have elapsed
C $3A0C,3 horizon_scroll_sub = A  [the value unbanked by the EX above]
@ $3A0F label=mhc_straight_road
N $3A0F No curvature: #REGbc stays zero, so the road adds no sideways drift.
C $3A0F,4 HL = horizontal_adjust + BC
C $3A13,7 horizontal_adjust = 0
C $3A1A,3 A = *$3A9B  -- Read self modified op in animate_hero_car -- crashed flag
C $3A1D,1 Set flags
C $3A1E,2 Jump to mhc_reset_turning_forces if zero
C $3A20,1 DE <> HL
C $3A21,1 D = H  [must be a delta]
@ $3A22 label=mhc_reset_turning_forces
C $3A22,1 Restore turning forces
C $3A23,4 right_turn = B
C $3A27,4 left_turn = C
C $3A2B,1 A -= B
C $3A2C,3 Jump to mhc_adjust_positive if positive
C $3A2F,1 Otherwise decrement D
@ $3A30 label=mhc_adjust_positive
C $3A30,3 E = A >> 1
C $3A33,1 HL += DE
C $3A34,1 Set flags
C $3A35,2 Jump to mhc_set_cornering if zero
C $3A37,3 Jump if positive
C $3A3A,2 A = -A
@ $3A3C label=mhc_check_cornering
C $3A3C,2 Compare A to 17
C $3A3E,2 A = 0  -- cornering = 0
C $3A40,2 Jump to mhc_set_cornering if A < 17
C $3A42,4 Jump if H bit 7 clear
C $3A46,4 Jump to mhc_set_cornering if D bit 7 set
C $3A4A,4 Jump to mhc_set_cornering if H bit 7 clear  -- never taken: #R$3A42 only reaches here when it is set
C $3A4E,2 Jump to mhc_is_cornering
@ $3A50 label=mhc_shift_positive
C $3A50,4 Jump to mhc_set_cornering if D bit 7 clear
C $3A54,4 Jump to mhc_set_cornering if H bit 7 set
@ $3A58 label=mhc_is_cornering
C $3A58,2 A = 1
@ $3A5A label=mhc_set_cornering
C $3A5A,3 cornering = A
C $3A5D,8 road_pos += HL  [must be a delta]
C $3A65,2 D = 1  -- flip flag
C $3A67,1 A = E  -- E holds half the (right_turn - left_turn) delta set at mhc_adjust_positive
C $3A68,1 Set flags -- OR A and AND A are equivalent here (both test sign/zero and clear carry); the choice is stylistic
C $3A69,3 Jump if positive
C $3A6C,1 D--  -- flip flag -> 0
C $3A6D,2 A = -A
@ $3A6F label=mhc_decide_turn_speed
C $3A6F,2 Compare A to 12
C $3A71,2 2 => Turn hard
C $3A73,2 Jump to mhc_exit if A >= 12
C $3A75,1 1 => Turn
C $3A76,2 Compare A to 6
C $3A78,2 Jump to mhc_exit if A >= 6
C $3A7A,1 0 => Straight
@ $3A7B label=mhc_exit
C $3A7B,4 turn_speed = B  -- should be 0/1/2
C $3A7F,4 flip_car = D  -- should be 0/1
C $3A83,3 A = *$37DF  -- Read jump counter [self modified]
C $3A86,2 Return if zero
C $3A88,4 cornering = 0  -- reset cornering if jumping
C $3A8C,1 Return
c $3A8D Animates the hero car
D $3A8D Used by the routines at #R$0324 and #R$08DC.
D $3A8D Called every frame after #R$37DE. It runs the crash spin: while the crashed flag is set the speed decays by a quarter each frame, the flag is cleared once the speed falls below the crash speed threshold, and the spin position advances by the crash spin speed. The road position is then clamped to its minimum and maximum, and the perp caught animation phase is driven.
D $3A8D The drawing is delegated: #R$3CC7 for the debris, #R$3BD2 for the "stop" hand, #R$3CFF for the car itself and, when cornering or boosting, #R$3D54 for the smoke.
@ $3A8D label=animate_hero_car
C $3A8D,7 Jump to #R$3A9A if speed != 0
N $3A94 Speed is zero.
C $3A94,3 Self modify 'LD A' @ #R$3B50 (below) to load zero
C $3A97,3 off_road = 0
@ $3A9A label=ahc_check_crashed
C $3A9A,2 A = <self modified>  -- crashed flag set by #R$2DBF
C $3A9C,3 Jump if not crashed
@ $3A9F label=ahc_crashed
N $3A9F Crashed.
C $3A9F,3 cornering = A (which is non-zero here)
C $3AA2,1 Preserve speed
C $3AA3,3 BC = <self modified>  -- set when crashed by #R$2DF3
C $3AA6,2 Compare speed against the crash exit threshold
C $3AA8,1 Restore speed
C $3AA9,2 Jump to #R$3ABE if speed is below the threshold
@ $3AAB label=ahc_speed_greater
C $3AAB,8 Divide speed by four (#REGd becomes zero since game max speed is 511)
C $3AB3,2 A |= 3  -- the decay is never less than 3, so it cannot stall at low speed
C $3AB5,1 E = A
C $3AB6,2 HL -= DE  -- overall expr is  new_speed = (speed - ((speed / 4) | 3))
C $3AB8,2 Jump to #R$3ABE if equal
C $3ABA,2 Turn speed = 2 (fast turning)
C $3ABC,2 Jump to #R$3AC5 if HL > DE
@ $3ABE label=ahc_speed_less_or_eq
N $3ABE Otherwise HL < DE.
C $3ABE,4 Clear crashed flag
C $3AC2,1 Turn speed = 1 (normal turning)
C $3AC3,2 Jump to set turn speed
@ $3AC5 label=ahc_assign_speed
C $3AC5,3 Set speed to #REGhl
@ $3AC8 label=ahc_assign_turn_speed
C $3AC8,3 Set turn_speed to #REGa: 1 via #R$3AC3 or 2 via #R$3AC5
N $3ACB This value is set by #R$2DE4, then decremented by 1/16 each time we pass here.
C $3ACB,3 HL = <self modified below>
N $3ACE Divide HL by 16.
C $3ACE,2 DE = HL
C $3AD0,4 DE / 2  -- after this it all fits into #REGe
C $3AD4,6 Divide #REGe by 8
C $3ADA,2 HL -= DE  -- i.e. original HL minus HL/16
C $3ADC,3 Self modify 'LD HL,$xxxx' @ #R$3ACB above
C $3AE0,3 Load road_pos
C $3AE3,2 Load flip_flag, self modified by #R$2DC1 in check_scenery_collisions
C $3AE5,6 flip_car = (flip_flag & 1)
C $3AEB,3 Jump if flip_flag is 1
C $3AEE,3 Jump if flip_flag is 2  -- never taken: scenery_hit only stores 0 or 1
@ $3AF1 label=ahc_increase_road_pos
N $3AF1 flip_flag was 0.
C $3AF1,1 Increment road position by #REGde
C $3AF2,2 Jump to set road_pos
@ $3AF4 label=ahc_reduce_road_pos
C $3AF4,2 Decrement road position by #REGde
@ $3AF6 label=ahc_assign_road_pos
C $3AF6,3 Set road_pos to #REGhl
N $3AF9 Decrement this counter.
C $3AF9,2 Set to 5 on collisions (by #R$2DC8, and decremented below)
C $3AFB,3 Jump if zero
C $3AFE,1 Decrement
C $3AFF,3 Self modify 'LD A,x' @ #R$3AF9 (above) to x = A
C $3B02,2 A = <self modified>  -- gets set to (flip flag + 1)
@ $3B04 label=ahc_store_flip
C $3B04,3 *$3B51 = A  (below)
@ $3B07 label=ahc_not_crashed
N $3B07 Arrive here if not crashed.
C $3B07,3 Load road_pos
C $3B0A,3 DE = <self modified>
C $3B0D,1 A = H
C $3B0E,1 Set flags
C $3B0F,3 Jump if road_pos is negative
C $3B12,2 Jump if non-zero
N $3B14 Otherwise it was zero.
C $3B14,1 A = L
C $3B15,1 A -= E
C $3B16,2 Jump if E > L
@ $3B18 label=ahc_clamp_right
C $3B18,3 DE = <self modified>
C $3B1B,1 A = H
C $3B1D,2 Jump if
C $3B21,1 A = L
C $3B22,1 A -= E
C $3B23,2 Jump if E > L
@ $3B25 label=ahc_clamp_to_limit
@ $3B26 label=ahc_assign_road_pos_2
C $3B26,3 Set road_pos to #REGhl
C $3B29,7 A = cornering | smoke
C $3B30,3 Effect 1 (cornering squeal), Priority 5
C $3B33,3 Call start_sfx if cornering or smoke
C $3B36,6 Jump if perp_caught_phase == 0
C $3B3C,3 Jump if perp_caught_phase is 1 (starts the pull over sequence)
N $3B3F New turn speed = MIN(A,2)
C $3B3F,4 Jump if A < 2
C $3B43,2 Else A = 2
@ $3B45 label=ahc_set_turn_speed
C $3B45,3 turn_speed = A
C $3B48,5 flip_car = 1
@ $3B4D label=ahc_debris
C $3B4D,3 Draw debris
@ $3B50 label=ahc_load_flip_flag
C $3B50,2 A = <self modified>  -- flip flag + 1
C $3B52,3 Jump if not flipped
N $3B55 Otherwise it's flipped.
C $3B55,1 C = A
C $3B56,1 A *= 2
C $3B57,3 A += C + 24
C $3B5A,1 C = A
C $3B5B,3 Load turn_speed
C $3B5E,4 Jump if < 2
N $3B62 turn_speed is 2.
C $3B62,3 Load flip_car
C $3B65,3 Jump if zero
C $3B68,1 2 -> 3
@ $3B69 label=ahc_next_frame
C $3B69,1 2/3 -> 3/4
@ $3B6A label=ahc_select_frame
C $3B6A,1 Bank
C $3B6B,6 B' = counter_A & 1  -- animation counter
C $3B77,1 Unbank
C $3B78,1 A = C
C $3B79,3 Draw crash
C $3B7C,4 off_road = 0
@ $3B80 label=ahc_draw
C $3B80,3 Call ahc_check_hand_flag
N $3B83 Make the car bounce up and down when it goes off-road.
C $3B83,2 Default bounce of zero to pass to draw_hero_car. It should be either 0 or 3.
C $3B85,6 Add the bounce only when one wheel is off-road (if off_road == 1)
C $3B8B,9 New bounce = (counter_C & 1) * 3  -- half rate counter 0/1/2/3
@ $3B94 label=ahc_draw_car
C $3B94,3 Load turn_speed
C $3B97,3 Call draw_hero_car
C $3B9A,6 Jump if cherry_light is zero
N $3BA0 Draw the cherry light.
C $3BA0,1 Base frame index 0
C $3BA1,3 Turn the light from a turn_speed of 1, shifting the frame by 2 per turn step
C $3BA4,3 Call draw_cherry_light
@ $3BA7 label=ahc_need_smoke
N $3BA7 Check to see if smoke needs drawing.
C $3BA7,4 Load counter_A (0/1/2/3 full rate) into #REGb  -- animate smoke fast if cornering
C $3BAB,3 Read cornering flag
C $3BAE,4 Jump to ahc_do_draw_smoke if it's non-zero
N $3BB2 Not cornering.
C $3BB2,4 Load counter_C (0/1/2/3 half rate) into #REGb
C $3BB6,1 Advance to boost var
C $3BB7,1 Read boost var
C $3BB8,1 Advance to smoke var
C $3BB9,1 Merge together
C $3BBA,2 Jump to ahc_do_draw_smoke if either is set
N $3BBC No boost nor smoke.
C $3BBC,3 Load off_road
C $3BBF,3 Return if not fully off-road
@ $3BC2 label=ahc_do_draw_smoke
N $3BC2 Otherwise we're off-road.
N $3BC2 Draw the smoke.
C $3BC2,2 A' = 0  -- draw unflipped
C $3BC4,1 A = B  -- smoke anim index
C $3BC7,1 Preserve smoke anim index
C $3BC8,3 Call draw_smoke - for the right hand side
C $3BCB,3 A' = 1  -- draw flipped
C $3BCE,1 Restore smoke anim index
C $3BCF,3 Exit via draw_smoke - for the left hand side
c $3BD2 Draws the "stop" hand shown when the perp is caught
D $3BD2 Used by the routine at #R$3A8D.
D $3BD2 Three cases, chosen by hand_flag. Zero returns at once and draws nothing. Any other value bar one draws the static hand, frame 36 or 37, through #R$3DC1. One is the animating case: a two speed delay counter steps through seven animation frames, the cherry light is switched on at the final frame, and one or two hand sprites are drawn per tick through #R$3DBC.
@ $3BD2 label=ahc_check_hand_flag
C $3BD2,5 Return if hand_flag is zero
@ $3BD7 label=ahc_hand_flag_non_zero
N $3BD7 Start the hand animation.
C $3BD7,3 Jump if hand_flag is one
@ $3BDA label=ahc_hand_flag_gt_one
N $3BDA Show the "stop" hand.
C $3BDA,1 Bank
C $3BDB,3 BC' = A
C $3BDE,1 Unbank
N $3BDF Pick the hand frame: 36 normally, 37 + flip_car when turning hard.
C $3BDF,5 Is turn_speed 2? (turn hard)
C $3BE4,2 A = 36
C $3BE6,3 Exit via #R$3DC1 if turn_speed != 2
N $3BE9 Otherwise turn_speed is 2 (turn hard).
C $3BE9,5 A = flip_car + 37
C $3BEE,3 Exit via #R$3DC1
@ $3BF1 label=ahc_hand_flag_one
N $3BF1 Start the animation.
C $3BF1,2 C = <self modified>  zeroed in start_chase
C $3BF3,2 A = <self modified>  -- a frame delay counter for the hand animation, gets set to 2
C $3BF5,1 Decrement counter
C $3BF6,3 Self modify 'LD A' @ #R$3BF3 (above) to load A
C $3BF9,2 Jump to ahc_store_hand_c if A != 0
N $3BFB A was zero.
C $3BFB,2 B = 2
C $3BFD,1 Increment C
C $3BFE,1 A = C
C $3BFF,4 Jump if >= 4
C $3C03,1 Increment A
C $3C04,1 C = A
C $3C05,4 Jump if != 2
C $3C09,1 Increment B
@ $3C0A label=ahc_store_hand_b
C $3C0A,4 Self modify 'LD A' @ #R$3BF3 (above) to load B
@ $3C0E label=ahc_store_hand_c
C $3C0E,4 Self modify 'LD C' @ #R$3BF1 (above) to load C
C $3C12,4 Jump if < 7
N $3C16 Hide the "stop" hand.
C $3C16,4 hand_flag = 0
C $3C1A,1 Return
@ $3C1B label=ahc_check_turning
C $3C1B,3 Load turn_speed
C $3C1E,2 Turning hard?
C $3C20,4 Jump if not turning hard with A = 6
C $3C24,10 A = (flip_car * 7) + 13
@ $3C2E label=ahc_draw_hand
C $3C2E,1 A += C  -- C is as $3C0E
C $3C2F,1 Preserve A
C $3C30,3 Call draw_crash_unflipped
C $3C33,1 Restore A
C $3C34,1 C = A
C $3C35,3 Read from 'LD C' @ #R$3BF1 (above) to load A
C $3C38,4 Jump to #R$3C41 if A >= 4
N $3C3C A < 4
C $3C3C,1 C++
C $3C3D,1 A = C
C $3C3E,3 Exit via draw_crash_unflipped
@ $3C41 label=ahc_enable_cherry_light
C $3C41,5 Enable the cherry_light
C $3C46,1 Return
c $3C47 Start the chase
D $3C47 Used by the routine at #R$2E8E.
@ $3C47 label=start_chase
C $3C47,4 Self modify 'LD C' @ #R$3BF1 to load 0
N $3C4B Starts the animation that puts the cherry light on the roof
C $3C4B,4 Set hand_flag to 1
N $3C4F Enable flashing lights and smash bar
C $3C4F,3 Set sighted_flag to 1
N $3C52 Start the hand animation's frame delay.
C $3C52,4 Self modify 'LD A' @ #R$3BF3 to load 2
c $3C6E Smash handling
D $3C6E Called each time the hero car rams the perp. It steps the debris sub-table selector on one place of four, resets the debris frame counter to 9 and increments smash_counter. Twenty hits finish the perp off via #R$1166; nineteen brings on Raymond's "ONE MORE TIME". smash_level, which drives the smash-o-meter, is then derived from smash_counter by a ladder of thresholds at 1, 4, 7, 11, 14 and 17 hits.
D $3C6E There is no direct caller: #R$304A pushes this address onto the stack as the perp's collision handler.
@ $3C6E label=smash
C $3C6E,8 Cycle #REGa one step through 0..3 each time the routine is entered
N $3C76 Setup debris_table entry in draw_debris
C $3C76,14 *$3CDA = #R$5361 + #REGa * 6
C $3C84,5 $3CC8 = 9  -- set counter in draw_debris
C $3C89,4 Load and increment smash_counter
C $3C8D,2 20 hits? [POKE this for single hit capture]
C $3C8F,3 Exit via fully_smashed if so
C $3C92,2 19 hits?
C $3C94,2 Jump to smash_set_counter if not
N $3C96 We have 19 hits
C $3C96,1 Preserve new smash counter
C $3C97,2 Set priority to 10
C $3C99,3 Raymond: "ONE MORE TIME"
C $3C9C,3 Call start_chatter (priority 10)
C $3C9F,1 Restore new smash counter
@ $3CA0 label=smash_set_counter
C $3CA0,3 Set smash_counter to #REGa
C $3CA3,5 Set smash_level to zero if smash_counter is zero
C $3CA8,5 Set smash_level to 1 if smash_counter < 4
C $3CAD,5 Set smash_level to 2 if smash_counter < 7
C $3CB2,5 Set smash_level to 3 if smash_counter < 11
C $3CB7,5 Set smash_level to 4 if smash_counter < 14
C $3CBC,5 Set smash_level to 5 if smash_counter < 17
C $3CC1,1 Otherwise set smash_level to 6
@ $3CC2 label=smash_set
C $3CC2,4 Set smash_level to #REGc
C $3CC6,1 Return
c $3CC7 Draws the debris animation
D $3CC7 Used by the routine at #R$3A8D.
@ $3CC7 label=draw_debris
C $3CC7,2 Load <self modified> frame counter  -- this is set to 9 to start the animation
C $3CC9,2 Return if the counter is zero (not animating)
C $3CCB,1 Decrement counter
C $3CCC,3 Self modify 'LD A' above with new counter value
C $3CCF,4 Double the frame counter, turning it into an offset in #REGde
C $3CD3,4 Self modify 'LD HL' below with the result
C $3CD7,2 3 iterations
C $3CD9,3 Load value <self modified by #R$3C81>  -- an entry in #R$5361
@ $3CDC label=dd_loop
C $3CDC,1 Preserve #REGbc (iterations)
C $3CE1,1 Preserve #REGhl (table addr)
C $3CE2,3 Load frame counter turned into offset <self modified> above
C $3CE5,1 BC = C since #REGc is set and #REGh is always zero here
C $3CE6,1 Add table address to offset
C $3CE7,1 Load vertical position
C $3CE8,2 Load horizontal position
C $3CF0,1 Bank
C $3CF1,3 B = 0
C $3CF6,1 Unbank
C $3CF7,3 Draw
C $3CFA,1 Restore #REGhl (addr)
C $3CFB,1 Restore #REGbc (iterations)
C $3CFC,2 Loop to dd_loop
C $3CFE,1 Return
c $3CFF Draws the car
D $3CFF Used by the routine at #R$3A8D.
@ $3CFF label=draw_hero_car
C $3CFF,6 If not turning (turn speed zero) then flip_car = 0
@ $3D05 label=dc_draw_shadow
C $3D05,2 Preserve turn speed argument
C $3D16,3 Call draw_hero_car_part to draw the shadow
C $3D19,1 Restore turn speed to #REGc
N $3D1A 117 is the car's usual vertical position. Smaller values make it move higher.
C $3D1A,5 D = 117 - <self modified car jump offset @ $3D1D>
C $3D32,6 If A >= 9 A -= 9  -- clamping
@ $3D38 label=dc_draw_middle
c $3D3B Draws a car part
D $3D3B Used by the routine at #R$3CFF.
@ $3D3B label=draw_hero_car_part
C $3D42,1 Advance to hero_car_part.rows
C $3D43,1 Read rows
C $3D44,1 Advance to hero_car_part.address
C $3D45,2 Read low byte of address
c $3D54 Draw the hero car's turbo smoke
D $3D54 Used by the routine at #R$3A8D.
D $3D54 Draws one cloud of turbo exhaust smoke, at vertical position 119 and centred at x + 127. It returns without drawing while the car is airborne. Unflipped, #REGc' is zero and x comes from the unflipped table; flipped, #REGc' is the byte width less one and x comes from the flipped table.
R $3D54 I:A Index 0..3 of car turbo smoke animation
R $3D54 I:A' Non-zero to draw flipped, for the left hand exhaust
@ $3D54 label=draw_smoke
N $3D54 Calculate the address of hero_car_turbo_smoke[#REGa]; entries are six bytes.
N $3D5F Don't draw smoke if car's mid-jump
C $3D5F,3 Read jump counter in move_hero_car
C $3D62,1 Set flags
C $3D63,1 Return if non-zero
N $3D77 Load width, height and flipped/unflipped x positions from hero_car_turbo_smoke[A_anim_frame]
C $3D77,2 C = *HL++  -- width
C $3D79,2 B = *HL++  -- height
N $3D83 Load frame data pointer into #REGhl
C $3D83,1 Load low byte
C $3D84,1 Advance
C $3D85,1 Load high byte
C $3D86,1 Finalise
N $3D87 Work out whether to draw the flipped (left) or normal (right) exhaust.
C $3D87,1 Preserve width/height
C $3D88,1 Bank
C $3D89,1 Bank
C $3D8A,1 Restore width/height
C $3D8B,1 B = A  -- copy flip flag
C $3D8C,1 E = C
C $3D8D,1 C--
C $3D8E,1 Set flags  -- test flip
C $3D8F,2 Jump to #R$3D96 if non-zero  -- flipped
C $3D91,1 C = A
C $3D92,1 Unbank
C $3D93,1 A = E
C $3D94,2 Jump to #R$3D98
@ $3D96 label=dsm_flip
C $3D96,1 Unbank
C $3D97,1 A = D
@ $3D98 label=dsm_draw
C $3D98,3 E = A + 127 -- horizontal position
C $3D9B,2 Set vertical position to 119
C $3D9D,2 Exit via #R$3DF9 (draw part using car_y)
c $3D9F Draw the cherry light on the car roof
D $3D9F Used by the routine at #R$3A8D.
D $3D9F Picks the light's sprite frame, then draws it via #R$3DBC. The base flicker comes from the bottom bit of the half rate counter. Once turn_speed reaches #REGb the light switches to its turned frames: #REGc is added once when the car is upright and twice when flip_car is set, so the turned frames come in left and right pairs.
R $3D9F I:A Base frame index into the cherry light sprites
R $3D9F I:B Lowest turn_speed that selects the turned frames, e.g. 1
R $3D9F I:C Frame delta added once, or twice when flipped, e.g. 2
@ $3D9F label=draw_cherry_light
C $3D9F,7 Take the bottom bit of the half rate counter_C (counts 0/1/2/3 then repeats) and add it to #REGa
C $3DA6,1 Bank A
C $3DA7,6 Jump to #R$3DBB if turn_speed < #REGb
C $3DAD,3 Load flip_car
C $3DB0,1 Set flags
C $3DB1,2 A = 0
C $3DB3,2 Jump to dcl_no_flip if flip_car is zero
C $3DB5,1 A += C
@ $3DB6 label=dcl_no_flip
C $3DB6,1 A += C
C $3DB7,1 C = A
C $3DB8,3 A' += C
@ $3DBB label=draw_crash_flipped
@ $3DBC label=draw_crash_unflipped
N $3DBC This entry point is used by the routine at #R$3A8D.
C $3DBC,5 BC' = 0   -- not self modified
c $3DC1 Draw one frame of the crash, hand and smash animation
D $3DC1 Used by the routines at #R$3A8D and #R$3BD2.
D $3DC1 Takes the x and y offsets and the adornment index from the frame table at #R$540F, reads that adornment's dimensions and bitmap, adjusts y for the jump height and the road's pitch, then draws it via #R$3DF9.
R $3DC1 I:A Frame index into the table at #R$540F
R $3DC1 I:B' Non-zero to draw the frame flipped horizontally
R $3DC1 I:C' Horizontal start offset within the sprite
@ $3DC1 label=draw_crash
C $3DC1,2 E = 128  -- base horizontal position; the frame's own offset is added at #R$3DD2
C $3DC3,6 Turn index into offset into car_frames (BC = A * 3)
C $3DC9,4 HL = #R$540F + BC  -> car_frames[index]  -- Point #REGhl at element
C $3DCD,5 D = *HL++ + 121  -- the frame's vertical position, biased by 121 to give a screen row
C $3DD2,4 E += *HL++ -- add to horz position/offset
C $3DD6,1 Load offset into car_adornments
C $3DD7,4 Point #REGhl at (car_adornments + BC)
C $3DDF,4 Read masked bitmap data pointer & advance
C $3DE3,1 Get byte width in #REGa
C $3DE4,3 Bank byte width in #REGe'
C $3DE7,3 Read car jump offset from 'SUB x' @ #R$3D1C
C $3DEA,4 D -= A  -- vert pos/offset - car jump offset
C $3DEE,3 Read self modified value in draw_hero_car that sets the car's pitch (0/3/6)
C $3DF1,2 0 -> 0, 3 -> 1, 6 -> 3
C $3DF3,2 Jump to #R$3DF9 if zero
N $3DF5 Otherwise pitch was 3/6.
C $3DF5,4 D += A - 2  -- make v.shift -1/1
c $3DF9 Draw a masked bitmap at (E,D)
D $3DF9 Used by the routines at #R$3D3B, #R$3D54 and #R$3DC1.
@ $3DF9 label=draw_masked_sprite_rel_car
C $3DF9,7 Subtract car_y from vertical position
b $3E03 Horizon scroll rate table
D $3E03 32 bytes, not 16 words: every user indexes it a byte at a time. #R$39DA and #R$3E73 load $3E02 and add a 1-based curvature magnitude; #R$3F98 adds a byte index built from the curvature and the speed; only #R$3E3F reads two adjacent entries, and it takes them high byte first (#REGb from the lower address, #REGc from the higher), which is not how a DEFW would be stored.
D $3E03 The first eight bytes are 255 divided by 1 to 8, so the value is the number of ticks between horizon steps and the scroll rate rises with the curvature.
D $3E03 breaks/crashes road rendering if messed with
@ $3E03 label=horizon_table
B $3E03,32,8
c $3E23 Scroll the horizon
D $3E23 Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $3E23 Returns immediately when the speed is zero. Otherwise two independent sections run.
D $3E23 Vertical (#R$3E64): with a non-zero incline, works out how many ticks have passed since the last vertical step, converts that to a movement using the per-incline rate from #R$3E03, applies it to horizon_level and carries the remainders in horizon_y_accum and horizon_y_step.
R $3E23 I:A' The scroll amount move_hero_car banked at #R$3A0B, consumed by #R$3E32; only meaningful when current_curvature is non-zero
R $3E23 O:A' Zeroed at #R$3E64 then used as the routine's own accumulator
@ $3E23 label=scroll_horizon
C $3E23,3 Load speed into #REGhl
C $3E26,3 Return if speed is zero
C $3E29,3 Load current_curvature into #REGa
C $3E2C,3 Jump if current_curvature is zero
@ $3E2F label=sh_curved_road
N $3E2F current_curvature is non-zero here.
C $3E2F,1 Bank current_curvature into #REGa', unbanking the scroll amount move_hero_car left there at #R$3A0B. The banked current_curvature is never read back: #R$3E4E overwrites #REGa. Only the flags come back, at #R$3E4D
C $3E30,2 Bottom bit of #REGh (speed.hi) moves to carry (#REGh now unused)
N $3E32 #REGa here is move_hero_car's scroll amount, unbanked by the EX above.
C $3E32,5 A = ((A << 3) + (carry << 2)) & 6
C $3E37,8 BC = horizon_curve_index + A
C $3E3F,3 32 byte horizon scroll rate table at #R$3E03
C $3E42,1 HL += BC
C $3E43,3 Two separate bytes, not a word: #REGb is the reload value for horizon_x_scroll (#R$3E4C) and #REGc the signed step applied to the shift (#R$3E4E)
N $3E46 Decrement horizon_x_scroll.
C $3E46,3 HL = &horizon_x_scroll
C $3E49,1 *HL--
C $3E4A,2 Jump if non-zero
N $3E4C It became zero.
C $3E4C,1 *HL = B  [reload value from the table]
C $3E4D,1 Restores the AF banked at #R$3E2F, which brings back the flags set by the AND A at #R$3E2C as well as #REGa
C $3E4E,1 A = C  [the table's signed step; this does not touch the flags]
C $3E52,2 A = -A
@ $3E54 label=sh_update_hz_shift
C $3E57,1 A += *HL
C $3E58,3 Jump if positive
N $3E5B Otherwise negative: wrap into 0-19.
@ $3E5D label=sh_reduce
@ $3E63 label=sh_set_hz_shift
C $3E63,1 Store new horizontal shift value
@ $3E64 label=sh_straight_road
C $3E64,3 Zero #REGa, #REGb, #REGe
C $3E67,1 Bank zeroed #REGa, unbank other one
C $3E68,5 Return if incline is zero (flat road)
C $3E6D,3 Jump if positive
N $3E70 Otherwise negative.
C $3E70,1 E++
C $3E71,2 A = -A
@ $3E73 label=sh_not_flat_road
C $3E73,3 #R$3E03 - 1: the incline magnitude added next is 1-based, so incline 1 selects the first byte
C $3E76,1 BC = A (B is zeroed earlier)
C $3E77,1 HL += BC
C $3E78,8 A = fast_counter - horizon_y_step
C $3E80,1 Set flags
C $3E81,1 Return if zero
C $3E82,1 C = *HL  -- loading from horizon table
@ $3E83 label=sh_divide_loop
C $3E83,1 A -= C
C $3E84,2 Jump if carry
C $3E86,1 B++
C $3E87,3 Add the rate to the accumulator kept in #REGa', which was zeroed at #R$3E64. #R$3EA6 reads the total back
C $3E8A,2 Loop
@ $3E8C label=sh_divide_done
C $3E8C,3 Return if B is zero
C $3E8F,5 horizon_y_accum += A
N $3E94 Sign extend the step count using the downhill flag #R$3E70 put in #REGe.
C $3E94,1 A = B  [the number of steps counted above]
C $3E95,2 Move the downhill flag into carry
C $3E97,2 B = 0  -- just widen to (B,A)
C $3E99,2 Jump if no carry
N $3E9B Otherwise negative.
C $3E9B,1 B = $FF
C $3E9C,2 A = -A
@ $3E9E label=sh_set_horizon
N $3E9E Adjust horizon_level by (B,A).
C $3E9E,8 Change horizon_level by (B,A)
C $3EA6,1 Retrieve the accumulator built at #R$3E88. #REGa is that total from here on, not the step count #R$3E9C left
C $3EA7,5 horizon_y_step += A
C $3EAC,1 Return
c $3EAD Updates the per-frame road level state
D $3EAD Used by the routine at #R$4219.
D $3EAD Called once a frame from read_map. It touches six things in order:
D $3EAD The horizon level moves by the accumulated incline step, then the accumulator is reset. The next height byte is read from the road buffer and halved to give the new incline. The frontmost height byte gives the pitch used to animate the car. A crest in the road launches the car into a jump, with the jump parameters chosen from a table. The new curvature byte, negated when the other fork is being taken, gives the horizon curve index and moves the horizon x scroll. Last, the difference between the old and the new curvature becomes this frame's steering correction and the curvature counters are reset.
@ $3EAD label=update_road_level
C $3EAD,4 B = horizon_y_accum  -- set by scroll_horizon
C $3EB1,2 C = 0   -- records the sign of the incline, so that #R$3EC0 can restore it after the arithmetic below
C $3EB3,3 Load incline ($FD..$03 = climbing..descending)
C $3EB6,1 Set flags
C $3EB7,3 Jump if road descending (positive value)
N $3EBA Otherwise road climbing (negative value).
C $3EBA,2 A = -A  -- make positive $FD..$FF => 3..1
C $3EBC,1 C++     -- set flag to 1
@ $3EBD label=url_incline_set
C $3EBD,1 A -= B (B is copy of horizon_y_accum, not used again)
C $3EBE,2 Jump if zero
@ $3EC0 label=url_incline_was_nonzero
C $3EC0,2 C is 0 or 1, so put into carry
C $3EC2,2 BC = C
C $3EC4,2 Jump if no carry (positive value)
N $3EC6 Otherwise negative value.
C $3EC6,2 A = -A  -- restore the climbing sign recorded in C
C $3EC8,1 B = $FF
@ $3EC9 label=url_alter_horizon_level
C $3EC9,3 Load #REGhl from horizon_level
C $3ECC,1 C = A
C $3ECD,1 HL += BC
C $3ECE,3 Store horizon_level
@ $3ED1 label=url_read_road_height
C $3ED1,3 Load road_buffer_offset.lo into #REGa
C $3ED4,2 Add (32+2) so it's the height data
C $3ED9,7 Zero horizon_y_step and horizon_y_accum
C $3EE0,3 A = (height byte) >> 1
C $3EE3,3 Jump if zero or positive; otherwise round towards zero
C $3EE6,1 A++
@ $3EE7 label=url_positive
C $3EE7,3 incline = A
C $3EEA,2 Step back 2 in the height data
C $3EEC,1 Read height byte
C $3EED,1 Copy to #REGc
C $3EEE,1 Set flags
C $3EEF,2 B = 0
C $3EF1,2 Jump if height was zero
C $3EF3,2 B = 6
C $3EF5,3 Jump if positive
N $3EF8 Else negative.
C $3EF8,2 A = -A
C $3EFA,2 B = 3
@ $3EFC label=url_another_positive
C $3EFC,4 Jump if A >= 3
C $3F00,2 B = 0
@ $3F02 label=url_ge_3
C $3F02,1 A = B
C $3F03,3 Self modify 'ADD A,x' @ #R$3D30
C $3F06,3 Load address of prev_road_height
C $3F09,1 Read prev_road_height
C $3F0A,1 Set flags
C $3F0B,3 Jump if positive (or zero)
N $3F0E Else negative.
C $3F0E,2 Test bit 7
C $3F10,2 Jump if non-zero
N $3F12 Else unset.
C $3F12,4 A = -A - 2
C $3F16,2 Jump if carry  (-A < 2)
N $3F18 Otherwise the previous height was at least 2 below zero and the current one is not negative: a crest, so consider a jump.
C $3F18,1 B = A
C $3F19,3 Load jump counter
C $3F1C,1 Set flags
C $3F1D,2 Jump if non-zero
C $3F1F,4 DE = speed
C $3F23,2 9-bit rotate right via carry
C $3F25,1 A = E
C $3F26,1 9-bit rotate left via carry
C $3F28,6 D = ~(A & 3) + 4
C $3F2E,2 A = B - D
C $3F30,4 Jump if <=
C $3F34,1 Preserve HL
C $3F35,8 HL = #R$37D2 + A*2  -- A is 1-based, so this addresses pair A of car_jump_params
C $3F3D,2 E = *HL++  (loads one of 2/4/6/8/10)
C $3F3F,1 Load the pair's second byte, one of 8/6/4/2/0, as the new jump value
C $3F40,3 Set jump counter
C $3F43,4 HL = #R$37C0 + #REGe  -- points into jump values table
C $3F47,3 Self modify #R$37F4 (mhc_midair)
C $3F4A,1 Restore HL, the address of prev_road_height
@ $3F4B label=url_potato
C $3F4B,1 *HL = C
C $3F4C,3 Load current_curvature into #REGa
C $3F4F,1 Preserve it
C $3F50,3 Load road_buffer_offset.lo into #REGa
C $3F56,4 Test fork_visible
C $3F5A,1 Load a curvature byte
C $3F5B,2 Jump if fork_visible was zero
@ $3F5D label=url_fork_visible
N $3F5D Forked road is visible.
C $3F5D,6 Jump if fork_in_progress is zero [set while the road forks]
C $3F63,4 Check fork_taken
C $3F67,1 Load a curvature byte again
C $3F68,2 Jump if left fork was taken
C $3F6A,2 Negate if right fork was taken
@ $3F6C label=url_fork_not_visible
C $3F6C,3 Store new curvature value to current_curvature
C $3F6F,1 Set flags
C $3F70,1 E = A
C $3F71,2 Jump if curvature byte was zero
C $3F73,2 E = 1
C $3F75,3 Jump if positive
N $3F78 Otherwise negative
C $3F7A,2 A = -A  -- make positive
@ $3F7C label=url_set_curve_index
C $3F7C,1 D = A. Nothing reads #REGd before the return, so this is redundant
C $3F7D,2 A *= 4
C $3F7F,3 horizon_curve_index = A
C $3F82,1 B = A
C $3F83,6 Jump if horizon_x_scroll is non-zero
C $3F89,3 Load speed into #REGhl
C $3F8C,1 Speed low byte
C $3F8D,2 Bottom bit of #REGh moves to carry (#REGh now unused)
C $3F8F,5 A = (A << 3) & 6
C $3F94,1 A += B
C $3F95,3 BC = A
C $3F98,4 HL = horizon_table + BC
C $3F9C,1 A = *HL
@ $3F9D label=url_set_x_scroll
C $3F9D,3 horizon_x_scroll = A
@ $3FA0 label=url_curvature
C $3FA0,3 A = curvature_ticks
C $3FA3,3 BC = A
C $3FA6,1 Unbank current curvature
C $3FA7,1 Set flags
C $3FA8,3 Jump if positive
N $3FAB Otherwise negative
C $3FAB,2 A = -A  -- make positive
C $3FAD,1 C++
@ $3FAE label=url_positive_curvature
C $3FAE,1 A -= B
C $3FAF,4 Jump if <=
C $3FB3,1 B = A
C $3FB4,2 A = A * 4
C $3FB6,2 B >>= 1
C $3FB8,1 A += B
C $3FBB,2 B = 0
C $3FBD,2 Jump if no carry
@ $3FBF label=url_negate_adjust
C $3FBF,1 B--
C $3FC0,2 A = -A
@ $3FC2 label=url_set_hz_adjust
C $3FC2,1 C = A
C $3FC3,4 Set horizontal_adjust to BC (this shifts the car left/right if +ve/-ve)
@ $3FC7 label=url_reset_ticks
C $3FC7,1 A = 0
C $3FC8,3 horizon_scroll_sub = 0
C $3FCB,3 curvature_ticks = 0
C $3FCE,1 Return
c $3FCF Lays out the road
D $3FCF Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $3FCF Called once a frame from read_map. It scans up to 20 lane data entries looking for a fork marker, a byte where (byte & $E1) == $E1, and takes one of two paths.
D $3FCF No fork: build the curve table for a straight road, then fill 104 entries each of the centre, centre right and centre left x-position tables by interpolating between the left and right tables that are already populated.
D $3FCF Fork: record which fork the player is taking, start the chatter, advance the spawn accumulator and the fork distance, then build the curve table twice, once per half of the road, moving road_pos temporarily for each. The fork loop runs as many iterations as the height at the fork calls for and the remaining entries are filled by falling into the non-fork path.
@ $3FCF label=layout_road
C $3FCF,3 Load road_buffer_offset.lo into #REGa [as byte]
C $3FD2,2 Add 64 so it's the lanes data offset (wrapping around)
N $3FD7 Count the distance to the forked road.
C $3FD7,3 #REGb = 22 iterations, #REGc = $E1 (a mask)  [forked road is $ED]
C $3FDA,2 Counter
@ $3FDC label=lr_loop1
C $3FDC,1 Load a lanes byte
C $3FDD,5 Jump to lr_forked_road if (lanes byte & $E1) == $E1
C $3FE2,1 Advance to next lanes byte (wrapping around)
C $3FE3,1 Increment counter
C $3FE4,2 Loop while #REGb
@ $3FE6 label=lr_no_fork
N $3FE6 No forked road found.
N $3FE6 The road is still rendered if the following call is nopped out, but it's in the wrong position.
C $3FE6,3 Call build_curve_table
C $3FE9,4 Self modify 'LD SP' @ #R$4028 to restore #REGsp on exit
C $3FED,3 Put $7E30 (road right) in #REGsp (so we can use POP for speed)
C $3FF0,2 Iterate from $30 to $00 in steps of 2 = 104 iterations
@ $3FF2 label=lr_calc_single_lane
N $3FF2 Note that the fork case branches back here.
@ $3FFB label=lr_init_loop
C $3FFB,3 Self modify the locations setup above
C $3FFE,3 Self modify #R$4002 (below) to load ($EF50 | A) (road left)
C $4001,1 Bank
N $4002 Centre = Left + (Right - Left) / 2
C $4006,1 Read from $ECxx
C $4007,2 HL = *$ECxx - *$E8xx  [total width]
C $4009,4 Divide HL by 2  [halve total width]
C $400D,2 BC = HL  [keep a copy]
C $400F,1 HL += DE  == (*$ECxx - *$E8xx) / 2 + *$E8xx  [calc centre from left]
C $4010,3 *$EAxx = HL (xx = self modified) (road centre)  [store centre pos]
C $4013,2 DE = BC  [copy halved width again]
C $4015,4 Divide BC by 2 again for quarter width
C $4019,1 == [centre] + [quarter width]
C $401A,3 *$EBxx = HL (xx = self modified) (road centre right) [store centre-right pos]
C $401D,2 == [[centre] + [quarter width]] - [half total width]
C $401F,3 *$E9xx = HL (xx = self modified) (road centre left) [store centre-left pos]
C $4022,2 A += 2 [remember A's not banked by EXX]
C $4024,1 Unbank
C $4025,3 Loop while #REGa
@ $4028 label=lr_exit
C $4028,3 Restore original #REGsp (self modified)
C $402B,1 Return
@ $402C label=lr_forked_road
N $402C Handle a forked road.
C $402D,3 fork_countdown = A
C $4032,5 Set fork_visible
C $4037,4 A = 106 - (A - *HL)  -- HL is $E3xx
C $403B,1 Preserve A
C $403C,3 Load fork_distance
C $403F,3 A = *DE & 4  -- DE is the lanes byte ptr
C $4042,2 Jump if non-zero
N $4044 Lanes byte & 4 is zero. Hit when the road forks (during the fork itself).
C $4044,4 A = fork_in_progress - 1
C $4048,2 Jump to lr_check_spawning if zero
C $404A,5 fork_in_progress = -A
C $404F,4 Get road position
C $4053,2 A = 1
C $4055,1 D--
C $4056,3 jump with A==1  => right fork
C $4059,3 jump with A==1  => left fork
C $405C,1 A = E  -- E is bottom of road position
C $405D,6 Jump with A==1 if E < 12
@ $4063 label=lr_left_fork
C $4063,1 A should be 1, will become zero
@ $4064 label=lr_check_correct_fork_taken
C $4064,3 Set fork_taken to #REGa
C $4067,1 0/1 -> 1/2
C $4068,1 Preserve HL (holds fork_distance)
C $4069,3 Load address of correct_fork
C $406C,1 Match?
C $406D,3 -> Tony: "LET'S GO. MR. DRIVER." <STOP>
C $4070,2 Jump to lr_chatter if correct fork was taken
N $4072 Incorrect fork was taken.
N $4077 Even the wrong fork earns a bonus of (40,000 + 10,000 * level number).
C $4077,5 A = wanted_stage_number + 4
C $407C,1 Set top digits
C $407D,1 Clear low digit
C $407E,1 Clear middle digits
C $407F,3 Call add_bonus
C $4082,3 -> Raymond: "WHAT ARE YOU DOING MAN!" / "THE BAD GUYS ARE GOING THE OTHER WAY." <STOP>
@ $4085 label=lr_chatter
C $4085,5 Call start_chatter (with priority 20)
C $408A,1 Restore HL (holds fork_distance)
@ $408B label=lr_check_spawning
C $408B,3 Load allow_spawning (0/1/2)
C $408E,3 Jump to lr_no_car_spawning if zero
N $4091 allow_spawning is non-zero.
C $4091,5 A = allow_spawning + spawn_accumulator
C $4096,1 C = A  -- copy so we can destroy A
C $4097,2 A -= 2
C $4099,2 Jump if A < 2
N $409B Otherwise clamp it to 2.
C $409B,1 C = A
N $409C Adjusting this delta will cause the forked road effect to proceed faster (higher values) or slower (lower values).
C $409C,7 Increase fork_distance by 16
@ $40A3 label=lr_store_spawn_accumulator
C $40A3,4 spawn_accumulator = C
@ $40A7 label=lr_no_car_spawning
C $40A7,3 A = spawn_accumulator
C $40AA,1 this must extract the bottom bit to carry
C $40AB,3 A = fast_counter
C $40AE,1 A = (A << 1) | carry
C $40AF,1 A = (...)
C $40B4,2 A -= 16  -- sets top nibble to $F
C $40B9,1 HL += DE  -- fork_distance + DE
@ $40BA label=lr_fork_visible
N $40BA Lanes byte & 4 is non-zero. Hit when the road forks (as it becomes visible).
C $40BA,1 Preserve HL
C $40BB,6 Jump if fork_taken was 1 (right fork taken)
@ $40C1 label=lr_left_fork_taken
N $40C1 Left fork was taken.
C $40C1,3 Call build_curve_table
C $40C4,1 Restore HL from earlier
C $40C5,3 Get road position
C $40C8,1 Stack it
C $40C9,1 Shift road_pos by the fork offset
C $40CA,3 Set road position
C $40CD,3 Call build_curve_table_forked
@ $40D2 label=lr_right_fork_taken
N $40D2 Right fork was taken.
C $40D2,3 Call build_curve_table_forked
C $40D5,1 DE = fork offset, pushed at #R$40BA
C $40D6,3 Get road position
C $40D9,1 Stack it
C $40DA,2 Shift road_pos the other way by the fork offset
C $40DC,3 Set road position
C $40DF,3 Call build_curve_table
@ $40E2 label=lr_restore_road_pos
C $40E2,1 Unstack road position
C $40E3,3 Set road position
C $40E6,1 B used as a counter in a moment
C $40E7,4 Self modify 'LD SP' @ #R$4028 to restore #REGsp
C $40EB,3 Put $7E30 (road right) in #REGsp (so we can use POP for speed)
C $40EE,2 Iterate from $30 to $00 in steps of 2 = 104 iterations [CHECK]
@ $40F6 label=lr_loop
C $40F6,2 Self modify the locations setup above
C $4107,1 Bank during inner loop
C $410C,1 Read from $ECxx
C $410D,5 (Right + Left) / 2  == new road centre
C $4112,3 *$EAxx = HL (xx = self modified) (store road centre)
C $4115,5 (Centre + Left) / 2  == new road centre left
C $411A,3 *$E9xx = HL (xx = self modified) store (road centre left)
C $411D,4 DE = *$EDxx (xx = self modified) (right fork's right outer edge)
C $4121,3 HL = *$EBxx (xx = self modified) (road centre right)
C $4124,5 (Centre-right + fork right edge) / 2  == new road centre right
C $4129,3 *$EBxx = HL (xx = self modified) store (road centre right)
C $412C,5 (Centre-right + fork right edge) / 2 == new road right
C $4134,2 A += 2
C $4136,1 Unbank
C $4137,2 Loop while #REGb > 0
C $4139,4 Jump to lr_exit if A is zero
C $4141,3 Jump back to #R$3FF2
c $4144 Handle exiting from a road fork
D $4144 Used by the routine at #R$0324.
D $4144 Returns at once unless the high byte of fork_distance is non-zero, so nothing happens until the fork has been travelled far enough.
D $4144 fork_taken then picks the left or the right exit: the five road data stream pointers - curvature, height, lanes, hazards and side objects - are pointed at that branch's exit tables, with the hazard, curvature and height pointers taken from operands that the map reader patched in earlier (#R$4453, #R$4391, #R$427A and #R$42CC). 32 curvature bytes are filled with the turn type, 32 lane bytes with the lane type and 32 object bytes are zeroed. All the fork and road counters are reset last, so the engine goes back to rendering a single road.
@ $4144 label=exit_fork
N $4144 When fork_distance exceeds 255 we can proceed.
N $4149 Reset road setup back to a single road now that the forked road has completed.
C $4149,4 A = fork_taken - 1
C $414D,2 Jump if A is zero (right fork taken)
@ $414F label=ef_left
N $414F Set up left route.
C $414F,3 D,E = $FC,$01  (curvature byte -4 => hard left turn, lanes byte = 1)
C $4152,1 Save for later
C $4153,6 road_leftside_ptr  = $5984
C $4159,6 road_rightside_ptr = $5980
C $415F,6 road_lanes_ptr     = $5992
C $4165,3 Self modified by #R$4453 to be the left route's hazards data
C $4168,3 Self modified by #R$4391 to be the left route's rightside data
C $416B,3 Self modified by #R$43DA to be the left route's leftside data
C $416E,1 Bank
C $416F,3 Self modified by #R$427A to be the left route's curvature data
C $4172,3 Self modified by #R$42CC to be the left route's height data
C $4175,3 Self modified by #R$4317 to be the left route's lanes data
C $4178,2 A = 64  -- added to the lanes offset below, so the stream cleared at #R$41E7 is the left objects one (64 + 64 = 128)
C $417A,2 Jump to ef_set_handlers
@ $417C label=ef_right
N $417C Set up right route.
C $417C,3 D,E = $04,$03  (curvature byte +4 => hard right turn, lanes byte = 3)
C $417F,1 Save for later
N $4180 Note the switch around here.
C $4180,6 road_leftside_ptr  = $5980
C $4186,6 road_rightside_ptr = $5984
C $418C,6 road_lanes_ptr     = $599E
C $4192,3 Self modified by #R$445B to be the right route's hazards data
C $4195,3 Self modified by #R$4391 to be the right route's rightside data
C $4198,3 Self modified by #R$43E2 to be the right route's leftside data
C $419B,1 Bank
C $419C,3 Self modified by #R$4280 to be the right route's curvature data
C $419F,3 Self modified by #R$42D4 to be the right route's height data
C $41A2,3 Self modified by #R$431F to be the right route's lanes data
C $41A5,2 A = 32  -- added to the lanes offset below, so the stream cleared at #R$41E7 is the right objects one (64 + 32 = 96)
@ $41A7 label=ef_set_handlers
C $41A7,3 Self modify rm_curvature_one_command handler
C $41AA,4 Self modify rm_height_one_command handler
C $41AE,4 Self modify rm_lanes_one_command handler
C $41B2,1 Unbank
C $41B3,4 Self modify rm_leftside_one_command handler
C $41B7,4 Self modify rm_rightside_one_command handler
C $41BB,3 Self modify rm_hazards_one_command handler
C $41BE,6 road_curvature_ptr = $5988
C $41C4,6 road_height_ptr    = $598D
C $41CA,6 road_hazard_ptr    = $597D
C $41D0,1 Suspected road curve type left/right
C $41D1,1 Copy road buffer additional offset
C $41D2,3 Load road_buffer_offset.lo into #REGa [as byte]
N $41D8 Set the 32 bytes at #REGhl to the road curvature type in #REGd.
C $41D8,2 32 iterations
@ $41DA label=ef_set_curvature_loop
C $41DA,1 Store
C $41DB,1 Advance
C $41DC,2 Loop
N $41DE Set the 32 bytes at #REGhl + 64 to the lane type in #REGe.
C $41DE,2 A = road_buffer_offset.lo + 64
C $41E0,1 Point #REGhl at lane bytes
C $41E1,2 32 iterations
@ $41E3 label=ef_set_lanes_loop
C $41E3,1 Store
C $41E4,1 Advance
C $41E5,2 Loop
N $41E7 Zero the 32 bytes at #REGhl + 64 + #REGc (the additional offset that was setup earlier). The road buffer holds six 32-byte streams in the order curvature, height, lanes, right objects, left objects, hazards, so this clears the objects stream on the inside of the fork being entered.
C $41E7,1 get offset
C $41E8,1 Point #REGhl at the objects bytes
C $41E9,1 E = 0, since B is zero
C $41EA,2 32 iterations
@ $41EC label=ef_set_objects_loop
C $41EC,1 Store
C $41ED,1 Advance
C $41EE,2 Loop
C $41F0,5 curvature_byte     = 0
C $41F5,3 height_byte         = 0
C $41F8,3 leftside_byte       = 0
C $41FB,3 rightside_byte      = 0
C $41FE,3 hazards_byte        = 0
C $4201,3 lanes_counter_byte  = 0
C $4204,3 fork_in_progress    = 0
C $4207,3 fork_taken          = 0
C $420A,3 fork_visible        = 0
C $4211,3 spawn_accumulator   = 1
C $4214,4 fork_distance       = 0  [B & C are zero here]
C $4218,1 Return
c $4219 Map reader
D $4219 Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $4219 Resets this frame's sound effect triggers and the allow-spawning counter, then works out how many times to advance the cyclic road buffer.
D $4219 At normal speed, meaning the high byte of the speed is zero, the buffer advances once only when the fast counter overflows after the speed has been added to it. At high speed, meaning that high byte is odd, the buffer is advanced once before the addition and a second time if the addition overflows. The advancing itself, and the decoding of each data channel, is left to #R$423D.
@ $4219 label=read_map
C $4219,1 Prepare to clear
C $421A,3 Clear trigger_left_hand_passed_object_sfx
C $421D,3 Clear trigger_right_hand_passed_object_sfx
C $4220,3 Clear allow_spawning
C $4223,3 Load address of fast_counter
C $4226,4 Load speed
C $422A,1 Copy bottom byte of speed
C $422B,4 Jump if bit 0 of the speed's high byte is clear. In practice D is 0 or 1, so this is a "speed < 256" test
N $422F Otherwise we're going fast. The buffer is cycled once here unconditionally, and again below if accumulating the speed into fast_counter carries, so a fast frame can advance the road twice.
C $422F,2 Preserve registers over next call
C $4231,3 Call rm_cycle_buffer_offset/#R$423D
C $4234,2 Restore
@ $4236 label=rm_check_speed
C $4236,2 Increment fast_counter by bottom byte of current speed
C $4238,2 Set flag to disallow car spawning
C $423A,3 Jump to rm_exit if fast_counter didn't carry (meaning we're going slow or have stopped)
@ $423D label=rm_cycle_buffer_offset
N $423D This entry point is used by the routine at #R$15B8.
C $423D,1 Set #REGhl to address of road_buffer_offset
C $423E,3 Load, increment and update road_buffer_offset.lo (wrapping around)
C $4246,7 Set trigger_right_hand_passed_object_sfx
C $424D,4 Point HL at first byte of left hand object data
C $4251,7 Set trigger_left_hand_passed_object_sfx
N $4258 -- CURVATURE --
C $4258,4 Step back 96 bytes to the curvature stream
N $425C The top nibble of each byte is a counter. The bottom nibble is curvature data.
C $425C,5 Decrement down the counter nibble
C $4261,2 Jump to rm_save_curvature_byte if curvature_byte >= 16
N $4263 Load a new curvature byte.
C $4263,5 Read and increment address of curvature data
C $4268,1 Read a curvature byte
C $4269,3 Jump to rm_curvature_regular_byte if non-zero
@ $426C label=rm_curvature_escape_byte
N $426C Handle curvature escape byte.
C $426C,1 #REGhl is now address of escape byte
C $426D,3 Increment, read command byte, increment again
C $4270,3 Jump to rm_curvature_jump_command if command byte is zero
C $4273,3 Jump to rm_curvature_one_command if command byte is one
N $4276 Otherwise it must be a fork road command (byte == 2).
C $4276,4 Load address of left route's curvature data
C $427A,4 Self modify 'LD HL,$xxxx' @ #R$416F to load the address
C $427E,4 Load address of right route's curvature data
C $4282,3 Self modify 'LD HL,$xxxx' @ #R$419C to load the address
C $4285,3 HL = #R$5971 -> forked road left curvature data
C $4288,2 Jump to rm_read_curvature
@ $428A label=rm_curvature_one_command
N $428A Handle a command byte of one: use the default (self-modified) map curvature address.
C $428A,3 HL = <map curvature address> -- Self modified by #R$41A7
C $428D,2 Jump to rm_read_curvature
@ $428F label=rm_curvature_jump_command
N $428F Handle a command byte of zero: jump to the address given in next two bytes.
C $428F,4 HL = wordat(HL)
@ $4293 label=rm_read_curvature
C $4293,1 #REGde is now map curvature address
C $4294,1 Read a curvature byte (regular, not an escape)
@ $4295 label=rm_curvature_regular_byte
C $4295,4 road_curvature_ptr = #REGde
C $4299,2 A -= 16  -- decrement counter in top nibble
@ $429B label=rm_save_curvature_byte
C $429B,3 curvature_byte = A
C $429E,2 Isolate direction bits
C $42A0,4 Jump to rm_set_curvature if (A & (1<<3)) is zero   -- bit 3 => left (so jump if right)
C $42A4,4 A = -(A & 7)  -- Left direction becomes -ve
@ $42A8 label=rm_set_curvature
N $42A8 Write the direction into the cyclic road buffer.
N $42AA -- HEIGHT --
C $42AA,4 L += 32
N $42AE The top nibble of each byte is a counter. The bottom nibble is height data.
C $42AE,5 A = height_byte - 16
C $42B3,2 Jump to rm_save_height_byte if height_byte >= 16
C $42B5,5 Read and increment address of height data
C $42BA,1 Read a height byte
C $42BB,3 Jump to rm_height_regular_byte if non-zero
N $42BE Handle height escape byte.
C $42BE,1 #REGhl is now address of escape byte
C $42BF,3 Increment, read command byte, increment again
C $42C2,4 Jump to rm_height_jump_command if command byte is zero
C $42C6,2 Jump to rm_height_one_command if command byte is one
N $42C8 Otherwise it must be a fork road command (byte == 2).
C $42C8,4 Load address of left route's height data
C $42CC,4 Self modify 'LD DE,$xxxx' @ #R$4172 to load the address
C $42D0,4 Load address of right route's height data
C $42D4,3 Self modify 'LD DE,$xxxx' @ #R$419F to load the address
C $42D7,3 HL = #R$5977 -> forked road height data
C $42DA,2 Jump to rm_read_height
@ $42DC label=rm_height_one_command
C $42DC,3 HL = <map height address> -- the right route's height data, self modified by #R$41AA at a fork
C $42DF,2 Jump to rm_read_height
@ $42E1 label=rm_height_jump_command
C $42E1,4 HL = wordat(HL)
@ $42E5 label=rm_read_height
C $42E5,1 #REGde is now height address
C $42E6,1 Read a height byte (regular, not an escape)
@ $42E7 label=rm_height_regular_byte
C $42E7,4 road_height_ptr = #REGde
C $42EB,2 A -= 16  -- decrement counter in top nibble
@ $42ED label=rm_save_height_byte
C $42ED,3 height_byte = A
C $42F5,4 L += 32
N $42F9 -- LANES --
N $42F9 Lanes bytes are counted (like RLE).
C $42F9,5 Decrement the lanes counter
C $42FE,2 Jump to rm_lanes_count_resume if non-zero
N $4300 Lanes counter hit zero, so reload.
C $4300,5 Read and increment address of lanes data
C $4305,1 Read a lanes byte
C $4306,3 Jump to rm_lanes_regular_byte if non-zero
N $4309 Handle lanes escape byte.
C $4309,1 #REGhl is now address of escape byte
C $430A,3 Increment, read command byte, increment again
C $430D,3 Jump to rm_lanes_jump_command if command byte is zero
C $4310,3 Jump to rm_lanes_one_command if command byte is one
N $4313 Otherwise it must be a fork road command (byte == 2).
C $4313,4 Load address of left route's lanes data
C $4317,4 Self modify 'LD BC,$xxxx' @ #R$4175 to load the address
C $431B,4 Load address of right route's lanes data
C $431F,3 Self modify 'LD BC,$xxxx' @ #R$41A2 to load the address
C $4322,3 HL = #R$597C -> forked road lanes data
C $4325,2 Jump to rm_read_lanes
@ $4327 label=rm_lanes_one_command
C $4327,3 HL = <self modified>  -- the right route's lanes data, set by #R$41AE at a fork
C $432A,2 Jump to rm_read_lanes
@ $432C label=rm_lanes_jump_command
C $432C,4 HL = wordat(HL)
@ $4330 label=rm_read_lanes
C $4330,1 #REGde is now lanes address
C $4331,1 Read a lanes byte (regular, not an escape)
@ $4332 label=rm_lanes_regular_byte
C $4332,4 lanes_counter_byte = (lanes byte) - 1
C $4336,5 road_lanes_ptr = ++DE
N $433B Store (map byte & $F7) to cyclic road buffer (HL).
C $433B,4 *HL = *DE & $F7
N $433F Store (map byte & $FB) to LD A below.
C $433F,3 A = *DE & $FB
C $4342,3 Self modify 'LD A,$xx' @ #R$434A (below)
C $4345,2 Jump to rm_lanes_done
@ $4347 label=rm_lanes_count_resume
N $4347 Resume updating lanes data.
C $4347,3 Store decremented lanes counter
C $434A,2 A = <self modified value>  -- Self modified above AND below
C $434C,1 C = A  -- Save temporarily
C $434D,4 Jump to rm_store_lanes if (A & $0C) is zero
N $4351 (bottom two bits significant)  $F3 is complement of $0C
C $4351,3 A = C & $F3  -- clear bits 2 and 3 so later rows store the lanes without them
C $4354,3 Self modify 'LD A,$xx' @ #R$434A (above)
@ $4357 label=rm_store_lanes
C $4357,1 Store to cyclic road buffer (HL)
@ $4358 label=rm_lanes_done
C $4358,4 L += 32
N $435C -- SKIPPING ALL OBJECTS AND HAZARDS --
C $4360,2 Jump to rm_rightside if it's zero
N $4362 Clear the right side, left side and hazards
C $4362,7 HL[ 0] = 0
C $4369,4 HL[32] = 0
C $436D,1 HL[64] = 0
C $436E,2 Reset no_objects_counter to 1
C $4370,3 Jump to rm_all_hazards
@ $4373 label=rm_rightside
N $4373 -- RIGHT-SIDE OBJECTS --
N $4373 The top nibble of each byte is a counter. The bottom nibble is rightside data.
C $4373,5 A = rightside_byte - 16
C $4378,2 Jump to rm_rightside_count_resume if rightside_byte >= 16
N $437A Rightside counter hit zero, so reload.
C $437A,5 Read and increment address of rightside data
C $437F,1 Read a rightside byte
C $4380,3 Jump to rm_rightside_regular_byte if non-zero
N $4383 Handle rightside escape byte.
C $4383,1 #REGhl is now address of escape byte
C $4384,3 Increment, read command byte, increment again
C $4387,3 Jump to rm_rightside_jump_command if command byte is zero
C $438A,3 Jump to rm_rightside_one_command if command byte is one
N $438D Otherwise it must be a fork road command (byte == 2).
C $438D,4 Load address of left route's rightside data
C $4391,4 Set modify 'LD DE,$xxxx' @ #R$4168 to load the address
C $4395,4 Load address of right route's rightside data
C $4399,3 Self modify 'LD DE,$xxxx' @ #R$4195 to load the address
C $439C,3 HL = fork_leftrightobjs_loop
C $439F,2 Jump to rm_read_rightside
@ $43A1 label=rm_rightside_one_command
C $43A1,3 HL = <self modified>  -- the right route's rightside data, set by #R$41B7 at a fork
C $43A4,2 Jump to rm_read_rightside
@ $43A6 label=rm_rightside_jump_command
C $43A6,4 HL = wordat(HL)
@ $43AA label=rm_read_rightside
C $43AA,1 #REGde is now lanes address
C $43AB,1 Read a rightside byte (regular, not an escape)
@ $43AC label=rm_rightside_regular_byte
C $43AC,4 road_rightside_ptr = DE
C $43B0,2 A -= 16
@ $43B2 label=rm_rightside_count_resume
C $43B2,3 rightside_byte = A  -- Store decremented rightside counter
C $43B5,3 *HL = A & $0F  -- Write to cyclic road buffer
C $43B8,4 L += 32
N $43BC -- LEFT-SIDE OBJECTS --
C $43BC,5 A = leftside_byte - 16
C $43C1,2 Jump to rm_leftside_count_resume if leftside_byte >= 16
C $43C3,5 DE = road_leftside_ptr + 1
C $43C8,1 Read a lanes byte
C $43C9,3 Jump to rm_leftside_regular_byte if non-zero
N $43CC Handle leftside escape byte.
C $43CC,1 #REGhl is now address of escape byte
C $43CD,3 Increment, read command byte, increment again
C $43D0,3 Jump to rm_leftside_jump_command if command byte is zero
C $43D3,3 Jump to rm_leftside_one_command if command byte is one
N $43D6 Otherwise it must be a fork road command (byte == 2).
C $43D6,4 Load address of left route's leftside data
C $43DA,4 Self modify 'LD BC,$xxxx' @ #R$416B
C $43DE,4 Load address of right route's leftside data
C $43E2,3 Self modify 'LD BC,$xxxx' @ #R$4198
C $43E5,3 HL = fork_leftrightobjs
C $43E8,2 Jump to rm_read_leftside
@ $43EA label=rm_leftside_one_command
C $43EA,3 HL = <self modified>  -- the right route's leftside data, set by #R$41B3 at a fork
C $43ED,2 Jump to rm_read_leftside
@ $43EF label=rm_leftside_jump_command
C $43EF,4 HL = wordat(HL)
@ $43F3 label=rm_read_leftside
C $43F3,1 #REGde is now lanes address
C $43F4,1 Read a leftside byte (regular, not an escape)
@ $43F5 label=rm_leftside_regular_byte
C $43F5,4 road_leftside_ptr = DE
C $43F9,2 A -= 16
@ $43FB label=rm_leftside_count_resume
C $43FB,3 leftside_byte = A  -- Store decremented leftside counter
C $43FE,3 *HL = A & $0F  -- Write to cyclic road buffer
C $4401,4 L += 32
N $4405 -- HAZARDS --
C $4405,5 A = hazards_byte - 1 (a counter)
C $440A,2 Jump to rm_set_hazards if counter >= 1
N $440C Otherwise decode...
C $440C,5 DE = road_hazard_ptr + 1
@ $4411 label=rm_restart_hazards_read
C $4411,1 Read a hazards byte
C $4412,3 Jump to rm_hazards_regular_byte if non-zero
N $4415 Handle hazards escape byte.
C $4415,1 #REGhl is now address of escape byte
C $4416,3 Increment, read command byte, increment again
C $4419,4 Jump to rm_hazards_jump_command if command byte is zero
C $441D,2 Jump to rm_hazards_one_command if command byte is one
C $441F,4 Jump to rm_hazards_fork_road_command if command byte is two
C $4423,4 Jump to rm_hazards_set_hazard_command if command byte is < 10 -- 3..9
C $4427,4 Jump to rm_hazards_set_arrow_command if command byte is < 13 -- 10..12
C $442B,4 Jump to rm_hazards_spawning_command if command byte is < 15 -- 13..14
C $442F,5 Otherwise helicopter_control = A - 11
C $4434,2 Jump to rm_do_restart
@ $4436 label=rm_hazards_spawning_command
N $4436 Handle car spawning commands (13/14 = enable/disable car spawning).
C $4436,5 dont_spawn_cars = A - 10  (13/14 in map data)
C $443B,2 Jump to rm_do_restart
@ $443D label=rm_hazards_set_arrow_command
N $443D Handle floating arrow commands (10/11/12 = off/left/right).
C $443D,5 floating_arrow = A - 7  (10/11/12 in map data)
C $4442,2 Jump to rm_do_restart if zero
C $4444,3 correct_fork = A  (0 or 1)
@ $4447 label=rm_do_restart
C $4448,2 Jump to rm_restart_hazards_read
@ $444A label=rm_hazards_set_hazard_command
N $444A Handle hazard commands (3 = off, 4/5/6 = tumbleweeds left/right/both, 7/8/9 => barriers)
N $444A When on left it uses lane 1, on right it uses lane 4, both it uses lane 2 and 3.
C $444A,3 Self modify 'LD (HL),xxxx' at #R$4476 to load A [which is command_no-3]
C $444D,2 Jump to rm_read_hazards
@ $444F label=rm_hazards_fork_road_command
C $4453,4 Self modify 'LD HL,$xxxx' @ #R$4165
C $4457,4 Load address of right route's hazards data
C $445B,3 Self modify 'LD HL,$xxxx' @ #R$4192
C $445E,3 HL = #R$5963
C $4461,2 Jump to rm_read_hazards
@ $4463 label=rm_hazards_one_command
C $4463,3 HL = 0
C $4466,2 Jump to rm_read_hazards
@ $4468 label=rm_hazards_jump_command
@ $446C label=rm_read_hazards
C $446C,1 #REGde is now hazards address
C $446D,1 Read a hazards byte (regular, not an escape)
@ $446E label=rm_hazards_regular_byte
C $446E,4 Update road_hazard_ptr
C $4472,1 Decrement counter
@ $4473 label=rm_set_hazards
C $4473,3 Update counter
C $4476,2 Write <current hazard command - self modified> to the cyclic road buffer
C $4478,2 no_objects_counter = 2
@ $447A label=rm_all_hazards
C $447D,3 Call #R$3EAD to update the road level
C $4484,3 Stride of hazards is 20 bytes
C $4487,3 6 iterations in #REGb & clear overtake counter in #REGc
@ $448A label=rm_hazard_loop
C $448A,6 If the hazard is active then jump to #R$449C
@ $4490 label=rm_hazard_loop_continue
C $4490,2 Move to next hazard
C $4492,2 Loop while #REGb
C $4494,1 Copy overtake counter
C $4495,3 Point #REGhl at overtake_bonus_counter
C $4499,1 Store the number of cars overtaken [only cars!]
C $449A,2 Jump to rm_hazard_continue
@ $449C label=rm_active_hazard
N $449C Could be any active hazard here.
C $449C,4 A = IX[15] + 1
C $44A0,2 Jump to rm_decrement_distance if zero
C $44A2,3 IX[1]--   -- buffer offset/distance
C $44A5,3 Jump to rm_hazard_loop_continue if non-zero
C $44A8,4 Mark the hazard entry unused
C $44AC,1 Top bit of #REGa set if hazard is vehicle
C $44AD,2 Jump to rm_hazard_loop_continue if no carry - hazard is not vehicle
N $44AF Overtook a car.
C $44AF,1 Increment overtake counter
C $44B0,2 Jump to rm_hazard_loop_continue
@ $44B2 label=rm_decrement_distance
N $44B2 Not perp specific: every occupied hazard slot has its distance decremented here each time the road buffer cycles, so this runs whenever hazards are in play.
C $44B2,8 Decrement the low byte of the distance
C $44BA,2 If the decrement carried (went 0 -> 255) jump to rm_decrement_distance_high_byte
C $44BC,2 Jump to rm_hazard_loop_continue if non-zero
N $44BE Low byte of distance was zero.
C $44BE,3 Load distance high byte
C $44C1,3 Jump to rm_hazard_loop_continue if non-zero
N $44C4 Both low and high bytes were zero - player has caught up with the perp. This will bump the perp forward so the player can never actually overtake them.
C $44C4,4 Set perp to be just one unit away
C $44C8,4 Set the fractional distance to $FF: the perp sits just under 2 units away
C $44CC,2 Jump to rm_hazard_loop_continue
@ $44CE label=rm_decrement_distance_high_byte
C $44CE,7 Decrement the high byte of the distance
C $44D5,2 Jump to rm_hazard_loop_continue
@ $44D7 label=rm_hazard_continue
@ $44D9 label=rm_exit
C $44D9,5 Increment allow_spawning by #REGa (which should be 0 or 1)
C $44DE,3 Exit via check_hazard_collisions/#R$3478
c $44E1 Set up the tunnel
D $44E1 Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $44E1 Three cases, chosen by the tunnel visible flag and the in-tunnel flag.
D $44E1 Neither set: no tunnel yet, so the tunnel sound effect is cleared, the two CALLs into #R$455B are NOPped out and the routine returns.
D $44E1 In a tunnel but not yet marked visible: adjacent pairs of the centre x-position table are scanned inwards from the near rows, counting the steps until the values converge. That count becomes the tunnel distance, the tunnel visible flag is set to 2 and the code falls through to arm the hooks.
D $44E1 Already visible: the scan is skipped and the hooks are armed straight away.
D $44E1 Arming the hooks means patching a CALL opcode back over the two NOPs, and the far wall mode is set to the in-tunnel flag inverted.
@ $44E1 label=prepare_tunnel
C $44E1,3 Read 'LD A,x' @ #R$4560 (in draw_tunnel)
C $44E4,1 Set flags
C $44E5,3 Read 'LD A,x' @ #R$4D44 (tunnel related)
C $44E8,2 Jump if tunnel has appeared
@ $44EA label=pt_no_tunnel
N $44EA Tunnel hasn't appeared.
C $44EA,1 Set flags
C $44EB,2 Jump if non-zero
C $44ED,4 Zero tunnel_sfx
C $44F1,2 #REGhl = 0
N $44F3 Remove draw_tunnel calls.
C $44F3,3 #R$23A9 = NOP (instruction)
C $44F6,3 #R$23AA & #R$23AB = NOP (instruction)
C $44F9,3 #R$23CB = NOP (instruction)
C $44FC,3 #R$23CC & #R$23CD = NOP (instruction)
C $44FF,1 Return
@ $4500 label=pt_yes_a_tunnel
N $4500 Tunnel has appeared.
C $4500,5 Set tunnel_sfx to 5. This quietens effects when in the tunnel
C $4505,3 -- somewhere in road height data table
C $4508,6 #REGbc = wordat(HL); #REGhl -= 4
C $450E,1 Bank
C $450F,3 -- somewhere in road height data table
C $4512,6 #REGde = wordat(HL); #REGhl -= 4
@ $4518 label=pt_tunnel_loop
C $4518,1 Bank
C $4519,3 #REGde = wordat(HL); #REGhl--
C $451C,1 Stack #REGde
C $451D,3 #REGhl -= 3
C $4521,2 #REGhl -= #REGbc
C $4523,1 Unstack
C $4524,2 Jump if #REGhl < #REGbc
C $4527,1 Bank
C $4528,6 #REGbc = wordat(HL); #REGhl -= 4
C $452E,1 Swap
C $452F,2 #REGhl -= #REGbc
C $4531,2 Jump if #REGhl < BC
C $4533,1 Swap
C $4534,2 #REGde = #REGbc
C $4536,1 A--
C $4537,2 Loop to pt_tunnel_loop
@ $4539 label=pt_set_tunnel_size
C $4539,3 A = 9 - A
C $453C,3 Self modify 'CP x' @ #R$455D  [15 when tunnel is small, 6 when fills screen]
C $453F,2 A = 2
C $4541,3 Self modify 'LD A,x' @ #R$4560 (in draw_tunnel below)
@ $4544 label=pt_arm_hooks
C $4544,2 A = 3
C $4546,3 Self modify 'LD A,x' @ #R$46E0
N $4549 Self modify #R$23A9 and #R$23CB to be CALL draw_tunnel.
C $4549,3 Load address of draw_tunnel
C $454C,2 Load opcode of 'CALL'
C $454E,6 Write CALL draw_tunnel to #R$23A9
C $4554,6 Write CALL draw_tunnel to #R$23CB
C $455A,1 Return
c $455B Tunnel entrance/interior/exit drawing code
@ $455B label=draw_tunnel
C $455B,2 Load the low byte of the height table pointer
N $455D Draw only on the row whose height table offset matches the tunnel's, which #R$4958 and #R$4BCB self modify into the CP below.
C $455D,2 Compare to <self modified>
C $455F,1 Return if not equal
C $4560,2 Load <self modified>
C $4564,1 Decrement #REGa
C $4565,2 Jump if zero
@ $4569 label=dt_fill_chosen
C $456A,4 Self modify 'LD DE,x' @ #R$4618
C $456E,4 Save #REGsp to restore on exit (self modify)
C $457F,1 Load byte at $EBxx
C $4580,1 Set flags
C $4581,3 Jump if zero
N $4584 This path is hit only when the tunnel is entered.
C $4586,3 Jump if positive
@ $4589 label=dt_max_fill
C $458B,2 Jump
@ $458D label=dt_byte_before
C $458D,3 A = HL[-1]
C $4590,5 Divide by 8
C $4595,1 D = A
@ $4596 label=dt_check_left
C $4598,1 A = *HL
C $4599,1 Set flags
C $459A,2 Jump if zero
C $459E,3 Jump if negative
C $45A1,3 Jump
@ $45A4 label=dt_left_at_zero
C $45A4,1 L--
@ $45B2 label=dt_compute_fill_bounds
@ $45B5 label=dt_set_fill_c
C $45B5,1 C = A
@ $45B6 label=dt_start_fill
C $45B6,1 A = D
C $45B7,3 Self modify 'JR x' @ #R$461D -- jump table target
C $45BA,1 A = E
C $45BE,3 A = IY[$35]
C $45C1,1 B = A
C $45DE,3 A = 128 - B
C $45E1,1 Bank/unbank
C $45E2,6 E = fast_counter & $E0
C $45E8,4 E >>= 2
C $45EC,1 A -= E
C $45ED,4 E >>= 2
C $45F1,1 A -= E
C $45F2,2 A += IY.low
C $45F6,1 E = A
C $45F7,5 B = IY[0] - B
C $45FC,1 A = *DE
C $45FD,1 E = A
C $45FE,6 A = (16 - IY.low) + E
C $4604,1 Bank/unbank
C $4605,1 B = A
C $4606,1 Bank/unbank
C $4607,1 A -= B
C $4608,1 D = A
C $4609,1 Bank/unbank
C $460A,1 A = D
C $460B,3 Jump if positive
C $460E,1 E = A
C $460F,2 A -= $81
C $4611,2 A = -A
C $4613,1 A += D
C $4614,1 D = A
C $4615,1 A = E
@ $4616 label=dt_draw_body
C $4616,1 Bank/unbank
C $4617,1 B = D
@ $461B label=dt_fill_loop
N $461B Loop
C $461B,1 Put destination in #REGsp so we can use PUSH for speed
C $461C,1 A = L, the low byte of the row address
@ $461D label=dt_jump_table_1
C $461D,2 Jump table (self modified)
C $461F,16 Store up to 16 words / 256 pixels
C $462F,16 Store up to 16 words / 256 pixels
C $467C,2 Loop
C $467E,1 Bank/unbank
C $467F,2 B >>= 1
C $4681,1 A = B
C $4682,4 B >>= 2
C $4686,1 A -= B
C $4687,1 B = A
C $4688,1 Bank/unbank
C $4689,1 Set flags
C $468A,3 Jump if negative
C $468D,1 A += B
C $468E,3 Jump if positive
C $4691,1 E = A
C $4692,2 A -= $81
C $4694,2 A = -A
C $4696,1 A = B
C $4697,1 B = A
C $4698,1 A = E
@ $4699 label=dt_draw_transition
C $4699,1 Bank/unbank
C $469A,1 A = B
C $469B,1 Bank/unbank
C $469C,1 B = A
@ $469D label=dt_transition_fill
@ $469F label=dt_jump_table_3
N $469F Loop
C $469F,1 Put it in #REGsp (so we can use PUSH for speed)
C $46D2,2 Loop
C $46D5,1 Set flags
C $46D6,3 Jump if negative
C $46D9,4 B = ~A + $82
C $46E0,2 A = <self modified>
C $46E2,1 Set flags
C $46E3,2 Jump if zero
C $46E5,1 A--
C $46E6,2 Jump if non-zero
@ $46EB label=dt_jump_table_4
C $46EB,1 Put it in #REGsp (so we can use PUSH for speed)
c $4724 Draws the road when lanes are changing
D $4724 Used by the routine at #R$4895.
D $4724 Fills the road edge position tables for a section where the road is narrowing or widening, interpolating the edge x positions between two height table entries in Bresenham fashion and writing them through an SP-based pointer.
D $4724 It is called around changes in lanes, e.g. at the start of a level, after a split, before a tunnel, after a tunnel or when the final loop restarts.
R $4724 I:H High byte of the left hand road position table ($E8 to $ED)
R $4724 I:IX Road buffer lanes pointer
R $4724 I:IY Height table pointer
R $4724 I:B' Fill pattern, passed on to draw_road
R $4724 I:C' Horizon scanline counter, passed on to draw_road
R $4724 I:DE' Back buffer address, passed on to draw_road
R $4724 I:L' Row index, passed on to draw_road
@ $4724 label=draw_road_lanes_change
C $4724,2 Load #REGiy.low (distance)
C $4726,2 Compare to 19
C $4728,3 Jump to exit if >= 19
C $472B,1 Bank distance
C $472F,3 Load lane flags from IX[0]
C $4732,1 Copy to #REGl
C $4733,2 Mask with 0b00001100
N $4738 Otherwise ...
C $4738,2 Decrement height table pointer
C $473A,2 Bit 5 of L set?
C $473C,2 Jump if clear
C $473E,2 Bit 7 of L set?
C $4742,2 Jump if set
C $4744,1 H = $EB
@ $4745 label=drlc_1
C $4745,2 Bit 4 of L set?
C $4747,3 Jump if clear
C $474A,1 Unbank distance / bank masked-lane-flags
C $474B,2 Compare to 2
C $474D,3 Jump if >= 2
C $4750,1 Bank distance again / unbank masked-lane-flags
C $4751,2 Compare to 4
C $4753,2 A = 32
C $4755,3 C = IY[1]
C $4758,2 Jump if != 4
C $475A,1 A = 0
C $475B,3 C = IY[2]
@ $475E label=drlc_2
C $475E,3 Self modify 'ADD A,x' @ #R$4785
C $4761,4 A = IY[0] - C
C $4765,6 Jump if A was <= C
C $476B,1 C = A
C $476C,2 B = A * 2
C $476E,8 L = ~(($60 - IY[0]) << 1)
C $4776,1 Point #REGsp at the table entry: the PUSH DE loop at #R$4876 fills it downwards (#R$4847 adjusts it first)
C $4777,3 DE = wordat(HL - 1);
C $477A,2 L = A - B
C $477C,1 H--
C $477D,8 A = (fast_counter ROR 3) & 0b00011100
C $4785,2 A += <self modified>
C $4787,3 Self modify 'LD HL,x' @ #R$4791 below  -- stash left hand table ptr
C $478A,1 Swap
C $478B,3 DE = A
C $478E,2 HL -= DE
C $4790,1 Swap
C $4791,3 HL = <self modified>
C $4794,3 Jump
@ $4797 label=drlc_3
N $4797 Another case.
C $4797,1 Bank
C $4798,2 Compare to 4
C $479A,3 Jump if non-zero
C $479D,6 A = IY[0] - IY[2]
C $47A3,6 Jump if IY[0] was <= IY[2]
C $47A9,1 C = A
C $47AA,2 B = A * 2
C $47AC,8 L = ~(($60 - IY[0]) << 1)
C $47B4,1 Point #REGsp at the table entry, as at #R$4776
C $47B5,1 D = *HL
C $47B6,1 L--
C $47B7,1 E = *HL
C $47B8,2 L = A - B
C $47BA,1 H--
C $47BB,3 Jump
@ $47BE label=drlc_4
C $47BE,1 Bank/unbank
C $47BF,2 Compare to 2
C $47C1,3 Jump if A >= 2
C $47C4,1 Bank/unbank
C $47C5,2 Compare to 4
C $47C7,2 A = 32
C $47C9,3 C = IY[1]
C $47CC,2 Jump if non-zero
C $47CE,1 A = 0
C $47CF,3 C = IY[2]
@ $47D2 label=drlc_5
C $47D2,3 Self modify 'ADD A,x' @ #R$47FD below
C $47D5,3 A = IY[0]
C $47D8,1 A -= C
C $47D9,6 Jump if A was <= C
C $47DF,2 C = A << 1
C $47E1,1 B = A
C $47E2,8 L = ~(($60 - IY[0]) << 1)
C $47EA,1 -- this pattern again (2)
C $47EB,1 H--
C $47EC,1 D = *HL
C $47ED,1 L--
C $47EE,1 E = *HL
C $47EF,2 L = A - B
C $47F1,1 H++
C $47F2,3 Self modify 'LD HL,x' @ #R$4804 below
C $47F5,8 A = (fast_counter ROR 3) & 0b00011100
C $47FD,2 A += <self modified>
C $47FF,3 HL = A
C $4802,1 HL += DE
C $4803,1 Swap
C $4804,3 HL = <self modified>
C $4807,3 Jump
@ $480A label=drlc_6
C $480A,1 Swap
C $480B,2 Compare to 4
C $480D,2 Jump if non-zero
C $480F,6 A = IY[0] - IY[2]
C $4815,6 Jump if IY[0] was <= IY[2]
C $481B,1 C = A
C $481C,1 A <<= 1
C $481D,1 B = A
C $481E,8 L = ~(($60 - IY[0]) << 1)
C $4826,1 -- this pattern again (3)
C $4827,1 H--
C $4828,1 D = *HL
C $4829,1 L--
C $482A,1 E = *HL
C $482B,2 L = A - B
C $482D,1 H++
@ $482E label=drlc_7
N $482E Continuation point.
C $482E,4 HL = wordat(HL); L--
C $4832,1 Set/clear flags before SBC
C $4833,2 HL -= DE
C $4835,1 A = L
C $4836,3 Jump if negative
C $4839,1 Set flags from A
C $483A,3 Jump if positive
C $483D,2 A = 127
C $483F,2 Jump
@ $4841 label=drlc_8
N $4841 Negative case.
C $4841,1 Set flags
C $4842,3 Jump if negative
C $4845,2 A = -127
@ $4847 label=drlc_9
N $4847 Positive case.
C $4847,1 SP++
C $4848,4 Bit 5 of IX[0] set?
C $484C,2 Jump if clear
C $484E,5 Move SP 256 bytes back
@ $4853 label=drlc_10
C $4853,1 L = A
C $4854,1 B = C
C $4855,1 A = C
C $4856,2 Bit 7 of L set?
C $4858,2 Jump if clear
N $485A Otherwise negative
C $485A,4 L = -L
C $485E,1 A = B
C $485F,1 Compare to L
C $4860,2 Load opcode of 'DEC DE'
C $4862,2 Jump if prev A was < L
C $4864,2 Jump
@ $4866 label=drlc_11
C $4866,1 Compare to L
C $4867,2 Load opcode of 'INC DE'
C $4869,2 Jump if prev A was < L
@ $486B label=drlc_self_modify
C $486B,3 Self modify instruction at #R$4875 below
C $486E,2 A = B >> 1
@ $4870 label=drlc_bresenham_loop
C $4870,1 A = L
C $4871,1 Compare to C
C $4872,2 Jump if A < C
C $4874,1 A -= C
C $4875,1 <self modified instruction> DE++ or DE--
@ $4876 label=drlc_14
C $4876,1 Stack DE
C $4877,2 Loop
@ $4879 label=drlc_15
C $4879,2 IY++
@ $487E label=drlc_16
N $487E Default to drawing a four lane highway.
C $487E,3 Set instruction #R$4917 to call dr_four_lane_highway/#R$49B5
C $4881,3 Jump
@ $4884 label=drlc_alt_bresenham
C $4884,3 Self modify instruction at #R$4888
C $4887,1 A = 0  -- init counter
@ $4888 label=drlc_alt_bresenham_loop
C $4888,1 <self modified instruction> DE++ or DE--
C $4889,1 A += C
C $488A,2 Jump if carry
C $488C,1 Compare to L
C $488D,2 Loop if A < L
@ $488F label=drlc_19
C $488F,1 A -= L
C $4890,1 Stack DE
C $4891,2 Loop
C $4893,2 Jump to exit
c $4895 Draws the road
D $4895 Used by the routines at #R$0324, #R$0445 and #R$08DC.
@ $4895 label=draw_road
N $48C3 This affects the thickness of the road edges and lane markings with increasing distance. A larger value means lines remain thick into distance.
C $48C3,5 Self modify 'LD A,x' @ #R$4B85 to load 3 (below)
C $48C8,4 Load address of height table[1]
C $48CC,6 C = $60 - IY[0]
N $48D2 Set initial road stripe state.
C $48D2,3 Load road_buffer_offset.lo
C $48D5,2 Add 64 so it's the lanes data offset
C $48DC,1 Copy lanes data offset to #REGb
C $48DD,5 Self modify 'LD A,x' @ #R$4B68 (below) to load <lanes data offset> & 1
C $48E2,4 Shift bit 1 of <lanes data offset> into carry
C $48FA,6 Self modify 'JP Z,x' @ #R$4917 to be dr_four_lane_highway/#R$49B5
C $4900,2 Set #REGl to $FF
@ $4912 label=dr_read_lanes
C $4912,3 Load a lanes byte
C $4915,2 Isolate bottom two bits (left hand position)
C $4917,3 Jump to <self modified> if zero (e.g. dr_four_lane_highway)
N $491A Otherwise it's anything other than the zero case.
C $491A,1 Bank
C $491B,3 Reload the lanes byte
C $4920,3 Self modify 'LD H,x' @ #R$4AE4
C $4923,3 Self modify 'LD H,x' @ #R$4A06
C $4926,1 Copy
C $4927,2 Shift bit 7 of lanes byte into carry. With bit 6 clear it means a 3-lane or 3/4-lane-change section; with bit 6 set it separates dirt track and forked road (bit 7 set) from tunnel (clear)
C $4929,2 Test former bit 6; is set for tunnel or for dirt track (carry preserved)
C $492B,2 Jump to dr_special_road if set
N $492D If bit 6 was clear then it's a normal road (not tunnel, dirt track or forked road).
C $492D,2 Jump to dr_two_lane if bit 7 was clear (any of the two-lane roads or 2-to-3 narrowing/widening lane types)
N $492F If bit 7 was set then it's a 3-lane, 3-to-4 lane or 4-to-3 lane section.
C $492F,2 $E8..$EA becomes $EB..$ED
C $4931,2 Set #REGc to -3
C $4933,3 Jump to dr_setup_scene_change
@ $4936 label=dr_two_lane
N $4936 If bit 7 was clear then it's a 2-lane, 2-to-3 lane or 3-to-2 lane section.
C $4936,2 $E8..$EA becomes $EA..$EC
C $4938,2 Set #REGc to -2
@ $493A label=dr_setup_scene_change
C $493A,3 Self modify 'LD H,x' @ #R$4A25
C $493D,3 Self modify 'LD H,x' @ #R$4B34
C $4940,1 Set #REGa to $FD or $FE (from #REGc)
C $4941,3 Self modify 'LD B,x' @ #R$49FF
C $4944,3 Exit via draw_road_lanes_change/#R$4724  [this is its only caller]
@ $4947 label=dr_special_road
N $4947 If bit 6 was clear then it's a special road (tunnel, dirt track or forked road).
C $4947,2 Jump to dr_dirt_track if carry set (bit 7 of lanes byte - dirt track flag)
N $4949 If bit 7 was clear then it's a tunnel section.
C $4949,2 Set #REGc to $FF
C $494B,2 Set #REGh to 1
C $494D,4 Jump if former bit 3 of lanes byte set (tunnel exit)
C $4951,4 Jump if former bit 2 of lanes byte clear (also tunnel exit... so that can't be right)
@ $4955 label=dr_tunnel_transition
N $4955 If bits 2 or 3 are set then it's a tunnel transition section.
C $4955,2 Load #REGiy.low (distance)
C $4958,3 Self modify 'CP x' @ #R$455D (in draw_tunnel) - tunnel distance
C $495B,2 Set #REGa to 1 - tunnel visible
C $495D,1 Set #REGc to 0 - fill pattern
C $495E,4 Jump if former bit 4 of lanes byte clear (tunnel entrance)
N $4962 If bit 4 is set then it's a tunnel exit.
C $4962,1 Set #REGc to $FF -- fill pattern
C $4963,1 Set #REGa to 2 -- tunnel visible
C $4964,1 Set #REGh to 0 -- in-tunnel flag
@ $4965 label=dr_set_visible_flag
C $4965,3 Self modify 'LD A,x' @ #R$4560 (in draw_tunnel)
@ $4968 label=dr_set_inside_flag
C $4968,1 Set #REGa to 0 (from #REGh)
C $4969,3 Self modify 'LD A,x' @ #R$4D44 (inside tunnel flag)
C $4988,3 Self modify 'LD H,x' @ #R$4A25
C $498B,3 Self modify 'LD H,x' @ #R$4B34
C $498E,2 Set #REGa to -1
C $4990,3 Self modify 'LD B,x' @ #R$49FF (-ve lane count)
@ $49B5 label=dr_four_lane_highway
C $49B5,1 Bank
C $49B8,3 Self modify 'LD H,x' @ #R$4AE4
C $49BB,3 Self modify 'LD H,x' @ #R$4A06
C $49BE,2 Set #REGa to $EC  -- set right hand road position to rightmost
C $49C0,3 Self modify 'LD H,x' @ #R$4B34
C $49C3,3 Self modify 'LD H,x' @ #R$4A25
C $49C6,2 Set #REGa to -4
@ $49FA label=dr_fill
C $49FA,4 Self modify 'LD DE,x' @ #R$4A44
C $49FE,1 A = L
C $49FF,2 B = <self modified>  e.g. $FC or $FD  -- -ve lane count
C $4A01,1 Bank
C $4A02,1 L = A
C $4A08,1 Load from table
C $4A09,1 Set flags
C $4A0A,3 Jump if zero
C $4A0D,2 A = 0 (not self modified)
C $4A0F,3 Jump if negative
C $4A14,3 Jump
@ $4A17 label=dr_byte_before
N $4A17 Pattern
C $4A17,3 Load HL[-1]
C $4A1A,1 A &= $F8  -- C is the mask $F8 here
C $4A1B,3 A >>= 3
@ $4A1F label=dr_set_offroad_jump
C $4A1F,1 E = A
C $4A20,2 A = ~E + B  -- B is 16
C $4A27,1 Read the high byte of the 16-bit edge position (the low byte is at L-1)
C $4A28,1 Set flags
C $4A29,3 Jump if zero  -- jump to calc bit
C $4A2E,3 Jump if positive
C $4A31,1 Edge beyond the left of the screen: set it to zero
C $4A32,3 Jump
@ $4A35 label=dr_calc_righthand_width
N $4A35 Same pattern again
C $4A35,1 L--
C $4A36,1 Read from table
C $4A37,1 Mask with $F8 (#REGc is the mask $F8 here)
C $4A38,3 A >>= 3
@ $4A3B label=dr_set_righthand_jump_table_target
C $4A3B,3 Self modify 'JR x' @ #R$4A7A -- righthand jump table target
N $4A3E Calculate road jump table target.
C $4A3E,3 A = ~A + B + E (== 15 - A + E)
C $4A44,3 DE = <self modified by #$49FA>
C $4A4B,1 H = D
@ $4A7A label=dr_righthand_jumptable
N $4A7A Fill right hand road stripes - starting from right hand side.
C $4A7A,2 Jump table (self modified)
@ $4A8B label=dr_fill_left_stripe
N $4A8B This entry point is used by the routine at #R$4895.
C $4AE3,1 Bank/unbank
C $4AE6,1 Read from left/centre-left/centre hand edge table at $E8xx/$E9xx/$EAxx
C $4AE7,3 Jump if non-zero
N $4AEA Otherwise zero.
C $4AEA,3 index = HL[-1]  -- Load the byte prior
N $4B03 AND-OR masking here. #REGde is address of screen buffer byte. #REGhl is address of mask byte, followed by bitmap byte [then again since the edges are 16x8]
C $4B03,1 Read a screen buffer byte
C $4B04,1 Apply the mask
C $4B05,1 Advance to bitmap byte
C $4B06,1 Apply the bitmap
C $4B07,1 Write the new screen buffer byte
C $4B11,1 Unbank
@ $4B12 label=dr_road_lane_marking_loop
N $4B12 Draw road lane markings.
C $4B12,1 Increment counter
C $4B13,2 Exit loop if zero
C $4B15,1 H++
C $4B17,1 Set flags
C $4B18,2 Loop if non-zero
C $4B1A,3 A = HL[-1], the low byte of the 16-bit edge position
C $4B1D,1 Bank
C $4B30,1 Unbank
C $4B31,3 Loop
@ $4B34 label=dr_edge_loop
C $4B34,2 Set high byte of table address to <self modified> e.g. $EC
C $4B36,1 A = *HL
C $4B37,1 L--
C $4B38,1 Set flags
C $4B39,2 Jump if non-zero
C $4B3B,1 A = *HL
C $4B3C,1 Bank
C $4B3D,1 E = A  -- save A
N $4B3E Must be the right hand edge handling.
C $4B5B,2 *DE++ = *HL++, BC--
N $4B5D AND-OR masking here. This affects road lines when altered.
C $4B5D,2 A = *DE & *HL
C $4B5F,1 L++
C $4B60,2 *DE = A | *HL
C $4B62,1 Unbank
@ $4B63 label=dr_next_row
C $4B63,1 L--
C $4B64,1 C--  -- road row counter
@ $4B68 label=dr_set_stripes
N $4B68 This causes the alternating road stripes.
C $4B68,2 Load <self modified>  -- loads (<lanes data offset> & 1)
C $4B6A,2 Toggle the road stripe state
C $4B6C,3 Write it back
C $4B6F,3 Jump if non-zero
@ $4B85 label=dr_edge_thickness
C $4B85,2 Load <self modified> edge width value
C $4B87,1 Decrement it
C $4B88,3 Self modify 'LD A' above @ #R$4B85 to be new #REGa
C $4B8B,3 Jump if non-zero
N $4B8E Otherwise edge width value was zero.
C $4B9A,5 Self modify 'LD A,x' @ #R$4B85 to be 5
@ $4B9F label=dr_edge_width_handled
N $4B9F Sampled IY = $8E01..$8E15
C $4B9F,3 Load IY[0]
C $4BA2,2 Increment #REGiy
C $4BA4,2 IX.low++  -- wrapping around
C $4BA6,3 A -= IY[0]
C $4BA9,2 Jump if zero
C $4BAB,3 Jump if positive
C $4BAE,3 Jump
@ $4BB1 label=dr_level_road
C $4BB1,2 L -= 2
C $4BB3,3 Load the lanes flags byte
C $4BB6,2 Bit 6 indicates tunnel or dirt track
C $4BB8,3 Loop back to #R$4B68 if clear (neither tunnel nor dirt track)
N $4BBB Tunnel or dirt track.
C $4BBB,2 Bit 7 indicates dirt track
C $4BBD,3 Loop back to #R$4B68 if set (dirt track only)
N $4BC0 Tunnel.
C $4BC0,2 Load 255
C $4BC2,2 Bit 2 indicates tunnel start
C $4BC4,2 Load 1  -- value for (tunnel related)
C $4BC6,2 Jump if clear: inside the tunnel, not at its start
C $4BC8,2 Load #REGiy.low (distance)
C $4BCB,3 Self modify 'CP x' @ #R$455D  [15 when tunnel is small, 6 when fills screen]
C $4BCE,2 A = 1
C $4BD0,1 255 -> 0
C $4BD1,2 Bit 4 of C set?
C $4BD3,1 C = A
C $4BD4,2 Jump if clear
C $4BD6,1 B--
C $4BD7,1 A++
C $4BD8,1 C--
@ $4BD9 label=dr_set_tunnel_a
C $4BD9,3 Self modify 'LD A,x' @ #R$4560 (in draw_tunnel)
C $4BDC,1 A = C
@ $4BDD label=dr_set_tunnel_c
C $4BDD,3 Self modify 'LD A,x' @ #R$4D44 (tunnel related)
C $4BFC,3 Jump
@ $4BFF label=dr_decreasing
N $4BFF Variation:
C $4BFF,3 C = IX[0]
C $4C02,2 Bit 6 of C set?
C $4C04,3 Jump if clear
C $4C07,2 Bit 7 of C set?
C $4C09,3 Jump if set
C $4C0C,1 Swap
C $4C0D,2 B = 255
C $4C0F,2 Bit 2 of C set?
C $4C11,2 A = 1
C $4C13,2 Jump if clear
C $4C15,2 Load #REGiy.low (distance)
C $4C18,3 Self modify 'CP x' @ #R$455D  [15 when tunnel is small, 6 when fills screen]
C $4C1B,2 A = 1
C $4C1D,1 B++
C $4C1E,2 Bit 4 of C set?
C $4C20,1 C = A
C $4C21,2 Jump if clear
C $4C23,1 B--
C $4C24,1 A++
C $4C25,1 C--
@ $4C26 label=dr_set_tunnel_a_2
C $4C26,3 Self modify 'LD A,x' @ #R$4560 (in draw_tunnel)
C $4C29,1 A = C
@ $4C2A label=dr_set_tunnel_c_2
C $4C2A,3 Self modify 'LD A,x' @ #R$4D44 (tunnel related)
C $4C49,1 Swap
@ $4C4A label=dr_height_step
C $4C4A,1 C = A
C $4C4B,3 A = IY[0]
C $4C4E,2 IY++
C $4C50,2 IX.low++
C $4C52,3 A -= IY[0]
C $4C55,2 Compare to $E0
C $4C57,3 Jump if A >= $E0
C $4C5A,2 Compare to $50
C $4C5C,2 Jump if A >= $50
@ $4C5E label=dr_skip_rows
C $4C5E,2 L -= 2
C $4C60,1 A += C
C $4C61,5 Jump if zero or negative
C $4C66,1 C = A
@ $4C6A label=dr_rising_road
C $4C6A,1 C = A
C $4C6B,2 Compare to $50
C $4C73,3 Load address of x in 'LD A,x' @ #R$4560 (in draw_tunnel)
C $4C76,3 Read 'LD A,x' @ #R$4D44 (tunnel related)
C $4C79,1 A |= *HL
C $4C7A,1 A >>= 1
C $4C7B,3 Jump if carry (bottom bit set)
C $4C80,3 Load horizon_level
C $4C83,2 C = 24
C $4C85,1 A = H
C $4C86,1 Set flags
C $4C87,3 Jump if negative
C $4C8A,2 Jump if non-zero
C $4C8C,2 A = L - B
C $4C8E,2 Jump if A was >= B
C $4C90,1 A += C
C $4C91,3 Jump if no carry
C $4C94,3 Jump if zero
C $4C97,1 C = A
@ $4C98 label=dr_set_sky_rows
C $4C98,1 A = C
C $4C9C,1 A += B
C $4C9D,3 Jump if positive
C $4CA0,5 A = -(A - 127) + C
C $4CA8,1 C = A
@ $4CA9 label=dr_backdrop_row_offset
N $4D44 The following value is tunnel related: 1 if in tunnel, 0 if not.
N $4D44 It alternates fast when there is a partial tunnel on screen.
C $4D44,2 A = <self modified>
C $4D46,1 Set flags
C $4D47,3 Jump if zero
@ $4D6F label=dr_sky_fill_scanline
C $4D6F,1 Put it in #REGsp (so we can use PUSH for speed)
C $4D70,15 Write 30 bytes of sky pixels
c $4DCE Set the colours for the forked road
D $4DCE Used by the routine at #R$4895.
@ $4DCE label=set_forked_road_colours
c $4DEE Forked road plotting
@ $4DEE label=draw_forked_road
C $4DEE,1 Bank
N $4DEF Reset/Update a load of self modified locations.
C $4DEF,3 Read 'LD A,x' @ #R$4B85
C $4DF2,3 Self modify 'LD A,x' @ #R$509C
C $4DF5,3 Read 'LD A,x' @ #R$4B68  -- read road stripe state
C $4DF8,3 Self modify 'LD A,x' @ #R$5079
@ $4E18 label=dfr_zoned_scanline
C $4E18,4 Self modify 'LD DE,x' @ #R$4EA0 to load current DE  -- start of current scanline
C $4E1C,1 A = L
C $4E1D,1 Bank/unbank
C $4E1E,1 L = A
C $4E24,1 A = *HL
C $4E25,1 Set flags
C $4E26,3 Jump if zero
C $4E29,2 A = 0 (not self modified)
C $4E2B,3 Jump if negative
C $4E30,3 Jump
@ $4E33 label=dfr_byte_before_1
N $4E33 The $E8xx edge is on screen (high byte zero): convert its low byte to a column.
C $4E33,3 A = HL[-1]
C $4E36,1 A &= C  -- C is the mask $F8 here
C $4E37,3 A >>= 3
@ $4E3B label=dfr_set_left_offroad
C $4E3B,1 E = A
C $4E3C,1 A = ~A
C $4E3D,1 A += B
C $4E41,2 H++
C $4E43,1 A = *HL
C $4E44,1 Set flags
C $4E45,3 Jump if zero
C $4E48,2 A = 0 (not self modified)
C $4E4A,3 Jump if negative
C $4E4F,3 Jump
@ $4E52 label=dfr_byte_before_2
N $4E52 As above for the $EAxx edge (seen when turning left at a fork).
C $4E52,3 A = HL[-1]
C $4E55,1 A &= C  -- C is the mask $F8 here
C $4E56,3 A >>= 3
@ $4E5A label=dfr_set_left_road
C $4E5A,1 D = A
C $4E5B,3 A = ~(A - E) + B
C $4E5E,3 Self modify 'JR x' @ #R$4EF3  -- set lefthand blank road jump table target
C $4E61,1 H++
C $4E62,1 A = *HL
C $4E63,1 Set flags
C $4E64,3 Jump if zero
C $4E67,2 A = 0 (not self modified)
C $4E69,3 Jump if negative
C $4E6E,3 Jump
@ $4E71 label=dfr_byte_before_3
N $4E71 As above for the $EBxx edge.
C $4E71,3 A = HL[-1]
C $4E74,1 A &= C  -- C is the mask $F8 here
C $4E75,3 A >>= 3
@ $4E79 label=dfr_set_middle_offroad
C $4E79,1 E = A
C $4E7A,1 A -= D
C $4E7B,1 A = ~A
C $4E7C,1 A += B
C $4E80,2 H += 2
C $4E82,1 A = *HL
C $4E83,1 Set flags
C $4E84,3 Jump if zero
C $4E87,2 A = 0 (not self modified)
C $4E89,3 Jump if negative
C $4E8E,3 Jump
@ $4E91 label=dfr_byte_before_4
N $4E91 Different chunk
C $4E91,2 A = HL[-1]
C $4E93,1 A &= C  -- C is the mask $F8 here
C $4E94,3 A >>= 3
@ $4E97 label=dfr_set_right_offroad
C $4E97,3 Self modify 'JR x' @ #R$4ED1  -- set righthand off-road jump table target
C $4E9A,1 A -= E
C $4E9B,2 A = ~A + B
C $4EA0,3 Load <self modified> address of start of current scanline
@ $4ED1 label=dfr_draw_righthand_verge
C $4ED1,17 Jump table (self modified)
@ $4EF3 label=dfr_draw_lefthand_road
N $4EF3 Draw blank road.
C $4F7E,1 Bank/unbank
C $4F81,1 Load from $E8xx
C $4F82,1 Set flags
C $4F83,2 Jump if non-zero
C $4F85,3 A = HL[-1]
C $4F9D,1 E = A
C $4F9E,1 A = *DE
C $4F9F,1 A = A & *HL  -- AND with ($E4xx)
C $4FA0,1 L++
C $4FA1,1 A |= *HL
C $4FA2,1 *DE = A
C $4FB1,1 A = *HL
C $4FB2,1 Set flags
C $4FB3,2 Jump if non-zero
C $4FB5,3 A = HL[-1]
C $4FB8,1 Bank/unbank
C $4FCA,1 *DE = A
C $4FCB,1 Bank/unbank
@ $4FCC label=dfr_marking_3
N $4FCC Similar chunk again to above... different rotates
C $4FCC,1 H++
C $4FCD,1 A = *HL
C $4FCE,1 Set flags
C $4FCF,2 Jump if non-zero
C $4FD1,3 A = HL[-1]
C $4FD4,1 Bank/unbank
C $4FD5,1 E = A
C $4FF2,2 *DE++ = *HL++, BC--
N $4FF4 AND-OR masking here.
C $4FF4,2 A = *DE & *HL
C $4FF6,1 L++
C $4FF7,1 A |= *HL
C $4FF8,1 *DE = A
C $4FF9,1 Bank/unbank
@ $4FFA label=dfr_marking_4
N $4FFA Similar chunk again
C $4FFA,1 H++
C $4FFB,1 A = *HL
C $4FFC,1 Set flags
C $4FFD,2 Jump if non-zero
C $4FFF,3 A = HL[-1]
C $5017,1 E = A
N $5018 AND-OR masking here.
C $5018,2 A = *DE & *HL
C $501A,1 L++
C $501B,1 A |= *HL
C $501C,1 *DE = A
C $502B,1 A = *HL
C $502C,1 Set flags
C $502D,2 Jump if non-zero
C $502F,3 A = HL[-1]
C $5032,1 Bank/unbank
C $5044,1 *DE = A
C $5045,1 Bank/unbank
@ $5046 label=dfr_marking_6
N $5046 Similar chunk again
C $5046,3 A = HL[-1]
C $5049,1 Set flags
C $504A,2 Jump if non-zero
C $504C,1 A = *HL
C $504D,1 Bank/unbank
C $504E,1 E = A
C $506C,2 *DE++ = *HL++, BC--
C $506E,1 A = *DE
C $506F,1 A &= *HL    -- AND-OR masking
C $5070,1 L++
C $5071,1 A |= *HL
C $5072,1 *DE = A
C $5073,1 Bank/unbank
@ $5074 label=dfr_next_row
C $5074,1 L--
C $5075,1 C--
@ $5079 label=dfr_loop
C $5079,2 A = <self modified>
C $507B,2 Toggle bit 0
C $507D,3 Self modify 'LD A,x' @ #R$5079 (just above)
C $5080,3 Jump if non-zero
@ $509C label=dfr_edge_countdown
C $509C,3 A = <self modified> - 1
C $509F,3 Self modify 'LD A,x' @ #R$509C
C $50A2,3 Jump if non-zero
C $50B1,5 Self modify 'LD A,x' @ #R$509C to load 5
@ $50B6 label=dfr_height_step
C $50B6,3 A = IY[0]
C $50B9,2 IY++
C $50BB,2 IX.low++
C $50BD,3 A -= IY[0]
C $50C0,2 Jump if zero
C $50C2,3 Jump if positive
@ $50C5 label=dfr_skip_rows
C $50C5,2 L -= 2
C $50C7,3 Loop
c $50CA Unused code
D $50CA I can't find what calls this routine. I've checked various stages...
@ $50CA label=dfr_unused_height_step
C $50CA,1 C = A
C $50CB,3 A = IY[0]
C $50CE,2 IY++
C $50D0,2 IX.low++
C $50D2,3 A -= IY[0]
C $50D5,5 Jump if >= 240
C $50DA,5 Exit via #R$4C70/dr_start_backdrop_fill if >= 80
C $50DF,2 L -= 2
C $50E1,1 A += C
C $50E2,5 Jump if zero or negative
C $50E7,1 C = A
C $50E8,3 Exit via #R$4E10
c $50EB Selects the near or far backdrop fill continuation by threshold
D $50EB Used by the routine at #R$4DEE.
@ $50EB label=backdrop_fill_dispatch
N $50EB This gets hit during road forks.
C $50EB,1 C = A
C $50EC,5 Jump if A < 80
C $50F1,3 Exit via #R$4C70/dr_start_backdrop_fill
c $50F4 Builds road curvature tables
D $50F4 Used by the routine at #R$3FCF.
D $50F4 Builds the table for one section of road at a time; #R$3FCF (layout_road) calls it multiple times per invocation, once for each section (main road, fork branches).
@ $50F4 label=build_curve_table_forked
N $50F4 This gets hit during road forks (where the roads bend outwards).
C $50F7,3 Load $ED $44 => Opcode of NEG instruction for #R$5147
C $50FA,2 Jump forward
@ $50FC label=build_curve_table
N $50FC This entry point is used by the routine at #R$3FCF.
C $50FC,3 Load two table high-bytes: $ED, $E9
C $50FF,3 Load opcodes of two NOP instructions for #R$5147
@ $5102 label=build_curve_table_self_modify
C $5102,4 Write pair of instructions in #REGde to #R$5147
N $510E Using road_buffer_offset as a full address here.
C $510E,3 Load road_buffer_offset into #REGhl
C $5111,1 Read a curvature data byte
N $5112 See similar code at #R$526D.
C $5112,3 Load fast_counter
C $5115,2 Isolate top three bits
C $5117,1 Move result to #REGb
N $5118 Map #REGb (0,32,64,96,...,224) to (0,22,44,66,...,154)
C $5118,5 Divide by 4 and subtract
C $511D,5 Divide by 16 and subtract
N $5122 Index the road animation table persp_x_scale_right.
N $512C Multiply #REGc by the top three bits of #REGa then divide by 8 (with rounding) on return.
C $512C,3 Call multiply (result in #REGa)
C $512F,6 A = (128 - A) & $FE
C $513A,3 -> curvature_table
C $513D,2 20 iterations
C $513F,1 Bank
C $5140,4 Read road position
N $5144 SP is regular stack here.
C $5144,1 Stack it
C $5145,1 Unbank
@ $5146 label=bct_loop
C $5146,1 Read road buffer byte
C $5147,2 Self modified above - Set to NOP (if non-forked) or NEG (if forked)
C $5149,1 Advance road buffer pointer (wrapping)
C $514A,1 Bank
C $514B,4 IX.low += A  -- point into bend table
C $514F,3 Initialise a multiplier result
N $5152 Subtract road_pos in #REGde from table entry, result in #REGbc.
C $5152,3 Reads low byte from the #R$F640 table (inward_bend_table)
C $5155,2 C = A - E
C $5157,3 Reads high byte
C $515A,2 B = A - D (with carry)
N $515C Sampled IY = $EE6E $EE6F $EE70 ..
C $515C,3 Load from somewhere in persp_x_scale_right[]
C $515F,2 Advance
N $5161 This is a multiplier of #REGhl (distance shift value computed above) by #REGa (value from $FE00Vertical perspective weights — Y scale by speed and distance+).
C $5161,1 Shift left
C $5162,2 Top bit not set
C $5164,2 Copy distance shift value
C $5166,1 Double it
@ $5167 label=bct_mult1
C $5167,1 Shift topmost bit out
C $5168,2 Jump if top bit not set
C $516A,1 Otherwise HL += BC
@ $516B label=bct_mult2
C $516B,5 Repeat
@ $5170 label=bct_mult3
C $5170,5 Repeat
@ $5175 label=bct_mult4
C $5175,5 Repeat
@ $517A label=bct_mult5
C $517A,5 Repeat
@ $517F label=bct_round
C $517F,1 A = H
C $5180,2 L <<= 1
C $5182,2 H = 0
C $5184,2 L = A + H + carry
C $5186,1 A <<= 1
C $5187,2 Jump if top bit not set
C $5189,1 H = $FF - make negative
@ $518A label=bct_topbitclear
C $518A,1 A >>= 1
C $518B,1 HL += DE
C $518C,1 Swap (DE is result)
C $518D,1 Unbank
C $518E,2 *DE++ = A
C $5190,2 Loop back to bct_loop to read buffer byte bit
C $5192,1 Pop road position
C $5193,2 B = 0  -- not self modified
C $5195,1 Bank
C $5199,3 Call build_curve_table_fill
C $519C,3 Load fast_counter
C $519F,2 Take top three bits
C $51A1,1 Move result to #REGb
N $51A2 Reduce #REGb 0..31 => 0..21.
C $51A2,5 Divide by 4 and subtract
C $51A7,5 Divide by 16 and subtract
N $51AC Index the road animation table persp_x_delta_left.
C $51B1,2 Jump if A+$60 had no carry
C $51B3,1 Add carry otherwise
@ $51B4 label=bct_build_curvature
N $51B4 Adds one of the entries somewhere in persp_x_delta_left to the 22 bytes at $8E20.
C $51B4,3 Address of curvature_table (written to)
C $51B7,2 22 iterations
@ $51B9 label=bct_curvature_loop
C $51B9,1 Load an entry from curvature_table
N $51BA This reads from (somewhere in) persp_x_delta_left in sequence.
C $51BA,1 Increment it by (HL)
C $51BB,1 Write back to (DE)
C $51BC,1 Increment entry address in persp_x_delta_left
C $51BD,1 Increment entry address in curvature_table
C $51BE,2 Loop while #REGb > 0
N $51C0 #REGde starts at road_pos - $127 (295) and is stepped and pushed for each row below, so this constant sets where the boundary sits horizontally. $109 is the road centre.
C $51C0,7 HL = road_pos - 295
C $51C7,1 Swap result to #REGde
C $51C8,2 Initialise total/counter
C $51CA,1 Unbank
@ $51CE label=build_curve_table_fill
N $51CE Called as subroutine, also fallthrough.
C $51CE,4 Address of height table (22 bytes long)
C $51D2,2 21 iterations
C $51D4,4 Save #REGsp to restore on exit (self modify)
C $51D8,1 Put address in #REGsp (so we can use PUSH for speed)
@ $51D9 label=bct_depth_loop
C $51D9,1 Bank
C $51DA,11 A = B - 2 + IY[0] - IY[1]; IY++
C $51E5,3 Jump to bct_endbit_negative if M
C $51E8,2 A += 2
C $51ED,1 A -= B
C $51EE,1 C = A
C $51EF,1 B = A
C $51F0,3 L = IY[$1F]
C $51F3,2 Test bit 7 of L
C $51F5,2 Jump if clear
C $51F7,4 L = -L
C $51FB,1 A = B
C $51FC,1 A < L ?
C $51FD,2 Opcode for DEC DE
C $51FF,2 Jump to bct_endbit_A if A < L
C $5201,3 Jump to bct_do_self_modify
@ $5204 label=bct_increment_case
C $5204,1 A < L ?
C $5205,2 Opcode for INC DE
C $5207,2 Jump to bct_endbit_A if A < L
@ $5209 label=bct_do_self_modify
C $5209,3 Self modify instruction below
C $520C,2 A = B >> 1
@ $520E label=bct_step_loop
C $520E,1 A += L
C $520F,1 A < C ?
C $5210,2 Jump if A < C
C $5212,1 A -= C
C $5213,1 Self modified: could be INC DE or DEC DE
@ $5214 label=bct_store_step
C $5214,1 Store the current state of #REGde to table
C $5215,2 Loop to bct_step_loop while #REGb > 0
C $5217,1 Unbank
C $5218,2 Loop to bct_depth_loop while #REGb > 0
@ $521A label=bct_exit
C $521A,3 Restore original #REGsp (self modified by #R$51D4)
C $521D,1 Return
@ $521E label=bct_endbit_A
N $521E Steep case. #REGa is the opcode to plant (INC DE or DEC DE), #REGb the number of entries, #REGc the row span, #REGl the absolute curvature step and #REGde the running position. Each entry steps #REGde until the total of #REGc reaches #REGl, Bresenham style.
C $521E,3 Self modify instruction below
C $5221,1 Initialise total to zero
@ $5222 label=bct_count_loop
C $5222,1 Self modified: could be INC DE or DEC DE
C $5223,1 Increment total by #REGc
C $5224,2 Jump if overflow
C $5226,3 Otherwise, loop if A < L
@ $5229 label=bct_carried_or_a_ge_l
C $5229,1 Decrement A by L
C $522A,1 Push the current state of #REGde to table
C $522B,2 Loop to bct_count_loop while #REGb > 0
C $522D,1 Unbank
C $522E,2 Loop to bct_depth_loop while #REGb > 0
C $5230,2 Exit via bct_exit
@ $5232 label=bct_endbit_negative
C $5236,1 A++
C $5237,2 Jump to bct_endbit_C if zero
C $5239,1 A++
C $523A,1 B = A
C $523B,3 A = IY[$1F]
C $523E,1 L = A
C $523F,1 A <<= 1
C $5240,2 H = $FF if L is negative, else 0: sign extend
C $5242,1 HL += DE
C $5243,1 swap
C $5244,1 Store #REGde to the table
C $5245,1 Back to the outer loop's registers
C $5246,1 Decrement the outer loop counter
C $5247,3 Loop to bct_depth_loop while #REGb > 0
C $524A,3 Exit via bct_exit
@ $524D label=bct_endbit_C
N $524D This is identical to the preceding sequence starting at #R$523A, so could be removed if #R$5237 instead just jumped over #R$5239.
c $5260 Builds the per-row height tables at #R$8E00 and $8E36
D $5260 Used by the routines at #R$0324, #R$0445 and #R$08DC.
D $5260 Called once a frame from the main loop. It reads the road buffer's height channel and the perspective Y scale table, and produces three things.
D $5260 The loop at #R$528A walks 21 rows of the height channel, accumulating the incline seen so far in #REGc. Each row's perspective scale is multiplied by the magnitude of that accumulator using the shift-and-add routine at #R$52AA, negating the multiplier when the accumulator is negative, and added to the row's base scale entry. The results are written to $8E00 onwards, with $A0 left as a sentinel after the twenty-first.
D $5260 The loop at #R$52E6 copies those 21 entries to $8E36, tracking a running minimum that starts at 96, so the copy never rises above the closest road point seen so far.
@ $5260 label=build_height_table
N $5260 Point #REGiy at the road buffer's height data.
C $5263,3 Load road_buffer_offset into #REGa
C $5266,2 Add 32 so it's the height data offset (wrapping around)
C $5268,2 #REGiy is now the road buffer height data pointer
C $526A,3 Read the current height byte into #REGc
N $526D The height byte is the byte B from the map data but converted like so: ((B & 15) - 8). Heights are therefore 0 for level road, 7 for max downslope, -8 for max upslope.
N $526D build A - an index into the road drawing tables.
N $526D See similar code at #R$25E2.
C $526D,5 A = fast_counter & $E0  -- top three bits
N $5272 Scale 0..223 (in steps of 16) to 0..153, reducing A by 31.25%, mapping the incoming value to the 7x22 byte tables. So fast_counter indexes the rows of the table.
C $5272,1 Copy for reducing
C $5273,1 Copy to be a multiplier later
C $5274,5 Divide A by 4 and subtract  -- nothing will rotate out due to AND $E0
C $5279,5 Divide A by 16 and subtract
N $527E Look up that value in the vertical table.
C $5282,1 Multiplier = (fast_counter & $E0) from above
N $5283 Multiplicand is the height byte from the map (7 max downslope, 0 level, -8 max upslope).
C $5283,3 Call multiply (A = multiplier, C = multiplicand) result in A
C $5286,3 Negate result and copy to C
C $5289,1 Bank
N $528A This builds the per-row height table at $8E01.
C $528A,2 21 iterations
C $528C,3 DE = $8E01
@ $528F label=bht_loop
C $528F,1 Unbank
C $5290,3 E = *HL * 2  -- HL points at $E6xx (road drawing tables)
C $5293,1 Preserve HL
C $5294,2 #REGde is now the value from table, widened
C $5296,2 Initialise result to zero
C $5298,1 A = negated multiply result from above
C $5299,3 A += *IY  -- a height byte
C $529C,1 C = A
C $529D,2 Jump to bht_continue if zero (since multiply by zero is a no-op)
C $529F,3 Jump if positive
N $52A2 Otherwise handle negative case.
C $52A2,5 E = -E; D = $FF  -- negate multiplier
C $52A7,3 A = -C  -- negate multiplicand
@ $52AA label=bht_multiplier
N $52AA Multiplier.
C $52AA,1 Discard bit 7, the sign (clear after the negation)
@ $52AB label=bht_bit6
C $52AB,1 Shift out a high bit of multiplicand
C $52AC,4 Copy multiplier (from #REGde) if a bit shifted out
C $52B0,1 Shift result up to prepare for next bit
@ $52B1 label=bht_bit5
C $52B1,1 Shift out a high bit of multiplicand
C $52B2,3 Add multiplier (from #REGde) if a bit shifted out
@ $52B5 label=bht_bit4
C $52B5,1 Shift result up to prepare for next bit
C $52B6,5 Repeat
@ $52BA label=bht_bit3
C $52BB,5 Repeat
@ $52BF label=bht_bit2
C $52C0,5 Repeat
@ $52C4 label=bht_bit1
C $52C5,5 Repeat
@ $52C9 label=bht_bit0
C $52CA,5 Repeat
@ $52CE label=bht_final_shift
C $52CF,1 A = H  -- top byte of result
@ $52D0 label=bht_continue
C $52D0,1 Restore HL
C $52D1,1 A += *HL  -- HL points at $E6xx (road drawing data)
C $52D2,1 Advance to next byte of HL while wrapping around
C $52D3,1 Bank
C $52D4,1 Write #REGa to the table at $E3xx
C $52D5,1 Increment address of entry in table (wrapping around)
C $52D6,2 IYl++ (wrapping around)
C $52D8,2 Loop to bht_loop while #REGb
C $52DA,3 Final byte is always $A0
N $52DD Copy the table to $8E36, clamping each entry to the running minimum (starting at 96).
C $52DD,3 Load address of destination
C $52E0,3 Load address of source, height_table[1]
C $52E3,3 B = 21 iterations, C = 96, the initial running minimum
@ $52E6 label=bht_loop2
C $52E6,1 Read from table just built
C $52E7,4 Jump to bht_write_it if (A - C) is positive
C $52EB,1 Otherwise it's negative, so use #REGa
@ $52EC label=bht_write_it
C $52EC,1 Write it
C $52ED,1 HL++  (wrapping around)
C $52EE,1 DE++  (wrapping around)
C $52EF,2 Loop to bht_loop2 while #REGb
c $52F2 Multiplies C by the top three bits of A, then divides by 8 with rounding
D $52F2 Used by the routines at #R$50F4 and #R$5260.
R $52F2 I:A Multiplier; only its top three bits are used
R $52F2 I:C Multiplicand (signed)
R $52F2 O:A #REGc * (#REGa >> 5) / 8, rounded
@ $52F2 label=scale_curvature_or_height
C $52F2,2 3 iterations only
C $52F4,1 Copy of multiplier to destroy
C $52F5,1 Initialise total to zero
@ $52F6 label=mult_loop
C $52F6,2 Shift the most significant bit out of multiplier
C $52F8,3 If it was set then increase total by multiplicand
@ $52FB label=mult_continue
C $52FB,1 Double the total
C $52FC,2 While iterations remain, goto mult_loop
C $52FE,1 Undo final doubling
C $52FF,8 Divide by 8 with rounding
b $5308 Transition tables
D $5308 Three records for each direction: a frame count then a pointer to the animation masks.
@ $5308 label=transition_table
B $5308,1,1 Frames
W $5309,2,2 Address relating to the masks at #R$FEB0
B $530B,1,1 Frames
W $530C,2,2 Address relating to the masks at #R$FEB0
B $530E,1,1 Frames
W $530F,2,2 Address relating to the masks at #R$FEB0
B $5311,1,1 Frames
W $5312,2,2 Address relating to the masks at #R$FEB0
B $5314,1,1 Frames
W $5315,2,2 Address relating to the masks at #R$FEB0
B $5317,1,1 Frames
W $5318,2,2 Address relating to the masks at #R$FEB0
b $531A Floating arrow offsets
@ $531A label=arrow_offsets
B $531A,2,2 4 pairs of (x,y)
B $531C,6,6 The other three (x,y) pairs
b $5322 Pointers to car-on-fire LODs
@ $5322 label=table_car_on_fire_LOD_ptrs
W $5322,2,2 32x6, frame A
W $5324,2,2 32x6, frame B
W $5326,2,2 32x11, frame A
W $5328,2,2 32x11, frame B
W $532A,2,2 32x16, frame A
W $532C,2,2 32x16, frame B
b $532E Smoke offsets
@ $532E label=smoke_offsets
B $532E,12,2 Six (x,y) smoke offsets, indexed by the operand at #R$3763
b $533A Smoke tables
D $533A first byte of each of the following is a counter
@ $533A label=smoke_burst_1
B $533A,39,13
@ $5347 label=smoke_burst_2
@ $5354 label=smoke_burst_3
b $5361 Debris tables
D $5361 Four groups of three addresses then five sub-tables of nine y/x position pairs.
@ $5361 label=debris_table
W $5361,24,2
@ $5379 label=debris_subtable_1
B $5379,18,2
@ $538B label=debris_subtable_2
B $538B,18,2
@ $539D label=debris_subtable_3
B $539D,18,2
@ $53AF label=debris_subtable_4
B $53AF,18,2
@ $53C1 label=debris_subtable_5
B $53C1,18,2
b $53D3 Hero car drawing data
D $53D3 Entries of four bytes: width in bytes, height in rows and the address of the bitmap. There are three groups (level, uphill and downhill) of three (straight on, turning and turning hard) followed by the shadows.
@ $53D3 label=hero_car_straight
B $53D3,2,2 Width (bytes), height (pixels)
W $53D5,2,2 Bitmap
@ $53D7 label=hero_car_turn
B $53D7,2,2 Width (bytes), height (pixels)
W $53D9,2,2 Bitmap
@ $53DB label=hero_car_turn_hard
B $53DB,2,2 Width (bytes), height (pixels)
W $53DD,2,2 Bitmap
@ $53DF label=hero_car_up
B $53DF,2,2 Width (bytes), height (pixels)
W $53E1,2,2 Bitmap
@ $53E3 label=hero_car_up_turn
B $53E3,2,2 Width (bytes), height (pixels)
W $53E5,2,2 Bitmap
@ $53E7 label=hero_car_up_turn_hard
B $53E7,2,2 Width (bytes), height (pixels)
W $53E9,2,2 Bitmap
@ $53EB label=hero_car_down
B $53EB,2,2 Width (bytes), height (pixels)
W $53ED,2,2 Bitmap
@ $53EF label=hero_car_down_turn
B $53EF,2,2 Width (bytes), height (pixels)
W $53F1,2,2 Bitmap
@ $53F3 label=hero_car_down_turn_hard
B $53F3,2,2 Width (bytes), height (pixels)
W $53F5,2,2 Bitmap
@ $53F7 label=hero_car_shadow
B $53F7,2,2 Width (bytes), height (pixels)
W $53F9,2,2 Bitmap
@ $53FB label=hero_car_shadow_turn
B $53FB,2,2 Width (bytes), height (pixels)
W $53FD,2,2 Bitmap
@ $53FF label=hero_car_shadow_turn_hard
B $53FF,2,2 Width (bytes), height (pixels)
W $5401,2,2 Bitmap
@ $5403 label=hero_car_turbo_smoke
B $5403,2,2 Turbo smoke 1: width (bytes), height (pixels)
B $5405,2,2 Vertical and horizontal position
W $5407,2,2 Bitmap
B $5409,2,2 Turbo smoke 2: width (bytes), height (pixels)
B $540B,2,2 Vertical and horizontal position
W $540D,2,2 Bitmap
b $540F Car graphic anim/adornment table
D $540F Groups of 3 bytes ref'd by #R$3DC9, one per animation frame: vertical position (biased by 121 to give a screen row), horizontal offset (added to a base of 128) and byte offset into car_adornments.
@ $540F label=car_frames
B $540F,3,3 Cherry light
B $5412,3,3 Flashing cherry light
B $5415,3,3 Cherry light
B $5418,3,3 Flashing cherry light
B $541B,3,3 Cherry light
B $541E,3,3 Flashing cherry light
B $5421,3,3 Putting-cherry-on-roof anim frame 1
B $5424,3,3 Cherry light
B $5427,3,3 Putting-cherry-on-roof anim frame 2
B $542A,3,3 Cherry light
B $542D,3,3 Putting-cherry-on-roof anim frame 3
B $5430,3,3 Putting-cherry-on-roof anim frame 2
B $5433,3,3 Putting-cherry-on-roof anim frame 1
B $5436,3,3 Putting-cherry-on-roof anim frame 1
B $5439,3,3 Cherry light
B $543C,3,3 Putting-cherry-on-roof anim frame 2
B $543F,3,3 Cherry light
B $5442,3,3 Putting-cherry-on-roof anim frame 3
B $5445,3,3 Putting-cherry-on-roof anim frame 2
B $5448,3,3 Putting-cherry-on-roof anim frame 1
B $544B,3,3 Putting-cherry-on-roof anim frame 1
B $544E,3,3 Cherry light
B $5451,3,3 Putting-cherry-on-roof anim frame 2
B $5454,3,3 Cherry light
B $5457,3,3 Putting-cherry-on-roof anim frame 3
B $545A,3,3 Putting-cherry-on-roof anim frame 2
B $545D,3,3 Putting-cherry-on-roof anim frame 1
B $5460,3,3 Crash/spark
B $5463,3,3 Crash/spark
B $5466,3,3 Crash/spark
B $5469,3,3 Crash/spark
B $546C,3,3 Crash/spark
B $546F,3,3 Crash/spark
B $5472,3,3 Crash/spark
B $5475,3,3 Crash/spark
B $5478,3,3 Crash/spark
B $547B,3,3 Putting-cherry-on-roof anim frame 2
B $547E,3,3 Putting-cherry-on-roof anim frame 2
B $5481,3,3 Putting-cherry-on-roof anim frame 2
b $5484 Car adornments
D $5484 Entries of four bytes: width in bytes, height in rows and the address of the bitmap. The third byte of each entry at #R$540F is an offset into this table.
@ $5484 label=car_adornments
B $5484,2,2 Width (bytes), height (pixels)
W $5486,2,2 Bitmap
B $5488,2,2 Width (bytes), height (pixels)
W $548A,2,2 Bitmap
B $548C,2,2 Width (bytes), height (pixels)
W $548E,2,2 Bitmap
B $5490,2,2 Width (bytes), height (pixels)
W $5492,2,2 Bitmap
B $5494,2,2 Width (bytes), height (pixels)
W $5496,2,2 Bitmap
B $5498,2,2 Width (bytes), height (pixels)
W $549A,2,2 Bitmap
b $549C Graphics definitions
D $549C Entries of five bytes: width in bytes, flags, height in pixels and the address of the bitmap. Flag bit 0 draws the bitmap mirrored.
@ $549C label=fire1_defns
N $549C Fire 1 LOD 1
B $549C,1,1 Width (bytes)
B $549D,1,1 Flags
B $549E,1,1 Height (pixels)
W $549F,2,2 Bitmap
N $54A1 Fire 1 LOD 2
B $54A1,1,1 Width (bytes)
B $54A2,1,1 Flags
B $54A3,1,1 Height (pixels)
W $54A4,2,2 Bitmap
N $54A6 Fire 1 LOD 3
B $54A6,1,1 Width (bytes)
B $54A7,1,1 Flags
B $54A8,1,1 Height (pixels)
W $54A9,2,2 Bitmap
N $54AB Fire 1 LOD 4
B $54AB,1,1 Width (bytes)
B $54AC,1,1 Flags
B $54AD,1,1 Height (pixels)
W $54AE,2,2 Bitmap
N $54B0 Fire 1 LOD 5
B $54B0,1,1 Width (bytes)
B $54B1,1,1 Flags
B $54B2,1,1 Height (pixels)
W $54B3,2,2 Bitmap
N $54B5 Fire 1 LOD 6
B $54B5,1,1 Width (bytes)
B $54B6,1,1 Flags
B $54B7,1,1 Height (pixels)
W $54B8,2,2 Bitmap
@ $54BA label=fire2_defns
N $54BA Fire 2 LOD 1
B $54BA,1,1 Width (bytes)
B $54BB,1,1 Flags
B $54BC,1,1 Height (pixels)
W $54BD,2,2 Bitmap
N $54BF Fire 2 LOD 2
B $54BF,1,1 Width (bytes)
B $54C0,1,1 Flags
B $54C1,1,1 Height (pixels)
W $54C2,2,2 Bitmap
N $54C4 Fire 2 LOD 3
B $54C4,1,1 Width (bytes)
B $54C5,1,1 Flags
B $54C6,1,1 Height (pixels)
W $54C7,2,2 Bitmap
N $54C9 Fire 2 LOD 4
B $54C9,1,1 Width (bytes)
B $54CA,1,1 Flags
B $54CB,1,1 Height (pixels)
W $54CC,2,2 Bitmap
N $54CE Fire 2 LOD 5
B $54CE,1,1 Width (bytes)
B $54CF,1,1 Flags
B $54D0,1,1 Height (pixels)
W $54D1,2,2 Bitmap
N $54D3 Fire 2 LOD 6
B $54D3,1,1 Width (bytes)
B $54D4,1,1 Flags
B $54D5,1,1 Height (pixels)
W $54D6,2,2 Bitmap
@ $54D8 label=fire3_defns
N $54D8 Fire 3 LOD 1
B $54D8,1,1 Width (bytes)
B $54D9,1,1 Flags
B $54DA,1,1 Height (pixels)
W $54DB,2,2 Bitmap
N $54DD Fire 3 LOD 2
B $54DD,1,1 Width (bytes)
B $54DE,1,1 Flags
B $54DF,1,1 Height (pixels)
W $54E0,2,2 Bitmap
N $54E2 Fire 3 LOD 3
B $54E2,1,1 Width (bytes)
B $54E3,1,1 Flags
B $54E4,1,1 Height (pixels)
W $54E5,2,2 Bitmap
N $54E7 Fire 3 LOD 4
B $54E7,1,1 Width (bytes)
B $54E8,1,1 Flags
B $54E9,1,1 Height (pixels)
W $54EA,2,2 Bitmap
N $54EC Fire 3 LOD 5
B $54EC,1,1 Width (bytes)
B $54ED,1,1 Flags
B $54EE,1,1 Height (pixels)
W $54EF,2,2 Bitmap
N $54F1 Fire 3 LOD 6
B $54F1,1,1 Width (bytes)
B $54F2,1,1 Flags
B $54F3,1,1 Height (pixels)
W $54F4,2,2 Bitmap
@ $54F6 label=fire4_defns
N $54F6 Fire 4 LOD 1
B $54F6,1,1 Width (bytes)
B $54F7,1,1 Flags
B $54F8,1,1 Height (pixels)
W $54F9,2,2 Bitmap
N $54FB Fire 4 LOD 2
B $54FB,1,1 Width (bytes)
B $54FC,1,1 Flags
B $54FD,1,1 Height (pixels)
W $54FE,2,2 Bitmap
N $5500 Fire 4 LOD 3
B $5500,1,1 Width (bytes)
B $5501,1,1 Flags
B $5502,1,1 Height (pixels)
W $5503,2,2 Bitmap
N $5505 Fire 4 LOD 4
B $5505,1,1 Width (bytes)
B $5506,1,1 Flags
B $5507,1,1 Height (pixels)
W $5508,2,2 Bitmap
N $550A Fire 4 LOD 5
B $550A,1,1 Width (bytes)
B $550B,1,1 Flags
B $550C,1,1 Height (pixels)
W $550D,2,2 Bitmap
N $550F Fire 4 LOD 6
B $550F,1,1 Width (bytes)
B $5510,1,1 Flags
B $5511,1,1 Height (pixels)
W $5512,2,2 Bitmap
@ $5514 label=fire5_defns
N $5514 Fire 5 LOD 1
B $5514,1,1 Width (bytes)
B $5515,1,1 Flags
B $5516,1,1 Height (pixels)
W $5517,2,2 Bitmap
N $5519 Fire 5 LOD 2
B $5519,1,1 Width (bytes)
B $551A,1,1 Flags
B $551B,1,1 Height (pixels)
W $551C,2,2 Bitmap
N $551E Fire 5 LOD 3
B $551E,1,1 Width (bytes)
B $551F,1,1 Flags
B $5520,1,1 Height (pixels)
W $5521,2,2 Bitmap
N $5523 Fire 5 LOD 4
B $5523,1,1 Width (bytes)
B $5524,1,1 Flags
B $5525,1,1 Height (pixels)
W $5526,2,2 Bitmap
N $5528 Fire 5 LOD 5
B $5528,1,1 Width (bytes)
B $5529,1,1 Flags
B $552A,1,1 Height (pixels)
W $552B,2,2 Bitmap
N $552D Fire 5 LOD 6
B $552D,1,1 Width (bytes)
B $552E,1,1 Flags
B $552F,1,1 Height (pixels)
W $5530,2,2 Bitmap
@ $5532 label=fire6_defns
N $5532 Fire 6 LOD 1
B $5532,1,1 Width (bytes)
B $5533,1,1 Flags
B $5534,1,1 Height (pixels)
W $5535,2,2 Bitmap
N $5537 Fire 6 LOD 2
B $5537,1,1 Width (bytes)
B $5538,1,1 Flags
B $5539,1,1 Height (pixels)
W $553A,2,2 Bitmap
N $553C Fire 6 LOD 3
B $553C,1,1 Width (bytes)
B $553D,1,1 Flags
B $553E,1,1 Height (pixels)
W $553F,2,2 Bitmap
N $5541 Fire 6 LOD 4
B $5541,1,1 Width (bytes)
B $5542,1,1 Flags
B $5543,1,1 Height (pixels)
W $5544,2,2 Bitmap
N $5546 Fire 6 LOD 5
B $5546,1,1 Width (bytes)
B $5547,1,1 Flags
B $5548,1,1 Height (pixels)
W $5549,2,2 Bitmap
N $554B Fire 6 LOD 6
B $554B,1,1 Width (bytes)
B $554C,1,1 Flags
B $554D,1,1 Height (pixels)
W $554E,2,2 Bitmap
@ $5550 label=smoke_defns
N $5550 Smoke LOD 1
B $5550,1,1 Width (bytes)
B $5551,1,1 Flags
B $5552,1,1 Height (pixels)
W $5553,2,2 Bitmap
N $5555 Smoke LOD 2
B $5555,1,1 Width (bytes)
B $5556,1,1 Flags
B $5557,1,1 Height (pixels)
W $5558,2,2 Bitmap
N $555A Smoke LOD 3
B $555A,1,1 Width (bytes)
B $555B,1,1 Flags
B $555C,1,1 Height (pixels)
W $555D,2,2 Bitmap
N $555F Smoke LOD 4
B $555F,1,1 Width (bytes)
B $5560,1,1 Flags
B $5561,1,1 Height (pixels)
W $5562,2,2 Bitmap
N $5564 Smoke LOD 5
B $5564,1,1 Width (bytes)
B $5565,1,1 Flags
B $5566,1,1 Height (pixels)
W $5567,2,2 Bitmap
N $5569 Smoke LOD 6
B $5569,1,1 Width (bytes)
B $556A,1,1 Flags
B $556B,1,1 Height (pixels)
W $556C,2,2 Bitmap
@ $556E label=floating_arrow_left_defn
N $556E Floating arrow (left) LOD 1
B $556E,1,1 Width (bytes)
B $556F,1,1 Flags
B $5570,1,1 Height (pixels)
W $5571,2,2 Bitmap
@ $5573 label=floating_arrow_right_defn
N $5573 Floating arrow (right) LOD 1
B $5573,1,1 Width (bytes)
B $5574,1,1 Flags
B $5575,1,1 Height (pixels)
W $5576,2,2 Bitmap
b $5578 Tunnel light graphics
@ $5578 label=tunnellight
W $5578,2,2 Address of the level of detail table
B $557A,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $558E label=tunnellight_lods
N $558E Tunnel light LOD 1
B $558E,1,1 Width (bytes)
B $558F,1,1 Flags
B $5590,1,1 Height (pixels)
W $5591,2,2 Bitmap
N $5593 Tunnel light LOD 2
B $5593,1,1 Width (bytes)
B $5594,1,1 Flags
B $5595,1,1 Height (pixels)
W $5596,2,2 Bitmap
N $5598 Tunnel light LOD 3
B $5598,1,1 Width (bytes)
B $5599,1,1 Flags
B $559A,1,1 Height (pixels)
W $559B,2,2 Bitmap
N $559D Tunnel light LOD 4
B $559D,1,1 Width (bytes)
B $559E,1,1 Flags
B $559F,1,1 Height (pixels)
W $55A0,2,2 Bitmap
N $55A2 Tunnel light LOD 5
B $55A2,1,1 Width (bytes)
B $55A3,1,1 Flags
B $55A4,1,1 Height (pixels)
W $55A5,2,2 Bitmap
N $55A7 Tunnel light LOD 6
B $55A7,1,1 Width (bytes)
B $55A8,1,1 Flags
B $55A9,1,1 Height (pixels)
W $55AA,2,2 Bitmap
@ $55AC label=short_pole
N $55AC Short pole: repeated byte counts and depth sets, ended by a count of one
B $55AC,1,1 Count
W $55AD,2,2 Address of a depth set
B $55AF,1,1 Count
W $55B0,2,2 Address of a depth set
B $55B2,1,1 End
@ $55B3 label=short_pole_depths_1
W $55B3,2,2 Address of the level of detail table
B $55B5,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $55C9 label=short_pole_depths_2
W $55C9,2,2 Address of the level of detail table
B $55CB,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $55DF label=short_pole_depths_3
W $55DF,2,2 Address of the level of detail table
B $55E1,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $55F5 label=short_pole_depths_4
W $55F5,2,2 Address of the level of detail table
B $55F7,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $560B label=short_pole_depths_5
W $560B,2,2 Address of the level of detail table
B $560D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $5621 label=short_pole_depths_6
W $5621,2,2 Address of the level of detail table
B $5623,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $5637 label=short_pole_lods
N $5637 Short pole LOD 1
B $5637,1,1 Width (bytes)
B $5638,1,1 Flags
B $5639,1,1 Height (pixels)
W $563A,2,2 Bitmap
N $563C Short pole LOD 2
B $563C,1,1 Width (bytes)
B $563D,1,1 Flags
B $563E,1,1 Height (pixels)
W $563F,2,2 Bitmap
N $5641 Short pole LOD 3
B $5641,1,1 Width (bytes)
B $5642,1,1 Flags
B $5643,1,1 Height (pixels)
W $5644,2,2 Bitmap
N $5646 Short pole LOD 4
B $5646,1,1 Width (bytes)
B $5647,1,1 Flags
B $5648,1,1 Height (pixels)
W $5649,2,2 Bitmap
N $564B Short pole LOD 5
B $564B,1,1 Width (bytes)
B $564C,1,1 Flags
B $564D,1,1 Height (pixels)
W $564E,2,2 Bitmap
N $5650 Short pole LOD 6
B $5650,1,1 Width (bytes)
B $5651,1,1 Flags
B $5652,1,1 Height (pixels)
W $5653,2,2 Bitmap
N $5655 Short pole LOD 7
B $5655,1,1 Width (bytes)
B $5656,1,1 Flags
B $5657,1,1 Height (pixels)
W $5658,2,2 Bitmap
N $565A Short pole LOD 8
B $565A,1,1 Width (bytes)
B $565B,1,1 Flags
B $565C,1,1 Height (pixels)
W $565D,2,2 Bitmap
N $565F Short pole LOD 9
B $565F,1,1 Width (bytes)
B $5660,1,1 Flags
B $5661,1,1 Height (pixels)
W $5662,2,2 Bitmap
N $5664 Short pole LOD 10
B $5664,1,1 Width (bytes)
B $5665,1,1 Flags
B $5666,1,1 Height (pixels)
W $5667,2,2 Bitmap
N $5673 Bitmap: Short pole LOD 1 (4x2)
B $5673,4,2 Bitmap data
N $5677 Bitmap: Short pole LOD 2 (4x4)
B $5677,8,2 Bitmap data
N $567F Bitmap: Short pole LOD 3 (2x1)
B $567F,1,1 Bitmap data
N $5680 Bitmap: Short pole LOD 4 (2x4)
B $5680,4,1 Bitmap data
N $5684 Bitmap: Short pole LOD 5 (2x1)
B $5684,1,1 Bitmap data
N $5685 Bitmap: Short pole LOD 6 (2x4)
B $5685,4,1 Bitmap data
N $5689 Bitmap: Short pole LOD 7 (4x3)
B $5689,6,2 Bitmap data
N $568F Bitmap: Short pole LOD 8 (4x4)
B $568F,8,2 Bitmap data
N $5697 Bitmap: Short pole LOD 9 (2x1)
B $5697,1,1 Bitmap data
N $5698 Bitmap: Short pole LOD 10 (2x4)
B $5698,4,1 Bitmap data
@ $56A1 label=barrier_lods
N $56A1 Barrier LOD 1
B $56A1,1,1 Width (bytes)
B $56A2,1,1 Flags
B $56A3,1,1 Height (pixels)
W $56A4,2,2 Bitmap
N $56A6 Barrier LOD 2
B $56A6,1,1 Width (bytes)
B $56A7,1,1 Flags
B $56A8,1,1 Height (pixels)
W $56A9,2,2 Bitmap
N $56AB Barrier LOD 3
B $56AB,1,1 Width (bytes)
B $56AC,1,1 Flags
B $56AD,1,1 Height (pixels)
W $56AE,2,2 Bitmap
N $56B0 Barrier LOD 4
B $56B0,1,1 Width (bytes)
B $56B1,1,1 Flags
B $56B2,1,1 Height (pixels)
W $56B3,2,2 Bitmap
N $56B5 Barrier LOD 5
B $56B5,1,1 Width (bytes)
B $56B6,1,1 Flags
B $56B7,1,1 Height (pixels)
W $56B8,2,2 Bitmap
N $56BA Barrier LOD 6
B $56BA,1,1 Width (bytes)
B $56BB,1,1 Flags
B $56BC,1,1 Height (pixels)
W $56BD,2,2 Bitmap
b $56BF Mini font
D $56BF Used for the chatter messages. Sixteen bytes per character.
@ $56BF label=mini_font
B $56BF,656,2
b $594F Data for perp escape scene
@ $594F label=perp_escape_hazards
N $594F Perp escape scene, hazards
B $594F,1,1 Wait for 27 units
B $5950,2,2 Escape, Command 9 (Start Spawning Two Barriers)
B $5952,1,1 Wait for 1 unit
B $5953,2,2 Escape, Command 3 (Stop Spawning Barriers)
@ $5955 label=perp_escape_curvature
N $5955 Perp escape scene, curvature
B $5955,1,1 Straight for 15 units
B $5956,2,2 Escape, Command 0 (Continue at <Address>)
W $5958,2,2 Loop
@ $595A label=perp_escape_height
N $595A Perp escape scene, height
B $595A,1,1 Level Road for 15 units
B $595B,2,2 Escape, Command 0 (Continue at <Address>)
W $595D,2,2 Loop
@ $595F label=perp_escape_lanes
N $595F Perp escape scene, lanes
B $595F,2,2 53 units of 3 Lanes L
B $5961,2,2 255 units of Tunnel, more than the scene ever shows, so no stop command follows
@ $5963 label=fork_hazards
N $5963 Fork scene, hazards
B $5963,1,1 Wait for 12
B $5964,2,2 Escape, Command 10 (Set Floating Arrow Off)
B $5966,1,1 Wait for 255
B $5967,2,2 Escape, Command 0 (Continue at <Address>)
W $5969,2,2 Loop
@ $596B label=fork_leftrightobjs
N $596B Fork scene, left and right hand objects The left-hand side starts reading at #R$596B and the right-hand side at #R$596C (see #R$439C and #R$43E5), so the left-hand poles run one unit behind the right-hand ones.
B $596B,1,1 1 units of Nothing
@ $596C label=fork_leftrightobjs_loop
B $596C,1,1 15 units of Short Pole
B $596D,2,2 Escape, Command 0 (Continue at <Address>)
W $596F,2,2 Loop
b $5971 Data for road forks
@ $5971 label=forked_road_curvature
N $5971 Road fork, curvature
B $5971,1,1 Straight for 1 unit
@ $5972 label=forked_road_curvature_loop
B $5972,1,1 Curve Left Hard for 15 units
B $5973,2,2 Escape, Command 0 (Continue at <Address>)
W $5975,2,2 Loop
@ $5977 label=forked_road_height
N $5977 Road fork, height
B $5977,1,1 Level Road for 15 units
B $5978,2,2 Escape, Command 0 (Continue at <Address>)
W $597A,2,2 Loop
@ $597C label=forked_road_lanes
N $597C Road fork, lanes
N $597C BROKEN! HTML[CALL:lanes_for_c($597C)]
B $597C,2,2 Forked Road for 255 units
b $597E Data for road fork exits
D $597E Data used when exiting from road forks.
@ $597E label=forked_road_exit_hazards
N $597E Road fork exit, hazards
B $597E,1,1 Wait for 18 units
B $597F,2,2 Escape, Command 1 (Fork End)
@ $5981 label=forked_road_exit_rightobjs
N $5981 Road fork exit, right objects
B $5981,1,1 Short Pole for 5 units
B $5982,1,1 Nothing for 13 units
B $5983,2,2 Escape, Command 1 (Fork End)
@ $5985 label=forked_road_exit_leftobjs
N $5985 Road fork exit, left objects
B $5985,1,1 Nothing for 5 units
B $5986,1,1 Nothing for 13 units
B $5987,2,2 Escape, Command 1 (Fork End)
@ $5989 label=forked_road_exit_curvature
N $5989 Road fork exit, curvature
B $5989,1,1 Straight for 15 units
B $598A,1,1 Straight for 15 units
B $598B,1,1 Straight for 6 units
B $598C,2,2 Escape, Command 1 (Fork End)
@ $598E label=forked_road_exit_height
N $598E Road fork exit, height
B $598E,1,1 Level Road for 15 units
B $598F,1,1 Level Road for 15 units
B $5990,1,1 Level Road for 6 units
B $5991,2,2 Escape, Command 1 (Fork End)
@ $5993 label=forked_road_exit_left_lanes
N $5993 Road fork exit, lanes (left fork)
B $5993,2,2 2 Lanes L for 10 units
B $5995,2,2 2-3 Widening L for 2 units
B $5997,2,2 3 Lanes L for 10 units
B $5999,2,2 3-4 Widening L for 2 units
B $599B,2,2 4 Lanes for 12 units
B $599D,2,2 Escape, Command 1 (Fork End)
@ $599F label=forked_road_exit_right_lanes
N $599F Road fork exit, lanes (right fork)
B $599F,2,2 2 Lanes R for 10 units
B $59A1,2,2 2-3 Widening R for 2 units
B $59A3,2,2 3 Lanes R for 10 units
B $59A5,2,2 3-4 Widening R for 2 units
B $59A7,2,2 4 Lanes for 12 units
B $59A9,2,2 Escape, Command 1 (Fork End)
b $59AB [Stage 1] Horizon graphic
D $59AB Twenty-four rows of 22 bytes.
@ $59AB label=bitmap_horizon
B $59AB,528,22
b $5BBB [Stage 1] Road and scenery colours
D $5BBB Copied into the road drawing code by #R$4895.
@ $5BBB label=road_colours
B $5BBB,6,6 Normal
B $5BC1,6,6 Dirt track
B $5BC7,3,3 Alternate
b $5BCA [Stage 1] Per-stage data
@ $5BCA label=addrof_pilot_mugshot_bitmap
W $5BCA,2,2 Address of the helicopter pilot's mugshot. Zero in stages without a helicopter.
@ $5BCC label=addrof_hittable_objects
W $5BCC,2,2 Address of the hittable hazards table
@ $5BCE label=addrof_right_hand_handlers
W $5BCE,2,2 Address of the right hand object handlers. Points seven bytes early to permit counting from one.
@ $5BD0 label=addrof_right_hand_objects
W $5BD0,2,2 Address of the right hand object definitions. Points seven bytes early.
@ $5BD2 label=addrof_right_hand_short_pole_object
W $5BD2,2,2 Address of the right hand short pole object definition
@ $5BD4 label=addrof_left_hand_handlers
W $5BD4,2,2 Address of the left hand object handlers. Points seven bytes early.
@ $5BD6 label=addrof_left_hand_objects
W $5BD6,2,2 Address of the left hand object definitions. Points seven bytes early.
@ $5BD8 label=addrof_left_hand_short_pole_object
W $5BD8,2,2 Address of the left hand short pole object definition
@ $5BDA label=addrof_perp_description
W $5BDA,2,2 Address of Nancy's perp description
@ $5BDC label=addrof_arrest_messages
W $5BDC,2,2 Address of the arrest messages (English)
@ $5BDE label=addrof_helicopter_stuff_1
W $5BDE,2,2 Address of the first helicopter frame
@ $5BE0 label=addrof_helicopter_stuff_2
W $5BE0,2,2 Address of the second helicopter frame
@ $5BE2 label=addrof_arrest_messages_french
W $5BE2,2,2 Address of the arrest messages (French)
W $5BE4,2,2 Always zero
@ $5BE6 label=lods_perp_car
W $5BE6,2,2 Perp's car
@ $5BE8 label=lods_vehicles
W $5BE8,2,2 Vehicle 1
W $5BEA,2,2 Vehicle 2
W $5BEC,2,2 Vehicle 3
W $5BEE,2,2 Vehicle 4
b $5BF0 [Stage 1] Per-stage difficulty settings
@ $5BF0 label=car_spawn_delay
B $5BF0,1,1 Delay between spawning cars
@ $5BF1 label=perp_lane_change_base
B $5BF1,1,1 Base value for how often the perp changes lane
@ $5BF2 label=perp_approach_base
B $5BF2,1,1 Base value for the perp's approach
b $5BF3 [Stage 1] Per-stage setup data
D $5BF3 The map pointers all point a byte earlier than the real data's start.
@ $5BF3 label=stage_set_up_data
W $5BF3,2,2 Road position
W $5BF5,2,2 Curvature
W $5BF7,2,2 Height
W $5BF9,2,2 Lanes
W $5BFB,2,2 Right objects
W $5BFD,2,2 Left objects
W $5BFF,2,2 Hazards
b $5C01 [Stage 1] Per-stage attract mode data
D $5C01 The map pointers all point a byte earlier than the real data's start.
@ $5C01 label=attract_data
W $5C01,2,2 Road position
W $5C03,2,2 Curvature
W $5C05,2,2 Height
W $5C07,2,2 Lanes
W $5C09,2,2 Right objects
W $5C0B,2,2 Left objects
W $5C0D,2,2 Hazards
b $5C0F [Stage 1] Nancy's perp description
@ $5C0F label=perp_description
B $5C0F,1,1 Nancy ($01)
W $5C10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5C12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5C14,2,2 -> English "WE'VE GOT AN EMERGENCY HERE."
W $5C16,2,2 -> French "NOUS AVONS UNE URGENCE POUR TOI"
W $5C18,2,2 -> English "RALPH THE IDAHO SLASHER,"
W $5C1A,2,2 -> French "RALPH, IDAHO SLASHER S'ENFUIT"
W $5C1C,2,2 -> English "IS FLEEING TOWARDS THE SUBURBS."
W $5C1E,2,2 -> French "VERS LA BANLIEUE. LE VEHICULE"
W $5C20,2,2 -> English "THE TARGET VEHICLE IS A"
W $5C22,2,2 -> French "A ATTEINDRE EST UNE VOITURE"
W $5C24,2,2 -> English "BLUE BRITISH SPORTS CAR.. OVER"
W $5C26,2,2 -> French "DE SPORT ANGIAISE... TERMINE."
B $5C28,1,1 Pause then run the block named by the next word
W $5C29,2,2 -> Three-way random choice
T $5C2B,28,27:n1 "WE'VE GOT AN EMERGENCY HERE."
T $5C47,24,23:n1 "RALPH THE IDAHO SLASHER,"
T $5C5F,31,30:n1 "IS FLEEING TOWARDS THE SUBURBS."
T $5C7E,23,22:n1 "THE TARGET VEHICLE IS A"
T $5C95,30,29:n1 "BLUE BRITISH SPORTS CAR.. OVER"
T $5CB3,31,30:n1 "NOUS AVONS UNE URGENCE POUR TOI"
T $5CD2,29,28:n1 "RALPH, IDAHO SLASHER S'ENFUIT"
T $5CEF,29,28:n1 "VERS LA BANLIEUE. LE VEHICULE"
T $5D0C,27,26:n1 "A ATTEINDRE EST UNE VOITURE"
T $5D27,29,28:n1 "DE SPORT ANGIAISE... TERMINE."
b $5D44 [Stage 1] Arrest messages (English)
@ $5D44 label=arrest_messages
B $5D44,1,1 Frame delay before the first message
B $5D45,1,1 Frame delay before the next message
B $5D46,1,1 Style (single height)
W $5D47,2,2 Screen position (offset into either screen buffer)
T $5D49,27,26:n1 "OK! YOU ARE UNDER ARREST ON"
B $5D64,1,1 Frame delay before the next message
B $5D65,1,1 Style (single height)
W $5D66,2,2 Screen position (offset into either screen buffer)
T $5D68,25,24:n1 "SUSPICION OF FIRST DEGREE"
B $5D81,1,1 Frame delay before the next message
B $5D82,1,1 Style (single height)
W $5D83,2,2 Screen position (offset into either screen buffer)
T $5D85,6,5:n1 "MURDER"
B $5D8B,1,1 Frame delay before the next message
B $5D8C,1,1 End of messages
b $5D8D [Stage 1] Arrest messages (French)
@ $5D8D label=arrest_messages_french
B $5D8D,1,1 Frame delay before the first message
B $5D8E,1,1 Frame delay before the next message
B $5D8F,1,1 Style (single height)
W $5D90,2,2 Screen position (offset into either screen buffer)
T $5D92,31,30:n1 "VOUS ETES EN ETAT D'ARRESTATION"
B $5DB1,1,1 Frame delay before the next message
B $5DB2,1,1 Style (single height)
W $5DB3,2,2 Screen position (offset into either screen buffer)
T $5DB5,24,23:n1 "SOUPCAINE DE MEUTRE AVEC"
B $5DCD,1,1 Frame delay before the next message
B $5DCE,1,1 Style (single height)
W $5DCF,2,2 Screen position (offset into either screen buffer)
T $5DD1,13,12:n1 "PREMEDITATION"
B $5DDE,1,1 Frame delay before the next message
B $5DDF,1,1 End of messages
b $5DE0 [Stage 1] Hittable hazards
@ $5DE0 label=hittable_objects_defs
B $5DE0,1,1 Collision width
W $5DE1,2,2 Address of level of detail table
B $5DE3,1,1 Collision width
W $5DE4,2,2 Address of level of detail table
b $5DE6 [Stage 1] Object graphic definitions (right)
@ $5DE6 label=right_hand_object_defs
N $5DE6 Entry 1 (tunnel light)
B $5DE6,3,3 Hit coord max, hit coord min, impact speed cap
@ $5DE9 label=right_hand_handlers
W $5DE9,2,2 Argument for routine passed in DE
W $5DEB,2,2 -> Routine at #R$26BA
N $5DED Entry 2 (unused)
B $5DED,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF0,2,2 Argument for routine passed in DE
W $5DF2,2,2
N $5DF4 Entry 3 (short pole)
B $5DF4,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF7,2,2 Argument for routine passed in DE
W $5DF9,2,2 -> Routine at #R$25D9
N $5DFB Entry 4 (tree)
B $5DFB,3,3 Hit coord max, hit coord min, impact speed cap
W $5DFE,2,2 Argument for routine passed in DE
W $5E00,2,2 -> Routine at #R$25D9
N $5E02 Entry 5 (bush)
B $5E02,3,3 Hit coord max, hit coord min, impact speed cap
W $5E05,2,2 Argument for routine passed in DE
W $5E07,2,2 -> Routine at #R$25D9
N $5E09 Entry 6 (street lamp)
B $5E09,3,3 Hit coord max, hit coord min, impact speed cap
W $5E0C,2,2 Argument for routine passed in DE
W $5E0E,2,2 -> Routine at #R$25D9
N $5E10 Entry 7 (telegraph pole)
B $5E10,3,3 Hit coord max, hit coord min, impact speed cap
W $5E13,2,2 Argument for routine passed in DE
W $5E15,2,2 -> Routine at #R$25D9
N $5E17 Entry 8 (turn sign pointing left)
B $5E17,3,3 Hit coord max, hit coord min, impact speed cap
W $5E1A,2,2 Argument for routine passed in DE
W $5E1C,2,2 -> Routine at #R$2723
N $5E1E Entry 9 (turn sign pointing right)
B $5E1E,3,3 Hit coord max, hit coord min, impact speed cap
W $5E21,2,2 Argument for routine passed in DE
W $5E23,2,2 -> Routine at #R$2723
b $5E25 [Stage 1] Object graphic definitions (left)
@ $5E25 label=left_hand_object_defs
N $5E25 Entry 10 (tunnel light)
B $5E25,3,3 Hit coord min, hit coord max, impact speed cap
@ $5E28 label=left_hand_handlers
W $5E28,2,2 Argument for routine passed in DE
W $5E2A,2,2 -> Routine at #R$26B5
N $5E2C Entry 11 (unused)
B $5E2C,3,3 Hit coord min, hit coord max, impact speed cap
W $5E2F,2,2 Argument for routine passed in DE
W $5E31,2,2
N $5E33 Entry 12 (short pole)
B $5E33,3,3 Hit coord min, hit coord max, impact speed cap
W $5E36,2,2 Argument for routine passed in DE
W $5E38,2,2 -> Routine at #R$25D4
N $5E3A Entry 13 (tree)
B $5E3A,3,3 Hit coord min, hit coord max, impact speed cap
W $5E3D,2,2 Argument for routine passed in DE
W $5E3F,2,2 -> Routine at #R$25D4
N $5E41 Entry 14 (bush)
B $5E41,3,3 Hit coord min, hit coord max, impact speed cap
W $5E44,2,2 Argument for routine passed in DE
W $5E46,2,2 -> Routine at #R$25D4
N $5E48 Entry 15 (street lamp)
B $5E48,3,3 Hit coord min, hit coord max, impact speed cap
W $5E4B,2,2 Argument for routine passed in DE
W $5E4D,2,2 -> Routine at #R$25D4
N $5E4F Entry 16 (telegraph pole)
B $5E4F,3,3 Hit coord min, hit coord max, impact speed cap
W $5E52,2,2 Argument for routine passed in DE
W $5E54,2,2 -> Routine at #R$25D4
N $5E56 Entry 17 (turn sign pointing left)
B $5E56,3,3 Hit coord min, hit coord max, impact speed cap
W $5E59,2,2 Argument for routine passed in DE
W $5E5B,2,2 -> Routine at #R$26E0
N $5E5D Entry 18 (turn sign pointing right)
B $5E5D,3,3 Hit coord min, hit coord max, impact speed cap
W $5E60,2,2 Argument for routine passed in DE
W $5E62,2,2 -> Routine at #R$26E0
b $5E64 [Stage 1] Map curvature data (start section)
@ $5E64 label=stage1_map_start_curvature
B $5E64,1,1 Curve Straight for 30 units
B $5E65,1,1
B $5E66,1,1 Curve Left for 29 units
B $5E67,1,1
B $5E68,1,1 Curve Right for 20 units
B $5E69,1,1
B $5E6A,1,1 Curve Straight for 75 units
B $5E6B,4,4
B $5E6F,1,1 Curve Left Hard for 14 units
B $5E70,1,1 Curve Left for 16 units
B $5E71,1,1
B $5E72,1,1 Curve Right for 31 units
B $5E73,2,2
B $5E75,1,1 Curve Straight for 24 units
B $5E76,1,1
B $5E77,1,1 Curve Left for 20 units
B $5E78,1,1
B $5E79,1,1 Curve Right Hard for 25 units
B $5E7A,1,1
B $5E7B,1,1 Curve Right for 11 units
B $5E7C,1,1 Curve Straight for 25 units
B $5E7D,1,1
B $5E7E,1,1 <Esc> Split
B $5E7F,1,1
W $5E80,2,2 [$4812] Left target
W $5E82,2,2 [$6028] Right target
b $5E84 [Stage 1] Map height data (start section)
@ $5E84 label=stage1_map_start_height
B $5E84,1,1 Level Road for 82 units
B $5E85,5,5
B $5E8A,1,1 Going Up 1 for 1 units
B $5E8B,1,1 Going Up 3 for 13 units
B $5E8C,1,1 Going Up 1 for 1 units
B $5E8D,1,1 Level Road for 1 units
B $5E8E,1,1 Going Down 1 for 1 units
B $5E8F,1,1 Going Down 3 for 24 units
B $5E90,1,1
B $5E91,1,1 Going Down 1 for 3 units
B $5E92,1,1 Level Road for 2 units
B $5E93,1,1 Going Up 3 for 2 units
B $5E94,1,1 Going Up 5 for 8 units
B $5E95,1,1 Going Down 5 for 8 units
B $5E96,1,1 Going Down 3 for 2 units
B $5E97,1,1 Level Road for 2 units
B $5E98,1,1 Going Up 1 for 3 units
B $5E99,1,1 Going Up 3 for 7 units
B $5E9A,1,1 Going Up 5 for 8 units
B $5E9B,1,1 Going Up 3 for 2 units
B $5E9C,1,1 Going Up 1 for 2 units
B $5E9D,1,1 Level Road for 6 units
B $5E9E,1,1 Going Down 1 for 2 units
B $5E9F,1,1 Going Down 3 for 14 units
B $5EA0,1,1 Going Down 1 for 15 units
B $5EA1,1,1 Level Road for 111 units
B $5EA2,7,7
B $5EA9,1,1 <Esc> Split
B $5EAA,1,1
W $5EAB,2,2 [$4826] Left target
W $5EAD,2,2 [$6043] Right target
b $5EAF [Stage 1] Map lanes data (start section)
@ $5EAF label=stage1_map_start_lanes
B $5EAF,1,1 3 Lanes L            [|||]  {81} for 30 units
B $5EB0,1,1
B $5EB1,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $5EB2,1,1
B $5EB3,1,1 4 Lanes              [||||] {00} for 288 units
B $5EB4,3,3
B $5EB7,1,1 <Esc> Split
B $5EB8,1,1
W $5EB9,2,2 [$5FA3] Left target
W $5EBB,2,2 [$6085] Right target
b $5EBD [Stage 1] Map hazards data (start section)
@ $5EBD label=stage1_map_start_hazards
B $5EBD,1,1 Wait for 147 units
B $5EBE,1,1 Disable Car Spawning
B $5EBF,1,1
B $5EC0,1,1 Wait for 12 units
B $5EC1,1,1 Set Floating Arrow to Right
B $5EC2,1,1
B $5EC3,1,1 Wait for 1 units
B $5EC4,1,1 <Esc> Split
B $5EC5,1,1
W $5EC6,2,2 [$5FA9] Left target
W $5EC8,2,2 [$608F] Right target
b $5ECA [Stage 1] Map left object data (start section)
@ $5ECA label=stage1_map_start_leftobjs
B $5ECA,1,1 BUSH for 1 units
B $5ECB,1,1 EMPTY for 1 units
B $5ECC,1,1 BUSH for 1 units
B $5ECD,1,1 EMPTY for 3 units
B $5ECE,1,1 BUSH for 1 units
B $5ECF,1,1 EMPTY for 3 units
B $5ED0,1,1 BUSH for 1 units
B $5ED1,1,1 EMPTY for 3 units
B $5ED2,1,1 BUSH for 1 units
B $5ED3,1,1 EMPTY for 5 units
B $5ED4,1,1 BUSH for 1 units
B $5ED5,1,1 EMPTY for 1 units
B $5ED6,1,1 BUSH for 1 units
B $5ED7,1,1 EMPTY for 3 units
B $5ED8,1,1 BUSH for 1 units
B $5ED9,1,1 EMPTY for 7 units
B $5EDA,1,1 TREE for 1 units
B $5EDB,1,1 EMPTY for 3 units
B $5EDC,1,1 TREE for 1 units
B $5EDD,1,1 Alternating (TREE, EMPTY) for 4 units
B $5EDE,4,4
B $5EE2,1,1 TREE for 6 units
B $5EE3,1,1 EMPTY for 11 units
B $5EE4,1,1 TREE for 1 units
B $5EE5,1,1 EMPTY for 7 units
B $5EE6,1,1 BUSH for 1 units
B $5EE7,1,1 EMPTY for 3 units
B $5EE8,1,1 BUSH for 1 units
B $5EE9,1,1 EMPTY for 3 units
B $5EEA,1,1 TREE for 1 units
B $5EEB,1,1 EMPTY for 3 units
B $5EEC,1,1 TREE for 1 units
B $5EED,1,1 EMPTY for 3 units
B $5EEE,1,1 TREE for 1 units
B $5EEF,1,1 EMPTY for 5 units
B $5EF0,1,1 TREE for 1 units
B $5EF1,1,1 EMPTY for 5 units
B $5EF2,1,1 TREE for 1 units
B $5EF3,1,1 EMPTY for 5 units
B $5EF4,1,1 TREE for 1 units
B $5EF5,1,1 EMPTY for 3 units
B $5EF6,1,1 TREE for 1 units
B $5EF7,1,1 EMPTY for 3 units
B $5EF8,1,1 TREE for 1 units
B $5EF9,1,1 EMPTY for 3 units
B $5EFA,1,1 BUSH for 1 units
B $5EFB,1,1 EMPTY for 1 units
B $5EFC,1,1 BUSH for 1 units
B $5EFD,1,1 EMPTY for 5 units
B $5EFE,1,1 STREET_LAMP for 1 units
B $5EFF,1,1 EMPTY for 3 units
B $5F00,1,1 STREET_LAMP for 1 units
B $5F01,1,1 EMPTY for 3 units
B $5F02,1,1 STREET_LAMP for 1 units
B $5F03,1,1 EMPTY for 3 units
B $5F04,1,1 STREET_LAMP for 1 units
B $5F05,1,1 EMPTY for 3 units
B $5F06,1,1 STREET_LAMP for 1 units
B $5F07,1,1 EMPTY for 3 units
B $5F08,1,1 STREET_LAMP for 1 units
B $5F09,1,1 EMPTY for 3 units
B $5F0A,1,1 STREET_LAMP for 1 units
B $5F0B,1,1 EMPTY for 3 units
B $5F0C,1,1 STREET_LAMP for 1 units
B $5F0D,1,1 EMPTY for 3 units
B $5F0E,1,1 STREET_LAMP for 1 units
B $5F0F,1,1 EMPTY for 3 units
B $5F10,1,1 STREET_LAMP for 1 units
B $5F11,1,1 EMPTY for 1 units
B $5F12,1,1 <Esc> Split
B $5F13,1,1
W $5F14,2,2 [$4851] Left target
W $5F16,2,2 [$60A9] Right target
b $5F18 [Stage 1] Map right object data (start section)
@ $5F18 label=stage1_map_start_rightobjs
B $5F18,1,1 TREE for 1 units
B $5F19,1,1 EMPTY for 3 units
B $5F1A,1,1 TREE for 1 units
B $5F1B,1,1 EMPTY for 3 units
B $5F1C,1,1 TREE for 1 units
B $5F1D,1,1 EMPTY for 1 units
B $5F1E,1,1 TREE for 1 units
B $5F1F,1,1 Alternating (TREE, EMPTY) for 4 units
B $5F20,4,4
B $5F24,1,1 TREE for 10 units
B $5F25,1,1 EMPTY for 3 units
B $5F26,1,1 TREE for 1 units
B $5F27,1,1 EMPTY for 3 units
B $5F28,1,1 TREE for 1 units
B $5F29,1,1 EMPTY for 7 units
B $5F2A,1,1 TREE for 1 units
B $5F2B,1,1 Alternating (TREE, EMPTY) for 4 units
B $5F2C,4,4
B $5F30,1,1 TREE for 4 units
B $5F31,1,1 EMPTY for 7 units
B $5F32,1,1 BUSH for 1 units
B $5F33,1,1 EMPTY for 3 units
B $5F34,1,1 BUSH for 1 units
B $5F35,1,1 EMPTY for 1 units
B $5F36,1,1 TREE for 1 units
B $5F37,1,1 Alternating (TREE, EMPTY) for 8 units
B $5F38,8,8
B $5F40,1,1 BUSH for 4 units
B $5F41,1,1 EMPTY for 1 units
B $5F42,1,1 BUSH for 1 units
B $5F43,1,1 EMPTY for 3 units
B $5F44,1,1 TREE for 1 units
B $5F45,1,1 EMPTY for 3 units
B $5F46,1,1 TREE for 1 units
B $5F47,1,1 EMPTY for 3 units
B $5F48,1,1 TREE for 1 units
B $5F49,1,1 Alternating (TREE, EMPTY) for 6 units
B $5F4A,6,6
B $5F50,1,1 TREE for 8 units
B $5F51,1,1 EMPTY for 5 units
B $5F52,1,1 TREE for 1 units
B $5F53,1,1 EMPTY for 1 units
B $5F54,1,1 TREE for 1 units
B $5F55,1,1 EMPTY for 5 units
B $5F56,1,1 TREE for 1 units
B $5F57,1,1 EMPTY for 5 units
B $5F58,1,1 STREET_LAMP for 1 units
B $5F59,1,1 EMPTY for 3 units
B $5F5A,1,1 STREET_LAMP for 1 units
B $5F5B,1,1 EMPTY for 3 units
B $5F5C,1,1 STREET_LAMP for 1 units
B $5F5D,1,1 EMPTY for 3 units
B $5F5E,1,1 STREET_LAMP for 1 units
B $5F5F,1,1 EMPTY for 3 units
B $5F60,1,1 STREET_LAMP for 1 units
B $5F61,1,1 EMPTY for 3 units
B $5F62,1,1 STREET_LAMP for 1 units
B $5F63,1,1 EMPTY for 3 units
B $5F64,1,1 STREET_LAMP for 1 units
B $5F65,1,1 EMPTY for 3 units
B $5F66,1,1 STREET_LAMP for 1 units
B $5F67,1,1 EMPTY for 3 units
B $5F68,1,1 STREET_LAMP for 1 units
B $5F69,1,1 EMPTY for 3 units
B $5F6A,1,1 STREET_LAMP for 1 units
B $5F6B,1,1 EMPTY for 1 units
B $5F6C,1,1 <Esc> Split
B $5F6D,1,1
W $5F6E,2,2 [$5FF2] Left target
W $5F70,2,2 [$60E3] Right target
b $5F72 [Stage 1] Map curvature data (left section)
@ $5F72 label=stage1_map_left_curvature
B $5F72,1,1 Curve Straight for 51 units
B $5F73,3,3
B $5F76,1,1 Curve Right for 12 units
B $5F77,1,1 Curve Right Hard for 17 units
B $5F78,1,1
B $5F79,1,1 Curve Right Very Hard for 30 units
B $5F7A,1,1
B $5F7B,1,1 Curve Right Hard for 12 units
B $5F7C,1,1 Curve Right for 14 units
B $5F7D,1,1 Curve Straight for 74 units
B $5F7E,4,4
B $5F82,1,1 <Esc> Jump
B $5F83,1,1
W $5F84,2,2 [$6113] Target
b $5F86 [Stage 1] Map height data (left section)
@ $5F86 label=stage1_map_left_height
B $5F86,1,1 Level Road for 13 units
B $5F87,1,1 Going Up 1 for 4 units
B $5F88,1,1 Going Up 3 for 4 units
B $5F89,1,1 Going Up 5 for 6 units
B $5F8A,1,1 Going Up 7 for 11 units
B $5F8B,1,1 Going Up 5 for 2 units
B $5F8C,1,1 Going Up 3 for 3 units
B $5F8D,1,1 Going Up 1 for 2 units
B $5F8E,1,1 Level Road for 97 units
B $5F8F,6,6
B $5F95,1,1 Going Down 1 for 3 units
B $5F96,1,1 Going Down 3 for 4 units
B $5F97,1,1 Going Down 5 for 6 units
B $5F98,1,1 Going Down 7 for 7 units
B $5F99,1,1 Going Down 5 for 7 units
B $5F9A,1,1 Going Down 3 for 5 units
B $5F9B,1,1 Going Down 1 for 3 units
B $5F9C,1,1 Level Road for 33 units
B $5F9D,2,2
B $5F9F,1,1 <Esc> Jump
B $5FA0,1,1
W $5FA1,2,2 [$6129] Target
b $5FA3 [Stage 1] Map lanes data (left section)
@ $5FA3 label=stage1_map_left_lanes
B $5FA3,1,1 4 Lanes              [||||] {00} for 210 units
B $5FA4,1,1
B $5FA5,1,1 <Esc> Jump
B $5FA6,1,1
W $5FA7,2,2 [$6145] Target
b $5FA9 [Stage 1] Map hazards data (left section)
@ $5FA9 label=stage1_map_left_hazards
B $5FA9,1,1 Wait for 10 units
B $5FAA,1,1 Enable Car Spawning
B $5FAB,1,1
B $5FAC,1,1 Wait for 95 units
B $5FAD,1,1 <Esc> Jump
B $5FAE,1,1
W $5FAF,2,2 [$6159] Target
b $5FB1 [Stage 1] Map left object data (left section)
@ $5FB1 label=stage1_map_left_leftobjs
B $5FB1,1,1 Alternating (TREE, EMPTY) for 4 units
B $5FB2,4,4
B $5FB6,1,1 TREE for 5 units
B $5FB7,1,1 EMPTY for 3 units
B $5FB8,1,1 TREE for 1 units
B $5FB9,1,1 EMPTY for 1 units
B $5FBA,1,1 TREE for 1 units
B $5FBB,1,1 Alternating (TREE, EMPTY) for 4 units
B $5FBC,4,4
B $5FC0,1,1 TREE for 4 units
B $5FC1,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5FC2,4,4
B $5FC6,1,1 TELEGRAPH_POLE for 4 units
B $5FC7,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5FC8,4,4
B $5FCC,1,1 TELEGRAPH_POLE for 4 units
B $5FCD,1,1 EMPTY for 3 units
B $5FCE,1,1 TELEGRAPH_POLE for 1 units
B $5FCF,1,1 EMPTY for 3 units
B $5FD0,1,1 TELEGRAPH_POLE for 1 units
B $5FD1,1,1 EMPTY for 3 units
B $5FD2,1,1 TELEGRAPH_POLE for 1 units
B $5FD3,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 8 units
B $5FD4,8,8
B $5FDC,1,1 TELEGRAPH_POLE for 4 units
B $5FDD,1,1 EMPTY for 7 units
B $5FDE,1,1 TELEGRAPH_POLE for 1 units
B $5FDF,1,1 EMPTY for 3 units
B $5FE0,1,1 TELEGRAPH_POLE for 1 units
B $5FE1,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $5FE2,4,4
B $5FE6,1,1 STREET_LAMP for 16 units
B $5FE7,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $5FE8,4,4
B $5FEC,1,1 STREET_LAMP for 4 units
B $5FED,1,1 EMPTY for 2 units
B $5FEE,1,1 <Esc> Jump
B $5FEF,1,1
W $5FF0,2,2 [$615E] Target
b $5FF2 [Stage 1] Map right object data (left section)
@ $5FF2 label=stage1_map_left_rightobjs
B $5FF2,1,1 Alternating (EMPTY, TELEGRAPH_POLE) for 6 units
B $5FF3,7,7
B $5FFA,1,1 EMPTY for 40 units
B $5FFB,1,1 TELEGRAPH_POLE for 1 units
B $5FFC,1,1 EMPTY for 3 units
B $5FFD,1,1 TELEGRAPH_POLE for 1 units
B $5FFE,1,1 EMPTY for 3 units
B $5FFF,1,1 TELEGRAPH_POLE for 1 units
B $6000,1,1 EMPTY for 1 units
B $6001,1,1 TELEGRAPH_POLE for 1 units
B $6002,1,1 EMPTY for 3 units
B $6003,1,1 TELEGRAPH_POLE for 1 units
B $6004,1,1 EMPTY for 3 units
B $6005,1,1 TELEGRAPH_POLE for 1 units
B $6006,1,1 EMPTY for 3 units
B $6007,1,1 TELEGRAPH_POLE for 1 units
B $6008,1,1 Alternating (STREET_LAMP, EMPTY) for 18 units
B $6009,18,8*2,2
B $601B,1,1 STREET_LAMP for 8 units
B $601C,1,1 Alternating (STREET_LAMP, EMPTY) for 6 units
B $601D,6,6
B $6023,1,1 STREET_LAMP for 4 units
B $6024,1,1 <Esc> Jump
B $6025,1,1
W $6026,2,2 [$4A1C] Target
b $6028 [Stage 1] Map curvature data (right section)
@ $6028 label=stage1_map_right_curvature
B $6028,1,1 Curve Straight for 23 units
B $6029,1,1
B $602A,1,1 Curve Left for 17 units
B $602B,1,1
B $602C,1,1 Curve Left Hard for 41 units
B $602D,2,2
B $602F,1,1 Curve Left for 6 units
B $6030,1,1 Curve Straight for 20 units
B $6031,1,1
B $6032,1,1 Curve Right for 7 units
B $6033,1,1 Curve Right Hard for 11 units
B $6034,1,1 Curve Right for 4 units
B $6035,1,1 Curve Left for 4 units
B $6036,1,1 Curve Left Hard for 19 units
B $6037,1,1
B $6038,1,1 Curve Left Very Hard for 15 units
B $6039,1,1 Curve Left Hard for 8 units
B $603A,1,1 Curve Right Hard for 9 units
B $603B,1,1 Curve Right Very Hard for 7 units
B $603C,1,1 Curve Right for 2 units
B $603D,1,1 Curve Straight for 17 units
B $603E,1,1
B $603F,1,1 <Esc> Jump
B $6040,1,1
W $6041,2,2 [$6113] Target
b $6043 [Stage 1] Map height data (right section)
@ $6043 label=stage1_map_right_height
B $6043,1,1 Level Road for 20 units
B $6044,1,1
B $6045,1,1 Going Up 3 for 5 units
B $6046,1,1 Level Road for 1 units
B $6047,1,1 Going Down 3 for 5 units
B $6048,1,1 Level Road for 1 units
B $6049,1,1 Going Up 3 for 5 units
B $604A,1,1 Level Road for 1 units
B $604B,1,1 Going Down 3 for 5 units
B $604C,1,1 Level Road for 1 units
B $604D,1,1 Going Up 3 for 5 units
B $604E,1,1 Level Road for 1 units
B $604F,1,1 Going Down 3 for 5 units
B $6050,1,1 Level Road for 1 units
B $6051,1,1 Going Up 3 for 5 units
B $6052,1,1 Level Road for 1 units
B $6053,1,1 Going Down 3 for 5 units
B $6054,1,1 Level Road for 1 units
B $6055,1,1 Going Up 3 for 5 units
B $6056,1,1 Level Road for 1 units
B $6057,1,1 Going Down 3 for 5 units
B $6058,1,1 Level Road for 1 units
B $6059,1,1 Going Up 3 for 5 units
B $605A,1,1 Level Road for 1 units
B $605B,1,1 Going Down 3 for 5 units
B $605C,1,1 Level Road for 1 units
B $605D,1,1 Going Up 3 for 5 units
B $605E,1,1 Level Road for 1 units
B $605F,1,1 Going Down 3 for 5 units
B $6060,1,1 Level Road for 1 units
B $6061,1,1 Going Up 3 for 5 units
B $6062,1,1 Level Road for 1 units
B $6063,1,1 Going Down 3 for 5 units
B $6064,1,1 Level Road for 1 units
B $6065,1,1 Going Up 3 for 5 units
B $6066,1,1 Level Road for 1 units
B $6067,1,1 Going Down 3 for 5 units
B $6068,1,1 Level Road for 1 units
B $6069,1,1 Going Up 3 for 5 units
B $606A,1,1 Level Road for 1 units
B $606B,1,1 Going Down 3 for 5 units
B $606C,1,1 Level Road for 1 units
B $606D,1,1 Going Up 3 for 5 units
B $606E,1,1 Level Road for 1 units
B $606F,1,1 Going Down 3 for 5 units
B $6070,1,1 Level Road for 1 units
B $6071,1,1 Going Up 3 for 5 units
B $6072,1,1 Level Road for 1 units
B $6073,1,1 Going Down 3 for 5 units
B $6074,1,1 Level Road for 1 units
B $6075,1,1 Going Up 3 for 5 units
B $6076,1,1 Level Road for 1 units
B $6077,1,1 Going Down 3 for 5 units
B $6078,1,1 Level Road for 1 units
B $6079,1,1 Going Up 3 for 5 units
B $607A,1,1 Level Road for 1 units
B $607B,1,1 Going Down 3 for 5 units
B $607C,1,1 Level Road for 1 units
B $607D,1,1 Going Up 3 for 5 units
B $607E,1,1 Level Road for 1 units
B $607F,1,1 Going Down 3 for 5 units
B $6080,1,1 Level Road for 11 units
B $6081,1,1 <Esc> Jump
B $6082,1,1
W $6083,2,2 [$6129] Target
b $6085 [Stage 1] Map lanes data (right section)
@ $6085 label=stage1_map_right_lanes
B $6085,1,1 4 Lanes              [||||] {00} for 20 units
B $6086,1,1
B $6087,1,1 4 Lanes dirt track   [||||] {C1} for 178 units
B $6088,1,1
B $6089,1,1 4 Lanes              [||||] {00} for 12 units
B $608A,1,1
B $608B,1,1 <Esc> Jump
B $608C,1,1
W $608D,2,2 [$6145] Target
b $608F [Stage 1] Map hazards data (right section)
@ $608F label=stage1_map_right_hazards
B $608F,1,1 Wait for 10 units
B $6090,1,1 Start Spawning HAZARD_2 Both Sides
B $6091,1,1
B $6092,1,1 Wait for 1 units
B $6093,1,1 Start Spawning HAZARD_1 Both Sides
B $6094,1,1
B $6095,1,1 Wait for 41 units
B $6096,1,1 Start Spawning HAZARD_2 Both Sides
B $6097,1,1
B $6098,1,1 Wait for 4 units
B $6099,1,1 Start Spawning HAZARD_1 Both Sides
B $609A,1,1
B $609B,1,1 Wait for 42 units
B $609C,1,1 Start Spawning HAZARD_2 Both Sides
B $609D,1,1
B $609E,1,1 Wait for 2 units
B $609F,1,1 Stop Spawning Hazards
B $60A0,1,1
B $60A1,1,1 Wait for 1 units
B $60A2,1,1 Enable Car Spawning
B $60A3,1,1
B $60A4,1,1 Wait for 4 units
B $60A5,1,1 <Esc> Jump
B $60A6,1,1
W $60A7,2,2 [$6159] Target
b $60A9 [Stage 1] Map left object data (right section)
@ $60A9 label=stage1_map_right_leftobjs
B $60A9,1,1 EMPTY for 10 units
B $60AA,1,1 SHORT_POLE for 1 units
B $60AB,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 10 units
B $60AC,10,8,2
B $60B6,1,1 TELEGRAPH_POLE for 8 units
B $60B7,1,1 EMPTY for 5 units
B $60B8,1,1 TELEGRAPH_POLE for 1 units
B $60B9,1,1 EMPTY for 1 units
B $60BA,1,1 TELEGRAPH_POLE for 1 units
B $60BB,1,1 EMPTY for 5 units
B $60BC,1,1 TELEGRAPH_POLE for 1 units
B $60BD,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $60BE,6,6
B $60C4,1,1 TELEGRAPH_POLE for 4 units
B $60C5,1,1 EMPTY for 3 units
B $60C6,1,1 TELEGRAPH_POLE for 1 units
B $60C7,1,1 EMPTY for 1 units
B $60C8,1,1 TELEGRAPH_POLE for 1 units
B $60C9,1,1 EMPTY for 3 units
B $60CA,1,1 TELEGRAPH_POLE for 1 units
B $60CB,1,1 EMPTY for 1 units
B $60CC,1,1 TELEGRAPH_POLE for 1 units
B $60CD,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $60CE,6,6
B $60D4,1,1 TELEGRAPH_POLE for 8 units
B $60D5,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $60D6,4,4
B $60DA,1,1 TELEGRAPH_POLE for 14 units
B $60DB,1,1 EMPTY for 5 units
B $60DC,1,1 STREET_LAMP for 1 units
B $60DD,1,1 EMPTY for 1 units
B $60DE,1,1 STREET_LAMP for 1 units
B $60DF,1,1 <Esc> Jump
B $60E0,1,1
W $60E1,2,2 [$615E] Target
b $60E3 [Stage 1] Map right object data (right section)
@ $60E3 label=stage1_map_right_rightobjs
B $60E3,1,1 STREET_LAMP for 1 units
B $60E4,1,1 EMPTY for 3 units
B $60E5,1,1 STREET_LAMP for 1 units
B $60E6,1,1 EMPTY for 3 units
B $60E7,1,1 STREET_LAMP for 1 units
B $60E8,1,1 EMPTY for 1 units
B $60E9,1,1 SHORT_POLE for 1 units
B $60EA,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $60EB,6,6
B $60F1,1,1 TELEGRAPH_POLE for 12 units
B $60F2,1,1 EMPTY for 9 units
B $60F3,1,1 TELEGRAPH_POLE for 1 units
B $60F4,1,1 EMPTY for 1 units
B $60F5,1,1 TELEGRAPH_POLE for 1 units
B $60F6,1,1 EMPTY for 7 units
B $60F7,1,1 TELEGRAPH_POLE for 1 units
B $60F8,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 18 units
B $60F9,18,8*2,2
B $610B,1,1 TELEGRAPH_POLE for 16 units
B $610C,1,1 EMPTY for 13 units
B $610D,1,1 TELEGRAPH_POLE for 1 units
B $610E,1,1 EMPTY for 8 units
B $610F,1,1 <Esc> Jump
B $6110,1,1
W $6111,2,2 [$4A1C] Target
b $6113 [Stage 1] Map curvature data (tunnel section)
@ $6113 label=stage1_map_tunnel_curvature
B $6113,1,1 Curve Straight for 35 units
B $6114,2,2
B $6116,1,1 Curve Left Hard for 12 units
B $6117,1,1 Curve Right for 1 units
B $6118,1,1 Curve Right Hard for 10 units
B $6119,1,1 Curve Right for 6 units
B $611A,1,1 Curve Straight for 8 units
B $611B,1,1 Curve Left for 16 units
B $611C,1,1
B $611D,1,1 Curve Right for 25 units
B $611E,1,1
B $611F,1,1 Curve Right Hard for 15 units
B $6120,1,1 Curve Right for 26 units
B $6121,1,1
B $6122,1,1 Curve Straight for 36 units
B $6123,2,2
B $6125,1,1 <Esc> Jump
B $6126,1,1
W $6127,2,2 [$4A20] Target
b $6129 [Stage 1] Map height data (tunnel section)
@ $6129 label=stage1_map_tunnel_height
B $6129,1,1 Going Down 5 for 15 units
B $612A,1,1 Going Down 3 for 3 units
B $612B,1,1 Level Road for 4 units
B $612C,1,1 Going Up 7 for 15 units
B $612D,1,1 Going Up 5 for 1 units
B $612E,1,1 Level Road for 28 units
B $612F,1,1
B $6130,1,1 Going Up 3 for 20 units
B $6131,1,1
B $6132,1,1 Going Up 5 for 6 units
B $6133,1,1 Going Up 7 for 8 units
B $6134,1,1 Going Up 5 for 2 units
B $6135,1,1 Going Up 3 for 2 units
B $6136,1,1 Level Road for 1 units
B $6137,1,1 Going Down 1 for 2 units
B $6138,1,1 Going Down 3 for 4 units
B $6139,1,1 Going Down 5 for 4 units
B $613A,1,1 Going Down 7 for 11 units
B $613B,1,1 Going Down 5 for 10 units
B $613C,1,1 Going Down 3 for 11 units
B $613D,1,1 Going Down 1 for 2 units
B $613E,1,1 Level Road for 41 units
B $613F,2,2
B $6141,1,1 <Esc> Jump
B $6142,1,1
W $6143,2,2 [$61A9] Target
b $6145 [Stage 1] Map lanes data (tunnel section)
@ $6145 label=stage1_map_tunnel_lanes
B $6145,1,1 4 Lanes              [||||] {00} for 44 units
B $6146,1,1
B $6147,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6148,1,1
B $6149,1,1 3 Lanes L            [|||]  {81} for 12 units
B $614A,1,1
B $614B,1,1 Tunnel start                {45} for 102 units
B $614C,1,1
B $614D,1,1 Tunnel exit                 {59} for 2 units
B $614E,1,1
B $614F,1,1 3 Lanes L            [|||]  {81} for 18 units
B $6150,1,1
B $6151,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6152,1,1
B $6153,1,1 4 Lanes              [||||] {00} for 8 units
B $6154,1,1
B $6155,1,1 <Esc> Jump
B $6156,1,1
W $6157,2,2 [$4B04] Target
b $6159 [Stage 1] Map hazards data (tunnel section)
@ $6159 label=stage1_map_tunnel_hazards
B $6159,1,1 Wait for 95 units
B $615A,1,1 <Esc> Jump
B $615B,1,1
W $615C,2,2 [$6217] Target
b $615E [Stage 1] Map left object data (tunnel section)
@ $615E label=stage1_map_tunnel_leftobjs
B $615E,1,1 EMPTY for 30 units
B $615F,1,1
B $6160,1,1 TUNNEL_LIGHT for 51 units
B $6161,3,3
B $6164,1,1 EMPTY for 14 units
B $6165,1,1 <Esc> Jump
B $6166,1,1
W $6167,2,2 [$4B3E] Target
b $6169 [Stage 1] Map right object data (tunnel section)
@ $6169 label=stage1_map_tunnel_rightobjs
B $6169,1,1 EMPTY for 30 units
B $616A,1,1
B $616B,1,1 TUNNEL_LIGHT for 51 units
B $616C,3,3
B $616F,1,1 EMPTY for 14 units
B $6170,1,1 <Esc> Jump
B $6171,1,1
W $6172,2,2 [$62B4] Target
b $6174 [Stage 1] Map curvature data (loop section)
@ $6174 label=stage1_map_loop_curvature
B $6174,1,1 Curve Straight for 3 units
B $6175,1,1 Curve Left for 23 units
B $6176,1,1
B $6177,1,1 Curve Right for 20 units
B $6178,1,1
B $6179,1,1 Curve Straight for 9 units
B $617A,1,1 Curve Left for 11 units
B $617B,1,1 Curve Right for 20 units
B $617C,1,1
B $617D,1,1 Curve Right Hard for 11 units
B $617E,1,1 Curve Straight for 1 units
B $617F,1,1 Curve Right Hard for 23 units
B $6180,1,1
B $6181,1,1 Curve Right for 9 units
B $6182,1,1 Curve Left for 9 units
B $6183,1,1 Curve Left Hard for 22 units
B $6184,1,1
B $6185,1,1 Curve Straight for 1 units
B $6186,1,1 Curve Left Hard for 18 units
B $6187,1,1
B $6188,1,1 Curve Left for 12 units
B $6189,1,1 Curve Straight for 17 units
B $618A,1,1
B $618B,1,1 Curve Left Hard for 5 units
B $618C,1,1 Curve Left Very Hard for 2 units
B $618D,1,1 Curve Left Hard for 2 units
B $618E,1,1 Curve Left for 2 units
B $618F,1,1 Curve Right for 2 units
B $6190,1,1 Curve Right Hard for 2 units
B $6191,1,1 Curve Right Very Hard for 10 units
B $6192,1,1 Curve Right Hard for 5 units
B $6193,1,1 Curve Right for 10 units
B $6194,1,1 Curve Straight for 153 units
B $6195,10,8,2
B $619F,1,1 Curve Right for 19 units
B $61A0,1,1
B $61A1,1,1 Curve Right Hard for 12 units
B $61A2,1,1 Curve Right for 6 units
B $61A3,1,1 Curve Left for 5 units
B $61A4,1,1 Curve Straight for 6 units
B $61A5,1,1 <Esc> Loop
B $61A6,1,1
W $61A7,2,2 [$4A20] Target
b $61A9 [Stage 1] Map height data (loop section)
@ $61A9 label=stage1_map_loop_height
B $61A9,1,1 Level Road for 55 units
B $61AA,3,3
B $61AD,1,1 Going Up 3 for 4 units
B $61AE,1,1 Going Up 5 for 10 units
B $61AF,1,1 Going Down 5 for 12 units
B $61B0,1,1 Going Down 3 for 4 units
B $61B1,1,1 Level Road for 51 units
B $61B2,3,3
B $61B5,1,1 Going Up 1 for 4 units
B $61B6,1,1 Going Up 3 for 5 units
B $61B7,1,1 Going Up 5 for 18 units
B $61B8,1,1
B $61B9,1,1 Going Up 7 for 15 units
B $61BA,1,1 Going Down 3 for 1 units
B $61BB,1,1 Going Down 7 for 6 units
B $61BC,1,1 Going Down 5 for 22 units
B $61BD,1,1
B $61BE,1,1 Going Down 3 for 45 units
B $61BF,2,2
B $61C1,1,1 Going Down 1 for 4 units
B $61C2,1,1 Level Road for 3 units
B $61C3,1,1 Going Up 1 for 5 units
B $61C4,1,1 Going Up 3 for 4 units
B $61C5,1,1 Going Up 5 for 1 units
B $61C6,1,1 Going Up 7 for 1 units
B $61C7,1,1 Going Up 5 for 12 units
B $61C8,1,1 Going Up 7 for 2 units
B $61C9,1,1 Going Down 7 for 6 units
B $61CA,1,1 Going Down 5 for 3 units
B $61CB,1,1 Going Down 3 for 2 units
B $61CC,1,1 Going Down 1 for 1 units
B $61CD,1,1 Level Road for 2 units
B $61CE,1,1 Going Up 1 for 1 units
B $61CF,1,1 Going Up 3 for 2 units
B $61D0,1,1 Going Up 5 for 3 units
B $61D1,1,1 Going Up 7 for 5 units
B $61D2,1,1 Going Up 5 for 2 units
B $61D3,1,1 Going Up 3 for 1 units
B $61D4,1,1 Going Up 1 for 1 units
B $61D5,1,1 Level Road for 1 units
B $61D6,1,1 Going Down 1 for 1 units
B $61D7,1,1 Going Down 3 for 2 units
B $61D8,1,1 Going Down 5 for 3 units
B $61D9,1,1 Going Down 3 for 5 units
B $61DA,1,1 Going Down 1 for 2 units
B $61DB,1,1 Level Road for 14 units
B $61DC,1,1 Going Up 1 for 1 units
B $61DD,1,1 Going Up 3 for 1 units
B $61DE,1,1 Going Up 5 for 2 units
B $61DF,1,1 Going Up 3 for 2 units
B $61E0,1,1 Going Up 1 for 1 units
B $61E1,1,1 Going Down 1 for 1 units
B $61E2,1,1 Going Down 3 for 2 units
B $61E3,1,1 Going Down 5 for 2 units
B $61E4,1,1 Going Down 3 for 1 units
B $61E5,1,1 Going Down 1 for 1 units
B $61E6,1,1 Level Road for 10 units
B $61E7,1,1 Going Down 1 for 1 units
B $61E8,1,1 Going Down 3 for 1 units
B $61E9,1,1 Going Down 5 for 2 units
B $61EA,1,1 Going Down 3 for 1 units
B $61EB,1,1 Going Down 1 for 1 units
B $61EC,1,1 Level Road for 1 units
B $61ED,1,1 Going Up 1 for 1 units
B $61EE,1,1 Going Up 3 for 1 units
B $61EF,1,1 Going Up 5 for 2 units
B $61F0,1,1 Going Up 3 for 1 units
B $61F1,1,1 Going Up 1 for 1 units
B $61F2,1,1 Level Road for 67 units
B $61F3,4,4
B $61F7,1,1 Going Down 3 for 2 units
B $61F8,1,1 Level Road for 3 units
B $61F9,1,1 <Esc> Loop
B $61FA,1,1
W $61FB,2,2 [$61A9] Target
b $61FD [Stage 1] Map lanes data (loop section)
@ $61FD label=stage1_map_loop_lanes
B $61FD,1,1 4 Lanes              [||||] {00} for 290 units
B $61FE,3,3
B $6201,1,1 4-3 Narrowing R      [/|||] {8E} for 34 units
B $6202,1,1
B $6203,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $6204,1,1
B $6205,1,1 4 Lanes              [||||] {00} for 30 units
B $6206,1,1
B $6207,1,1 3 Lanes L            [|||]  {81} for 10 units
B $6208,1,1
B $6209,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $620A,1,1
B $620B,1,1 4 Lanes              [||||] {00} for 22 units
B $620C,1,1
B $620D,1,1 4-3 Narrowing R      [/|||] {8E} for 6 units
B $620E,1,1
B $620F,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $6210,1,1
B $6211,1,1 4 Lanes              [||||] {00} for 52 units
B $6212,1,1
B $6213,1,1 <Esc> Loop
B $6214,1,1
W $6215,2,2 [$4B04] Target
b $6217 [Stage 1] Map hazards data (loop section)
@ $6217 label=stage1_map_loop_hazards
B $6217,1,1 Wait for 42 units
B $6218,1,1 Start Spawning HAZARD_2 Left
B $6219,1,1
B $621A,1,1 Wait for 2 units
B $621B,1,1 Stop Spawning Hazards
B $621C,1,1
B $621D,1,1 Wait for 4 units
B $621E,1,1 Start Spawning HAZARD_2 Left
B $621F,1,1
B $6220,1,1 Wait for 2 units
B $6221,1,1 Stop Spawning Hazards
B $6222,1,1
B $6223,1,1 Wait for 27 units
B $6224,1,1 Start Spawning HAZARD_2 Right
B $6225,1,1
B $6226,1,1 Wait for 2 units
B $6227,1,1 Stop Spawning Hazards
B $6228,1,1
B $6229,1,1 Wait for 99 units
B $622A,1,1 Start Spawning HAZARD_2 Right
B $622B,1,1
B $622C,1,1 Wait for 1 units
B $622D,1,1 Stop Spawning Hazards
B $622E,1,1
B $622F,1,1 Wait for 46 units
B $6230,1,1 <Esc> Loop
B $6231,1,1
W $6232,2,2 [$6217] Target
b $6234 [Stage 1] Map left object data (loop section)
@ $6234 label=stage1_map_loop_leftobjs
B $6234,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $6235,4,4
B $6239,1,1 STREET_LAMP for 4 units
B $623A,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 4 units
B $623B,4,4
B $623F,1,1 TURN_SIGN_POINTING_RIGHT for 7 units
B $6240,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $6241,6,6
B $6247,1,1 TELEGRAPH_POLE for 6 units
B $6248,1,1 EMPTY for 3 units
B $6249,1,1 TELEGRAPH_POLE for 1 units
B $624A,1,1 EMPTY for 1 units
B $624B,1,1 TELEGRAPH_POLE for 1 units
B $624C,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 6 units
B $624D,6,6
B $6253,1,1 TURN_SIGN_POINTING_RIGHT for 4 units
B $6254,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 4 units
B $6255,4,4
B $6259,1,1 TURN_SIGN_POINTING_RIGHT for 10 units
B $625A,1,1 EMPTY for 3 units
B $625B,1,1 Alternating (EMPTY, TURN_SIGN_POINTING_LEFT) for 4 units
B $625C,4,4
B $6260,1,1 EMPTY for 4 units
B $6261,1,1 TELEGRAPH_POLE for 1 units
B $6262,1,1 EMPTY for 1 units
B $6263,1,1 TELEGRAPH_POLE for 1 units
B $6264,1,1 EMPTY for 7 units
B $6265,1,1 TURN_SIGN_POINTING_LEFT for 1 units
B $6266,1,1 EMPTY for 1 units
B $6267,1,1 TURN_SIGN_POINTING_LEFT for 1 units
B $6268,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $6269,4,4
B $626D,1,1 STREET_LAMP for 16 units
B $626E,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 4 units
B $626F,4,4
B $6273,1,1 TURN_SIGN_POINTING_RIGHT for 4 units
B $6274,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $6275,4,4
B $6279,1,1 STREET_LAMP for 4 units
B $627A,1,1 EMPTY for 11 units
B $627B,1,1 TREE for 1 units
B $627C,1,1 EMPTY for 3 units
B $627D,1,1 TREE for 1 units
B $627E,1,1 EMPTY for 3 units
B $627F,1,1 Alternating (EMPTY, BUSH) for 4 units
B $6280,4,4
B $6284,1,1 EMPTY for 6 units
B $6285,1,1 TREE for 1 units
B $6286,1,1 EMPTY for 1 units
B $6287,1,1 TREE for 1 units
B $6288,1,1 EMPTY for 5 units
B $6289,1,1 TREE for 1 units
B $628A,1,1 EMPTY for 1 units
B $628B,1,1 TREE for 1 units
B $628C,1,1 Alternating (BUSH, EMPTY) for 4 units
B $628D,4,4
B $6291,1,1 BUSH for 6 units
B $6292,1,1 EMPTY for 3 units
B $6293,1,1 TREE for 1 units
B $6294,1,1 EMPTY for 3 units
B $6295,1,1 TREE for 1 units
B $6296,1,1 EMPTY for 3 units
B $6297,1,1 TREE for 1 units
B $6298,1,1 EMPTY for 1 units
B $6299,1,1 TREE for 1 units
B $629A,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $629B,4,4
B $629F,1,1 STREET_LAMP for 4 units
B $62A0,1,1 EMPTY for 3 units
B $62A1,1,1 STREET_LAMP for 1 units
B $62A2,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 8 units
B $62A3,8,8
B $62AB,1,1 TURN_SIGN_POINTING_RIGHT for 10 units
B $62AC,1,1 EMPTY for 7 units
B $62AD,1,1 STREET_LAMP for 1 units
B $62AE,1,1 EMPTY for 1 units
B $62AF,1,1 STREET_LAMP for 1 units
B $62B0,1,1 <Esc> Loop
B $62B1,1,1
W $62B2,2,2 [$4B3E] Target
b $62B4 [Stage 1] Map right object data (loop section)
@ $62B4 label=stage1_map_loop_rightobjs
B $62B4,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 6 units
B $62B5,6,6
B $62BB,1,1 TURN_SIGN_POINTING_LEFT for 3 units
B $62BC,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $62BD,4,4
B $62C1,1,1 TELEGRAPH_POLE for 4 units
B $62C2,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 8 units
B $62C3,8,8
B $62CB,1,1 TELEGRAPH_POLE for 8 units
B $62CC,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 10 units
B $62CD,10,8,2
B $62D7,1,1 TURN_SIGN_POINTING_RIGHT for 6 units
B $62D8,1,1 EMPTY for 15 units
B $62D9,1,1 TELEGRAPH_POLE for 1 units
B $62DA,1,1 EMPTY for 3 units
B $62DB,1,1 TELEGRAPH_POLE for 1 units
B $62DC,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 6 units
B $62DD,6,6
B $62E3,1,1 TURN_SIGN_POINTING_LEFT for 4 units
B $62E4,1,1 Alternating (STREET_LAMP, EMPTY) for 6 units
B $62E5,6,6
B $62EB,1,1 STREET_LAMP for 8 units
B $62EC,1,1 EMPTY for 3 units
B $62ED,1,1 STREET_LAMP for 1 units
B $62EE,1,1 EMPTY for 3 units
B $62EF,1,1 STREET_LAMP for 1 units
B $62F0,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 6 units
B $62F1,6,6
B $62F7,1,1 TURN_SIGN_POINTING_RIGHT for 10 units
B $62F8,1,1 Alternating (BUSH, EMPTY) for 4 units
B $62F9,5,5
B $62FE,1,1 BUSH for 22 units
B $62FF,1,1 EMPTY for 5 units
B $6300,1,1 BUSH for 1 units
B $6301,1,1 EMPTY for 3 units
B $6302,1,1 BUSH for 1 units
B $6303,1,1 EMPTY for 3 units
B $6304,1,1 TREE for 1 units
B $6305,1,1 EMPTY for 3 units
B $6306,1,1 TREE for 1 units
B $6307,1,1 EMPTY for 5 units
B $6308,1,1 TREE for 1 units
B $6309,1,1 EMPTY for 3 units
B $630A,1,1 TREE for 1 units
B $630B,1,1 EMPTY for 3 units
B $630C,1,1 TREE for 1 units
B $630D,1,1 Alternating (TREE, EMPTY) for 4 units
B $630E,4,4
B $6312,1,1 TREE for 12 units
B $6313,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 8 units
B $6314,8,8
B $631C,1,1 TURN_SIGN_POINTING_RIGHT for 10 units
B $631D,1,1 EMPTY for 3 units
B $631E,1,1 TURN_SIGN_POINTING_RIGHT for 1 units
B $631F,1,1 EMPTY for 1 units
B $6320,1,1 TURN_SIGN_POINTING_RIGHT for 1 units
B $6321,1,1 EMPTY for 5 units
B $6322,1,1 STREET_LAMP for 1 units
B $6323,1,1 EMPTY for 1 units
B $6324,1,1 STREET_LAMP for 1 units
B $6325,1,1 EMPTY for 2 units
B $6326,1,1 <Esc> Loop
B $6327,1,1
W $6328,2,2 [$62B4] Target
b $632A [Stage 1] Graphics definitions and bitmaps
D $632A Five byte definitions (width, flags, height, bitmap), the depth sets that choose between them and the bitmaps themselves. The bitmaps are unmasked.
@ $632A label=traffic_vehicle_1_lods
N $632A Traffic vehicle 1 LOD 1
B $632A,1,1 Width (bytes)
B $632B,1,1 Flags
B $632C,1,1 Height (pixels)
W $632D,2,2 Bitmap
N $632F Traffic vehicle 1 LOD 2
B $632F,1,1 Width (bytes)
B $6330,1,1 Flags
B $6331,1,1 Height (pixels)
W $6332,2,2 Bitmap
N $6334 Traffic vehicle 1 LOD 3
B $6334,1,1 Width (bytes)
B $6335,1,1 Flags
B $6336,1,1 Height (pixels)
W $6337,2,2 Bitmap
N $6339 Traffic vehicle 1 LOD 4
B $6339,1,1 Width (bytes)
B $633A,1,1 Flags
B $633B,1,1 Height (pixels)
W $633C,2,2 Bitmap
N $633E Traffic vehicle 1 LOD 5
B $633E,1,1 Width (bytes)
B $633F,1,1 Flags
B $6340,1,1 Height (pixels)
W $6341,2,2 Bitmap
N $6343 Traffic vehicle 1 LOD 6
B $6343,1,1 Width (bytes)
B $6344,1,1 Flags
B $6345,1,1 Height (pixels)
W $6346,2,2 Bitmap
@ $6348 label=traffic_vehicle_2_lods
N $6348 Traffic vehicle 2 LOD 1
B $6348,1,1 Width (bytes)
B $6349,1,1 Flags
B $634A,1,1 Height (pixels)
W $634B,2,2 Bitmap
N $634D Traffic vehicle 2 LOD 2
B $634D,1,1 Width (bytes)
B $634E,1,1 Flags
B $634F,1,1 Height (pixels)
W $6350,2,2 Bitmap
N $6352 Traffic vehicle 2 LOD 3
B $6352,1,1 Width (bytes)
B $6353,1,1 Flags
B $6354,1,1 Height (pixels)
W $6355,2,2 Bitmap
N $6357 Traffic vehicle 2 LOD 4
B $6357,1,1 Width (bytes)
B $6358,1,1 Flags
B $6359,1,1 Height (pixels)
W $635A,2,2 Bitmap
N $635C Traffic vehicle 2 LOD 5
B $635C,1,1 Width (bytes)
B $635D,1,1 Flags
B $635E,1,1 Height (pixels)
W $635F,2,2 Bitmap
N $6361 Traffic vehicle 2 LOD 6
B $6361,1,1 Width (bytes)
B $6362,1,1 Flags
B $6363,1,1 Height (pixels)
W $6364,2,2 Bitmap
@ $6366 label=perp_s_car_lods
N $6366 Perp's car LOD 1
B $6366,1,1 Width (bytes)
B $6367,1,1 Flags
B $6368,1,1 Height (pixels)
W $6369,2,2 Bitmap
N $636B Perp's car LOD 2
B $636B,1,1 Width (bytes)
B $636C,1,1 Flags
B $636D,1,1 Height (pixels)
W $636E,2,2 Bitmap
N $6370 Perp's car LOD 3
B $6370,1,1 Width (bytes)
B $6371,1,1 Flags
B $6372,1,1 Height (pixels)
W $6373,2,2 Bitmap
N $6375 Perp's car LOD 4
B $6375,1,1 Width (bytes)
B $6376,1,1 Flags
B $6377,1,1 Height (pixels)
W $6378,2,2 Bitmap
N $637A Perp's car LOD 5
B $637A,1,1 Width (bytes)
B $637B,1,1 Flags
B $637C,1,1 Height (pixels)
W $637D,2,2 Bitmap
N $637F Perp's car LOD 6
B $637F,1,1 Width (bytes)
B $6380,1,1 Flags
B $6381,1,1 Height (pixels)
W $6382,2,2 Bitmap
N $6384 Bitmap: Traffic vehicle 1 LOD 1 (24x29)
B $6384,348,12 Bitmap data
N $64E0 Bitmap: Traffic vehicle 1 LOD 2 (16x22)
B $64E0,176,8 Bitmap data
N $6590 Bitmaps: Traffic vehicle 1 LOD 3 (8x10); Traffic vehicle 1 LOD 4 (8x10)
B $6590,40,4 Bitmap data
N $65B8 Bitmaps: Traffic vehicle 1 LOD 5 (6x6); Traffic vehicle 1 LOD 6 (6x6)
B $65B8,18,3 Bitmap data
N $65CA Bitmap: Traffic vehicle 2 LOD 1 (22x38)
B $65CA,418,11 Bitmap data
N $676C Bitmap: Traffic vehicle 2 LOD 2 (16x28)
B $676C,224,8 Bitmap data
N $684C Bitmaps: Traffic vehicle 2 LOD 3 (8x15); Traffic vehicle 2 LOD 4 (8x15)
B $684C,60,4 Bitmap data
N $6888 Bitmaps: Traffic vehicle 2 LOD 5 (6x9); Traffic vehicle 2 LOD 6 (6x9)
B $6888,27,3 Bitmap data
N $68A3 Bitmap: Perp's car LOD 1 (24x31)
B $68A3,372,12 Bitmap data
N $6A17 Bitmap: Perp's car LOD 2 (16x22)
B $6A17,176,8 Bitmap data
N $6AC7 Bitmaps: Perp's car LOD 3 (8x10); Perp's car LOD 4 (8x10)
B $6AC7,40,4 Bitmap data
N $6AEF Bitmaps: Perp's car LOD 5 (6x7); Perp's car LOD 6 (6x7)
B $6AEF,21,3 Bitmap data
@ $6B04 label=turn_sign_pointing_right_depths
W $6B04,2,2 Address of the level of detail table
B $6B06,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6B1A label=turn_sign_pointing_left_depths
W $6B1A,2,2 Address of the level of detail table
B $6B1C,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6B30 label=turn_sign_pointing_right_lods
N $6B30 Turn sign pointing right LOD 1
B $6B30,1,1 Width (bytes)
B $6B31,1,1 Flags
B $6B32,1,1 Height (pixels)
W $6B33,2,2 Bitmap
N $6B35 Turn sign pointing right LOD 2
B $6B35,1,1 Width (bytes)
B $6B36,1,1 Flags
B $6B37,1,1 Height (pixels)
W $6B38,2,2 Bitmap
N $6B3A Turn sign pointing right LOD 3
B $6B3A,1,1 Width (bytes)
B $6B3B,1,1 Flags
B $6B3C,1,1 Height (pixels)
W $6B3D,2,2 Bitmap
N $6B3F Turn sign pointing right LOD 4
B $6B3F,1,1 Width (bytes)
B $6B40,1,1 Flags
B $6B41,1,1 Height (pixels)
W $6B42,2,2 Bitmap
N $6B44 Turn sign pointing right LOD 5
B $6B44,1,1 Width (bytes)
B $6B45,1,1 Flags
B $6B46,1,1 Height (pixels)
W $6B47,2,2 Bitmap
N $6B49 Turn sign pointing right LOD 6
B $6B49,1,1 Width (bytes)
B $6B4A,1,1 Flags
B $6B4B,1,1 Height (pixels)
W $6B4C,2,2 Bitmap
N $6B4E Turn sign pointing right LOD 7
B $6B4E,1,1 Width (bytes)
B $6B4F,1,1 Flags
B $6B50,1,1 Height (pixels)
W $6B51,2,2 Bitmap
N $6B53 Turn sign pointing right LOD 8
B $6B53,1,1 Width (bytes)
B $6B54,1,1 Flags
B $6B55,1,1 Height (pixels)
W $6B56,2,2 Bitmap
N $6B58 Turn sign pointing right LOD 9
B $6B58,1,1 Width (bytes)
B $6B59,1,1 Flags
B $6B5A,1,1 Height (pixels)
W $6B5B,2,2 Bitmap
N $6B5D Turn sign pointing right LOD 10
B $6B5D,1,1 Width (bytes)
B $6B5E,1,1 Flags
B $6B5F,1,1 Height (pixels)
W $6B60,2,2 Bitmap
N $6B62 Bitmaps: Turn sign pointing right LOD 1 (16x40); Turn sign pointing right LOD 6 (16x40)
B $6B62,320,8 Bitmap data
N $6CA2 Bitmaps: Turn sign pointing right LOD 2 (12x30); Turn sign pointing right LOD 7 (12x30)
B $6CA2,180,6 Bitmap data
N $6D56 Bitmaps: Turn sign pointing right LOD 3 (8x20); Turn sign pointing right LOD 8 (8x20)
B $6D56,80,4 Bitmap data
N $6DA6 Bitmaps: Turn sign pointing right LOD 4 (6x15); Turn sign pointing right LOD 9 (6x15)
B $6DA6,45,3 Bitmap data
N $6DD3 Bitmaps: Turn sign pointing right LOD 5 (4x13); Turn sign pointing right LOD 10 (4x13)
B $6DD3,26,2 Bitmap data
@ $6DED label=hittable_hazard_lods
N $6DED Hittable hazard LOD 1
B $6DED,1,1 Width (bytes)
B $6DEE,1,1 Flags
B $6DEF,1,1 Height (pixels)
W $6DF0,2,2 Bitmap
N $6DF2 Hittable hazard LOD 2
B $6DF2,1,1 Width (bytes)
B $6DF3,1,1 Flags
B $6DF4,1,1 Height (pixels)
W $6DF5,2,2 Bitmap
N $6DF7 Hittable hazard LOD 3
B $6DF7,1,1 Width (bytes)
B $6DF8,1,1 Flags
B $6DF9,1,1 Height (pixels)
W $6DFA,2,2 Bitmap
N $6DFC Hittable hazard LOD 4
B $6DFC,1,1 Width (bytes)
B $6DFD,1,1 Flags
B $6DFE,1,1 Height (pixels)
W $6DFF,2,2 Bitmap
N $6E01 Hittable hazard LOD 5
B $6E01,1,1 Width (bytes)
B $6E02,1,1 Flags
B $6E03,1,1 Height (pixels)
W $6E04,2,2 Bitmap
N $6E06 Hittable hazard LOD 6
B $6E06,1,1 Width (bytes)
B $6E07,1,1 Flags
B $6E08,1,1 Height (pixels)
W $6E09,2,2 Bitmap
N $6E0B Bitmap: Hittable hazard LOD 1 (8x15)
B $6E0B,60,4 Bitmap data
N $6E47 Bitmap: Hittable hazard LOD 2 (6x12)
B $6E47,36,3 Bitmap data
N $6E6B Bitmaps: Hittable hazard LOD 3 (4x8); Hittable hazard LOD 4 (4x8)
B $6E6B,16,2 Bitmap data
N $6E7B Bitmaps: Hittable hazard LOD 5 (2x6); Hittable hazard LOD 6 (2x4)
B $6E7B,6,1 Bitmap data
@ $6E81 label=street_lamp
N $6E81 Street lamp: repeated byte counts and depth sets, ended by a count of one
B $6E81,1,1 Count
W $6E82,2,2 Address of a depth set
B $6E84,1,1 Count
W $6E85,2,2 Address of a depth set
B $6E87,1,1 Count
W $6E88,2,2 Address of a depth set
B $6E8A,1,1 End
@ $6E8B label=street_lamp_2
N $6E8B Street lamp: repeated byte counts and depth sets, ended by a count of one
B $6E8B,1,1 Count
W $6E8C,2,2 Address of a depth set
B $6E8E,1,1 Count
W $6E8F,2,2 Address of a depth set
B $6E91,1,1 Count
W $6E92,2,2 Address of a depth set
B $6E94,1,1 End
@ $6E95 label=street_lamp_depths
W $6E95,2,2 Address of the level of detail table
B $6E97,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6EAB label=street_lamp_2_depths
W $6EAB,2,2 Address of the level of detail table
B $6EAD,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6EC1 label=street_lamp_lods
N $6EC1 Street lamp LOD 1
B $6EC1,1,1 Width (bytes)
B $6EC2,1,1 Flags
B $6EC3,1,1 Height (pixels)
W $6EC4,2,2 Bitmap
N $6EC6 Street lamp LOD 2
B $6EC6,1,1 Width (bytes)
B $6EC7,1,1 Flags
B $6EC8,1,1 Height (pixels)
W $6EC9,2,2 Bitmap
N $6ECB Street lamp LOD 3
B $6ECB,1,1 Width (bytes)
B $6ECC,1,1 Flags
B $6ECD,1,1 Height (pixels)
W $6ECE,2,2 Bitmap
N $6ED0 Street lamp LOD 4
B $6ED0,1,1 Width (bytes)
B $6ED1,1,1 Flags
B $6ED2,1,1 Height (pixels)
W $6ED3,2,2 Bitmap
N $6ED5 Street lamp LOD 5
B $6ED5,1,1 Width (bytes)
B $6ED6,1,1 Flags
B $6ED7,1,1 Height (pixels)
W $6ED8,2,2 Bitmap
N $6EDA Street lamp LOD 6
B $6EDA,1,1 Width (bytes)
B $6EDB,1,1 Flags
B $6EDC,1,1 Height (pixels)
W $6EDD,2,2 Bitmap
@ $6EDF label=street_lamp_lods_2
N $6EDF Street lamp LOD 1
B $6EDF,1,1 Width (bytes)
B $6EE0,1,1 Flags
B $6EE1,1,1 Height (pixels)
W $6EE2,2,2 Bitmap
N $6EE4 Street lamp LOD 2
B $6EE4,1,1 Width (bytes)
B $6EE5,1,1 Flags
B $6EE6,1,1 Height (pixels)
W $6EE7,2,2 Bitmap
N $6EE9 Street lamp LOD 3
B $6EE9,1,1 Width (bytes)
B $6EEA,1,1 Flags
B $6EEB,1,1 Height (pixels)
W $6EEC,2,2 Bitmap
N $6EEE Street lamp LOD 4
B $6EEE,1,1 Width (bytes)
B $6EEF,1,1 Flags
B $6EF0,1,1 Height (pixels)
W $6EF1,2,2 Bitmap
N $6EF3 Street lamp LOD 5
B $6EF3,1,1 Width (bytes)
B $6EF4,1,1 Flags
B $6EF5,1,1 Height (pixels)
W $6EF6,2,2 Bitmap
N $6EF8 Street lamp LOD 6
B $6EF8,1,1 Width (bytes)
B $6EF9,1,1 Flags
B $6EFA,1,1 Height (pixels)
W $6EFB,2,2 Bitmap
N $6EFD Bitmap: Street lamp LOD 1 (16x7)
B $6EFD,56,8 Bitmap data
N $6F35 Bitmap: Street lamp LOD 2 (10x5)
B $6F35,25,5 Bitmap data
N $6F4E Bitmap: Street lamp LOD 3 (8x5)
B $6F4E,20,4 Bitmap data
N $6F62 Bitmap: Street lamp LOD 4 (8x5)
B $6F62,20,4 Bitmap data
N $6F76 Bitmap: Street lamp LOD 5 (6x4)
B $6F76,12,3 Bitmap data
N $6F82 Bitmap: Street lamp LOD 6 (4x2)
B $6F82,4,2 Bitmap data
@ $6F86 label=telegraph_pole
N $6F86 Telegraph pole: repeated byte counts and depth sets, ended by a count of one
B $6F86,1,1 Count
W $6F87,2,2 Address of a depth set
B $6F89,1,1 Count
W $6F8A,2,2 Address of a depth set
B $6F8C,1,1 Count
W $6F8D,2,2 Address of a depth set
B $6F8F,1,1 End
@ $6F90 label=telegraph_pole_2
N $6F90 Telegraph pole: repeated byte counts and depth sets, ended by a count of one
B $6F90,1,1 Count
W $6F91,2,2 Address of a depth set
B $6F93,1,1 Count
W $6F94,2,2 Address of a depth set
B $6F96,1,1 Count
W $6F97,2,2 Address of a depth set
B $6F99,1,1 End
@ $6F9A label=telegraph_pole_2_depths
W $6F9A,2,2 Address of the level of detail table
B $6F9C,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6FB0 label=telegraph_pole_depths
W $6FB0,2,2 Address of the level of detail table
B $6FB2,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6FC6 label=telegraph_pole_lods
N $6FC6 Telegraph pole LOD 1
B $6FC6,1,1 Width (bytes)
B $6FC7,1,1 Flags
B $6FC8,1,1 Height (pixels)
W $6FC9,2,2 Bitmap
N $6FCB Telegraph pole LOD 2
B $6FCB,1,1 Width (bytes)
B $6FCC,1,1 Flags
B $6FCD,1,1 Height (pixels)
W $6FCE,2,2 Bitmap
N $6FD0 Telegraph pole LOD 3
B $6FD0,1,1 Width (bytes)
B $6FD1,1,1 Flags
B $6FD2,1,1 Height (pixels)
W $6FD3,2,2 Bitmap
N $6FD5 Telegraph pole LOD 4
B $6FD5,1,1 Width (bytes)
B $6FD6,1,1 Flags
B $6FD7,1,1 Height (pixels)
W $6FD8,2,2 Bitmap
N $6FDA Telegraph pole LOD 5
B $6FDA,1,1 Width (bytes)
B $6FDB,1,1 Flags
B $6FDC,1,1 Height (pixels)
W $6FDD,2,2 Bitmap
N $6FDF Telegraph pole LOD 6
B $6FDF,1,1 Width (bytes)
B $6FE0,1,1 Flags
B $6FE1,1,1 Height (pixels)
W $6FE2,2,2 Bitmap
N $6FE4 Bitmap: Telegraph pole LOD 1 (12x16)
B $6FE4,96,6 Bitmap data
N $7044 Bitmap: Telegraph pole LOD 2 (10x12)
B $7044,60,5 Bitmap data
N $7080 Bitmap: Telegraph pole LOD 3 (6x8)
B $7080,24,3 Bitmap data
N $7098 Bitmap: Telegraph pole LOD 4 (4x5)
B $7098,10,2 Bitmap data
N $70A2 Bitmap: Telegraph pole LOD 5 (4x3)
B $70A2,6,2 Bitmap data
N $70A8 Not yet identified
N $70AC Bitmap: Telegraph pole LOD 6 (4x3)
B $70AC,6,2 Bitmap data
@ $70B2 label=tree
N $70B2 Tree: repeated byte counts and depth sets, ended by a count of one
B $70B2,1,1 Count
W $70B3,2,2 Address of a depth set
B $70B5,1,1 Count
W $70B6,2,2 Address of a depth set
B $70B8,1,1 Count
W $70B9,2,2 Address of a depth set
B $70BB,1,1 Count
W $70BC,2,2 Address of a depth set
B $70BE,1,1 Count
W $70BF,2,2 Address of a depth set
B $70C1,1,1 End
@ $70C2 label=bush
N $70C2 Bush: repeated byte counts and depth sets, ended by a count of one
B $70C2,1,1 Count
W $70C3,2,2 Address of a depth set
B $70C5,1,1 Count
W $70C6,2,2 Address of a depth set
B $70C8,1,1 Count
W $70C9,2,2 Address of a depth set
B $70CB,1,1 End
@ $70CC label=tree_depths
W $70CC,2,2 Address of the level of detail table
B $70CE,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $70E2 label=tree_depths_2
W $70E2,2,2 Address of the level of detail table
B $70E4,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $70F8 label=tree_depths_3
W $70F8,2,2 Address of the level of detail table
B $70FA,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $710E label=tree_depths_4
W $710E,2,2 Address of the level of detail table
B $7110,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7124 label=tree_depths_5
W $7124,2,2 Address of the level of detail table
B $7126,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $713A label=tree_lods
N $713A Tree LOD 1
B $713A,1,1 Width (bytes)
B $713B,1,1 Flags
B $713C,1,1 Height (pixels)
W $713D,2,2 Bitmap
N $713F Tree LOD 2
B $713F,1,1 Width (bytes)
B $7140,1,1 Flags
B $7141,1,1 Height (pixels)
W $7142,2,2 Bitmap
N $7144 Tree LOD 3
B $7144,1,1 Width (bytes)
B $7145,1,1 Flags
B $7146,1,1 Height (pixels)
W $7147,2,2 Bitmap
N $7149 Tree LOD 4
B $7149,1,1 Width (bytes)
B $714A,1,1 Flags
B $714B,1,1 Height (pixels)
W $714C,2,2 Bitmap
N $714E Tree LOD 5
B $714E,1,1 Width (bytes)
B $714F,1,1 Flags
B $7150,1,1 Height (pixels)
W $7151,2,2 Bitmap
N $7153 Tree LOD 6
B $7153,1,1 Width (bytes)
B $7154,1,1 Flags
B $7155,1,1 Height (pixels)
W $7156,2,2 Bitmap
N $7158 Tree LOD 7
B $7158,1,1 Width (bytes)
B $7159,1,1 Flags
B $715A,1,1 Height (pixels)
W $715B,2,2 Bitmap
N $715D Tree LOD 8
B $715D,1,1 Width (bytes)
B $715E,1,1 Flags
B $715F,1,1 Height (pixels)
W $7160,2,2 Bitmap
N $7162 Tree LOD 9
B $7162,1,1 Width (bytes)
B $7163,1,1 Flags
B $7164,1,1 Height (pixels)
W $7165,2,2 Bitmap
N $7167 Tree LOD 10
B $7167,1,1 Width (bytes)
B $7168,1,1 Flags
B $7169,1,1 Height (pixels)
W $716A,2,2 Bitmap
N $716C Tree LOD 11
B $716C,1,1 Width (bytes)
B $716D,1,1 Flags
B $716E,1,1 Height (pixels)
W $716F,2,2 Bitmap
N $7171 Tree LOD 12
B $7171,1,1 Width (bytes)
B $7172,1,1 Flags
B $7173,1,1 Height (pixels)
W $7174,2,2 Bitmap
N $7176 Tree LOD 13
B $7176,1,1 Width (bytes)
B $7177,1,1 Flags
B $7178,1,1 Height (pixels)
W $7179,2,2 Bitmap
N $717B Tree LOD 14
B $717B,1,1 Width (bytes)
B $717C,1,1 Flags
B $717D,1,1 Height (pixels)
W $717E,2,2 Bitmap
N $7180 Tree LOD 15
B $7180,1,1 Width (bytes)
B $7181,1,1 Flags
B $7182,1,1 Height (pixels)
W $7183,2,2 Bitmap
N $7185 Tree LOD 16
B $7185,1,1 Width (bytes)
B $7186,1,1 Flags
B $7187,1,1 Height (pixels)
W $7188,2,2 Bitmap
N $718A Tree LOD 17
B $718A,1,1 Width (bytes)
B $718B,1,1 Flags
B $718C,1,1 Height (pixels)
W $718D,2,2 Bitmap
N $718F Tree LOD 18
B $718F,1,1 Width (bytes)
B $7190,1,1 Flags
B $7191,1,1 Height (pixels)
W $7192,2,2 Bitmap
N $7194 Tree LOD 19
B $7194,1,1 Width (bytes)
B $7195,1,1 Flags
B $7196,1,1 Height (pixels)
W $7197,2,2 Bitmap
N $7199 Tree LOD 20
B $7199,1,1 Width (bytes)
B $719A,1,1 Flags
B $719B,1,1 Height (pixels)
W $719C,2,2 Bitmap
N $719E Tree LOD 21
B $719E,1,1 Width (bytes)
B $719F,1,1 Flags
B $71A0,1,1 Height (pixels)
W $71A1,2,2 Bitmap
N $71A3 Tree LOD 22
B $71A3,1,1 Width (bytes)
B $71A4,1,1 Flags
B $71A5,1,1 Height (pixels)
W $71A6,2,2 Bitmap
N $71A8 Tree LOD 23
B $71A8,1,1 Width (bytes)
B $71A9,1,1 Flags
B $71AA,1,1 Height (pixels)
W $71AB,2,2 Bitmap
N $71AD Tree LOD 24
B $71AD,1,1 Width (bytes)
B $71AE,1,1 Flags
B $71AF,1,1 Height (pixels)
W $71B0,2,2 Bitmap
N $71B2 Tree LOD 25
B $71B2,1,1 Width (bytes)
B $71B3,1,1 Flags
B $71B4,1,1 Height (pixels)
W $71B5,2,2 Bitmap
N $71B7 Tree LOD 26
B $71B7,1,1 Width (bytes)
B $71B8,1,1 Flags
B $71B9,1,1 Height (pixels)
W $71BA,2,2 Bitmap
N $71BC Tree LOD 27
B $71BC,1,1 Width (bytes)
B $71BD,1,1 Flags
B $71BE,1,1 Height (pixels)
W $71BF,2,2 Bitmap
N $71C1 Tree LOD 28
B $71C1,1,1 Width (bytes)
B $71C2,1,1 Flags
B $71C3,1,1 Height (pixels)
W $71C4,2,2 Bitmap
N $71C6 Tree LOD 29
B $71C6,1,1 Width (bytes)
B $71C7,1,1 Flags
B $71C8,1,1 Height (pixels)
W $71C9,2,2 Bitmap
N $71CB Tree LOD 30
B $71CB,1,1 Width (bytes)
B $71CC,1,1 Flags
B $71CD,1,1 Height (pixels)
W $71CE,2,2 Bitmap
N $71D0 Bitmap: Tree LOD 1 (32x5)
B $71D0,80,16 Bitmap data
N $7220 Bitmap: Tree LOD 2 (8x4)
B $7220,16,4 Bitmap data
N $7230 Bitmap: Tree LOD 3 (28x3)
B $7230,42,14 Bitmap data
N $725A Bitmap: Tree LOD 4 (32x16)
B $725A,256,16 Bitmap data
N $735A Bitmap: Tree LOD 5 (28x12)
B $735A,168,14 Bitmap data
N $7402 Bitmap: Tree LOD 6 (24x3)
B $7402,36,12 Bitmap data
N $7426 Bitmap: Tree LOD 7 (6x2)
B $7426,6,3 Bitmap data
N $742C Bitmap: Tree LOD 8 (22x2)
B $742C,22,11 Bitmap data
N $7442 Bitmap: Tree LOD 9 (24x12)
B $7442,144,12 Bitmap data
N $74D2 Bitmap: Tree LOD 10 (20x8)
B $74D2,80,10 Bitmap data
N $7522 Bitmap: Tree LOD 11 (16x2)
B $7522,16,8 Bitmap data
N $7532 Bitmap: Tree LOD 12 (4x2)
B $7532,4,2 Bitmap data
N $7536 Bitmap: Tree LOD 13 (12x2)
B $7536,12,6 Bitmap data
N $7542 Bitmap: Tree LOD 14 (20x8)
B $7542,80,10 Bitmap data
N $7592 Bitmap: Tree LOD 15 (16x8)
B $7592,64,8 Bitmap data
N $75D2 Bitmap: Tree LOD 16 (12x2)
B $75D2,12,6 Bitmap data
N $75DE Bitmap: Tree LOD 17 (4x2)
B $75DE,4,2 Bitmap data
N $75E2 Bitmap: Tree LOD 18 (12x2)
B $75E2,12,6 Bitmap data
N $75EE Bitmap: Tree LOD 19 (14x4)
B $75EE,28,7 Bitmap data
N $760A Bitmap: Tree LOD 20 (12x2)
B $760A,12,6 Bitmap data
N $7616 Bitmap: Tree LOD 21 (12x1)
B $7616,6,6 Bitmap data
N $761C Bitmap: Tree LOD 22 (4x2)
B $761C,4,2 Bitmap data
N $7620 Bitmap: Tree LOD 23 (8x1)
B $7620,4,4 Bitmap data
N $7624 Bitmap: Tree LOD 24 (12x2)
B $7624,12,6 Bitmap data
N $7630 Bitmap: Tree LOD 25 (8x2)
B $7630,8,4 Bitmap data
N $7638 Bitmap: Tree LOD 26 (8x1)
B $7638,4,4 Bitmap data
N $763C Bitmap: Tree LOD 27 (4x2)
B $763C,4,2 Bitmap data
N $7640 Bitmap: Tree LOD 28 (8x1)
B $7640,4,4 Bitmap data
N $7644 Bitmap: Tree LOD 29 (8x2)
B $7644,8,4 Bitmap data
N $764C Bitmap: Tree LOD 30 (8x1)
B $764C,4,4 Bitmap data
N $7650 Not yet identified
s $7967 [Stage 1] Unused
s $79AB Unused
g $7A00 Road drawing buffers
D $7A00 Workspace for the edges of the road, a page at a time, as at $E800 in the Spectrum version.
@ $7A00 label=road_buffers
S $7A00,256,256
S $7B00,256,256
S $7C00,256,256
S $7D00,256,256
S $7E00,256,256
s $7F00 Workspace and stack
D $7F00 The 64K game also runs its disc loader from here. See #R$0C52.
b $8000 Screen buffer 1: screen lines 0, 8, 16...
B $8000,512,64 Scoreboard panel
S $8200,1024,1024 Playfield
b $8600 Pixel swapping table
D $8600 Swaps the two Mode 0 pixels in a byte. Used to draw flipped sprites. Built by #R$BA79.
@ $8600 label=flip_table
B $8600,256,16
b $8700 Mask table
D $8700 Gives the mask for a byte of two Mode 0 pixels where ink zero is transparent. Built by #R$BA79.
@ $8700 label=mask_table
B $8700,256,16
b $8800 Screen buffer 1: screen lines 1, 9, 17...
B $8800,512,64 Scoreboard panel
S $8A00,1024,1024 Playfield
g $8E00 Road geometry workspace
D $8E00 Holds what the Spectrum version has at $E300.
@ $8E00 label=height_table
B $8E00,32,8 Height table
@ $8E20 label=curvature_table
B $8E20,22,8 Curvature table
@ $8E36 label=clamped_heights
B $8E36,21,8 Clamped heights
@ $8E4B label=horizon_values
B $8E4B,1,1 Horizon value
@ $8E4C label=object_positions
B $8E4C,21,8 Object positions
b $8E61 Graphics: hero car straight
N $8E61 Bitmap: Hero car straight (24x29)
B $8E61,348,12 Bitmap data
b $8FBD Turbo icons
D $8FBD Drawn by #R$216B.
@ $8FBD label=turbo_icons
b $9000 Screen buffer 1: screen lines 2, 10, 18...
B $9000,512,64 Scoreboard panel
S $9200,1024,1024 Playfield
b $9600 Graphics: hero car turn and others
N $9600 Bitmap: Hero car turn (24x29)
B $9600,348,12 Bitmap data
N $975C Bitmap: Car adornment LOD 3 (12x20)
B $975C,120,6 Bitmap data
N $97D4 Bitmap: Smoke LOD 2 (8x11)
B $97D4,44,4 Bitmap data
b $9800 Screen buffer 1: screen lines 3, 11, 19...
B $9800,512,64 Scoreboard panel
S $9A00,1024,1024 Playfield
b $9E00 Graphics: hero car turn hard and others
N $9E00 Bitmap: Hero car turn hard (26x29)
B $9E00,377,13 Bitmap data
N $9F79 Bitmap: Turbo smoke LOD 2 (16x15)
B $9F79,120,8 Bitmap data
N $9FF1 Bitmap: Car adornment LOD 1 (4x6)
B $9FF1,12,2 Bitmap data
N $9FFD Bitmap: Smoke LOD 6 (2x3)
B $9FFD,3,1 Bitmap data
b $A000 Screen buffer 1: screen lines 4, 12, 20...
B $A000,512,64 Scoreboard panel
S $A200,1024,1024 Playfield
b $A600 Graphics: hero car up and others
N $A600 Bitmap: Hero car up (24x30)
B $A600,360,12 Bitmap data
N $A768 Bitmap: Tunnel light LOD 1 (8x14)
B $A768,56,4 Bitmap data
N $A7A0 Bitmap: Tunnel light LOD 2 (6x11)
B $A7A0,33,3 Bitmap data
N $A7C1 Bitmaps: Tunnel light LOD 3 (4x8); Tunnel light LOD 4 (4x8)
B $A7C1,16,2 Bitmap data
N $A7D1 Bitmaps: Tunnel light LOD 5 (4x6); Tunnel light LOD 6 (4x6)
B $A7D1,12,2 Bitmap data
N $A7DD Bitmaps: Fire 1 LOD 2 (8x8); Fire 2 LOD 2 (8x8)
B $A7DD,8,4 Bitmap data
N $A7E5 Bitmaps: Fire 3 LOD 2 (8x6); Fire 4 LOD 2 (8x6)
B $A7E5,12,4 Bitmap data
N $A7F1 Bitmaps: Fire 5 LOD 2 (8x3); Fire 6 LOD 2 (8x3)
B $A7F1,12,4 Bitmap data
s $A7FD Unused
b $A800 Screen buffer 1: screen lines 5, 13, 21...
B $A800,512,64 Scoreboard panel
S $AA00,1024,1024 Playfield
b $AE00 Graphics: hero car up turn and others
N $AE00 Bitmap: Hero car up turn (24x30)
B $AE00,360,12 Bitmap data
N $AF68 Bitmap: Barrier LOD 3 (12x15)
B $AF68,90,6 Bitmap data
N $AFC2 Bitmaps: Barrier LOD 4 (8x10); Barrier LOD 5 (8x10)
B $AFC2,40,4 Bitmap data
N $AFEA Bitmap: Barrier LOD 6 (6x6)
B $AFEA,18,3 Bitmap data
s $AFFC Unused
b $B000 Screen buffer 1: screen lines 6, 14, 22...
B $B000,512,64 Scoreboard panel
S $B200,1024,1024 Playfield
b $B600 Graphics: hero car up turn hard and others
N $B600 Bitmap: Hero car up turn hard (26x30)
B $B600,390,13 Bitmap data
N $B786 Bitmap: Turbo smoke LOD 1 (16x15)
B $B786,120,8 Bitmap data
s $B7FE Unused
s $B800 Screen buffer 1: screen lines 7, 15, 23...
B $B800,512,64 Scoreboard panel
c $BA00 Start-up
D $BA00 Works out whether the machine has 128K then runs the matching command list, which loads the stages and speech. This release never runs it: its loader does the same job then jumps to #R$BA79. The routines called at $0056 and $0C5B are no longer there. The code lies in the first screen buffer so is lost when the game starts.
@ $BA00 label=startup
@ $BA25 label=startup_next
N $BA25 Run the next start-up command.
C $BA25,4 Load screen address into #REGde
@ $BA2B label=startup_load
N $BA2B Start-up command: load a file.
@ $BA3C label=startup_bank
N $BA3C Start-up command: select a RAM bank.
b $BA45 Start-up command lists
D $BA45 Each command is a routine address followed by its two or four bytes of operands. This list is for 128K machines.
@ $BA45 label=startup_commands_128k
W $BA45,2,2 Select RAM bank
B $BA47,2,2 Gate Array bank selector
W $BA49,2,2 Load a file
W $BA4B,2,2 Destination
B $BA4D,2,2 File numbers and bank table entry
W $BA4F,2,2 Select RAM bank
B $BA51,2,2 Gate Array bank selector
W $BA53,2,2 Load a file
W $BA55,2,2 Destination
B $BA57,2,2 File numbers and bank table entry
W $BA59,2,2 Select RAM bank
B $BA5B,2,2 Gate Array bank selector
W $BA5D,2,2 Load a file
W $BA5F,2,2 Destination
B $BA61,2,2 File numbers and bank table entry
W $BA63,2,2 Select RAM bank
B $BA65,2,2 Gate Array bank selector
W $BA67,2,2 Load a file
W $BA69,2,2 Destination
B $BA6B,2,2 File numbers and bank table entry
W $BA6D,2,2 Select RAM bank
B $BA6F,2,2 Gate Array bank selector
@ $BA71 label=startup_commands_64k
N $BA71 This list is for 64K machines.
W $BA71,2,2 Load a file (routine missing from this release)
W $BA73,2,2 Destination
B $BA75,2,2 File numbers
W $BA77,2,2 Finish at #R$BA79
c $BA79 Set up the machine for the game
D $BA79 Draws the panel, moves tables into the gaps between screen lines, builds the flip and mask tables and copies the finished screen to the other buffer.
@ $BA79 label=startup_init
C $BAB4,4 DE = wordat(HL); HL += 2 -- Destination pointer
C $BAB8,4 BC = wordat(HL); HL += 2 -- Count
C $BABC,1 Exchange top of stack and HL. HL is now source pointer
C $BABD,2 Copy
b $BB00 Start-up palette
D $BB00 Sixteen Gate Array colour bytes.
@ $BB00 label=startup_palette
B $BB00,16,8
c $BB10 Set up the display and enter the game
D $BB10 Programs the CRTC, sets the palette and a black border then jumps to #R$0300.
@ $BB10 label=startup_display
C $BB10,99
c $BB73 Copy a 16 byte wide strip of the panel to the screen
D $BB73 Used by the routine at #R$BA79.
@ $BB73 label=startup_copy_strip
b $BB91 Start-up relocation table
D $BB91 Tables and graphics are packed end to end from $8000. Each record moves the next block of them into a gap between screen lines.
@ $BB91 label=relocations
W $BB91,2,2 Destination
W $BB93,2,2 Length
W $BB95,2,2 Destination
W $BB97,2,2 Length
W $BB99,2,2 Destination
W $BB9B,2,2 Length
W $BB9D,2,2 Destination
W $BB9F,2,2 Length
W $BBA1,2,2 Destination
W $BBA3,2,2 Length
W $BBA5,2,2 Destination
W $BBA7,2,2 Length
W $BBA9,2,2 Destination
W $BBAB,2,2 Length
W $BBAD,2,2 Destination
W $BBAF,2,2 Length
W $BBB1,2,2 Destination
W $BBB3,2,2 Length
W $BBB5,2,2 Destination
W $BBB7,2,2 Length
W $BBB9,2,2 Destination
W $BBBB,2,2 Length
W $BBBD,2,2 Destination
W $BBBF,2,2 Length
W $BBC1,2,2 Destination
W $BBC3,2,2 Length
W $BBC5,2,2 Destination
W $BBC7,2,2 Length
W $BBC9,2,2 Destination
W $BBCB,2,2 Length
B $BBCD,3,3
s $BBD0 Screen buffer 1 (continued)
S $BBD0,560,560
b $BE00 Graphics: hero car down and others
N $BE00 Bitmap: Hero car down (24x27)
B $BE00,324,12 Bitmap data
N $BF44 Bitmap: Hero car shadow (26x13)
B $BF44,169,13 Bitmap data
s $BFED Unused
b $C000 Screen buffer 2: screen lines 0, 8, 16...
B $C000,512,64 Scoreboard panel
S $C200,1024,1024 Playfield
b $C600 Graphics: hero car down turn and others
N $C600 Bitmap: Hero car down turn (24x27)
B $C600,324,12 Bitmap data
N $C744 Bitmap: Hero car shadow turn (26x13)
B $C744,169,13 Bitmap data
N $C7ED Bitmap: Smoke LOD 5 (4x5)
B $C7ED,10,2 Bitmap data
N $C7F7 Bitmaps: Fire 1 LOD 3 (4x4); Fire 2 LOD 3 (4x4)
B $C7F7,2,2 Bitmap data
N $C7F9 Bitmaps: Fire 1 LOD 4 (4x3); Fire 2 LOD 4 (4x3); Fire 3 LOD 3 (4x3); Fire 4 LOD 3 (4x3)
B $C7F9,2,2 Bitmap data
N $C7FB Bitmaps: Fire 1 LOD 5 (4x2); Fire 2 LOD 5 (4x2); Fire 3 LOD 4 (4x2); Fire 4 LOD 4 (4x2); Fire 5 LOD 3 (4x2); Fire 5 LOD 4 (4x2); Fire 6 LOD 3 (4x2); Fire 6 LOD 4 (4x2)
B $C7FB,2,2 Bitmap data
N $C7FD Bitmaps: Fire 1 LOD 6 (4x1); Fire 2 LOD 6 (4x1); Fire 3 LOD 5 (4x1); Fire 3 LOD 6 (4x1); Fire 4 LOD 5 (4x1); Fire 4 LOD 6 (4x1); Fire 5 LOD 5 (4x1); Fire 5 LOD 6 (4x1); Fire 6 LOD 5 (4x1); Fire 6 LOD 6 (4x1)
B $C7FD,2,2 Bitmap data
s $C7FF Unused
b $C800 Screen buffer 2: screen lines 1, 9, 17...
B $C800,512,64 Scoreboard panel
S $CA00,1024,1024 Playfield
b $CE00 Graphics: hero car down turn hard and others
N $CE00 Bitmap: Hero car down turn hard (26x27)
B $CE00,351,13 Bitmap data
N $CF5F Bitmap: Car adornment LOD 2 (12x17)
B $CF5F,102,6 Bitmap data
N $CFC5 Bitmap: Car adornment LOD 4 (4x4)
B $CFC5,8,2 Bitmap data
N $CFCD Bitmap: Car adornment LOD 5 (6x8)
B $CFCD,24,3 Bitmap data
N $CFE5 Bitmap: Car adornment LOD 6 (4x11)
B $CFE5,22,2 Bitmap data
s $CFFB Unused
b $D000 Screen buffer 2: screen lines 2, 10, 18...
B $D000,512,64 Scoreboard panel
S $D200,1024,1024 Playfield
b $D600 Nancy's portrait
@ $D600 label=portrait_1
B $D600,320,8
b $D740 Graphics: fire 1 and others
N $D740 Bitmaps: Fire 1 LOD 1 (12x16); Fire 2 LOD 1 (12x16)
B $D740,30,6 Bitmap data
N $D75E Bitmaps: Fire 3 LOD 1 (12x11); Fire 4 LOD 1 (12x11)
B $D75E,30,6 Bitmap data
N $D77C Bitmaps: Fire 5 LOD 1 (12x6); Fire 6 LOD 1 (12x6)
B $D77C,36,6 Bitmap data
b $D7A0 Road markings
D $D7A0 Alternating mask and bitmap bytes for the edges and lanes of the road.
@ $D7A0 label=road_markings
B $D7A0,96,8
b $D800 Screen buffer 2: screen lines 3, 11, 19...
B $D800,512,64 Scoreboard panel
S $DA00,1024,1024 Playfield
b $DE00 Portrait
@ $DE00 label=portrait_2
B $DE00,320,8
b $DF40 Graphics: hero car shadow turn hard and others
N $DF40 Bitmap: Hero car shadow turn hard (26x13)
B $DF40,169,13 Bitmap data
N $DFE9 Bitmap: Smoke LOD 4 (6x7)
B $DFE9,21,3 Bitmap data
s $DFFE Unused
b $E000 Screen buffer 2: screen lines 4, 12, 20...
B $E000,512,64 Scoreboard panel
S $E200,1024,1024 Playfield
b $E600 LED font
D $E600 Used by the scoreboard.
@ $E600 label=ledfont
B $E600,224,2
b $E6E0 Pre-game screen graphic
D $E6E0 Drawn by #R$05E9.
@ $E6E0 label=pregame_graphic
b $E740 Graphics: floating arrow and others
N $E740 Bitmaps: Floating arrow (left) LOD 1 (12x20); Floating arrow (right) LOD 1 (12x20)
B $E740,120,6 Bitmap data
N $E7B8 Bitmap: Smoke LOD 1 (8x13)
B $E7B8,52,4 Bitmap data
s $E7EC Unused
b $E800 Screen buffer 2: screen lines 5, 13, 21...
B $E800,512,64 Scoreboard panel
S $EA00,1024,1024 Playfield
b $EE00 Horizontal perspective scaling table
D $EE00 Eight rows of 22 bytes, one row per speed band.
@ $EE00 label=persp_x_scale_right
B $EE00,176,22
b $EEB0 Horizontal perspective delta table
D $EEB0 Eight rows of 22 bytes, one row per speed band.
@ $EEB0 label=persp_x_delta_left
B $EEB0,176,22
b $EF60 Graphics: barrier
N $EF60 Bitmaps: Barrier LOD 1 (16x20); Barrier LOD 2 (16x20)
B $EF60,160,8 Bitmap data
b $F000 Screen buffer 2: screen lines 6, 14, 22...
B $F000,512,64 Scoreboard panel
S $F200,1024,1024 Playfield
b $F600 Outward bend table
D $F600 Thirty-two words used for forking roads. The counterpart of $E500 in the Spectrum version.
@ $F600 label=outward_bend_table
W $F600,64,8
b $F640 Inward bend table
D $F640 Ninety-six words used for regular roads.
@ $F640 label=inward_bend_table
W $F640,192,8
g $F700 Road buffer
D $F700 A page of map data in the course of being drawn.
@ $F700 label=road_buffer
S $F700,256,256
b $F800 Screen buffer 2: screen lines 7, 15, 23...
B $F800,512,64 Scoreboard panel
S $FA00,1024,1024 Playfield
b $FE00 Vertical perspective scaling table
D $FE00 Eight rows of 22 bytes, one row per speed band.
@ $FE00 label=persp_y_scale
B $FE00,176,22
b $FEB0 Transition animation masks
D $FEB0 Used by #R$12CF by way of #R$5308.
@ $FEB0 label=transition_masks
B $FEB0,304,8
b $FFE0 Graphics: smoke
N $FFE0 Bitmap: Smoke LOD 3 (6x9)
B $FFE0,27,3 Bitmap data
s $FFFB Unused
