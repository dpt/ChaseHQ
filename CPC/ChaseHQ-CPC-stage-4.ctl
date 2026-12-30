> $59AB ; ChaseHQ-CPC-stage-4.ctl
> $59AB ; This is a SkoolKit control file that disassembles the data for stage 4 of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $59AB ;
> $59AB ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $59AB ;
b $59AB [Stage 4] Horizon graphic
D $59AB Twenty-four rows of 22 bytes.
@ $59AB label=bitmap_horizon
@ $59AB start
@ $59AB org
@ $59AB remote=main:$25D4,$25D9
@ $59AB remote=main:$26B5,$26BA
B $59AB,528,22
b $5BBB [Stage 4] Road and scenery colours
D $5BBB Copied into the road drawing code by #R$4895@main.
@ $5BBB label=road_colours
B $5BBB,6,6 Normal
B $5BC1,6,6 Dirt track
B $5BC7,3,3 Alternate
b $5BCA [Stage 4] Per-stage data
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
b $5BF0 [Stage 4] Per-stage difficulty settings
@ $5BF0 label=car_spawn_delay
B $5BF0,1,1 Delay between spawning cars
@ $5BF1 label=perp_lane_change_base
B $5BF1,1,1 Base value for how often the perp changes lane
@ $5BF2 label=perp_approach_base
B $5BF2,1,1 Base value for the perp's approach
b $5BF3 [Stage 4] Per-stage setup data
D $5BF3 The map pointers all point a byte earlier than the real data's start.
@ $5BF3 label=stage_set_up_data
W $5BF3,2,2 Road position
W $5BF5,2,2 Curvature
W $5BF7,2,2 Height
W $5BF9,2,2 Lanes
W $5BFB,2,2 Right objects
W $5BFD,2,2 Left objects
W $5BFF,2,2 Hazards
b $5C01 [Stage 4] Per-stage attract mode data
D $5C01 The map pointers all point a byte earlier than the real data's start.
@ $5C01 label=attract_data
W $5C01,2,2 Road position
W $5C03,2,2 Curvature
W $5C05,2,2 Height
W $5C07,2,2 Lanes
W $5C09,2,2 Right objects
W $5C0B,2,2 Left objects
W $5C0D,2,2 Hazards
b $5C0F [Stage 4] Nancy's perp description
@ $5C0F label=perp_description
B $5C0F,1,1 Nancy ($01)
W $5C10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5C12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5C14,2,2 -> English "WE'VE GOT AN EMERGENCY HERE."
W $5C16,2,2 -> French "NOUS AVONS UNE URGENCE POUR TOI"
W $5C18,2,2 -> English "THE L.A. KIDNAPPER IS,"
W $5C1A,2,2 -> French "LE KIDNAPPEUR DE LOS ANGELES"
W $5C1C,2,2 -> English "SPEEDING TOWARDS THE OUTSKIRTS."
W $5C1E,2,2 -> French "FONCE A TOUTE VITESSE HORS DE"
W $5C20,2,2 -> English "OF TOWN. THE TARGET VEHICLE IS"
W $5C22,2,2 -> French "LA VILLE DANS UNE VOITURE"
W $5C24,2,2 -> English "A BLUE TWO SEATER... OVER"
W $5C26,2,2 -> French "A DEUX PLACES BLEUE... TERMINE."
B $5C28,1,1 Pause then run the block named by the next word
W $5C29,2,2 -> Three-way random choice
T $5C2B,28,27:n1 "WE'VE GOT AN EMERGENCY HERE."
T $5C47,22,21:n1 "THE L.A. KIDNAPPER IS,"
T $5C5D,31,30:n1 "SPEEDING TOWARDS THE OUTSKIRTS."
T $5C7C,30,29:n1 "OF TOWN. THE TARGET VEHICLE IS"
T $5C9A,25,24:n1 "A BLUE TWO SEATER... OVER"
b $5CB3 [Stage 4] Arrest messages (English)
@ $5CB3 label=arrest_messages
B $5CB3,1,1 Frame delay before the first message
B $5CB4,1,1 Frame delay before the next message
B $5CB5,1,1 Style (single height)
W $5CB6,2,2 Screen position (offset into either screen buffer)
T $5CB8,27,26:n1 "OK! YOU ARE UNDER ARREST ON"
B $5CD3,1,1 Frame delay before the next message
B $5CD4,1,1 Style (single height)
W $5CD5,2,2 Screen position (offset into either screen buffer)
T $5CD7,24,23:n1 "SUSPICION OF KIDNAPPING."
B $5CEF,1,1 Frame delay before the next message
B $5CF0,1,1 End of messages
b $5CF1 [Stage 4] Nancy's perp description (French)
@ $5CF1 label=perp_description_french
T $5CF1,31,30:n1 "NOUS AVONS UNE URGENCE POUR TOI"
T $5D10,28,27:n1 "LE KIDNAPPEUR DE LOS ANGELES"
T $5D2C,29,28:n1 "FONCE A TOUTE VITESSE HORS DE"
T $5D49,25,24:n1 "LA VILLE DANS UNE VOITURE"
T $5D62,31,30:n1 "A DEUX PLACES BLEUE... TERMINE."
b $5D81 [Stage 4] Arrest messages (French)
@ $5D81 label=arrest_messages_french
B $5D81,1,1 Frame delay before the first message
B $5D82,1,1 Frame delay before the next message
B $5D83,1,1 Style (single height)
W $5D84,2,2 Screen position (offset into either screen buffer)
T $5D86,31,30:n1 "VOUS ETES EN ETAT D'ARRESTATION"
B $5DA5,1,1 Frame delay before the next message
B $5DA6,1,1 Style (single height)
W $5DA7,2,2 Screen position (offset into either screen buffer)
T $5DA9,24,23:n1 "SOUPCANNE DE KIDNAPPING."
B $5DC1,1,1 Frame delay before the next message
B $5DC2,1,1 End of messages
b $5DC3 [Stage 4] Hittable hazards
@ $5DC3 label=hittable_objects_defs
B $5DC3,1,1 Collision width
W $5DC4,2,2 Address of level of detail table
B $5DC6,1,1 Collision width
W $5DC7,2,2 Address of level of detail table
b $5DC9 [Stage 4] Object graphic definitions (right)
@ $5DC9 label=right_hand_object_defs
N $5DC9 Entry 1 (tunnel light)
B $5DC9,3,3 Hit coord max, hit coord min, impact speed cap
@ $5DCC label=right_hand_handlers
W $5DCC,2,2 Argument for routine passed in DE
W $5DCE,2,2 -> Routine at #R$26BA@main
N $5DD0 Entry 2 (unused)
B $5DD0,3,3 Hit coord max, hit coord min, impact speed cap
W $5DD3,2,2 Argument for routine passed in DE
W $5DD5,2,2
N $5DD7 Entry 3 (short pole)
B $5DD7,3,3 Hit coord max, hit coord min, impact speed cap
W $5DDA,2,2 Argument for routine passed in DE
W $5DDC,2,2 -> Routine at #R$25D9@main
N $5DDE Entry 4 (near column)
B $5DDE,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE1,2,2 Argument for routine passed in DE
W $5DE3,2,2 -> Routine at #R$25D9@main
N $5DE5 Entry 5 (far column)
B $5DE5,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE8,2,2 Argument for routine passed in DE
W $5DEA,2,2 -> Routine at #R$25D9@main
N $5DEC Entry 6 (pile of rocks)
B $5DEC,3,3 Hit coord max, hit coord min, impact speed cap
W $5DEF,2,2 Argument for routine passed in DE
W $5DF1,2,2 -> Routine at #R$25D9@main
N $5DF3 Entry 7 (street lamp)
B $5DF3,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF6,2,2 Argument for routine passed in DE
W $5DF8,2,2 -> Routine at #R$25D9@main
N $5DFA Entry 8 (turn sign pointing left)
B $5DFA,3,3 Hit coord max, hit coord min, impact speed cap
W $5DFD,2,2 Argument for routine passed in DE
W $5DFF,2,2 -> Routine at #R$2723@main
N $5E01 Entry 9 (turn sign pointing right)
B $5E01,3,3 Hit coord max, hit coord min, impact speed cap
W $5E04,2,2 Argument for routine passed in DE
W $5E06,2,2 -> Routine at #R$2723@main
b $5E08 [Stage 4] Object graphic definitions (left)
@ $5E08 label=left_hand_object_defs
N $5E08 Entry 10 (tunnel light)
B $5E08,3,3 Hit coord min, hit coord max, impact speed cap
@ $5E0B label=left_hand_handlers
W $5E0B,2,2 Argument for routine passed in DE
W $5E0D,2,2 -> Routine at #R$26B5@main
N $5E0F Entry 11 (unused)
B $5E0F,3,3 Hit coord min, hit coord max, impact speed cap
W $5E12,2,2 Argument for routine passed in DE
W $5E14,2,2
N $5E16 Entry 12 (short pole)
B $5E16,3,3 Hit coord min, hit coord max, impact speed cap
W $5E19,2,2 Argument for routine passed in DE
W $5E1B,2,2 -> Routine at #R$25D4@main
N $5E1D Entry 13 (near column)
B $5E1D,3,3 Hit coord min, hit coord max, impact speed cap
W $5E20,2,2 Argument for routine passed in DE
W $5E22,2,2 -> Routine at #R$25D4@main
N $5E24 Entry 14 (far column)
B $5E24,3,3 Hit coord min, hit coord max, impact speed cap
W $5E27,2,2 Argument for routine passed in DE
W $5E29,2,2 -> Routine at #R$25D4@main
N $5E2B Entry 15 (pile of rocks)
B $5E2B,3,3 Hit coord min, hit coord max, impact speed cap
W $5E2E,2,2 Argument for routine passed in DE
W $5E30,2,2 -> Routine at #R$25D4@main
N $5E32 Entry 16 (street lamp)
B $5E32,3,3 Hit coord min, hit coord max, impact speed cap
W $5E35,2,2 Argument for routine passed in DE
W $5E37,2,2 -> Routine at #R$25D4@main
N $5E39 Entry 17 (turn sign pointing left)
B $5E39,3,3 Hit coord min, hit coord max, impact speed cap
W $5E3C,2,2 Argument for routine passed in DE
W $5E3E,2,2 -> Routine at #R$26E0@main
N $5E40 Entry 18 (turn sign pointing right)
B $5E40,3,3 Hit coord min, hit coord max, impact speed cap
W $5E43,2,2 Argument for routine passed in DE
W $5E45,2,2 -> Routine at #R$26E0@main
b $5E47 [Stage 4] Map curvature data (start section)
@ $5E47 label=stage4_map_start_curvature
B $5E47,1,1 Curve Straight for 54 units
B $5E48,3,3
B $5E4B,1,1 Curve Right Hard for 11 units
B $5E4C,1,1 Curve Right Very Hard for 6 units
B $5E4D,1,1 Curve Right Hard for 10 units
B $5E4E,1,1 Curve Straight for 40 units
B $5E4F,2,2
B $5E51,1,1 Curve Left for 50 units
B $5E52,3,3
B $5E55,1,1 Curve Right for 50 units
B $5E56,3,3
B $5E59,1,1 Curve Straight for 39 units
B $5E5A,2,2
B $5E5C,1,1 Curve Left Hard for 12 units
B $5E5D,1,1 Curve Left Very Hard for 7 units
B $5E5E,1,1 Curve Left Hard for 22 units
B $5E5F,1,1
B $5E60,1,1 Curve Straight for 34 units
B $5E61,2,2
B $5E63,1,1 Curve Right for 46 units
B $5E64,3,3
B $5E67,1,1 Curve Straight for 19 units
B $5E68,1,1
B $5E69,1,1 <Esc> Split
B $5E6A,1,1
W $5E6B,2,2 [$5FED] Left target
W $5E6D,2,2 [$606F] Right target
b $5E6F [Stage 4] Map height data (start section)
@ $5E6F label=stage4_map_start_height
B $5E6F,1,1 Level Road for 40 units
B $5E70,2,2
B $5E72,1,1 Going Up 3 for 2 units
B $5E73,1,1 Going Up 5 for 5 units
B $5E74,1,1 Going Up 7 for 1 units
B $5E75,1,1 Going Down 5 for 2 units
B $5E76,1,1 Going Down 3 for 11 units
B $5E77,1,1 Going Down 1 for 5 units
B $5E78,1,1 Level Road for 27 units
B $5E79,1,1
B $5E7A,1,1 Going Down 3 for 1 units
B $5E7B,1,1 Going Down 5 for 1 units
B $5E7C,1,1 Going Down 7 for 3 units
B $5E7D,1,1 Going Down 5 for 1 units
B $5E7E,1,1 Going Down 3 for 1 units
B $5E7F,1,1 Going Down 1 for 1 units
B $5E80,1,1 Level Road for 5 units
B $5E81,1,1 Going Up 1 for 1 units
B $5E82,1,1 Going Up 3 for 1 units
B $5E83,1,1 Going Up 5 for 1 units
B $5E84,1,1 Going Up 7 for 2 units
B $5E85,1,1 Going Up 5 for 2 units
B $5E86,1,1 Going Up 3 for 2 units
B $5E87,1,1 Going Up 1 for 1 units
B $5E88,1,1 Level Road for 95 units
B $5E89,6,6
B $5E8F,1,1 Going Up 1 for 1 units
B $5E90,1,1 Going Up 3 for 1 units
B $5E91,1,1 Going Up 5 for 1 units
B $5E92,1,1 Going Up 7 for 8 units
B $5E93,1,1 Going Up 5 for 2 units
B $5E94,1,1 Going Up 3 for 1 units
B $5E95,1,1 Going Up 1 for 1 units
B $5E96,1,1 Level Road for 1 units
B $5E97,1,1 Going Down 1 for 1 units
B $5E98,1,1 Going Down 3 for 2 units
B $5E99,1,1 Going Down 5 for 1 units
B $5E9A,1,1 Going Down 7 for 8 units
B $5E9B,1,1 Going Down 5 for 1 units
B $5E9C,1,1 Going Down 3 for 2 units
B $5E9D,1,1 Going Down 1 for 5 units
B $5E9E,1,1 Level Road for 153 units
B $5E9F,10,8,2
B $5EA9,1,1 <Esc> Split
B $5EAA,1,1
W $5EAB,2,2 [$6005] Left target
W $5EAD,2,2 [$6085] Right target
b $5EAF [Stage 4] Map lanes data (start section)
@ $5EAF label=stage4_map_start_lanes
B $5EAF,1,1 4 Lanes              [||||] {00} for 400 units
B $5EB0,3,3
B $5EB3,1,1 <Esc> Split
B $5EB4,1,1
W $5EB5,2,2 [$6017] Left target
W $5EB7,2,2 [$6097] Right target
b $5EB9 [Stage 4] Map hazards data (start section)
@ $5EB9 label=stage4_map_start_hazards
B $5EB9,1,1 Wait for 31 units
B $5EBA,1,1 Start Spawning HAZARD_1 Both Sides
B $5EBB,1,1
B $5EBC,1,1 Wait for 4 units
B $5EBD,1,1 Stop Spawning Hazards
B $5EBE,1,1
B $5EBF,1,1 Wait for 29 units
B $5EC0,1,1 Start Spawning HAZARD_1 Right
B $5EC1,1,1
B $5EC2,1,1 Wait for 2 units
B $5EC3,1,1 Stop Spawning Hazards
B $5EC4,1,1
B $5EC5,1,1 Wait for 29 units
B $5EC6,1,1 Start Spawning HAZARD_1 Left
B $5EC7,1,1
B $5EC8,1,1 Wait for 2 units
B $5EC9,1,1 Stop Spawning Hazards
B $5ECA,1,1
B $5ECB,1,1 Wait for 21 units
B $5ECC,1,1 Start helicopter (pilot says turn right)
B $5ECD,1,1
B $5ECE,1,1 Wait for 20 units
B $5ECF,1,1 Start Spawning HAZARD_1 Right
B $5ED0,1,1
B $5ED1,1,1 Wait for 2 units
B $5ED2,1,1 Stop Spawning Hazards
B $5ED3,1,1
B $5ED4,1,1 Wait for 53 units
B $5ED5,1,1 Disable Car Spawning
B $5ED6,1,1
B $5ED7,1,1 Wait for 6 units
B $5ED8,1,1 Set Floating Arrow to Right
B $5ED9,1,1
B $5EDA,1,1 Wait for 1 units
B $5EDB,1,1 <Esc> Split
B $5EDC,1,1
W $5EDD,2,2 [$602B] Left target
W $5EDF,2,2 [$60AB] Right target
b $5EE1 [Stage 4] Map left object data (start section)
@ $5EE1 label=stage4_map_start_leftobjs
B $5EE1,1,1 Alternating (STREET_LAMP, EMPTY) for 20 units
B $5EE2,19,8*2,3
B $5EF5,1,1 Alternating (STREET_LAMP, FAR_COLUMN) for 4 units
B $5EF6,3,3
B $5EF9,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $5EFA,3,3
B $5EFD,1,1 STREET_LAMP for 1 units
B $5EFE,1,1 EMPTY for 2 units
B $5EFF,1,1 FAR_COLUMN for 1 units
B $5F00,1,1 Alternating (STREET_LAMP, EMPTY) for 4 units
B $5F01,4,4
B $5F05,1,1 STREET_LAMP for 3 units
B $5F06,1,1 EMPTY for 3 units
B $5F07,1,1 STREET_LAMP for 1 units
B $5F08,1,1 EMPTY for 3 units
B $5F09,1,1 STREET_LAMP for 1 units
B $5F0A,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 8 units
B $5F0B,8,8
B $5F13,1,1 TURN_SIGN_POINTING_LEFT for 12 units
B $5F14,1,1 Alternating (STREET_LAMP, EMPTY) for 18 units
B $5F15,18,8*2,2
B $5F27,1,1 STREET_LAMP for 4 units
B $5F28,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 14 units
B $5F29,14,8,6
B $5F37,1,1 TURN_SIGN_POINTING_RIGHT for 4 units
B $5F38,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 12 units
B $5F39,12,8,4
B $5F45,1,1 PILE_OF_ROCKS for 6 units
B $5F46,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 8 units
B $5F47,8,8
B $5F4F,1,1 TURN_SIGN_POINTING_LEFT for 6 units
B $5F50,1,1 Alternating (STREET_LAMP, EMPTY) for 8 units
B $5F51,8,8
B $5F59,1,1 STREET_LAMP for 14 units
B $5F5A,1,1 EMPTY for 3 units
B $5F5B,1,1 STREET_LAMP for 1 units
B $5F5C,1,1 EMPTY for 1 units
B $5F5D,1,1 STREET_LAMP for 1 units
B $5F5E,1,1 EMPTY for 3 units
B $5F5F,1,1 STREET_LAMP for 1 units
B $5F60,1,1 EMPTY for 1 units
B $5F61,1,1 STREET_LAMP for 1 units
B $5F62,1,1 EMPTY for 3 units
B $5F63,1,1 STREET_LAMP for 1 units
B $5F64,1,1 EMPTY for 1 units
B $5F65,1,1 STREET_LAMP for 1 units
B $5F66,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 10 units
B $5F67,10,8,2
B $5F71,1,1 PILE_OF_ROCKS for 4 units
B $5F72,1,1 EMPTY for 7 units
B $5F73,1,1 <Esc> Split
B $5F74,1,1
W $5F75,2,2 [$6036] Left target
W $5F77,2,2 [$60B6] Right target
b $5F79 [Stage 4] Map right object data (start section)
@ $5F79 label=stage4_map_start_rightobjs
B $5F79,1,1 Alternating (STREET_LAMP, EMPTY) for 6 units
B $5F7A,5,5
B $5F7F,1,1 STREET_LAMP for 1 units
B $5F80,1,1 Alternating (STREET_LAMP, EMPTY) for 6 units
B $5F81,6,6
B $5F87,1,1 Alternating (STREET_LAMP, FAR_COLUMN) for 4 units
B $5F88,3,3
B $5F8B,1,1 Alternating (STREET_LAMP, EMPTY) for 14 units
B $5F8C,13,8,5
B $5F99,1,1 STREET_LAMP for 2 units
B $5F9A,1,1 EMPTY for 3 units
B $5F9B,1,1 STREET_LAMP for 1 units
B $5F9C,1,1 EMPTY for 3 units
B $5F9D,1,1 STREET_LAMP for 1 units
B $5F9E,1,1 EMPTY for 5 units
B $5F9F,1,1 STREET_LAMP for 1 units
B $5FA0,1,1 EMPTY for 3 units
B $5FA1,1,1 STREET_LAMP for 1 units
B $5FA2,1,1 EMPTY for 3 units
B $5FA3,1,1 STREET_LAMP for 1 units
B $5FA4,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 16 units
B $5FA5,16,8
B $5FB5,1,1 TURN_SIGN_POINTING_LEFT for 12 units
B $5FB6,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 4 units
B $5FB7,7,7
B $5FBE,1,1 PILE_OF_ROCKS for 50 units
B $5FBF,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 10 units
B $5FC0,10,8,2
B $5FCA,1,1 TURN_SIGN_POINTING_LEFT for 4 units
B $5FCB,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 4 units
B $5FCC,4,4
B $5FD0,1,1 PILE_OF_ROCKS for 4 units
B $5FD1,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 10 units
B $5FD2,10,8,2
B $5FDC,1,1 PILE_OF_ROCKS for 4 units
B $5FDD,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 6 units
B $5FDE,7,7
B $5FE5,1,1 PILE_OF_ROCKS for 18 units
B $5FE6,1,1 EMPTY for 3 units
B $5FE7,1,1 <Esc> Split
B $5FE8,1,1
W $5FE9,2,2 [$605F] Left target
W $5FEB,2,2 [$60F8] Right target
b $5FED [Stage 4] Map curvature data (left section)
@ $5FED label=stage4_map_left_curvature
B $5FED,1,1 Curve Straight for 35 units
B $5FEE,2,2
B $5FF0,1,1 Curve Left Hard for 12 units
B $5FF1,1,1 Curve Right for 1 units
B $5FF2,1,1 Curve Right Hard for 10 units
B $5FF3,1,1 Curve Right for 6 units
B $5FF4,1,1 Curve Straight for 8 units
B $5FF5,1,1 Curve Left for 16 units
B $5FF6,1,1
B $5FF7,1,1 Curve Right for 25 units
B $5FF8,1,1
B $5FF9,1,1 Curve Right Hard for 15 units
B $5FFA,1,1 Curve Right for 26 units
B $5FFB,1,1
B $5FFC,1,1 Curve Straight for 14 units
B $5FFD,1,1 Curve Right Hard for 10 units
B $5FFE,1,1 Curve Right Very Hard for 8 units
B $5FFF,1,1 Curve Right Hard for 7 units
B $6000,1,1 Curve Straight for 11 units
B $6001,1,1 <Esc> Jump
B $6002,1,1
W $6003,2,2 [$6122] Target
b $6005 [Stage 4] Map height data (left section)
@ $6005 label=stage4_map_left_height
B $6005,1,1 Level Road for 204 units
B $6006,13,8,5
B $6013,1,1 <Esc> Jump
B $6014,1,1
W $6015,2,2 [$6145] Target
b $6017 [Stage 4] Map lanes data (left section)
@ $6017 label=stage4_map_left_lanes
B $6017,1,1 4 Lanes              [||||] {00} for 2 units
B $6018,1,1
B $6019,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $601A,1,1
B $601B,1,1 3 Lanes L            [|||]  {81} for 8 units
B $601C,1,1
B $601D,1,1 Tunnel start                {45} for 102 units
B $601E,1,1
B $601F,1,1 Tunnel exit                 {59} for 2 units
B $6020,1,1
B $6021,1,1 3 Lanes L            [|||]  {81} for 18 units
B $6022,1,1
B $6023,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6024,1,1
B $6025,1,1 4 Lanes              [||||] {00} for 68 units
B $6026,1,1
B $6027,1,1 <Esc> Jump
B $6028,1,1
W $6029,2,2 [$617E] Target
b $602B [Stage 4] Map hazards data (left section)
@ $602B label=stage4_map_left_hazards
B $602B,1,1 Wait for 10 units
B $602C,1,1 Stop helicopter
B $602D,1,1
B $602E,1,1 Wait for 2 units
B $602F,1,1 Enable Car Spawning
B $6030,1,1
B $6031,1,1 Wait for 90 units
B $6032,1,1 <Esc> Jump
B $6033,1,1
W $6034,2,2 [$61A6] Target
b $6036 [Stage 4] Map left object data (left section)
@ $6036 label=stage4_map_left_leftobjs
B $6036,1,1 EMPTY for 2 units
B $6037,1,1 STREET_LAMP for 1 units
B $6038,1,1 EMPTY for 1 units
B $6039,1,1 STREET_LAMP for 1 units
B $603A,1,1 EMPTY for 2 units
B $603B,1,1 TUNNEL_LIGHT for 51 units
B $603C,3,3
B $603F,1,1 Alternating (EMPTY, PILE_OF_ROCKS) for 22 units
B $6040,22,8*2,6
B $6056,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 4 units
B $6057,4,4
B $605B,1,1 <Esc> Jump
B $605C,1,1
W $605D,2,2 [$61CF] Target
b $605F [Stage 4] Map right object data (left section)
@ $605F label=stage4_map_left_rightobjs
B $605F,1,1 EMPTY for 2 units
B $6060,1,1 STREET_LAMP for 1 units
B $6061,1,1 EMPTY for 1 units
B $6062,1,1 STREET_LAMP for 1 units
B $6063,1,1 EMPTY for 2 units
B $6064,1,1 TUNNEL_LIGHT for 51 units
B $6065,3,3
B $6068,1,1 EMPTY for 44 units
B $6069,2,2
B $606B,1,1 <Esc> Jump
B $606C,1,1
W $606D,2,2 [$6262] Target
b $606F [Stage 4] Map curvature data (right section)
@ $606F label=stage4_map_right_curvature
B $606F,1,1 Curve Straight for 12 units
B $6070,1,1 Curve Left for 8 units
B $6071,1,1 Curve Left Hard for 16 units
B $6072,1,1
B $6073,1,1 Curve Left for 18 units
B $6074,1,1
B $6075,1,1 Curve Straight for 30 units
B $6076,1,1
B $6077,1,1 Curve Right Hard for 12 units
B $6078,1,1 Curve Right Very Hard for 13 units
B $6079,1,1 Curve Right Hard for 12 units
B $607A,1,1 Curve Right for 33 units
B $607B,2,2
B $607D,1,1 Curve Straight for 48 units
B $607E,3,3
B $6081,1,1 <Esc> Jump
B $6082,1,1
W $6083,2,2 [$6122] Target
b $6085 [Stage 4] Map height data (right section)
@ $6085 label=stage4_map_right_height
B $6085,1,1 Level Road for 202 units
B $6086,13,8,5
B $6093,1,1 <Esc> Jump
B $6094,1,1
W $6095,2,2 [$6145] Target
b $6097 [Stage 4] Map lanes data (right section)
@ $6097 label=stage4_map_right_lanes
B $6097,1,1 4 Lanes              [||||] {00} for 88 units
B $6098,1,1
B $6099,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $609A,1,1
B $609B,1,1 3 Lanes L            [|||]  {81} for 20 units
B $609C,1,1
B $609D,1,1 Tunnel start                {45} for 52 units
B $609E,1,1
B $609F,1,1 Tunnel exit                 {59} for 2 units
B $60A0,1,1
B $60A1,1,1 3 Lanes L            [|||]  {81} for 10 units
B $60A2,1,1
B $60A3,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $60A4,1,1
B $60A5,1,1 4 Lanes              [||||] {00} for 26 units
B $60A6,1,1
B $60A7,1,1 <Esc> Jump
B $60A8,1,1
W $60A9,2,2 [$617E] Target
b $60AB [Stage 4] Map hazards data (right section)
@ $60AB label=stage4_map_right_hazards
B $60AB,1,1 Wait for 10 units
B $60AC,1,1 Enable Car Spawning
B $60AD,1,1
B $60AE,1,1 Wait for 36 units
B $60AF,1,1 Stop helicopter
B $60B0,1,1
B $60B1,1,1 Wait for 55 units
B $60B2,1,1 <Esc> Jump
B $60B3,1,1
W $60B4,2,2 [$61A6] Target
b $60B6 [Stage 4] Map left object data (right section)
@ $60B6 label=stage4_map_right_leftobjs
B $60B6,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 20 units
B $60B7,19,8*2,3
B $60CA,1,1 PILE_OF_ROCKS for 1 units
B $60CB,1,1 EMPTY for 3 units
B $60CC,1,1 PILE_OF_ROCKS for 1 units
B $60CD,1,1 EMPTY for 3 units
B $60CE,1,1 PILE_OF_ROCKS for 1 units
B $60CF,1,1 EMPTY for 3 units
B $60D0,1,1 PILE_OF_ROCKS for 1 units
B $60D1,1,1 EMPTY for 1 units
B $60D2,1,1 PILE_OF_ROCKS for 1 units
B $60D3,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 10 units
B $60D4,10,8,2
B $60DE,1,1 STREET_LAMP for 8 units
B $60DF,1,1 EMPTY for 3 units
B $60E0,1,1 TUNNEL_LIGHT for 26 units
B $60E1,1,1
B $60E2,1,1 Alternating (STREET_LAMP, EMPTY) for 16 units
B $60E3,16,8
B $60F3,1,1 STREET_LAMP for 3 units
B $60F4,1,1 <Esc> Jump
B $60F5,1,1
W $60F6,2,2 [$61CF] Target
b $60F8 [Stage 4] Map right object data (right section)
@ $60F8 label=stage4_map_right_rightobjs
B $60F8,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 10 units
B $60F9,10,8,2
B $6103,1,1 TURN_SIGN_POINTING_LEFT for 13 units
B $6104,1,1 EMPTY for 13 units
B $6105,1,1 STREET_LAMP for 1 units
B $6106,1,1 EMPTY for 3 units
B $6107,1,1 STREET_LAMP for 1 units
B $6108,1,1 EMPTY for 3 units
B $6109,1,1 TURN_SIGN_POINTING_LEFT for 1 units
B $610A,1,1 Alternating (STREET_LAMP, EMPTY) for 16 units
B $610B,18,8*2,2
B $611D,1,1 STREET_LAMP for 40 units
B $611E,1,1 <Esc> Jump
B $611F,1,1
W $6120,2,2 [$6262] Target
b $6122 [Stage 4] Map curvature data (loop section)
@ $6122 label=stage4_map_loop_curvature
B $6122,1,1 Curve Straight for 67 units
B $6123,4,4
B $6127,1,1 Curve Left for 14 units
B $6128,1,1 Curve Left Hard for 20 units
B $6129,1,1
B $612A,1,1 Curve Right Very Hard for 10 units
B $612B,1,1 Curve Left Hard for 20 units
B $612C,1,1
B $612D,1,1 Curve Left for 30 units
B $612E,1,1
B $612F,1,1 Curve Straight for 69 units
B $6130,4,4
B $6134,1,1 Curve Right Hard for 31 units
B $6135,2,2
B $6137,1,1 Curve Right Very Hard for 10 units
B $6138,1,1 Curve Right Hard for 30 units
B $6139,1,1
B $613A,1,1 Curve Straight for 101 units
B $613B,6,6
B $6141,1,1 <Esc> Loop
B $6142,1,1
W $6143,2,2 [$6122] Target
b $6145 [Stage 4] Map height data (loop section)
@ $6145 label=stage4_map_loop_height
B $6145,1,1 Level Road for 14 units
B $6146,1,1 Going Up 3 for 2 units
B $6147,1,1 Going Up 5 for 2 units
B $6148,1,1 Going Up 7 for 4 units
B $6149,1,1 Going Up 5 for 1 units
B $614A,1,1 Going Up 3 for 1 units
B $614B,1,1 Going Down 3 for 1 units
B $614C,1,1 Going Down 5 for 2 units
B $614D,1,1 Going Down 7 for 10 units
B $614E,1,1 Going Down 5 for 2 units
B $614F,1,1 Going Down 3 for 1 units
B $6150,1,1 Going Up 3 for 1 units
B $6151,1,1 Going Up 5 for 2 units
B $6152,1,1 Going Up 7 for 7 units
B $6153,1,1 Going Up 5 for 1 units
B $6154,1,1 Going Down 7 for 2 units
B $6155,1,1 Going Down 5 for 1 units
B $6156,1,1 Going Down 3 for 1 units
B $6157,1,1 Going Down 1 for 4 units
B $6158,1,1 Level Road for 119 units
B $6159,7,7
B $6160,1,1 Going Down 3 for 1 units
B $6161,1,1 Going Down 5 for 2 units
B $6162,1,1 Going Down 7 for 3 units
B $6163,1,1 Going Down 5 for 1 units
B $6164,1,1 Going Down 3 for 1 units
B $6165,1,1 Going Up 3 for 1 units
B $6166,1,1 Going Up 5 for 1 units
B $6167,1,1 Going Up 7 for 7 units
B $6168,1,1 Going Down 7 for 1 units
B $6169,1,1 Going Down 5 for 1 units
B $616A,1,1 Going Down 3 for 2 units
B $616B,1,1 Going Down 1 for 2 units
B $616C,1,1 Level Road for 201 units
B $616D,13,8,5
B $617A,1,1 <Esc> Loop
B $617B,1,1
W $617C,2,2 [$6145] Target
b $617E [Stage 4] Map lanes data (loop section)
@ $617E label=stage4_map_loop_lanes
B $617E,1,1 4 Lanes              [||||] {00} for 306 units
B $617F,3,3
B $6182,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6183,1,1
B $6184,1,1 3 Lanes L            [|||]  {81} for 6 units
B $6185,1,1
B $6186,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6187,1,1
B $6188,1,1 4 Lanes              [||||] {00} for 8 units
B $6189,1,1
B $618A,1,1 4-3 Narrowing R      [/|||] {8E} for 8 units
B $618B,1,1
B $618C,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $618D,1,1
B $618E,1,1 4 Lanes              [||||] {00} for 8 units
B $618F,1,1
B $6190,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6191,1,1
B $6192,1,1 3 Lanes L            [|||]  {81} for 6 units
B $6193,1,1
B $6194,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6195,1,1
B $6196,1,1 4 Lanes              [||||] {00} for 16 units
B $6197,1,1
B $6198,1,1 4-3 Narrowing R      [/|||] {8E} for 2 units
B $6199,1,1
B $619A,1,1 3-2 Narrowing R       [/||] {0F} for 14 units
B $619B,1,1
B $619C,1,1 2-3 Widening R        [\||] {1F} for 2 units
B $619D,1,1
B $619E,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $619F,1,1
B $61A0,1,1 4 Lanes              [||||] {00} for 14 units
B $61A1,1,1
B $61A2,1,1 <Esc> Loop
B $61A3,1,1
W $61A4,2,2 [$617E] Target
b $61A6 [Stage 4] Map hazards data (loop section)
@ $61A6 label=stage4_map_loop_hazards
B $61A6,1,1 Wait for 32 units
B $61A7,1,1 Start Spawning HAZARD_1 Left
B $61A8,1,1
B $61A9,1,1 Wait for 2 units
B $61AA,1,1 Stop Spawning Hazards
B $61AB,1,1
B $61AC,1,1 Wait for 26 units
B $61AD,1,1 Start Spawning HAZARD_1 Right
B $61AE,1,1
B $61AF,1,1 Wait for 2 units
B $61B0,1,1 Stop Spawning Hazards
B $61B1,1,1
B $61B2,1,1 Wait for 61 units
B $61B3,1,1 Start Spawning HAZARD_1 Left
B $61B4,1,1
B $61B5,1,1 Wait for 2 units
B $61B6,1,1 Stop Spawning Hazards
B $61B7,1,1
B $61B8,1,1 Wait for 9 units
B $61B9,1,1 Start Spawning HAZARD_1 Left
B $61BA,1,1
B $61BB,1,1 Wait for 2 units
B $61BC,1,1 Stop Spawning Hazards
B $61BD,1,1
B $61BE,1,1 Wait for 23 units
B $61BF,1,1 Start Spawning HAZARD_2 Both Sides
B $61C0,1,1
B $61C1,1,1 Wait for 2 units
B $61C2,1,1 Stop Spawning Hazards
B $61C3,1,1
B $61C4,1,1 Wait for 26 units
B $61C5,1,1 Start Spawning HAZARD_2 Right
B $61C6,1,1
B $61C7,1,1 Wait for 2 units
B $61C8,1,1 Stop Spawning Hazards
B $61C9,1,1
B $61CA,1,1 Wait for 12 units
B $61CB,1,1 <Esc> Loop
B $61CC,1,1
W $61CD,2,2 [$61A6] Target
b $61CF [Stage 4] Map left object data (loop section)
@ $61CF label=stage4_map_loop_leftobjs
B $61CF,1,1 Alternating (STREET_LAMP, EMPTY) for 12 units
B $61D0,11,8,3
B $61DB,1,1 STREET_LAMP for 1 units
B $61DC,1,1 Alternating (FAR_COLUMN, EMPTY) for 4 units
B $61DD,4,4
B $61E1,1,1 FAR_COLUMN for 6 units
B $61E2,1,1 Alternating (NEAR_COLUMN, EMPTY) for 12 units
B $61E3,12,8,4
B $61EF,1,1 NEAR_COLUMN for 6 units
B $61F0,1,1 Alternating (NEAR_COLUMN, FAR_COLUMN) for 4 units
B $61F1,4,4
B $61F5,1,1 Alternating (TURN_SIGN_POINTING_RIGHT, EMPTY) for 4 units
B $61F6,4,4
B $61FA,1,1 TURN_SIGN_POINTING_RIGHT for 8 units
B $61FB,1,1 Alternating (NEAR_COLUMN, EMPTY) for 18 units
B $61FC,18,8*2,2
B $620E,1,1 NEAR_COLUMN for 16 units
B $620F,1,1 Alternating (FAR_COLUMN, NEAR_COLUMN) for 4 units
B $6210,4,4
B $6214,1,1 EMPTY for 9 units
B $6215,1,1 NEAR_COLUMN for 1 units
B $6216,1,1 Alternating (NEAR_COLUMN, EMPTY) for 42 units
B $6217,42,8*5,2
B $6241,1,1 NEAR_COLUMN for 4 units
B $6242,1,1 Alternating (FAR_COLUMN, EMPTY) for 4 units
B $6243,4,4
B $6247,1,1 FAR_COLUMN for 6 units
B $6248,1,1 EMPTY for 3 units
B $6249,1,1 NEAR_COLUMN for 1 units
B $624A,1,1 EMPTY for 1 units
B $624B,1,1 FAR_COLUMN for 1 units
B $624C,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 6 units
B $624D,6,6
B $6253,1,1 PILE_OF_ROCKS for 4 units
B $6254,1,1 EMPTY for 6 units
B $6255,1,1 TURN_SIGN_POINTING_RIGHT for 4 units
B $6256,1,1 EMPTY for 3 units
B $6257,1,1 NEAR_COLUMN for 1 units
B $6258,1,1 Alternating (NEAR_COLUMN, EMPTY) for 4 units
B $6259,4,4
B $625D,1,1 NEAR_COLUMN for 6 units
B $625E,1,1 <Esc> Loop
B $625F,1,1
W $6260,2,2 [$61CF] Target
b $6262 [Stage 4] Map right object data (loop section)
@ $6262 label=stage4_map_loop_rightobjs
B $6262,1,1 Alternating (FAR_COLUMN, EMPTY) for 4 units
B $6263,5,5
B $6268,1,1 FAR_COLUMN for 19 units
B $6269,1,1 Alternating (FAR_COLUMN, NEAR_COLUMN) for 4 units
B $626A,4,4
B $626E,1,1 Alternating (EMPTY, NEAR_COLUMN) for 4 units
B $626F,3,3
B $6272,1,1 Alternating (TURN_SIGN_POINTING_LEFT, EMPTY) for 6 units
B $6273,6,6
B $6279,1,1 TURN_SIGN_POINTING_LEFT for 8 units
B $627A,1,1 Alternating (NEAR_COLUMN, EMPTY) for 38 units
B $627B,38,8*4,6
B $62A1,1,1 NEAR_COLUMN for 4 units
B $62A2,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 4 units
B $62A3,4,4
B $62A7,1,1 PILE_OF_ROCKS for 8 units
B $62A8,1,1 EMPTY for 3 units
B $62A9,1,1 PILE_OF_ROCKS for 1 units
B $62AA,1,1 EMPTY for 1 units
B $62AB,1,1 PILE_OF_ROCKS for 1 units
B $62AC,1,1 EMPTY for 10 units
B $62AD,1,1 Alternating (NEAR_COLUMN, EMPTY) for 34 units
B $62AE,34,8*4,2
B $62D0,1,1 NEAR_COLUMN for 2 units
B $62D1,1,1 EMPTY for 3 units
B $62D2,1,1 NEAR_COLUMN for 1 units
B $62D3,1,1 FAR_COLUMN for 1 units
B $62D4,1,1 NEAR_COLUMN for 1 units
B $62D5,1,1 EMPTY for 14 units
B $62D6,1,1 TURN_SIGN_POINTING_LEFT for 2 units
B $62D7,1,1 Alternating (PILE_OF_ROCKS, EMPTY) for 6 units
B $62D8,6,6
B $62DE,1,1 PILE_OF_ROCKS for 8 units
B $62DF,1,1 Alternating (NEAR_COLUMN, EMPTY) for 4 units
B $62E0,4,4
B $62E4,1,1 NEAR_COLUMN for 10 units
B $62E5,1,1 <Esc> Loop
B $62E6,1,1
W $62E7,2,2 [$6262] Target
b $62E9 [Stage 4] Graphics definitions and bitmaps
D $62E9 Five byte definitions (width, flags, height, bitmap), the depth sets that choose between them and the bitmaps themselves. The bitmaps are unmasked.
@ $62E9 label=perp_s_car_lods
N $62E9 Perp's car LOD 1
B $62E9,1,1 Width (bytes)
B $62EA,1,1 Flags
B $62EB,1,1 Height (pixels)
W $62EC,2,2 Bitmap
N $62EE Perp's car LOD 2
B $62EE,1,1 Width (bytes)
B $62EF,1,1 Flags
B $62F0,1,1 Height (pixels)
W $62F1,2,2 Bitmap
N $62F3 Perp's car LOD 3
B $62F3,1,1 Width (bytes)
B $62F4,1,1 Flags
B $62F5,1,1 Height (pixels)
W $62F6,2,2 Bitmap
N $62F8 Perp's car LOD 4
B $62F8,1,1 Width (bytes)
B $62F9,1,1 Flags
B $62FA,1,1 Height (pixels)
W $62FB,2,2 Bitmap
N $62FD Perp's car LOD 5
B $62FD,1,1 Width (bytes)
B $62FE,1,1 Flags
B $62FF,1,1 Height (pixels)
W $6300,2,2 Bitmap
N $6302 Perp's car LOD 6
B $6302,1,1 Width (bytes)
B $6303,1,1 Flags
B $6304,1,1 Height (pixels)
W $6305,2,2 Bitmap
@ $6307 label=traffic_vehicle_2_lods
N $6307 Traffic vehicle 2 LOD 1
B $6307,1,1 Width (bytes)
B $6308,1,1 Flags
B $6309,1,1 Height (pixels)
W $630A,2,2 Bitmap
N $630C Traffic vehicle 2 LOD 2
B $630C,1,1 Width (bytes)
B $630D,1,1 Flags
B $630E,1,1 Height (pixels)
W $630F,2,2 Bitmap
N $6311 Traffic vehicle 2 LOD 3
B $6311,1,1 Width (bytes)
B $6312,1,1 Flags
B $6313,1,1 Height (pixels)
W $6314,2,2 Bitmap
N $6316 Traffic vehicle 2 LOD 4
B $6316,1,1 Width (bytes)
B $6317,1,1 Flags
B $6318,1,1 Height (pixels)
W $6319,2,2 Bitmap
N $631B Traffic vehicle 2 LOD 5
B $631B,1,1 Width (bytes)
B $631C,1,1 Flags
B $631D,1,1 Height (pixels)
W $631E,2,2 Bitmap
N $6320 Traffic vehicle 2 LOD 6
B $6320,1,1 Width (bytes)
B $6321,1,1 Flags
B $6322,1,1 Height (pixels)
W $6323,2,2 Bitmap
@ $6325 label=traffic_vehicle_1_lods
N $6325 Traffic vehicle 1 LOD 1
B $6325,1,1 Width (bytes)
B $6326,1,1 Flags
B $6327,1,1 Height (pixels)
W $6328,2,2 Bitmap
N $632A Traffic vehicle 1 LOD 2
B $632A,1,1 Width (bytes)
B $632B,1,1 Flags
B $632C,1,1 Height (pixels)
W $632D,2,2 Bitmap
N $632F Traffic vehicle 1 LOD 3
B $632F,1,1 Width (bytes)
B $6330,1,1 Flags
B $6331,1,1 Height (pixels)
W $6332,2,2 Bitmap
N $6334 Traffic vehicle 1 LOD 4
B $6334,1,1 Width (bytes)
B $6335,1,1 Flags
B $6336,1,1 Height (pixels)
W $6337,2,2 Bitmap
N $6339 Traffic vehicle 1 LOD 5
B $6339,1,1 Width (bytes)
B $633A,1,1 Flags
B $633B,1,1 Height (pixels)
W $633C,2,2 Bitmap
N $633E Traffic vehicle 1 LOD 6
B $633E,1,1 Width (bytes)
B $633F,1,1 Flags
B $6340,1,1 Height (pixels)
W $6341,2,2 Bitmap
N $6343 Bitmap: Perp's car LOD 1 (24x30)
B $6343,360,12 Bitmap data
N $64AB Bitmap: Perp's car LOD 2 (16x21)
B $64AB,168,8 Bitmap data
N $6553 Bitmaps: Perp's car LOD 3 (12x15); Perp's car LOD 4 (12x15)
B $6553,90,6 Bitmap data
N $65AD Bitmaps: Perp's car LOD 5 (6x8); Perp's car LOD 6 (6x8)
B $65AD,24,3 Bitmap data
N $65C5 Bitmap: Traffic vehicle 2 LOD 1 (24x30)
B $65C5,360,12 Bitmap data
N $672D Bitmap: Traffic vehicle 2 LOD 2 (14x20)
B $672D,140,7 Bitmap data
N $67B9 Bitmaps: Traffic vehicle 2 LOD 3 (8x11); Traffic vehicle 2 LOD 4 (8x11)
B $67B9,44,4 Bitmap data
N $67E5 Bitmaps: Traffic vehicle 2 LOD 5 (6x8); Traffic vehicle 2 LOD 6 (6x8)
B $67E5,24,3 Bitmap data
N $67FD Bitmap: Traffic vehicle 1 LOD 1 (24x31)
B $67FD,372,12 Bitmap data
N $6971 Bitmap: Traffic vehicle 1 LOD 2 (16x22)
B $6971,176,8 Bitmap data
N $6A21 Bitmaps: Traffic vehicle 1 LOD 3 (8x10); Traffic vehicle 1 LOD 4 (8x10)
B $6A21,40,4 Bitmap data
N $6A49 Bitmaps: Traffic vehicle 1 LOD 5 (6x7); Traffic vehicle 1 LOD 6 (6x7)
B $6A49,21,3 Bitmap data
b $6A5E [Stage 4] Helicopter data
@ $6A5E label=helicopter_frame_1
W $6A5E,2,2 Address of the part 1 of frame 1
W $6A60,2,2 Address of the part 2 of frame 1
@ $6A62 label=helicopter_frame_2
W $6A62,2,2 Address of the part 1 of frame 2
W $6A64,2,2 Address of the part 2 of frame 2
B $6A66,1,1 Horizontal offset
N $6A67 Helicopter frame 1 part 1 LOD 1
B $6A67,1,1 Width (bytes)
B $6A68,1,1 Flags
B $6A69,1,1 Height (pixels)
W $6A6A,2,2 Bitmap
B $6A6C,1,1 Horizontal offset
N $6A6D Helicopter frame 1 part 2 LOD 1
B $6A6D,1,1 Width (bytes)
B $6A6E,1,1 Flags
B $6A6F,1,1 Height (pixels)
W $6A70,2,2 Bitmap
B $6A72,1,1 Horizontal offset
N $6A73 Helicopter frame 2 part 1 LOD 1
B $6A73,1,1 Width (bytes)
B $6A74,1,1 Flags
B $6A75,1,1 Height (pixels)
W $6A76,2,2 Bitmap
B $6A78,1,1 Horizontal offset
N $6A79 Helicopter frame 2 part 2 LOD 1
B $6A79,1,1 Width (bytes)
B $6A7A,1,1 Flags
B $6A7B,1,1 Height (pixels)
W $6A7C,2,2 Bitmap
N $6A7E Bitmaps: Helicopter frame 1 part 1 LOD 1 (28x44); Helicopter frame 2 part 1 LOD 1 (28x44)
B $6A7E,616,14 Bitmap data
N $6CE6 Bitmaps: Helicopter frame 1 part 2 LOD 1 (20x10); Helicopter frame 2 part 2 LOD 1 (20x10)
B $6CE6,100,10 Bitmap data
b $6D4A [Stage 4] Pilot's mugshot
@ $6D4A label=pilot_mugshot
B $6D4A,320,8 Bitmap data
@ $6E8A label=near_column
N $6E8A Near column: repeated byte counts and depth sets, ended by a count of one
B $6E8A,1,1 Count
W $6E8B,2,2 Address of a depth set
B $6E8D,1,1 Count
W $6E8E,2,2 Address of a depth set
B $6E90,1,1 Count
W $6E91,2,2 Address of a depth set
B $6E93,1,1 End
@ $6E94 label=near_column_depths
W $6E94,2,2 Address of the level of detail table
B $6E96,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6EAA label=near_column_depths_2
W $6EAA,2,2 Address of the level of detail table
B $6EAC,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6EC0 label=near_column_depths_3
W $6EC0,2,2 Address of the level of detail table
B $6EC2,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6ED6 label=far_column
N $6ED6 Far column: repeated byte counts and depth sets, ended by a count of one
B $6ED6,1,1 Count
W $6ED7,2,2 Address of a depth set
B $6ED9,1,1 Count
W $6EDA,2,2 Address of a depth set
B $6EDC,1,1 Count
W $6EDD,2,2 Address of a depth set
B $6EDF,1,1 End
@ $6EE0 label=far_column_depths
W $6EE0,2,2 Address of the level of detail table
B $6EE2,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6EF6 label=far_column_depths_2
W $6EF6,2,2 Address of the level of detail table
B $6EF8,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6F0C label=far_column_depths_3
W $6F0C,2,2 Address of the level of detail table
B $6F0E,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6F22 label=near_column_lods
N $6F22 Near column LOD 1
B $6F22,1,1 Width (bytes)
B $6F23,1,1 Flags
B $6F24,1,1 Height (pixels)
W $6F25,2,2 Bitmap
N $6F27 Near column LOD 2
B $6F27,1,1 Width (bytes)
B $6F28,1,1 Flags
B $6F29,1,1 Height (pixels)
W $6F2A,2,2 Bitmap
N $6F2C Near column LOD 3
B $6F2C,1,1 Width (bytes)
B $6F2D,1,1 Flags
B $6F2E,1,1 Height (pixels)
W $6F2F,2,2 Bitmap
N $6F31 Near column LOD 4
B $6F31,1,1 Width (bytes)
B $6F32,1,1 Flags
B $6F33,1,1 Height (pixels)
W $6F34,2,2 Bitmap
N $6F36 Near column LOD 5
B $6F36,1,1 Width (bytes)
B $6F37,1,1 Flags
B $6F38,1,1 Height (pixels)
W $6F39,2,2 Bitmap
N $6F3B Near column LOD 6
B $6F3B,1,1 Width (bytes)
B $6F3C,1,1 Flags
B $6F3D,1,1 Height (pixels)
W $6F3E,2,2 Bitmap
N $6F40 Near column LOD 7
B $6F40,1,1 Width (bytes)
B $6F41,1,1 Flags
B $6F42,1,1 Height (pixels)
W $6F43,2,2 Bitmap
N $6F45 Near column LOD 8
B $6F45,1,1 Width (bytes)
B $6F46,1,1 Flags
B $6F47,1,1 Height (pixels)
W $6F48,2,2 Bitmap
N $6F4A Near column LOD 9
B $6F4A,1,1 Width (bytes)
B $6F4B,1,1 Flags
B $6F4C,1,1 Height (pixels)
W $6F4D,2,2 Bitmap
N $6F4F Near column LOD 10
B $6F4F,1,1 Width (bytes)
B $6F50,1,1 Flags
B $6F51,1,1 Height (pixels)
W $6F52,2,2 Bitmap
N $6F54 Near column LOD 11
B $6F54,1,1 Width (bytes)
B $6F55,1,1 Flags
B $6F56,1,1 Height (pixels)
W $6F57,2,2 Bitmap
N $6F59 Near column LOD 12
B $6F59,1,1 Width (bytes)
B $6F5A,1,1 Flags
B $6F5B,1,1 Height (pixels)
W $6F5C,2,2 Bitmap
N $6F5E Near column LOD 13
B $6F5E,1,1 Width (bytes)
B $6F5F,1,1 Flags
B $6F60,1,1 Height (pixels)
W $6F61,2,2 Bitmap
N $6F63 Near column LOD 14
B $6F63,1,1 Width (bytes)
B $6F64,1,1 Flags
B $6F65,1,1 Height (pixels)
W $6F66,2,2 Bitmap
N $6F68 Near column LOD 15
B $6F68,1,1 Width (bytes)
B $6F69,1,1 Flags
B $6F6A,1,1 Height (pixels)
W $6F6B,2,2 Bitmap
N $6F6D Bitmap: Near column LOD 1 (28x10)
B $6F6D,140,14 Bitmap data
N $6FF9 Bitmap: Near column LOD 2 (20x8)
B $6FF9,80,10 Bitmap data
N $7049 Bitmap: Near column LOD 3 (28x5)
B $7049,70,14 Bitmap data
N $708F Bitmap: Near column LOD 4 (20x8)
B $708F,80,10 Bitmap data
N $70DF Bitmap: Near column LOD 5 (16x6)
B $70DF,48,8 Bitmap data
N $710F Bitmap: Near column LOD 6 (20x3)
B $710F,30,10 Bitmap data
N $712D Bitmap: Near column LOD 7 (12x5)
B $712D,30,6 Bitmap data
N $714B Bitmap: Near column LOD 8 (12x4)
B $714B,24,6 Bitmap data
N $7163 Bitmap: Near column LOD 9 (12x2)
B $7163,12,6 Bitmap data
N $716F Bitmap: Near column LOD 10 (8x3)
B $716F,12,4 Bitmap data
N $717B Bitmap: Near column LOD 11 (8x3)
B $717B,12,4 Bitmap data
N $7187 Bitmap: Near column LOD 12 (8x2)
B $7187,8,4 Bitmap data
N $718F Bitmap: Near column LOD 13 (6x2)
B $718F,6,3 Bitmap data
N $7195 Bitmap: Near column LOD 14 (6x2)
B $7195,6,3 Bitmap data
N $719B Bitmap: Near column LOD 15 (6x2)
B $719B,6,3 Bitmap data
@ $71A1 label=pile_of_rocks
N $71A1 Pile of rocks: repeated byte counts and depth sets, ended by a count of one
B $71A1,1,1 Count
W $71A2,2,2 Address of a depth set
B $71A4,1,1 Count
W $71A5,2,2 Address of a depth set
B $71A7,1,1 End
@ $71A8 label=pile_of_rocks_2
N $71A8 Pile of rocks: repeated byte counts and depth sets, ended by a count of one
B $71A8,1,1 Count
W $71A9,2,2 Address of a depth set
B $71AB,1,1 Count
W $71AC,2,2 Address of a depth set
B $71AE,1,1 End
@ $71AF label=pile_of_rocks_depths
W $71AF,2,2 Address of the level of detail table
B $71B1,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $71C5 label=pile_of_rocks_depths_2
W $71C5,2,2 Address of the level of detail table
B $71C7,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $71DB label=pile_of_rocks_2_depths
W $71DB,2,2 Address of the level of detail table
B $71DD,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $71F1 label=pile_of_rocks_lods
N $71F1 Pile of rocks LOD 1
B $71F1,1,1 Width (bytes)
B $71F2,1,1 Flags
B $71F3,1,1 Height (pixels)
W $71F4,2,2 Bitmap
N $71F6 Pile of rocks LOD 2
B $71F6,1,1 Width (bytes)
B $71F7,1,1 Flags
B $71F8,1,1 Height (pixels)
W $71F9,2,2 Bitmap
N $71FB Pile of rocks LOD 3
B $71FB,1,1 Width (bytes)
B $71FC,1,1 Flags
B $71FD,1,1 Height (pixels)
W $71FE,2,2 Bitmap
N $7200 Pile of rocks LOD 4
B $7200,1,1 Width (bytes)
B $7201,1,1 Flags
B $7202,1,1 Height (pixels)
W $7203,2,2 Bitmap
N $7205 Pile of rocks LOD 5
B $7205,1,1 Width (bytes)
B $7206,1,1 Flags
B $7207,1,1 Height (pixels)
W $7208,2,2 Bitmap
N $720A Pile of rocks LOD 6
B $720A,1,1 Width (bytes)
B $720B,1,1 Flags
B $720C,1,1 Height (pixels)
W $720D,2,2 Bitmap
N $720F Pile of rocks LOD 7
B $720F,1,1 Width (bytes)
B $7210,1,1 Flags
B $7211,1,1 Height (pixels)
W $7212,2,2 Bitmap
N $7214 Pile of rocks LOD 8
B $7214,1,1 Width (bytes)
B $7215,1,1 Flags
B $7216,1,1 Height (pixels)
W $7217,2,2 Bitmap
N $7219 Pile of rocks LOD 9
B $7219,1,1 Width (bytes)
B $721A,1,1 Flags
B $721B,1,1 Height (pixels)
W $721C,2,2 Bitmap
N $721E Pile of rocks LOD 10
B $721E,1,1 Width (bytes)
B $721F,1,1 Flags
B $7220,1,1 Height (pixels)
W $7221,2,2 Bitmap
N $7223 Bitmap: Pile of rocks LOD 1 (24x15)
B $7223,180,12 Bitmap data
N $72D7 Bitmap: Pile of rocks LOD 2 (18x15)
B $72D7,135,9 Bitmap data
N $735E Bitmap: Pile of rocks LOD 3 (16x9)
B $735E,72,8 Bitmap data
N $73A6 Bitmap: Pile of rocks LOD 4 (14x10)
B $73A6,70,7 Bitmap data
N $73EC Bitmap: Pile of rocks LOD 5 (10x7)
B $73EC,35,5 Bitmap data
N $740F Bitmap: Pile of rocks LOD 6 (8x6)
B $740F,24,4 Bitmap data
N $7427 Bitmap: Pile of rocks LOD 7 (8x5)
B $7427,20,4 Bitmap data
N $743B Bitmap: Pile of rocks LOD 8 (6x2)
B $743B,6,3 Bitmap data
N $7441 Bitmap: Pile of rocks LOD 9 (6x3)
B $7441,9,3 Bitmap data
N $744A Bitmap: Pile of rocks LOD 10 (4x3)
B $744A,6,2 Bitmap data
@ $7450 label=hittable_hazard_lods
N $7450 Hittable hazard LOD 1
B $7450,1,1 Width (bytes)
B $7451,1,1 Flags
B $7452,1,1 Height (pixels)
W $7453,2,2 Bitmap
N $7455 Hittable hazard LOD 2
B $7455,1,1 Width (bytes)
B $7456,1,1 Flags
B $7457,1,1 Height (pixels)
W $7458,2,2 Bitmap
N $745A Hittable hazard LOD 3
B $745A,1,1 Width (bytes)
B $745B,1,1 Flags
B $745C,1,1 Height (pixels)
W $745D,2,2 Bitmap
N $745F Hittable hazard LOD 4
B $745F,1,1 Width (bytes)
B $7460,1,1 Flags
B $7461,1,1 Height (pixels)
W $7462,2,2 Bitmap
N $7464 Hittable hazard LOD 5
B $7464,1,1 Width (bytes)
B $7465,1,1 Flags
B $7466,1,1 Height (pixels)
W $7467,2,2 Bitmap
N $7469 Hittable hazard LOD 6
B $7469,1,1 Width (bytes)
B $746A,1,1 Flags
B $746B,1,1 Height (pixels)
W $746C,2,2 Bitmap
N $746E Bitmap: Hittable hazard LOD 1 (10x18)
B $746E,90,5 Bitmap data
N $74C8 Bitmaps: Hittable hazard LOD 2 (6x12); Hittable hazard LOD 3 (6x12)
B $74C8,36,3 Bitmap data
N $74EC Bitmaps: Hittable hazard LOD 4 (4x9); Hittable hazard LOD 5 (4x9)
B $74EC,18,2 Bitmap data
N $74FE Bitmap: Hittable hazard LOD 6 (4x6)
B $74FE,12,2 Bitmap data
@ $750A label=turn_sign_pointing_right_depths
W $750A,2,2 Address of the level of detail table
B $750C,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7520 label=turn_sign_pointing_left_depths
W $7520,2,2 Address of the level of detail table
B $7522,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7536 label=turn_sign_pointing_right_lods
N $7536 Turn sign pointing right LOD 1
B $7536,1,1 Width (bytes)
B $7537,1,1 Flags
B $7538,1,1 Height (pixels)
W $7539,2,2 Bitmap
N $753B Turn sign pointing right LOD 2
B $753B,1,1 Width (bytes)
B $753C,1,1 Flags
B $753D,1,1 Height (pixels)
W $753E,2,2 Bitmap
N $7540 Turn sign pointing right LOD 3
B $7540,1,1 Width (bytes)
B $7541,1,1 Flags
B $7542,1,1 Height (pixels)
W $7543,2,2 Bitmap
N $7545 Turn sign pointing right LOD 4
B $7545,1,1 Width (bytes)
B $7546,1,1 Flags
B $7547,1,1 Height (pixels)
W $7548,2,2 Bitmap
N $754A Turn sign pointing right LOD 5
B $754A,1,1 Width (bytes)
B $754B,1,1 Flags
B $754C,1,1 Height (pixels)
W $754D,2,2 Bitmap
N $754F Turn sign pointing right LOD 6
B $754F,1,1 Width (bytes)
B $7550,1,1 Flags
B $7551,1,1 Height (pixels)
W $7552,2,2 Bitmap
N $7554 Turn sign pointing right LOD 7
B $7554,1,1 Width (bytes)
B $7555,1,1 Flags
B $7556,1,1 Height (pixels)
W $7557,2,2 Bitmap
N $7559 Turn sign pointing right LOD 8
B $7559,1,1 Width (bytes)
B $755A,1,1 Flags
B $755B,1,1 Height (pixels)
W $755C,2,2 Bitmap
N $755E Turn sign pointing right LOD 9
B $755E,1,1 Width (bytes)
B $755F,1,1 Flags
B $7560,1,1 Height (pixels)
W $7561,2,2 Bitmap
N $7563 Turn sign pointing right LOD 10
B $7563,1,1 Width (bytes)
B $7564,1,1 Flags
B $7565,1,1 Height (pixels)
W $7566,2,2 Bitmap
N $7568 Bitmaps: Turn sign pointing right LOD 1 (16x40); Turn sign pointing right LOD 6 (16x40)
B $7568,320,8 Bitmap data
N $76A8 Bitmaps: Turn sign pointing right LOD 2 (12x30); Turn sign pointing right LOD 7 (12x30)
B $76A8,180,6 Bitmap data
N $775C Bitmaps: Turn sign pointing right LOD 3 (8x20); Turn sign pointing right LOD 8 (8x20)
B $775C,80,4 Bitmap data
N $77AC Bitmaps: Turn sign pointing right LOD 4 (6x15); Turn sign pointing right LOD 9 (6x15)
B $77AC,45,3 Bitmap data
N $77D9 Bitmaps: Turn sign pointing right LOD 5 (4x13); Turn sign pointing right LOD 10 (4x13)
B $77D9,26,2 Bitmap data
@ $77F3 label=street_lamp
N $77F3 Street lamp: repeated byte counts and depth sets, ended by a count of one
B $77F3,1,1 Count
W $77F4,2,2 Address of a depth set
B $77F6,1,1 Count
W $77F7,2,2 Address of a depth set
B $77F9,1,1 Count
W $77FA,2,2 Address of a depth set
B $77FC,1,1 End
@ $77FD label=street_lamp_2
N $77FD Street lamp: repeated byte counts and depth sets, ended by a count of one
B $77FD,1,1 Count
W $77FE,2,2 Address of a depth set
B $7800,1,1 Count
W $7801,2,2 Address of a depth set
B $7803,1,1 Count
W $7804,2,2 Address of a depth set
B $7806,1,1 End
@ $7807 label=street_lamp_depths
W $7807,2,2 Address of the level of detail table
B $7809,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $781D label=street_lamp_2_depths
W $781D,2,2 Address of the level of detail table
B $781F,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7833 label=street_lamp_lods
N $7833 Street lamp LOD 1
B $7833,1,1 Width (bytes)
B $7834,1,1 Flags
B $7835,1,1 Height (pixels)
W $7836,2,2 Bitmap
N $7838 Street lamp LOD 2
B $7838,1,1 Width (bytes)
B $7839,1,1 Flags
B $783A,1,1 Height (pixels)
W $783B,2,2 Bitmap
N $783D Street lamp LOD 3
B $783D,1,1 Width (bytes)
B $783E,1,1 Flags
B $783F,1,1 Height (pixels)
W $7840,2,2 Bitmap
N $7842 Street lamp LOD 4
B $7842,1,1 Width (bytes)
B $7843,1,1 Flags
B $7844,1,1 Height (pixels)
W $7845,2,2 Bitmap
N $7847 Street lamp LOD 5
B $7847,1,1 Width (bytes)
B $7848,1,1 Flags
B $7849,1,1 Height (pixels)
W $784A,2,2 Bitmap
N $784C Street lamp LOD 6
B $784C,1,1 Width (bytes)
B $784D,1,1 Flags
B $784E,1,1 Height (pixels)
W $784F,2,2 Bitmap
N $7851 Bitmap: Street lamp LOD 1 (20x8)
B $7851,80,10 Bitmap data
N $78A1 Bitmap: Street lamp LOD 2 (14x6)
B $78A1,42,7 Bitmap data
N $78CB Bitmap: Street lamp LOD 3 (10x3)
B $78CB,15,5 Bitmap data
N $78DA Bitmap: Street lamp LOD 4 (8x3)
B $78DA,12,4 Bitmap data
N $78E6 Bitmap: Street lamp LOD 5 (8x3)
B $78E6,12,4 Bitmap data
N $78F2 Bitmap: Street lamp LOD 6 (6x2)
B $78F2,6,3 Bitmap data
N $78F8 Not yet identified
s $7967 [Stage 4] Unused
