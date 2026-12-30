> $59AB ; ChaseHQ-CPC-stage-2.ctl
> $59AB ; This is a SkoolKit control file that disassembles the data for stage 2 of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $59AB ;
> $59AB ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $59AB ;
b $59AB [Stage 2] Horizon graphic
D $59AB Twenty-four rows of 22 bytes.
@ $59AB label=bitmap_horizon
@ $59AB start
@ $59AB org
@ $59AB remote=main:$25D4,$25D9
@ $59AB remote=main:$26B5,$26BA
B $59AB,528,22
b $5BBB [Stage 2] Road and scenery colours
D $5BBB Copied into the road drawing code by #R$4895@main.
@ $5BBB label=road_colours
B $5BBB,6,6 Normal
B $5BC1,6,6 Dirt track
B $5BC7,3,3 Alternate
b $5BCA [Stage 2] Per-stage data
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
b $5BF0 [Stage 2] Per-stage difficulty settings
@ $5BF0 label=car_spawn_delay
B $5BF0,1,1 Delay between spawning cars
@ $5BF1 label=perp_lane_change_base
B $5BF1,1,1 Base value for how often the perp changes lane
@ $5BF2 label=perp_approach_base
B $5BF2,1,1 Base value for the perp's approach
b $5BF3 [Stage 2] Per-stage setup data
D $5BF3 The map pointers all point a byte earlier than the real data's start.
@ $5BF3 label=stage_set_up_data
W $5BF3,2,2 Road position
W $5BF5,2,2 Curvature
W $5BF7,2,2 Height
W $5BF9,2,2 Lanes
W $5BFB,2,2 Right objects
W $5BFD,2,2 Left objects
W $5BFF,2,2 Hazards
b $5C01 [Stage 2] Per-stage attract mode data
D $5C01 The map pointers all point a byte earlier than the real data's start.
@ $5C01 label=attract_data
W $5C01,2,2 Road position
W $5C03,2,2 Curvature
W $5C05,2,2 Height
W $5C07,2,2 Lanes
W $5C09,2,2 Right objects
W $5C0B,2,2 Left objects
W $5C0D,2,2 Hazards
b $5C0F [Stage 2] Nancy's perp description
@ $5C0F label=perp_description
B $5C0F,1,1 Nancy ($01)
W $5C10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5C12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5C14,2,2 -> English "WE'VE GOT AN EMERGENCY HERE."
W $5C16,2,2 -> French "NOUS AVONS UNE URGENCE POUR TOI"
W $5C18,2,2 -> English "CARLOS, THE NEW YORK ARMED"
W $5C1A,2,2 -> French "CARLOS, LE GANGSTER ARME DE"
W $5C1C,2,2 -> English "ROBBER, HAS BEEN SPOTTED"
W $5C1E,2,2 -> French "NEW YORK, A ETE REPERE DANS"
W $5C20,2,2 -> English "IN A YELLOW SPORTS CAR,"
W $5C22,2,2 -> French "UNE VOITURE DE SPORT JAUNE"
W $5C24,2,2 -> English "ON THE FREEWAY.. OVER"
W $5C26,2,2 -> French "SUR L'AUTOROUTE... TERMINE."
B $5C28,1,1 Pause then run the block named by the next word
W $5C29,2,2 -> Three-way random choice
T $5C2B,28,27:n1 "WE'VE GOT AN EMERGENCY HERE."
T $5C47,26,25:n1 "CARLOS, THE NEW YORK ARMED"
T $5C61,24,23:n1 "ROBBER, HAS BEEN SPOTTED"
T $5C79,23,22:n1 "IN A YELLOW SPORTS CAR,"
T $5C90,21,20:n1 "ON THE FREEWAY.. OVER"
b $5CA5 [Stage 2] Arrest messages (English)
@ $5CA5 label=arrest_messages
B $5CA5,1,1 Frame delay before the first message
B $5CA6,1,1 Frame delay before the next message
B $5CA7,1,1 Style (single height)
W $5CA8,2,2 Screen position (offset into either screen buffer)
T $5CAA,27,26:n1 "OK! YOU ARE UNDER ARREST ON"
B $5CC5,1,1 Frame delay before the next message
B $5CC6,1,1 Style (single height)
W $5CC7,2,2 Screen position (offset into either screen buffer)
T $5CC9,27,26:n1 "SUSPICION OF ARMED ROBBERY."
B $5CE4,1,1 Frame delay before the next message
B $5CE5,1,1 End of messages
b $5CE6 [Stage 2] Nancy's perp description (French)
@ $5CE6 label=perp_description_french
T $5CE6,31,30:n1 "NOUS AVONS UNE URGENCE POUR TOI"
T $5D05,27,26:n1 "CARLOS, LE GANGSTER ARME DE"
T $5D20,27,26:n1 "NEW YORK, A ETE REPERE DANS"
T $5D3B,26,25:n1 "UNE VOITURE DE SPORT JAUNE"
T $5D55,27,26:n1 "SUR L'AUTOROUTE... TERMINE."
b $5D70 [Stage 2] Arrest messages (French)
@ $5D70 label=arrest_messages_french
B $5D70,1,1 Frame delay before the first message
B $5D71,1,1 Frame delay before the next message
B $5D72,1,1 Style (single height)
W $5D73,2,2 Screen position (offset into either screen buffer)
T $5D75,31,30:n1 "VOUS ETES EN ETAT D'ARRESTATION"
B $5D94,1,1 Frame delay before the next message
B $5D95,1,1 Style (single height)
W $5D96,2,2 Screen position (offset into either screen buffer)
T $5D98,29,28:n1 "SOUPCANNE DE VOL A MAIN ARMEE"
B $5DB5,1,1 Frame delay before the next message
B $5DB6,1,1 End of messages
b $5DB7 [Stage 2] Hittable hazards
@ $5DB7 label=hittable_objects_defs
B $5DB7,1,1 Collision width
W $5DB8,2,2 Address of level of detail table
B $5DBA,1,1 Collision width
W $5DBB,2,2 Address of level of detail table
b $5DBD [Stage 2] Object graphic definitions (right)
@ $5DBD label=right_hand_object_defs
N $5DBD Entry 1 (tunnel light)
B $5DBD,3,3 Hit coord max, hit coord min, impact speed cap
@ $5DC0 label=right_hand_handlers
W $5DC0,2,2 Argument for routine passed in DE
W $5DC2,2,2 -> Routine at #R$26BA@main
N $5DC4 Entry 2 (unused)
B $5DC4,3,3 Hit coord max, hit coord min, impact speed cap
W $5DC7,2,2 Argument for routine passed in DE
W $5DC9,2,2
N $5DCB Entry 3 (short pole)
B $5DCB,3,3 Hit coord max, hit coord min, impact speed cap
W $5DCE,2,2 Argument for routine passed in DE
W $5DD0,2,2 -> Routine at #R$25D9@main
N $5DD2 Entry 4 (huge rock)
B $5DD2,3,3 Hit coord max, hit coord min, impact speed cap
W $5DD5,2,2 Argument for routine passed in DE
W $5DD7,2,2 -> Routine at #R$25D9@main
N $5DD9 Entry 5 (palm tree)
B $5DD9,3,3 Hit coord max, hit coord min, impact speed cap
W $5DDC,2,2 Argument for routine passed in DE
W $5DDE,2,2 -> Routine at #R$25D9@main
N $5DE0 Entry 6 (leaves)
B $5DE0,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE3,2,2 Argument for routine passed in DE
W $5DE5,2,2 -> Routine at #R$25D9@main
N $5DE7 Entry 7 (double street lamp)
B $5DE7,3,3 Hit coord max, hit coord min, impact speed cap
W $5DEA,2,2 Argument for routine passed in DE
W $5DEC,2,2 -> Routine at #R$25D9@main
b $5DEE [Stage 2] Object graphic definitions (left)
@ $5DEE label=left_hand_object_defs
N $5DEE Entry 8 (tunnel light)
B $5DEE,3,3 Hit coord min, hit coord max, impact speed cap
@ $5DF1 label=left_hand_handlers
W $5DF1,2,2 Argument for routine passed in DE
W $5DF3,2,2 -> Routine at #R$26B5@main
N $5DF5 Entry 9 (unused)
B $5DF5,3,3 Hit coord min, hit coord max, impact speed cap
W $5DF8,2,2 Argument for routine passed in DE
W $5DFA,2,2
N $5DFC Entry 10 (short pole)
B $5DFC,3,3 Hit coord min, hit coord max, impact speed cap
W $5DFF,2,2 Argument for routine passed in DE
W $5E01,2,2 -> Routine at #R$25D4@main
N $5E03 Entry 11 (huge rock)
B $5E03,3,3 Hit coord min, hit coord max, impact speed cap
W $5E06,2,2 Argument for routine passed in DE
W $5E08,2,2 -> Routine at #R$25D4@main
N $5E0A Entry 12 (palm tree)
B $5E0A,3,3 Hit coord min, hit coord max, impact speed cap
W $5E0D,2,2 Argument for routine passed in DE
W $5E0F,2,2 -> Routine at #R$25D4@main
N $5E11 Entry 13 (leaves)
B $5E11,3,3 Hit coord min, hit coord max, impact speed cap
W $5E14,2,2 Argument for routine passed in DE
W $5E16,2,2 -> Routine at #R$25D4@main
N $5E18 Entry 14 (double street lamp)
B $5E18,3,3 Hit coord min, hit coord max, impact speed cap
W $5E1B,2,2 Argument for routine passed in DE
W $5E1D,2,2 -> Routine at #R$25D4@main
b $5E1F [Stage 2] Map curvature data (start section)
@ $5E1F label=stage2_map_start_curvature
B $5E1F,1,1 Curve Straight for 73 units
B $5E20,4,4
B $5E24,1,1 Curve Right for 24 units
B $5E25,1,1
B $5E26,1,1 Curve Right Hard for 27 units
B $5E27,1,1
B $5E28,1,1 Curve Right for 20 units
B $5E29,1,1
B $5E2A,1,1 Curve Straight for 59 units
B $5E2B,3,3
B $5E2E,1,1 Curve Left for 12 units
B $5E2F,1,1 Curve Left Hard for 59 units
B $5E30,3,3
B $5E33,1,1 Curve Left for 14 units
B $5E34,1,1 Curve Straight for 59 units
B $5E35,3,3
B $5E38,1,1 Curve Right for 16 units
B $5E39,1,1
B $5E3A,1,1 Curve Straight for 37 units
B $5E3B,2,2
B $5E3D,1,1 <Esc> Split
B $5E3E,1,1
W $5E3F,2,2 [$5FCC] Left target
W $5E41,2,2 [$60CF] Right target
b $5E43 [Stage 2] Map height data (start section)
@ $5E43 label=stage2_map_start_height
B $5E43,1,1 Level Road for 2 units
B $5E44,1,1 Going Up 1 for 7 units
B $5E45,1,1 Going Up 3 for 12 units
B $5E46,1,1 Going Up 1 for 3 units
B $5E47,1,1 Level Road for 3 units
B $5E48,1,1 Going Down 1 for 3 units
B $5E49,1,1 Going Down 3 for 20 units
B $5E4A,1,1
B $5E4B,1,1 Going Down 1 for 6 units
B $5E4C,1,1 Level Road for 55 units
B $5E4D,3,3
B $5E50,1,1 Going Up 1 for 4 units
B $5E51,1,1 Going Up 3 for 4 units
B $5E52,1,1 Going Up 5 for 12 units
B $5E53,1,1 Going Up 3 for 4 units
B $5E54,1,1 Going Up 1 for 3 units
B $5E55,1,1 Level Road for 44 units
B $5E56,2,2
B $5E58,1,1 Going Down 1 for 2 units
B $5E59,1,1 Going Down 3 for 8 units
B $5E5A,1,1 Going Down 5 for 7 units
B $5E5B,1,1 Going Down 3 for 2 units
B $5E5C,1,1 Going Down 1 for 3 units
B $5E5D,1,1 Level Road for 68 units
B $5E5E,4,2
B $5E62,1,1 Going Down 1 for 3 units
B $5E63,1,1 Going Down 3 for 6 units
B $5E64,1,1 Going Down 5 for 16 units
B $5E65,1,1
B $5E66,1,1 Going Down 3 for 3 units
B $5E67,1,1 Level Road for 3 units
B $5E68,1,1 Going Up 3 for 5 units
B $5E69,1,1 Going Up 5 for 4 units
B $5E6A,1,1 Going Up 7 for 14 units
B $5E6B,1,1 Going Up 5 for 4 units
B $5E6C,1,1 Going Down 5 for 4 units
B $5E6D,1,1 Going Down 3 for 14 units
B $5E6E,1,1 Going Down 1 for 3 units
B $5E6F,1,1 Level Road for 49 units
B $5E70,3,3
B $5E73,1,1 <Esc> Split
B $5E74,1,1
W $5E75,2,2 [$5FE2] Left target
W $5E77,2,2 [$60E2] Right target
b $5E79 [Stage 2] Map lanes data (start section)
@ $5E79 label=stage2_map_start_lanes
B $5E79,1,1 4 Lanes              [||||] {00} for 2 units
B $5E7A,1,1
B $5E7B,1,1 4-3 Narrowing R      [/|||] {8E} for 30 units
B $5E7C,1,1
B $5E7D,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $5E7E,1,1
B $5E7F,1,1 4 Lanes              [||||] {00} for 10 units
B $5E80,1,1
B $5E81,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $5E82,1,1
B $5E83,1,1 3 Lanes L            [|||]  {81} for 130 units
B $5E84,1,1
B $5E85,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $5E86,1,1
B $5E87,1,1 4 Lanes              [||||] {00} for 222 units
B $5E88,1,1
B $5E89,1,1 <Esc> Split
B $5E8A,1,1
W $5E8B,2,2 [$6007] Left target
W $5E8D,2,2 [$60F4] Right target
b $5E8F [Stage 2] Map hazards data (start section)
@ $5E8F label=stage2_map_start_hazards
B $5E8F,1,1 Wait for 38 units
B $5E90,1,1 Start Spawning HAZARD_1 Left
B $5E91,1,1
B $5E92,1,1 Wait for 2 units
B $5E93,1,1 Stop Spawning Hazards
B $5E94,1,1
B $5E95,1,1 Wait for 10 units
B $5E96,1,1 Start Spawning HAZARD_1 Left
B $5E97,1,1
B $5E98,1,1 Wait for 2 units
B $5E99,1,1 Stop Spawning Hazards
B $5E9A,1,1
B $5E9B,1,1 Wait for 45 units
B $5E9C,1,1 Start Spawning HAZARD_1 Right
B $5E9D,1,1
B $5E9E,1,1 Wait for 2 units
B $5E9F,1,1 Stop Spawning Hazards
B $5EA0,1,1
B $5EA1,1,1 Wait for 16 units
B $5EA2,1,1 Start Spawning HAZARD_1 Right
B $5EA3,1,1
B $5EA4,1,1 Wait for 2 units
B $5EA5,1,1 Stop Spawning Hazards
B $5EA6,1,1
B $5EA7,1,1 Wait for 8 units
B $5EA8,1,1 Start helicopter (pilot says turn left)
B $5EA9,1,1
B $5EAA,1,1 Wait for 19 units
B $5EAB,1,1 Start Spawning HAZARD_1 Left
B $5EAC,1,1
B $5EAD,1,1 Wait for 2 units
B $5EAE,1,1 Stop Spawning Hazards
B $5EAF,1,1
B $5EB0,1,1 Wait for 29 units
B $5EB1,1,1 Start Spawning HAZARD_1 Left
B $5EB2,1,1
B $5EB3,1,1 Wait for 2 units
B $5EB4,1,1 Stop Spawning Hazards
B $5EB5,1,1
B $5EB6,1,1 Wait for 13 units
B $5EB7,1,1 Disable Car Spawning
B $5EB8,1,1
B $5EB9,1,1 Wait for 9 units
B $5EBA,1,1 Set Floating Arrow to Left
B $5EBB,1,1
B $5EBC,1,1 Wait for 1 units
B $5EBD,1,1 <Esc> Split
B $5EBE,1,1
W $5EBF,2,2 [$601B] Left target
W $5EC1,2,2 [$610E] Right target
b $5EC3 [Stage 2] Map left object data (start section)
@ $5EC3 label=stage2_map_start_leftobjs
B $5EC3,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $5EC4,5,4,1
B $5EC9,1,1 LEAVES for 1 units
B $5ECA,1,1 EMPTY for 3 units
B $5ECB,1,1 LEAVES for 1 units
B $5ECC,1,1 EMPTY for 3 units
B $5ECD,1,1 LEAVES for 1 units
B $5ECE,1,1 Alternating (LEAVES, EMPTY) for 4 units
B $5ECF,4,1,3
B $5ED3,1,1 LEAVES for 4 units
B $5ED4,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $5ED5,6,3
B $5EDB,1,1 PALM_TREE for 14 units
B $5EDC,1,1 Alternating (PALM_TREE, EMPTY) for 8 units
B $5EDD,8,3,5
B $5EE5,1,1 PALM_TREE for 10 units
B $5EE6,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5EE7,4,1,3
B $5EEB,1,1 PALM_TREE for 4 units
B $5EEC,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5EED,4,3,1
B $5EF1,1,1 PALM_TREE for 4 units
B $5EF2,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $5EF3,6,5,1
B $5EF9,1,1 PALM_TREE for 8 units
B $5EFA,1,1 EMPTY for 3 units
B $5EFB,1,1 PALM_TREE for 1 units
B $5EFC,1,1 EMPTY for 1 units
B $5EFD,1,1 PALM_TREE for 1 units
B $5EFE,1,1 EMPTY for 3 units
B $5EFF,1,1 PALM_TREE for 1 units
B $5F00,1,1 EMPTY for 1 units
B $5F01,1,1 PALM_TREE for 1 units
B $5F02,1,1 EMPTY for 3 units
B $5F03,1,1 PALM_TREE for 1 units
B $5F04,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5F05,4,3,1
B $5F09,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $5F0A,5,5
B $5F0F,1,1 LEAVES for 4 units
B $5F10,1,1 EMPTY for 3 units
B $5F11,1,1 PALM_TREE for 1 units
B $5F12,1,1 EMPTY for 1 units
B $5F13,1,1 LEAVES for 1 units
B $5F14,1,1 EMPTY for 1 units
B $5F15,1,1 Alternating (EMPTY, LEAVES) for 4 units
B $5F16,4,2
B $5F1A,1,1 EMPTY for 2 units
B $5F1B,1,1 PALM_TREE for 1 units
B $5F1C,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 36 units
B $5F1D,36,3,5,3,5,3,5,3,5,3,1
B $5F41,1,1 DOUBLE_STREET_LAMP for 8 units
B $5F42,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $5F43,4,4
B $5F47,1,1 DOUBLE_STREET_LAMP for 6 units
B $5F48,1,1 EMPTY for 3 units
B $5F49,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F4A,1,1 EMPTY for 1 units
B $5F4B,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F4C,1,1 EMPTY for 3 units
B $5F4D,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F4E,1,1 EMPTY for 1 units
B $5F4F,1,1 <Esc> Split
B $5F50,1,1
W $5F51,2,2 [$603B] Left target
W $5F53,2,2 [$6125] Right target
b $5F55 [Stage 2] Map right object data (start section)
@ $5F55 label=stage2_map_start_rightobjs
B $5F55,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 8 units
B $5F56,8,2,6
B $5F5E,1,1 DOUBLE_STREET_LAMP for 3 units
B $5F5F,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5F60,4,4
B $5F64,1,1 PALM_TREE for 8 units
B $5F65,1,1 EMPTY for 3 units
B $5F66,1,1 PALM_TREE for 1 units
B $5F67,1,1 EMPTY for 1 units
B $5F68,1,1 PALM_TREE for 1 units
B $5F69,1,1 EMPTY for 3 units
B $5F6A,1,1 PALM_TREE for 1 units
B $5F6B,1,1 EMPTY for 3 units
B $5F6C,1,1 PALM_TREE for 1 units
B $5F6D,1,1 EMPTY for 1 units
B $5F6E,1,1 PALM_TREE for 1 units
B $5F6F,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $5F70,6,6
B $5F76,1,1 LEAVES for 4 units
B $5F77,1,1 EMPTY for 3 units
B $5F78,1,1 LEAVES for 1 units
B $5F79,1,1 EMPTY for 3 units
B $5F7A,1,1 LEAVES for 1 units
B $5F7B,1,1 EMPTY for 1 units
B $5F7C,1,1 LEAVES for 1 units
B $5F7D,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $5F7E,4,2
B $5F82,1,1 DOUBLE_STREET_LAMP for 4 units
B $5F83,1,1 EMPTY for 3 units
B $5F84,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F85,1,1 EMPTY for 3 units
B $5F86,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F87,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $5F88,4,4
B $5F8C,1,1 DOUBLE_STREET_LAMP for 4 units
B $5F8D,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5F8E,5,2,3
B $5F93,1,1 PALM_TREE for 22 units
B $5F94,1,1 EMPTY for 3 units
B $5F95,1,1 PALM_TREE for 1 units
B $5F96,1,1 EMPTY for 1 units
B $5F97,1,1 PALM_TREE for 1 units
B $5F98,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $5F99,4,4
B $5F9D,1,1 PALM_TREE for 14 units
B $5F9E,1,1 EMPTY for 3 units
B $5F9F,1,1 PALM_TREE for 1 units
B $5FA0,1,1 EMPTY for 3 units
B $5FA1,1,1 Alternating (EMPTY, DOUBLE_STREET_LAMP) for 30 units
B $5FA2,30,6,2,6,2,6,2,6
B $5FC0,1,1 EMPTY for 6 units
B $5FC1,1,1 DOUBLE_STREET_LAMP for 1 units
B $5FC2,1,1 EMPTY for 1 units
B $5FC3,1,1 DOUBLE_STREET_LAMP for 1 units
B $5FC4,1,1 EMPTY for 21 units
B $5FC5,1,1
B $5FC6,1,1 <Esc> Split
B $5FC7,1,1
W $5FC8,2,2 [$608C] Left target
W $5FCA,2,2 [$6163] Right target
b $5FCC [Stage 2] Map curvature data (left section)
@ $5FCC label=stage2_map_left_curvature
B $5FCC,1,1 Curve Straight for 39 units
B $5FCD,2,2
B $5FCF,1,1 Curve Right for 33 units
B $5FD0,2,2
B $5FD2,1,1 Curve Straight for 29 units
B $5FD3,1,1
B $5FD4,1,1 Curve Right for 13 units
B $5FD5,1,1 Curve Right Hard for 8 units
B $5FD6,1,1 Curve Right for 8 units
B $5FD7,1,1 Curve Straight for 21 units
B $5FD8,1,1
B $5FD9,1,1 Curve Left for 14 units
B $5FDA,1,1 Curve Straight for 15 units
B $5FDB,1,1 Curve Right for 21 units
B $5FDC,1,1
B $5FDD,1,1 Curve Straight for 9 units
B $5FDE,1,1 <Esc> Jump
B $5FDF,1,1
W $5FE0,2,2 [$619E] Target
b $5FE2 [Stage 2] Map height data (left section)
@ $5FE2 label=stage2_map_left_height
B $5FE2,1,1 Going Up 3 for 8 units
B $5FE3,1,1 Going Up 5 for 6 units
B $5FE4,1,1 Going Up 7 for 7 units
B $5FE5,1,1 Going Up 5 for 2 units
B $5FE6,1,1 Going Up 3 for 3 units
B $5FE7,1,1 Going Up 1 for 1 units
B $5FE8,1,1 Going Down 1 for 2 units
B $5FE9,1,1 Going Down 3 for 2 units
B $5FEA,1,1 Going Down 5 for 35 units
B $5FEB,2,2
B $5FED,1,1 Going Down 3 for 2 units
B $5FEE,1,1 Going Down 1 for 2 units
B $5FEF,1,1 Going Up 1 for 2 units
B $5FF0,1,1 Going Up 3 for 2 units
B $5FF1,1,1 Going Up 5 for 48 units
B $5FF2,3,3
B $5FF5,1,1 Going Up 3 for 35 units
B $5FF6,2,2
B $5FF8,1,1 Going Up 1 for 1 units
B $5FF9,1,1 Level Road for 1 units
B $5FFA,1,1 Going Down 1 for 1 units
B $5FFB,1,1 Going Down 3 for 1 units
B $5FFC,1,1 Going Down 5 for 16 units
B $5FFD,1,1
B $5FFE,1,1 Going Down 7 for 11 units
B $5FFF,1,1 Going Down 5 for 20 units
B $6000,1,1
B $6001,1,1 Going Down 3 for 1 units
B $6002,1,1 Going Down 1 for 1 units
B $6003,1,1 <Esc> Jump
B $6004,1,1
W $6005,2,2 [$61B1] Target
b $6007 [Stage 2] Map lanes data (left section)
@ $6007 label=stage2_map_left_lanes
B $6007,1,1 4 Lanes              [||||] {00} for 78 units
B $6008,1,1
B $6009,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $600A,1,1
B $600B,1,1 3 Lanes L            [|||]  {81} for 10 units
B $600C,1,1
B $600D,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $600E,1,1
B $600F,1,1 4 Lanes              [||||] {00} for 42 units
B $6010,1,1
B $6011,1,1 4-3 Narrowing R      [/|||] {8E} for 4 units
B $6012,1,1
B $6013,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $6014,1,1
B $6015,1,1 4 Lanes              [||||] {00} for 70 units
B $6016,1,1
B $6017,1,1 <Esc> Jump
B $6018,1,1
W $6019,2,2 [$61C2] Target
b $601B [Stage 2] Map hazards data (left section)
@ $601B label=stage2_map_left_hazards
B $601B,1,1 Wait for 10 units
B $601C,1,1 Enable Car Spawning
B $601D,1,1
B $601E,1,1 Wait for 11 units
B $601F,1,1 Start Spawning HAZARD_2 Both Sides
B $6020,1,1
B $6021,1,1 Wait for 1 units
B $6022,1,1 Stop Spawning Hazards
B $6023,1,1
B $6024,1,1 Wait for 6 units
B $6025,1,1 Start Spawning HAZARD_2 Both Sides
B $6026,1,1
B $6027,1,1 Wait for 1 units
B $6028,1,1 Stop Spawning Hazards
B $6029,1,1
B $602A,1,1 Wait for 9 units
B $602B,1,1 Start Spawning HAZARD_1 Right
B $602C,1,1
B $602D,1,1 Wait for 2 units
B $602E,1,1 Stop Spawning Hazards
B $602F,1,1
B $6030,1,1 Wait for 50 units
B $6031,1,1 Stop helicopter
B $6032,1,1
B $6033,1,1 Wait for 1 units
B $6034,1,1 Stop Spawning Hazards
B $6035,1,1
B $6036,1,1 Wait for 14 units
B $6037,1,1 <Esc> Jump
B $6038,1,1
W $6039,2,2 [$61D6] Target
b $603B [Stage 2] Map left object data (left section)
@ $603B label=stage2_map_left_leftobjs
B $603B,1,1 Alternating (PALM_TREE, EMPTY) for 16 units
B $603C,15,4*3,3
B $604B,1,1 PALM_TREE for 1 units
B $604C,1,1 EMPTY for 5 units
B $604D,1,1 PALM_TREE for 1 units
B $604E,1,1 EMPTY for 1 units
B $604F,1,1 PALM_TREE for 1 units
B $6050,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $6051,6,6
B $6057,1,1 PALM_TREE for 4 units
B $6058,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $6059,6,6
B $605F,1,1 PALM_TREE for 4 units
B $6060,1,1 EMPTY for 3 units
B $6061,1,1 PALM_TREE for 1 units
B $6062,1,1 EMPTY for 3 units
B $6063,1,1 PALM_TREE for 1 units
B $6064,1,1 EMPTY for 3 units
B $6065,1,1 PALM_TREE for 1 units
B $6066,1,1 EMPTY for 3 units
B $6067,1,1 PALM_TREE for 1 units
B $6068,1,1 Alternating (LEAVES, EMPTY) for 4 units
B $6069,4,4
B $606D,1,1 LEAVES for 4 units
B $606E,1,1 EMPTY for 3 units
B $606F,1,1 LEAVES for 1 units
B $6070,1,1 Alternating (LEAVES, EMPTY) for 4 units
B $6071,4,4
B $6075,1,1 LEAVES for 4 units
B $6076,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $6077,6,1,5
B $607D,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $607E,3,2,1
B $6081,1,1 LEAVES for 4 units
B $6082,1,1 EMPTY for 1 units
B $6083,1,1 PALM_TREE for 1 units
B $6084,1,1 EMPTY for 3 units
B $6085,1,1 LEAVES for 1 units
B $6086,1,1 EMPTY for 3 units
B $6087,1,1 PALM_TREE for 1 units
B $6088,1,1 <Esc> Jump
B $6089,1,1
W $608A,2,2 [$61DB] Target
b $608C [Stage 2] Map right object data (left section)
@ $608C label=stage2_map_left_rightobjs
B $608C,1,1 EMPTY for 16 units
B $608D,1,1
B $608E,1,1 DOUBLE_STREET_LAMP for 1 units
B $608F,1,1 EMPTY for 3 units
B $6090,1,1 DOUBLE_STREET_LAMP for 1 units
B $6091,1,1 EMPTY for 3 units
B $6092,1,1 DOUBLE_STREET_LAMP for 1 units
B $6093,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $6094,4,4
B $6098,1,1 DOUBLE_STREET_LAMP for 4 units
B $6099,1,1 EMPTY for 3 units
B $609A,1,1 DOUBLE_STREET_LAMP for 1 units
B $609B,1,1 EMPTY for 3 units
B $609C,1,1 DOUBLE_STREET_LAMP for 1 units
B $609D,1,1 EMPTY for 3 units
B $609E,1,1 DOUBLE_STREET_LAMP for 1 units
B $609F,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 6 units
B $60A0,6,6
B $60A6,1,1 DOUBLE_STREET_LAMP for 4 units
B $60A7,1,1 EMPTY for 3 units
B $60A8,1,1 DOUBLE_STREET_LAMP for 1 units
B $60A9,1,1 EMPTY for 3 units
B $60AA,1,1 LEAVES for 1 units
B $60AB,1,1 EMPTY for 1 units
B $60AC,1,1 Alternating (EMPTY, LEAVES) for 6 units
B $60AD,6,3
B $60B3,1,1 EMPTY for 4 units
B $60B4,1,1 Alternating (EMPTY, DOUBLE_STREET_LAMP) for 6 units
B $60B5,6,3
B $60BB,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $60BC,4,4
B $60C0,1,1 DOUBLE_STREET_LAMP for 5 units
B $60C1,1,1 EMPTY for 3 units
B $60C2,1,1 DOUBLE_STREET_LAMP for 1 units
B $60C3,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $60C4,4,4
B $60C8,1,1 DOUBLE_STREET_LAMP for 4 units
B $60C9,1,1 EMPTY for 3 units
B $60CA,1,1 DOUBLE_STREET_LAMP for 1 units
B $60CB,1,1 <Esc> Jump
B $60CC,1,1
W $60CD,2,2 [$61FB] Target
b $60CF [Stage 2] Map curvature data (right section)
@ $60CF label=stage2_map_right_curvature
B $60CF,1,1 Curve Straight for 84 units
B $60D0,5,5
B $60D5,1,1 Curve Left for 97 units
B $60D6,6,2,4
B $60DC,1,1 Curve Straight for 29 units
B $60DD,1,1
B $60DE,1,1 <Esc> Jump
B $60DF,1,1
W $60E0,2,2 [$619E] Target
b $60E2 [Stage 2] Map height data (right section)
@ $60E2 label=stage2_map_right_height
B $60E2,1,1 Level Road for 210 units
B $60E3,13,5,3,5
B $60F0,1,1 <Esc> Jump
B $60F1,1,1
W $60F2,2,2 [$61B1] Target
b $60F4 [Stage 2] Map lanes data (right section)
@ $60F4 label=stage2_map_right_lanes
B $60F4,1,1 4 Lanes              [||||] {00} for 6 units
B $60F5,1,1
B $60F6,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $60F7,1,1
B $60F8,1,1 3 Lanes L            [|||]  {81} for 8 units
B $60F9,1,1
B $60FA,1,1 Tunnel start                {45} for 44 units
B $60FB,1,1
B $60FC,1,1 Tunnel exit                 {59} for 2 units
B $60FD,1,1
B $60FE,1,1 3 Lanes L            [|||]  {81} for 40 units
B $60FF,1,1
B $6100,1,1 [3D] for 2 units
B $6101,1,1
B $6102,1,1 2 Lanes L            [||]   {01} for 38 units
B $6103,1,1
B $6104,1,1 2-3 Widening L       [\||]  {2D} for 2 units
B $6105,1,1
B $6106,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6107,1,1
B $6108,1,1 4 Lanes              [||||] {00} for 64 units
B $6109,1,1
B $610A,1,1 <Esc> Jump
B $610B,1,1
W $610C,2,2 [$61C2] Target
b $610E [Stage 2] Map hazards data (right section)
@ $610E label=stage2_map_right_hazards
B $610E,1,1 Wait for 5 units
B $610F,1,1 Stop helicopter
B $6110,1,1
B $6111,1,1 Wait for 7 units
B $6112,1,1 Enable Car Spawning
B $6113,1,1
B $6114,1,1 Wait for 59 units
B $6115,1,1 Start Spawning HAZARD_2 Left
B $6116,1,1
B $6117,1,1 Wait for 1 units
B $6118,1,1 Stop Spawning Hazards
B $6119,1,1
B $611A,1,1 Wait for 22 units
B $611B,1,1 Start Spawning HAZARD_1 Both Sides
B $611C,1,1
B $611D,1,1 Wait for 4 units
B $611E,1,1 Stop Spawning Hazards
B $611F,1,1
B $6120,1,1 Wait for 7 units
B $6121,1,1 <Esc> Jump
B $6122,1,1
W $6123,2,2 [$61D6] Target
b $6125 [Stage 2] Map left object data (right section)
@ $6125 label=stage2_map_right_leftobjs
B $6125,1,1 EMPTY for 9 units
B $6126,1,1 TUNNEL_LIGHT for 22 units
B $6127,1,1
B $6128,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 10 units
B $6129,10,7,1,2
B $6133,1,1 DOUBLE_STREET_LAMP for 6 units
B $6134,1,1 EMPTY for 3 units
B $6135,1,1 DOUBLE_STREET_LAMP for 1 units
B $6136,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 12 units
B $6137,12,1,7,1,3
B $6143,1,1 DOUBLE_STREET_LAMP for 4 units
B $6144,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $6145,6,3
B $614B,1,1 LEAVES for 6 units
B $614C,1,1 EMPTY for 3 units
B $614D,1,1 LEAVES for 1 units
B $614E,1,1 Alternating (LEAVES, EMPTY) for 8 units
B $614F,8,1,7
B $6157,1,1 LEAVES for 4 units
B $6158,1,1 Alternating (LEAVES, EMPTY) for 4 units
B $6159,4,4
B $615D,1,1 LEAVES for 4 units
B $615E,1,1 EMPTY for 2 units
B $615F,1,1 <Esc> Jump
B $6160,1,1
W $6161,2,2 [$61DB] Target
b $6163 [Stage 2] Map right object data (right section)
@ $6163 label=stage2_map_right_rightobjs
B $6163,1,1 EMPTY for 9 units
B $6164,1,1 TUNNEL_LIGHT for 22 units
B $6165,1,1
B $6166,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $6167,6,1,5
B $616D,1,1 PALM_TREE for 14 units
B $616E,1,1 EMPTY for 3 units
B $616F,1,1 PALM_TREE for 1 units
B $6170,1,1 EMPTY for 1 units
B $6171,1,1 PALM_TREE for 1 units
B $6172,1,1 Alternating (PALM_TREE, EMPTY) for 6 units
B $6173,6,5,1
B $6179,1,1 PALM_TREE for 4 units
B $617A,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $617B,4,4
B $617F,1,1 PALM_TREE for 4 units
B $6180,1,1 EMPTY for 3 units
B $6181,1,1 PALM_TREE for 1 units
B $6182,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 22 units
B $6183,22,5,3,5,3,5,1
B $6199,1,1 DOUBLE_STREET_LAMP for 4 units
B $619A,1,1 <Esc> Jump
B $619B,1,1
W $619C,2,2 [$61FB] Target
b $619E [Stage 2] Map curvature data (merge section)
@ $619E label=stage2_map_merge_curvature
B $619E,1,1 Curve Straight for 28 units
B $619F,1,1
B $61A0,1,1 Curve Right Hard for 22 units
B $61A1,1,1
B $61A2,1,1 Curve Straight for 8 units
B $61A3,1,1 Curve Left Hard for 26 units
B $61A4,1,1
B $61A5,1,1 Curve Straight for 12 units
B $61A6,1,1 Curve Right for 42 units
B $61A7,2,1
B $61A9,1,1 Curve Straight for 52 units
B $61AA,3,3
B $61AD,1,1 <Esc> Jump
B $61AE,1,1
W $61AF,2,2 [$6207] Target
b $61B1 [Stage 2] Map height data (merge section)
@ $61B1 label=stage2_map_merge_height
B $61B1,1,1 Level Road for 190 units
B $61B2,12,6,2,4
B $61BE,1,1 <Esc> Jump
B $61BF,1,1
W $61C0,2,2 [$622F] Target
b $61C2 [Stage 2] Map lanes data (merge section)
@ $61C2 label=stage2_map_merge_lanes
B $61C2,1,1 4 Lanes              [||||] {00} for 8 units
B $61C3,1,1
B $61C4,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $61C5,1,1
B $61C6,1,1 3 Lanes L            [|||]  {81} for 10 units
B $61C7,1,1
B $61C8,1,1 Tunnel start                {45} for 122 units
B $61C9,1,1
B $61CA,1,1 Tunnel exit                 {59} for 2 units
B $61CB,1,1
B $61CC,1,1 3 Lanes L            [|||]  {81} for 10 units
B $61CD,1,1
B $61CE,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $61CF,1,1
B $61D0,1,1 4 Lanes              [||||] {00} for 34 units
B $61D1,1,1
B $61D2,1,1 <Esc> Jump
B $61D3,1,1
W $61D4,2,2 [$6273] Target
b $61D6 [Stage 2] Map hazards data (merge section)
@ $61D6 label=stage2_map_merge_hazards
B $61D6,1,1 Wait for 95 units
B $61D7,1,1 <Esc> Jump
B $61D8,1,1
W $61D9,2,2 [$6283] Target
b $61DB [Stage 2] Map left object data (merge section)
@ $61DB label=stage2_map_merge_leftobjs
B $61DB,1,1 EMPTY for 11 units
B $61DC,1,1 TUNNEL_LIGHT for 14 units
B $61DD,1,1 EMPTY for 21 units
B $61DE,1,1
B $61DF,1,1 TUNNEL_LIGHT for 26 units
B $61E0,1,1
B $61E1,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 20 units
B $61E2,20,6,2,6,2,4
B $61F6,1,1 DOUBLE_STREET_LAMP for 3 units
B $61F7,1,1 <Esc> Jump
B $61F8,1,1
W $61F9,2,2 [$62A6] Target
b $61FB [Stage 2] Map right object data (merge section)
@ $61FB label=stage2_map_merge_rightobjs
B $61FB,1,1 EMPTY for 26 units
B $61FC,1,1
B $61FD,1,1 TUNNEL_LIGHT for 19 units
B $61FE,1,1
B $61FF,1,1 EMPTY for 50 units
B $6200,3,3
B $6203,1,1 <Esc> Jump
B $6204,1,1
W $6205,2,2 [$632E] Target
b $6207 [Stage 2] Map curvature data (loop section)
@ $6207 label=stage2_map_loop_curvature
B $6207,1,1 Curve Straight for 28 units
B $6208,1,1
B $6209,1,1 Curve Right for 37 units
B $620A,2,2
B $620C,1,1 Curve Straight for 23 units
B $620D,1,1
B $620E,1,1 Curve Left for 8 units
B $620F,1,1 Curve Left Hard for 14 units
B $6210,1,1 Curve Left for 31 units
B $6211,2,2
B $6213,1,1 Curve Straight for 31 units
B $6214,2,2
B $6216,1,1 Curve Left for 49 units
B $6217,3,1,2
B $621A,1,1 Curve Straight for 59 units
B $621B,3,3
B $621E,1,1 Curve Right Hard for 34 units
B $621F,2,1
B $6221,1,1 Curve Right for 27 units
B $6222,1,1
B $6223,1,1 Curve Straight for 59 units
B $6224,3,3
B $6227,1,1 Curve Left for 41 units
B $6228,2,2
B $622A,1,1 Curve Straight for 9 units
B $622B,1,1 <Esc> Loop
B $622C,1,1
W $622D,2,2 [$6207] Target
b $622F [Stage 2] Map height data (loop section)
@ $622F label=stage2_map_loop_height
B $622F,1,1 Level Road for 11 units
B $6230,1,1 Going Up 3 for 14 units
B $6231,1,1 Going Down 5 for 20 units
B $6232,1,1
B $6233,1,1 Going Up 3 for 20 units
B $6234,1,1
B $6235,1,1 Going Up 5 for 3 units
B $6236,1,1 Going Up 7 for 4 units
B $6237,1,1 Going Down 5 for 5 units
B $6238,1,1 Going Down 3 for 2 units
B $6239,1,1 Level Road for 67 units
B $623A,4,4
B $623E,1,1 Going Down 1 for 1 units
B $623F,1,1 Going Down 3 for 1 units
B $6240,1,1 Going Down 5 for 4 units
B $6241,1,1 Going Down 3 for 1 units
B $6242,1,1 Going Up 3 for 1 units
B $6243,1,1 Going Up 5 for 1 units
B $6244,1,1 Going Up 7 for 10 units
B $6245,1,1 Going Up 5 for 2 units
B $6246,1,1 Going Down 3 for 4 units
B $6247,1,1 Going Down 5 for 11 units
B $6248,1,1 Going Down 3 for 1 units
B $6249,1,1 Going Down 1 for 1 units
B $624A,1,1 Level Road for 34 units
B $624B,2,2
B $624D,1,1 Going Up 3 for 9 units
B $624E,1,1 Going Down 3 for 16 units
B $624F,1,1
B $6250,1,1 Going Up 3 for 7 units
B $6251,1,1 Going Up 7 for 3 units
B $6252,1,1 Going Up 5 for 1 units
B $6253,1,1 Going Up 3 for 1 units
B $6254,1,1 Level Road for 13 units
B $6255,1,1 Going Down 1 for 2 units
B $6256,1,1 Going Down 3 for 12 units
B $6257,1,1 Level Road for 82 units
B $6258,5,5
B $625D,1,1 Going Up 3 for 1 units
B $625E,1,1 Going Up 5 for 1 units
B $625F,1,1 Going Up 7 for 3 units
B $6260,1,1 Going Up 5 for 1 units
B $6261,1,1 Going Up 3 for 1 units
B $6262,1,1 Going Up 1 for 1 units
B $6263,1,1 Going Down 1 for 1 units
B $6264,1,1 Going Down 3 for 1 units
B $6265,1,1 Going Down 5 for 1 units
B $6266,1,1 Going Down 7 for 2 units
B $6267,1,1 Going Down 5 for 2 units
B $6268,1,1 Going Down 3 for 2 units
B $6269,1,1 Going Down 1 for 1 units
B $626A,1,1 Level Road for 68 units
B $626B,4,4
B $626F,1,1 <Esc> Loop
B $6270,1,1
W $6271,2,2 [$622F] Target
b $6273 [Stage 2] Map lanes data (loop section)
@ $6273 label=stage2_map_loop_lanes
B $6273,1,1 4 Lanes              [||||] {00} for 92 units
B $6274,1,1
B $6275,1,1 3 Lanes L            [|||]  {81} for 46 units
B $6276,1,1
B $6277,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6278,1,1
B $6279,1,1 4 Lanes              [||||] {00} for 102 units
B $627A,1,1
B $627B,1,1 3 Lanes R             [|||] {82} for 6 units
B $627C,1,1
B $627D,1,1 4 Lanes              [||||] {00} for 202 units
B $627E,1,1
B $627F,1,1 <Esc> Loop
B $6280,1,1
W $6281,2,2 [$6273] Target
b $6283 [Stage 2] Map hazards data (loop section)
@ $6283 label=stage2_map_loop_hazards
B $6283,1,1 Wait for 19 units
B $6284,1,1 Start Spawning HAZARD_1 Left
B $6285,1,1
B $6286,1,1 Wait for 3 units
B $6287,1,1 Stop Spawning Hazards
B $6288,1,1
B $6289,1,1 Wait for 23 units
B $628A,1,1 Start Spawning HAZARD_2 Right
B $628B,1,1
B $628C,1,1 Wait for 2 units
B $628D,1,1 Stop Spawning Hazards
B $628E,1,1
B $628F,1,1 Wait for 54 units
B $6290,1,1 Start Spawning HAZARD_1 Right
B $6291,1,1
B $6292,1,1 Wait for 2 units
B $6293,1,1 Stop Spawning Hazards
B $6294,1,1
B $6295,1,1 Wait for 18 units
B $6296,1,1 Start Spawning HAZARD_2 Left
B $6297,1,1
B $6298,1,1 Wait for 1 units
B $6299,1,1 Stop Spawning Hazards
B $629A,1,1
B $629B,1,1 Wait for 2 units
B $629C,1,1 Start Spawning HAZARD_2 Left
B $629D,1,1
B $629E,1,1 Wait for 1 units
B $629F,1,1 Stop Spawning Hazards
B $62A0,1,1
B $62A1,1,1 Wait for 100 units
B $62A2,1,1 <Esc> Loop
B $62A3,1,1
W $62A4,2,2 [$6283] Target
b $62A6 [Stage 2] Map left object data (loop section)
@ $62A6 label=stage2_map_loop_leftobjs
B $62A6,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 4 units
B $62A7,3,1,2
B $62AA,1,1 DOUBLE_STREET_LAMP for 1 units
B $62AB,1,1 Alternating (HUGE_ROCK, EMPTY) for 30 units
B $62AC,30,4*7,2
B $62CA,1,1 HUGE_ROCK for 6 units
B $62CB,1,1 Alternating (PALM_TREE, EMPTY) for 8 units
B $62CC,8,4
B $62D4,1,1 PALM_TREE for 4 units
B $62D5,1,1 EMPTY for 3 units
B $62D6,1,1 LEAVES for 1 units
B $62D7,1,1 EMPTY for 1 units
B $62D8,1,1 LEAVES for 1 units
B $62D9,1,1 EMPTY for 3 units
B $62DA,1,1 LEAVES for 1 units
B $62DB,1,1 Alternating (LEAVES, EMPTY) for 6 units
B $62DC,6,4,2
B $62E2,1,1 LEAVES for 10 units
B $62E3,1,1 Alternating (PALM_TREE, EMPTY) for 14 units
B $62E4,15,4*3,3
B $62F3,1,1 PALM_TREE for 24 units
B $62F4,1,1 Alternating (HUGE_ROCK, EMPTY) for 26 units
B $62F5,29,3,5,3,5,3,5,3,2
B $6312,1,1 HUGE_ROCK for 48 units
B $6313,1,1 EMPTY for 3 units
B $6314,1,1 HUGE_ROCK for 1 units
B $6315,1,1 EMPTY for 3 units
B $6316,1,1 HUGE_ROCK for 1 units
B $6317,1,1 Alternating (HUGE_ROCK, EMPTY) for 12 units
B $6318,12,8,4
B $6324,1,1 HUGE_ROCK for 4 units
B $6325,1,1 EMPTY for 3 units
B $6326,1,1 HUGE_ROCK for 1 units
B $6327,1,1 EMPTY for 3 units
B $6328,1,1 HUGE_ROCK for 1 units
B $6329,1,1 EMPTY for 2 units
B $632A,1,1 <Esc> Loop
B $632B,1,1
W $632C,2,2 [$62A6] Target
b $632E [Stage 2] Map right object data (loop section)
@ $632E label=stage2_map_loop_rightobjs
B $632E,1,1 EMPTY for 2 units
B $632F,1,1 LEAVES for 1 units
B $6330,1,1 EMPTY for 3 units
B $6331,1,1 LEAVES for 1 units
B $6332,1,1 EMPTY for 3 units
B $6333,1,1 LEAVES for 1 units
B $6334,1,1 EMPTY for 1 units
B $6335,1,1 LEAVES for 1 units
B $6336,1,1 EMPTY for 3 units
B $6337,1,1 LEAVES for 1 units
B $6338,1,1 EMPTY for 3 units
B $6339,1,1 LEAVES for 1 units
B $633A,1,1 EMPTY for 7 units
B $633B,1,1 PALM_TREE for 1 units
B $633C,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $633D,4,3,1
B $6341,1,1 PALM_TREE for 4 units
B $6342,1,1 Alternating (HUGE_ROCK, EMPTY) for 48 units
B $6343,48,5,8*5,3
B $6373,1,1 HUGE_ROCK for 10 units
B $6374,1,1 Alternating (HUGE_ROCK, EMPTY) for 52 units
B $6375,52,3,5,3,5,3,5,3,5,3,5,3,5,3,1
B $63A9,1,1 HUGE_ROCK for 6 units
B $63AA,1,1 Alternating (PALM_TREE, EMPTY) for 4 units
B $63AB,4,4
B $63AF,1,1 PALM_TREE for 4 units
B $63B0,1,1 Alternating (HUGE_ROCK, EMPTY) for 8 units
B $63B1,8,7,1
B $63B9,1,1 HUGE_ROCK for 4 units
B $63BA,1,1 Alternating (HUGE_ROCK, EMPTY) for 12 units
B $63BB,12,5,3,4
B $63C7,1,1 HUGE_ROCK for 8 units
B $63C8,1,1 EMPTY for 3 units
B $63C9,1,1 HUGE_ROCK for 1 units
B $63CA,1,1 EMPTY for 3 units
B $63CB,1,1 HUGE_ROCK for 1 units
B $63CC,1,1 EMPTY for 3 units
B $63CD,1,1 HUGE_ROCK for 1 units
B $63CE,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 10 units
B $63CF,10,1,7,1
B $63D9,1,1 DOUBLE_STREET_LAMP for 10 units
B $63DA,1,1 <Esc> Loop
B $63DB,1,1
W $63DC,2,2 [$632E] Target
b $63DE [Stage 2] Graphics definitions and bitmaps
D $63DE Five byte definitions (width, flags, height, bitmap), the depth sets that choose between them and the bitmaps themselves. The bitmaps are unmasked.
@ $63DE label=perp_s_car_lods
N $63DE Perp's car LOD 1
B $63DE,1,1 Width (bytes)
B $63DF,1,1 Flags
B $63E0,1,1 Height (pixels)
W $63E1,2,2 Bitmap
N $63E3 Perp's car LOD 2
B $63E3,1,1 Width (bytes)
B $63E4,1,1 Flags
B $63E5,1,1 Height (pixels)
W $63E6,2,2 Bitmap
N $63E8 Perp's car LOD 3
B $63E8,1,1 Width (bytes)
B $63E9,1,1 Flags
B $63EA,1,1 Height (pixels)
W $63EB,2,2 Bitmap
N $63ED Perp's car LOD 4
B $63ED,1,1 Width (bytes)
B $63EE,1,1 Flags
B $63EF,1,1 Height (pixels)
W $63F0,2,2 Bitmap
N $63F2 Perp's car LOD 5
B $63F2,1,1 Width (bytes)
B $63F3,1,1 Flags
B $63F4,1,1 Height (pixels)
W $63F5,2,2 Bitmap
N $63F7 Perp's car LOD 6
B $63F7,1,1 Width (bytes)
B $63F8,1,1 Flags
B $63F9,1,1 Height (pixels)
W $63FA,2,2 Bitmap
@ $63FC label=traffic_vehicle_2_lods
N $63FC Traffic vehicle 2 LOD 1
B $63FC,1,1 Width (bytes)
B $63FD,1,1 Flags
B $63FE,1,1 Height (pixels)
W $63FF,2,2 Bitmap
N $6401 Traffic vehicle 2 LOD 2
B $6401,1,1 Width (bytes)
B $6402,1,1 Flags
B $6403,1,1 Height (pixels)
W $6404,2,2 Bitmap
N $6406 Traffic vehicle 2 LOD 3
B $6406,1,1 Width (bytes)
B $6407,1,1 Flags
B $6408,1,1 Height (pixels)
W $6409,2,2 Bitmap
N $640B Traffic vehicle 2 LOD 4
B $640B,1,1 Width (bytes)
B $640C,1,1 Flags
B $640D,1,1 Height (pixels)
W $640E,2,2 Bitmap
N $6410 Traffic vehicle 2 LOD 5
B $6410,1,1 Width (bytes)
B $6411,1,1 Flags
B $6412,1,1 Height (pixels)
W $6413,2,2 Bitmap
N $6415 Traffic vehicle 2 LOD 6
B $6415,1,1 Width (bytes)
B $6416,1,1 Flags
B $6417,1,1 Height (pixels)
W $6418,2,2 Bitmap
@ $641A label=traffic_vehicle_1_lods
N $641A Traffic vehicle 1 LOD 1
B $641A,1,1 Width (bytes)
B $641B,1,1 Flags
B $641C,1,1 Height (pixels)
W $641D,2,2 Bitmap
N $641F Traffic vehicle 1 LOD 2
B $641F,1,1 Width (bytes)
B $6420,1,1 Flags
B $6421,1,1 Height (pixels)
W $6422,2,2 Bitmap
N $6424 Traffic vehicle 1 LOD 3
B $6424,1,1 Width (bytes)
B $6425,1,1 Flags
B $6426,1,1 Height (pixels)
W $6427,2,2 Bitmap
N $6429 Traffic vehicle 1 LOD 4
B $6429,1,1 Width (bytes)
B $642A,1,1 Flags
B $642B,1,1 Height (pixels)
W $642C,2,2 Bitmap
N $642E Traffic vehicle 1 LOD 5
B $642E,1,1 Width (bytes)
B $642F,1,1 Flags
B $6430,1,1 Height (pixels)
W $6431,2,2 Bitmap
N $6433 Traffic vehicle 1 LOD 6
B $6433,1,1 Width (bytes)
B $6434,1,1 Flags
B $6435,1,1 Height (pixels)
W $6436,2,2 Bitmap
N $6438 Bitmap: Perp's car LOD 1 (22x30)
B $6438,330,11 Bitmap data
N $6582 Bitmap: Perp's car LOD 2 (16x22)
B $6582,176,8 Bitmap data
N $6632 Bitmaps: Perp's car LOD 3 (8x12); Perp's car LOD 4 (8x12)
B $6632,48,4 Bitmap data
N $6662 Bitmaps: Perp's car LOD 5 (6x8); Perp's car LOD 6 (6x8)
B $6662,24,3 Bitmap data
N $667A Bitmap: Traffic vehicle 2 LOD 1 (24x29)
B $667A,348,12 Bitmap data
N $67D6 Bitmap: Traffic vehicle 2 LOD 2 (16x19)
B $67D6,152,8 Bitmap data
N $686E Bitmaps: Traffic vehicle 2 LOD 3 (12x13); Traffic vehicle 2 LOD 4 (12x13)
B $686E,78,6 Bitmap data
N $68BC Bitmaps: Traffic vehicle 2 LOD 5 (6x8); Traffic vehicle 2 LOD 6 (6x8)
B $68BC,24,3 Bitmap data
N $68D4 Bitmap: Traffic vehicle 1 LOD 1 (24x28)
B $68D4,336,12 Bitmap data
N $6A24 Bitmap: Traffic vehicle 1 LOD 2 (16x19)
B $6A24,152,8 Bitmap data
N $6ABC Bitmaps: Traffic vehicle 1 LOD 3 (12x13); Traffic vehicle 1 LOD 4 (12x13)
B $6ABC,78,6 Bitmap data
N $6B0A Bitmaps: Traffic vehicle 1 LOD 5 (6x8); Traffic vehicle 1 LOD 6 (6x8)
B $6B0A,24,3 Bitmap data
b $6B22 [Stage 2] Helicopter data
@ $6B22 label=helicopter_frame_1
W $6B22,2,2 Address of the part 1 of frame 1
W $6B24,2,2 Address of the part 2 of frame 1
@ $6B26 label=helicopter_frame_2
W $6B26,2,2 Address of the part 1 of frame 2
W $6B28,2,2 Address of the part 2 of frame 2
B $6B2A,1,1 Horizontal offset
N $6B2B Helicopter frame 1 part 1 LOD 1
B $6B2B,1,1 Width (bytes)
B $6B2C,1,1 Flags
B $6B2D,1,1 Height (pixels)
W $6B2E,2,2 Bitmap
B $6B30,1,1 Horizontal offset
N $6B31 Helicopter frame 1 part 2 LOD 1
B $6B31,1,1 Width (bytes)
B $6B32,1,1 Flags
B $6B33,1,1 Height (pixels)
W $6B34,2,2 Bitmap
B $6B36,1,1 Horizontal offset
N $6B37 Helicopter frame 2 part 1 LOD 1
B $6B37,1,1 Width (bytes)
B $6B38,1,1 Flags
B $6B39,1,1 Height (pixels)
W $6B3A,2,2 Bitmap
B $6B3C,1,1 Horizontal offset
N $6B3D Helicopter frame 2 part 2 LOD 1
B $6B3D,1,1 Width (bytes)
B $6B3E,1,1 Flags
B $6B3F,1,1 Height (pixels)
W $6B40,2,2 Bitmap
N $6B42 Bitmaps: Helicopter frame 1 part 1 LOD 1 (28x44); Helicopter frame 2 part 1 LOD 1 (28x44)
B $6B42,616,14 Bitmap data
N $6DAA Bitmaps: Helicopter frame 1 part 2 LOD 1 (20x10); Helicopter frame 2 part 2 LOD 1 (20x10)
B $6DAA,100,10 Bitmap data
b $6E0E [Stage 2] Pilot's mugshot
@ $6E0E label=pilot_mugshot
B $6E0E,320,8 Bitmap data
@ $6F4E label=huge_rock
N $6F4E Huge rock: repeated byte counts and depth sets, ended by a count of one
B $6F4E,1,1 Count
W $6F4F,2,2 Address of a depth set
B $6F51,1,1 Count
W $6F52,2,2 Address of a depth set
B $6F54,1,1 Count
W $6F55,2,2 Address of a depth set
B $6F57,1,1 Count
W $6F58,2,2 Address of a depth set
B $6F5A,1,1 End
@ $6F5B label=huge_rock_depths
W $6F5B,2,2 Address of the level of detail table
B $6F5D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6F71 label=huge_rock_depths_2
W $6F71,2,2 Address of the level of detail table
B $6F73,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6F87 label=huge_rock_depths_3
W $6F87,2,2 Address of the level of detail table
B $6F89,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6F9D label=huge_rock_depths_4
W $6F9D,2,2 Address of the level of detail table
B $6F9F,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6FB3 label=huge_rock_2
N $6FB3 Huge rock: repeated byte counts and depth sets, ended by a count of one
B $6FB3,1,1 Count
W $6FB4,2,2 Address of a depth set
B $6FB6,1,1 Count
W $6FB7,2,2 Address of a depth set
B $6FB9,1,1 Count
W $6FBA,2,2 Address of a depth set
B $6FBC,1,1 Count
W $6FBD,2,2 Address of a depth set
B $6FBF,1,1 End
@ $6FC0 label=huge_rock_2_depths
W $6FC0,2,2 Address of the level of detail table
B $6FC2,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6FD6 label=huge_rock_2_depths_2
W $6FD6,2,2 Address of the level of detail table
B $6FD8,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6FEC label=huge_rock_2_depths_3
W $6FEC,2,2 Address of the level of detail table
B $6FEE,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7002 label=huge_rock_2_depths_4
W $7002,2,2 Address of the level of detail table
B $7004,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7018 label=huge_rock_lods
N $7018 Huge rock LOD 1
B $7018,1,1 Width (bytes)
B $7019,1,1 Flags
B $701A,1,1 Height (pixels)
W $701B,2,2 Bitmap
N $701D Huge rock LOD 2
B $701D,1,1 Width (bytes)
B $701E,1,1 Flags
B $701F,1,1 Height (pixels)
W $7020,2,2 Bitmap
N $7022 Huge rock LOD 3
B $7022,1,1 Width (bytes)
B $7023,1,1 Flags
B $7024,1,1 Height (pixels)
W $7025,2,2 Bitmap
N $7027 Huge rock LOD 4
B $7027,1,1 Width (bytes)
B $7028,1,1 Flags
B $7029,1,1 Height (pixels)
W $702A,2,2 Bitmap
N $702C Huge rock LOD 5
B $702C,1,1 Width (bytes)
B $702D,1,1 Flags
B $702E,1,1 Height (pixels)
W $702F,2,2 Bitmap
N $7031 Huge rock LOD 6
B $7031,1,1 Width (bytes)
B $7032,1,1 Flags
B $7033,1,1 Height (pixels)
W $7034,2,2 Bitmap
N $7036 Huge rock LOD 7
B $7036,1,1 Width (bytes)
B $7037,1,1 Flags
B $7038,1,1 Height (pixels)
W $7039,2,2 Bitmap
N $703B Huge rock LOD 8
B $703B,1,1 Width (bytes)
B $703C,1,1 Flags
B $703D,1,1 Height (pixels)
W $703E,2,2 Bitmap
N $7040 Huge rock LOD 9
B $7040,1,1 Width (bytes)
B $7041,1,1 Flags
B $7042,1,1 Height (pixels)
W $7043,2,2 Bitmap
N $7045 Huge rock LOD 10
B $7045,1,1 Width (bytes)
B $7046,1,1 Flags
B $7047,1,1 Height (pixels)
W $7048,2,2 Bitmap
N $704A Huge rock LOD 11
B $704A,1,1 Width (bytes)
B $704B,1,1 Flags
B $704C,1,1 Height (pixels)
W $704D,2,2 Bitmap
N $704F Huge rock LOD 12
B $704F,1,1 Width (bytes)
B $7050,1,1 Flags
B $7051,1,1 Height (pixels)
W $7052,2,2 Bitmap
N $7054 Huge rock LOD 13
B $7054,1,1 Width (bytes)
B $7055,1,1 Flags
B $7056,1,1 Height (pixels)
W $7057,2,2 Bitmap
N $7059 Huge rock LOD 14
B $7059,1,1 Width (bytes)
B $705A,1,1 Flags
B $705B,1,1 Height (pixels)
W $705C,2,2 Bitmap
N $705E Huge rock LOD 15
B $705E,1,1 Width (bytes)
B $705F,1,1 Flags
B $7060,1,1 Height (pixels)
W $7061,2,2 Bitmap
N $7063 Huge rock LOD 16
B $7063,1,1 Width (bytes)
B $7064,1,1 Flags
B $7065,1,1 Height (pixels)
W $7066,2,2 Bitmap
N $7068 Huge rock LOD 17
B $7068,1,1 Width (bytes)
B $7069,1,1 Flags
B $706A,1,1 Height (pixels)
W $706B,2,2 Bitmap
N $706D Huge rock LOD 18
B $706D,1,1 Width (bytes)
B $706E,1,1 Flags
B $706F,1,1 Height (pixels)
W $7070,2,2 Bitmap
N $7072 Huge rock LOD 19
B $7072,1,1 Width (bytes)
B $7073,1,1 Flags
B $7074,1,1 Height (pixels)
W $7075,2,2 Bitmap
N $7077 Huge rock LOD 20
B $7077,1,1 Width (bytes)
B $7078,1,1 Flags
B $7079,1,1 Height (pixels)
W $707A,2,2 Bitmap
@ $707C label=huge_rock_lods_2
N $707C Huge rock LOD 1
B $707C,1,1 Width (bytes)
B $707D,1,1 Flags
B $707E,1,1 Height (pixels)
W $707F,2,2 Bitmap
N $7081 Huge rock LOD 2
B $7081,1,1 Width (bytes)
B $7082,1,1 Flags
B $7083,1,1 Height (pixels)
W $7084,2,2 Bitmap
N $7086 Huge rock LOD 3
B $7086,1,1 Width (bytes)
B $7087,1,1 Flags
B $7088,1,1 Height (pixels)
W $7089,2,2 Bitmap
N $708B Huge rock LOD 4
B $708B,1,1 Width (bytes)
B $708C,1,1 Flags
B $708D,1,1 Height (pixels)
W $708E,2,2 Bitmap
N $7090 Huge rock LOD 5
B $7090,1,1 Width (bytes)
B $7091,1,1 Flags
B $7092,1,1 Height (pixels)
W $7093,2,2 Bitmap
N $7095 Huge rock LOD 6
B $7095,1,1 Width (bytes)
B $7096,1,1 Flags
B $7097,1,1 Height (pixels)
W $7098,2,2 Bitmap
N $709A Huge rock LOD 7
B $709A,1,1 Width (bytes)
B $709B,1,1 Flags
B $709C,1,1 Height (pixels)
W $709D,2,2 Bitmap
N $709F Huge rock LOD 8
B $709F,1,1 Width (bytes)
B $70A0,1,1 Flags
B $70A1,1,1 Height (pixels)
W $70A2,2,2 Bitmap
N $70A4 Huge rock LOD 9
B $70A4,1,1 Width (bytes)
B $70A5,1,1 Flags
B $70A6,1,1 Height (pixels)
W $70A7,2,2 Bitmap
N $70A9 Huge rock LOD 10
B $70A9,1,1 Width (bytes)
B $70AA,1,1 Flags
B $70AB,1,1 Height (pixels)
W $70AC,2,2 Bitmap
N $70AE Huge rock LOD 11
B $70AE,1,1 Width (bytes)
B $70AF,1,1 Flags
B $70B0,1,1 Height (pixels)
W $70B1,2,2 Bitmap
N $70B3 Huge rock LOD 12
B $70B3,1,1 Width (bytes)
B $70B4,1,1 Flags
B $70B5,1,1 Height (pixels)
W $70B6,2,2 Bitmap
N $70B8 Huge rock LOD 13
B $70B8,1,1 Width (bytes)
B $70B9,1,1 Flags
B $70BA,1,1 Height (pixels)
W $70BB,2,2 Bitmap
N $70BD Huge rock LOD 14
B $70BD,1,1 Width (bytes)
B $70BE,1,1 Flags
B $70BF,1,1 Height (pixels)
W $70C0,2,2 Bitmap
N $70C2 Huge rock LOD 15
B $70C2,1,1 Width (bytes)
B $70C3,1,1 Flags
B $70C4,1,1 Height (pixels)
W $70C5,2,2 Bitmap
N $70C7 Huge rock LOD 16
B $70C7,1,1 Width (bytes)
B $70C8,1,1 Flags
B $70C9,1,1 Height (pixels)
W $70CA,2,2 Bitmap
N $70CC Huge rock LOD 17
B $70CC,1,1 Width (bytes)
B $70CD,1,1 Flags
B $70CE,1,1 Height (pixels)
W $70CF,2,2 Bitmap
N $70D1 Huge rock LOD 18
B $70D1,1,1 Width (bytes)
B $70D2,1,1 Flags
B $70D3,1,1 Height (pixels)
W $70D4,2,2 Bitmap
N $70D6 Huge rock LOD 19
B $70D6,1,1 Width (bytes)
B $70D7,1,1 Flags
B $70D8,1,1 Height (pixels)
W $70D9,2,2 Bitmap
N $70DB Huge rock LOD 20
B $70DB,1,1 Width (bytes)
B $70DC,1,1 Flags
B $70DD,1,1 Height (pixels)
W $70DE,2,2 Bitmap
N $70E0 Bitmap: Huge rock LOD 1 (20x8)
B $70E0,80,10 Bitmap data
N $7130 Bitmap: Huge rock LOD 2 (28x8)
B $7130,112,14 Bitmap data
N $71A0 Bitmap: Huge rock LOD 3 (28x8)
B $71A0,112,14 Bitmap data
N $7210 Bitmap: Huge rock LOD 3 (28x8)
B $7210,112,14 Bitmap data
N $7280 Bitmap: Huge rock LOD 4 (32x8)
B $7280,128,16 Bitmap data
N $7300 Bitmap: Huge rock LOD 5 (12x4)
B $7300,24,6 Bitmap data
N $7318 Bitmap: Huge rock LOD 6 (18x4)
B $7318,36,9 Bitmap data
N $733C Bitmap: Huge rock LOD 7 (20x6)
B $733C,60,10 Bitmap data
N $7378 Bitmap: Huge rock LOD 7 (20x6)
B $7378,60,10 Bitmap data
N $73B4 Bitmap: Huge rock LOD 8 (24x6)
B $73B4,72,12 Bitmap data
N $73FC Bitmap: Huge rock LOD 9 (8x3)
B $73FC,12,4 Bitmap data
N $7408 Bitmap: Huge rock LOD 10 (12x3)
B $7408,18,6 Bitmap data
N $741A Bitmap: Huge rock LOD 11 (12x4)
B $741A,24,6 Bitmap data
N $7432 Bitmap: Huge rock LOD 11 (12x4)
B $7432,24,6 Bitmap data
N $744A Bitmap: Huge rock LOD 12 (16x4)
B $744A,32,8 Bitmap data
N $746A Bitmap: Huge rock LOD 13 (4x2)
B $746A,4,2 Bitmap data
N $746E Bitmap: Huge rock LOD 14 (8x3)
B $746E,12,4 Bitmap data
N $747A Bitmap: Huge rock LOD 15 (8x3)
B $747A,12,4 Bitmap data
N $7486 Bitmap: Huge rock LOD 15 (8x3)
B $7486,12,4 Bitmap data
N $7492 Bitmap: Huge rock LOD 16 (10x2)
B $7492,10,5 Bitmap data
N $749C Bitmap: Huge rock LOD 17 (2x1)
B $749C,1,1 Bitmap data
N $749D Bitmap: Huge rock LOD 18 (4x1)
B $749D,2,2 Bitmap data
N $749F Bitmap: Huge rock LOD 19 (6x2)
B $749F,6,3 Bitmap data
N $74A5 Bitmap: Huge rock LOD 19 (6x2)
B $74A5,6,3 Bitmap data
N $74AB Bitmap: Huge rock LOD 20 (8x2)
B $74AB,8,4 Bitmap data
@ $74B3 label=palm_tree
N $74B3 Palm tree: repeated byte counts and depth sets, ended by a count of one
B $74B3,1,1 Count
W $74B4,2,2 Address of a depth set
B $74B6,1,1 Count
W $74B7,2,2 Address of a depth set
B $74B9,1,1 Count
W $74BA,2,2 Address of a depth set
@ $74BC label=leaves
N $74BC Leaves: repeated byte counts and depth sets, ended by a count of one
B $74BC,1,1 Count
W $74BD,2,2 Address of a depth set
B $74BF,1,1 End
@ $74C0 label=palm_tree_2
N $74C0 Palm tree: repeated byte counts and depth sets, ended by a count of one
B $74C0,1,1 Count
W $74C1,2,2 Address of a depth set
B $74C3,1,1 Count
W $74C4,2,2 Address of a depth set
B $74C6,1,1 Count
W $74C7,2,2 Address of a depth set
@ $74C9 label=leaves_2
N $74C9 Leaves: repeated byte counts and depth sets, ended by a count of one
B $74C9,1,1 Count
W $74CA,2,2 Address of a depth set
B $74CC,1,1 End
@ $74CD label=palm_tree_depths
W $74CD,2,2 Address of the level of detail table
B $74CF,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $74E3 label=palm_tree_depths_2
W $74E3,2,2 Address of the level of detail table
B $74E5,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $74F9 label=palm_tree_depths_3
W $74F9,2,2 Address of the level of detail table
B $74FB,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $750F label=palm_tree_depths_4
W $750F,2,2 Address of the level of detail table
B $7511,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7525 label=palm_tree_2_depths
W $7525,2,2 Address of the level of detail table
B $7527,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $753B label=palm_tree_2_depths_2
W $753B,2,2 Address of the level of detail table
B $753D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7551 label=palm_tree_2_depths_3
W $7551,2,2 Address of the level of detail table
B $7553,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7567 label=palm_tree_lods
N $7567 Palm tree LOD 1
B $7567,1,1 Width (bytes)
B $7568,1,1 Flags
B $7569,1,1 Height (pixels)
W $756A,2,2 Bitmap
N $756C Palm tree LOD 2
B $756C,1,1 Width (bytes)
B $756D,1,1 Flags
B $756E,1,1 Height (pixels)
W $756F,2,2 Bitmap
N $7571 Palm tree LOD 3
B $7571,1,1 Width (bytes)
B $7572,1,1 Flags
B $7573,1,1 Height (pixels)
W $7574,2,2 Bitmap
N $7576 Palm tree LOD 4
B $7576,1,1 Width (bytes)
B $7577,1,1 Flags
B $7578,1,1 Height (pixels)
W $7579,2,2 Bitmap
N $757B Palm tree LOD 5
B $757B,1,1 Width (bytes)
B $757C,1,1 Flags
B $757D,1,1 Height (pixels)
W $757E,2,2 Bitmap
N $7580 Palm tree LOD 6
B $7580,1,1 Width (bytes)
B $7581,1,1 Flags
B $7582,1,1 Height (pixels)
W $7583,2,2 Bitmap
N $7585 Palm tree LOD 7
B $7585,1,1 Width (bytes)
B $7586,1,1 Flags
B $7587,1,1 Height (pixels)
W $7588,2,2 Bitmap
N $758A Palm tree LOD 8
B $758A,1,1 Width (bytes)
B $758B,1,1 Flags
B $758C,1,1 Height (pixels)
W $758D,2,2 Bitmap
N $758F Palm tree LOD 9
B $758F,1,1 Width (bytes)
B $7590,1,1 Flags
B $7591,1,1 Height (pixels)
W $7592,2,2 Bitmap
N $7594 Palm tree LOD 10
B $7594,1,1 Width (bytes)
B $7595,1,1 Flags
B $7596,1,1 Height (pixels)
W $7597,2,2 Bitmap
N $7599 Palm tree LOD 11
B $7599,1,1 Width (bytes)
B $759A,1,1 Flags
B $759B,1,1 Height (pixels)
W $759C,2,2 Bitmap
N $759E Palm tree LOD 12
B $759E,1,1 Width (bytes)
B $759F,1,1 Flags
B $75A0,1,1 Height (pixels)
W $75A1,2,2 Bitmap
N $75A3 Palm tree LOD 13
B $75A3,1,1 Width (bytes)
B $75A4,1,1 Flags
B $75A5,1,1 Height (pixels)
W $75A6,2,2 Bitmap
N $75A8 Palm tree LOD 14
B $75A8,1,1 Width (bytes)
B $75A9,1,1 Flags
B $75AA,1,1 Height (pixels)
W $75AB,2,2 Bitmap
N $75AD Palm tree LOD 15
B $75AD,1,1 Width (bytes)
B $75AE,1,1 Flags
B $75AF,1,1 Height (pixels)
W $75B0,2,2 Bitmap
N $75B2 Palm tree LOD 16
B $75B2,1,1 Width (bytes)
B $75B3,1,1 Flags
B $75B4,1,1 Height (pixels)
W $75B5,2,2 Bitmap
N $75B7 Palm tree LOD 17
B $75B7,1,1 Width (bytes)
B $75B8,1,1 Flags
B $75B9,1,1 Height (pixels)
W $75BA,2,2 Bitmap
N $75BC Palm tree LOD 18
B $75BC,1,1 Width (bytes)
B $75BD,1,1 Flags
B $75BE,1,1 Height (pixels)
W $75BF,2,2 Bitmap
N $75C1 Palm tree LOD 19
B $75C1,1,1 Width (bytes)
B $75C2,1,1 Flags
B $75C3,1,1 Height (pixels)
W $75C4,2,2 Bitmap
N $75C6 Palm tree LOD 20
B $75C6,1,1 Width (bytes)
B $75C7,1,1 Flags
B $75C8,1,1 Height (pixels)
W $75C9,2,2 Bitmap
N $75CB Bitmap: Palm tree LOD 1 (18x25)
B $75CB,225,9 Bitmap data
N $76AC Bitmap: Palm tree LOD 2 (4x2)
B $76AC,4,2 Bitmap data
N $76B0 Bitmap: Palm tree LOD 3 (2x2)
B $76B0,2,1 Bitmap data
N $76B2 Bitmap: Palm tree LOD 4 (20x5)
B $76B2,50,10 Bitmap data
N $76E4 Bitmap: Palm tree LOD 5 (14x19)
B $76E4,133,7 Bitmap data
N $7769 Bitmap: Palm tree LOD 6 (2x2)
B $7769,2,1 Bitmap data
N $776B Bitmap: Palm tree LOD 7 (2x2)
B $776B,2,1 Bitmap data
N $776D Bitmap: Palm tree LOD 8 (12x4)
B $776D,24,6 Bitmap data
N $7785 Bitmap: Palm tree LOD 9 (8x11)
B $7785,44,4 Bitmap data
N $77B1 Bitmap: Palm tree LOD 10 (2x2)
B $77B1,2,1 Bitmap data
N $77B3 Bitmap: Palm tree LOD 11 (2x2)
B $77B3,2,1 Bitmap data
N $77B5 Bitmap: Palm tree LOD 12 (8x3)
B $77B5,12,4 Bitmap data
N $77C1 Bitmap: Palm tree LOD 13 (8x9)
B $77C1,36,4 Bitmap data
N $77E5 Bitmap: Palm tree LOD 14 (2x2)
B $77E5,2,1 Bitmap data
N $77E7 Bitmap: Palm tree LOD 15 (2x2)
B $77E7,2,1 Bitmap data
N $77E9 Bitmap: Palm tree LOD 16 (6x2)
B $77E9,6,3 Bitmap data
N $77EF Bitmap: Palm tree LOD 17 (8x7)
B $77EF,28,4 Bitmap data
N $780B Bitmap: Palm tree LOD 18 (2x3)
B $780B,3,1 Bitmap data
N $780E Bitmap: Palm tree LOD 19 (2x2)
B $780E,2,1 Bitmap data
N $7810 Bitmap: Palm tree LOD 20 (6x2)
B $7810,6,3 Bitmap data
@ $7816 label=double_street_lamp
N $7816 Double street lamp: repeated byte counts and depth sets, ended by a count of one
B $7816,1,1 Count
W $7817,2,2 Address of a depth set
B $7819,1,1 Count
W $781A,2,2 Address of a depth set
B $781C,1,1 Count
W $781D,2,2 Address of a depth set
B $781F,1,1 End
@ $7820 label=double_street_lamp_2
N $7820 Double street lamp: repeated byte counts and depth sets, ended by a count of one
B $7820,1,1 Count
W $7821,2,2 Address of a depth set
B $7823,1,1 Count
W $7824,2,2 Address of a depth set
B $7826,1,1 Count
W $7827,2,2 Address of a depth set
B $7829,1,1 End
@ $782A label=double_street_lamp_depths
W $782A,2,2 Address of the level of detail table
B $782C,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7840 label=double_street_lamp_2_depths
W $7840,2,2 Address of the level of detail table
B $7842,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7856 label=double_street_lamp_lods
N $7856 Double street lamp LOD 1
B $7856,1,1 Width (bytes)
B $7857,1,1 Flags
B $7858,1,1 Height (pixels)
W $7859,2,2 Bitmap
N $785B Double street lamp LOD 2
B $785B,1,1 Width (bytes)
B $785C,1,1 Flags
B $785D,1,1 Height (pixels)
W $785E,2,2 Bitmap
N $7860 Double street lamp LOD 3
B $7860,1,1 Width (bytes)
B $7861,1,1 Flags
B $7862,1,1 Height (pixels)
W $7863,2,2 Bitmap
N $7865 Double street lamp LOD 4
B $7865,1,1 Width (bytes)
B $7866,1,1 Flags
B $7867,1,1 Height (pixels)
W $7868,2,2 Bitmap
N $786A Double street lamp LOD 5
B $786A,1,1 Width (bytes)
B $786B,1,1 Flags
B $786C,1,1 Height (pixels)
W $786D,2,2 Bitmap
N $786F Double street lamp LOD 6
B $786F,1,1 Width (bytes)
B $7870,1,1 Flags
B $7871,1,1 Height (pixels)
W $7872,2,2 Bitmap
N $7874 Bitmap: Double street lamp LOD 1 (20x8)
B $7874,80,10 Bitmap data
N $78C4 Bitmap: Double street lamp LOD 2 (14x6)
B $78C4,42,7 Bitmap data
N $78EE Bitmap: Double street lamp LOD 3 (10x3)
B $78EE,15,5 Bitmap data
N $78FD Bitmap: Double street lamp LOD 4 (8x3)
B $78FD,12,4 Bitmap data
N $7909 Bitmap: Double street lamp LOD 5 (8x3)
B $7909,12,4 Bitmap data
N $7915 Bitmap: Double street lamp LOD 6 (6x2)
B $7915,6,3 Bitmap data
N $791B Not yet identified
s $7967 [Stage 2] Unused
