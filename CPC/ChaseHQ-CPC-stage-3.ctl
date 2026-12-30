> $59AB ; ChaseHQ-CPC-stage-3.ctl
> $59AB ; This is a SkoolKit control file that disassembles the data for stage 3 of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $59AB ;
> $59AB ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $59AB ;
b $59AB [Stage 3] Horizon graphic
D $59AB Twenty-four rows of 22 bytes.
@ $59AB label=bitmap_horizon
@ $59AB start
@ $59AB org
@ $59AB remote=main:$25D4,$25D9
@ $59AB remote=main:$26B5,$26BA
B $59AB,528,22
b $5BBB [Stage 3] Road and scenery colours
D $5BBB Copied into the road drawing code by #R$4895@main.
@ $5BBB label=road_colours
B $5BBB,6,6 Normal
B $5BC1,6,6 Dirt track
B $5BC7,3,3 Alternate
b $5BCA [Stage 3] Per-stage data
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
b $5BF0 [Stage 3] Per-stage difficulty settings
@ $5BF0 label=car_spawn_delay
B $5BF0,1,1 Delay between spawning cars
@ $5BF1 label=perp_lane_change_base
B $5BF1,1,1 Base value for how often the perp changes lane
@ $5BF2 label=perp_approach_base
B $5BF2,1,1 Base value for the perp's approach
b $5BF3 [Stage 3] Per-stage setup data
D $5BF3 The map pointers all point a byte earlier than the real data's start.
@ $5BF3 label=stage_set_up_data
W $5BF3,2,2 Road position
W $5BF5,2,2 Curvature
W $5BF7,2,2 Height
W $5BF9,2,2 Lanes
W $5BFB,2,2 Right objects
W $5BFD,2,2 Left objects
W $5BFF,2,2 Hazards
b $5C01 [Stage 3] Per-stage attract mode data
D $5C01 The map pointers all point a byte earlier than the real data's start.
@ $5C01 label=attract_data
W $5C01,2,2 Road position
W $5C03,2,2 Curvature
W $5C05,2,2 Height
W $5C07,2,2 Lanes
W $5C09,2,2 Right objects
W $5C0B,2,2 Left objects
W $5C0D,2,2 Hazards
b $5C0F [Stage 3] Nancy's perp description
@ $5C0F label=perp_description
B $5C0F,1,1 Nancy ($01)
W $5C10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5C12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5C14,2,2 -> English "WE'VE GOT AN EMERGENCY HERE."
W $5C16,2,2 -> French "NOUS AVONS UNE URGENCE POUR TOI"
W $5C18,2,2 -> English "A GANG OF CHICAGO PUSHERS,"
W $5C1A,2,2 -> French "UNE BANDE DE DEALERS DE CHICAGO"
W $5C1C,2,2 -> English "ARE FLEEING TOWARDS THE SUBURBS"
W $5C1E,2,2 -> French "S'ENFUIT VERS LA BANLIEUE."
W $5C20,2,2 -> English "THE TARGET VEHICLE IS A"
W $5C22,2,2 -> French "LE VEHICULE A ATTEINDRE EST UNE"
W $5C24,2,2 -> English "GERMAN SPORTS CAR.. OVER"
W $5C26,2,2 -> French "VOITURE DE SPORT... TERMINE."
B $5C28,1,1 Pause then run the block named by the next word
W $5C29,2,2 -> Three-way random choice
T $5C2B,28,27:n1 "WE'VE GOT AN EMERGENCY HERE."
T $5C47,26,25:n1 "A GANG OF CHICAGO PUSHERS,"
T $5C61,31,30:n1 "ARE FLEEING TOWARDS THE SUBURBS"
T $5C80,23,22:n1 "THE TARGET VEHICLE IS A"
T $5C97,24,23:n1 "GERMAN SPORTS CAR.. OVER"
b $5CAF [Stage 3] Arrest messages (English)
@ $5CAF label=arrest_messages
B $5CAF,1,1 Frame delay before the first message
B $5CB0,1,1 Frame delay before the next message
B $5CB1,1,1 Style (single height)
W $5CB2,2,2 Screen position (offset into either screen buffer)
T $5CB4,27,26:n1 "OK! YOU ARE UNDER ARREST ON"
B $5CCF,1,1 Frame delay before the next message
B $5CD0,1,1 Style (single height)
W $5CD1,2,2 Screen position (offset into either screen buffer)
T $5CD3,27,26:n1 "SUSPICION OF SELLING DRUGS."
B $5CEE,1,1 Frame delay before the next message
B $5CEF,1,1 End of messages
b $5CF0 [Stage 3] Nancy's perp description (French)
@ $5CF0 label=perp_description_french
T $5CF0,31,30:n1 "NOUS AVONS UNE URGENCE POUR TOI"
T $5D0F,31,30:n1 "UNE BANDE DE DEALERS DE CHICAGO"
T $5D2E,26,25:n1 "S'ENFUIT VERS LA BANLIEUE."
T $5D48,31,30:n1 "LE VEHICULE A ATTEINDRE EST UNE"
T $5D67,28,27:n1 "VOITURE DE SPORT... TERMINE."
b $5D83 [Stage 3] Arrest messages (French)
@ $5D83 label=arrest_messages_french
B $5D83,1,1 Frame delay before the first message
B $5D84,1,1 Frame delay before the next message
B $5D85,1,1 Style (single height)
W $5D86,2,2 Screen position (offset into either screen buffer)
T $5D88,31,30:n1 "VOUS ETES EN ETAT D'ARRESTATION"
B $5DA7,1,1 Frame delay before the next message
B $5DA8,1,1 Style (single height)
W $5DA9,2,2 Screen position (offset into either screen buffer)
T $5DAB,30,29:n1 "SOUPCANNE DE TRAFFIC DE DROGUE"
B $5DC9,1,1 Frame delay before the next message
B $5DCA,1,1 End of messages
b $5DCB [Stage 3] Hittable hazards
@ $5DCB label=hittable_objects_defs
B $5DCB,1,1 Collision width
W $5DCC,2,2 Address of level of detail table
B $5DCE,1,1 Collision width
W $5DCF,2,2 Address of level of detail table
b $5DD1 [Stage 3] Object graphic definitions (right)
@ $5DD1 label=right_hand_object_defs
N $5DD1 Entry 1 (tunnel light)
B $5DD1,3,3 Hit coord max, hit coord min, impact speed cap
@ $5DD4 label=right_hand_handlers
W $5DD4,2,2 Argument for routine passed in DE
W $5DD6,2,2 -> Routine at #R$26BA@main
N $5DD8 Entry 2 (overhead bridge)
B $5DD8,3,3 Hit coord max, hit coord min, impact speed cap
W $5DDB,2,2 Argument for routine passed in DE
W $5DDD,2,2 -> Routine at #R$25D9@main
N $5DDF Entry 3 (short pole)
B $5DDF,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE2,2,2 Argument for routine passed in DE
W $5DE4,2,2 -> Routine at #R$25D9@main
N $5DE6 Entry 4 (tower block)
B $5DE6,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE9,2,2 Argument for routine passed in DE
W $5DEB,2,2 -> Routine at #R$25D9@main
N $5DED Entry 5 (speed limit sign)
B $5DED,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF0,2,2 Argument for routine passed in DE
W $5DF2,2,2 -> Routine at #R$25D9@main
N $5DF4 Entry 6 (telegraph pole)
B $5DF4,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF7,2,2 Argument for routine passed in DE
W $5DF9,2,2 -> Routine at #R$25D9@main
b $5DFB [Stage 3] Object graphic definitions (left)
@ $5DFB label=left_hand_object_defs
N $5DFB Entry 7 (tunnel light)
B $5DFB,3,3 Hit coord min, hit coord max, impact speed cap
@ $5DFE label=left_hand_handlers
W $5DFE,2,2 Argument for routine passed in DE
W $5E00,2,2 -> Routine at #R$26B5@main
N $5E02 Entry 8 (overhead bridge)
B $5E02,3,3 Hit coord min, hit coord max, impact speed cap
W $5E05,2,2 Argument for routine passed in DE
W $5E07,2,2 -> Routine at #R$2474@main
N $5E09 Entry 9 (short pole)
B $5E09,3,3 Hit coord min, hit coord max, impact speed cap
W $5E0C,2,2 Argument for routine passed in DE
W $5E0E,2,2 -> Routine at #R$25D4@main
N $5E10 Entry 10 (tower block)
B $5E10,3,3 Hit coord min, hit coord max, impact speed cap
W $5E13,2,2 Argument for routine passed in DE
W $5E15,2,2 -> Routine at #R$25D4@main
N $5E17 Entry 11 (speed limit sign)
B $5E17,3,3 Hit coord min, hit coord max, impact speed cap
W $5E1A,2,2 Argument for routine passed in DE
W $5E1C,2,2 -> Routine at #R$25D4@main
N $5E1E Entry 12 (telegraph pole)
B $5E1E,3,3 Hit coord min, hit coord max, impact speed cap
W $5E21,2,2 Argument for routine passed in DE
W $5E23,2,2 -> Routine at #R$25D4@main
b $5E25 [Stage 3] Map curvature data (start section)
@ $5E25 label=stage3_map_start_curvature
B $5E25,1,1 Curve Straight for 65 units
B $5E26,4,4
B $5E2A,1,1 Curve Right for 136 units
B $5E2B,9,8,1
B $5E34,1,1 Curve Straight for 39 units
B $5E35,2,2
B $5E37,1,1 Curve Left Hard for 51 units
B $5E38,3,3
B $5E3B,1,1 Curve Straight for 25 units
B $5E3C,1,1
B $5E3D,1,1 Curve Right Hard for 55 units
B $5E3E,3,3
B $5E41,1,1 Curve Straight for 29 units
B $5E42,1,1
B $5E43,1,1 <Esc> Split
B $5E44,1,1
W $5E45,2,2 [$5F91] Left target
W $5E47,2,2 [$493D] Right target
b $5E49 [Stage 3] Map height data (start section)
@ $5E49 label=stage3_map_start_height
B $5E49,1,1 Level Road for 400 units
B $5E4A,26,8*3,2
B $5E64,1,1 <Esc> Split
B $5E65,1,1
W $5E66,2,2 [$5FA6] Left target
W $5E68,2,2 [$608C] Right target
b $5E6A [Stage 3] Map lanes data (start section)
@ $5E6A label=stage3_map_start_lanes
B $5E6A,1,1 3 Lanes R             [|||] {82} for 60 units
B $5E6B,1,1
B $5E6C,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $5E6D,1,1
B $5E6E,1,1 4 Lanes              [||||] {00} for 338 units
B $5E6F,3,3
B $5E72,1,1 <Esc> Split
B $5E73,1,1
W $5E74,2,2 [$5FE8] Left target
W $5E76,2,2 [$60A1] Right target
b $5E78 [Stage 3] Map hazards data (start section)
@ $5E78 label=stage3_map_start_hazards
B $5E78,1,1 Wait for 193 units
B $5E79,1,1 Disable Car Spawning
B $5E7A,1,1
B $5E7B,1,1 Wait for 3 units
B $5E7C,1,1 Set Floating Arrow to Left
B $5E7D,1,1
B $5E7E,1,1 Wait for 4 units
B $5E7F,1,1 <Esc> Split
B $5E80,1,1
W $5E81,2,2 [$5FF2] Left target
W $5E83,2,2 [$4990] Right target
b $5E85 [Stage 3] Map left object data (start section)
@ $5E85 label=stage3_map_start_leftobjs
B $5E85,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 28 units
B $5E86,27,8*3,3
B $5EA1,1,1 TELEGRAPH_POLE for 1 units
B $5EA2,1,1 Alternating (TOWER_BLOCK, EMPTY) for 18 units
B $5EA3,18,8*2,2
B $5EB5,1,1 TOWER_BLOCK for 10 units
B $5EB6,1,1 EMPTY for 3 units
B $5EB7,1,1 TOWER_BLOCK for 1 units
B $5EB8,1,1 EMPTY for 3 units
B $5EB9,1,1 TOWER_BLOCK for 1 units
B $5EBA,1,1 EMPTY for 3 units
B $5EBB,1,1 TOWER_BLOCK for 1 units
B $5EBC,1,1 EMPTY for 3 units
B $5EBD,1,1 TOWER_BLOCK for 1 units
B $5EBE,1,1 EMPTY for 1 units
B $5EBF,1,1 TOWER_BLOCK for 1 units
B $5EC0,1,1 EMPTY for 3 units
B $5EC1,1,1 TELEGRAPH_POLE for 1 units
B $5EC2,1,1 EMPTY for 1 units
B $5EC3,1,1 TELEGRAPH_POLE for 1 units
B $5EC4,1,1 EMPTY for 3 units
B $5EC5,1,1 TELEGRAPH_POLE for 1 units
B $5EC6,1,1 Alternating (TOWER_BLOCK, EMPTY) for 4 units
B $5EC7,4,4
B $5ECB,1,1 TOWER_BLOCK for 8 units
B $5ECC,1,1 Alternating (TOWER_BLOCK, EMPTY) for 18 units
B $5ECD,18,8*2,2
B $5EDF,1,1 TOWER_BLOCK for 8 units
B $5EE0,1,1 EMPTY for 3 units
B $5EE1,1,1 TELEGRAPH_POLE for 1 units
B $5EE2,1,1 EMPTY for 3 units
B $5EE3,1,1 TELEGRAPH_POLE for 1 units
B $5EE4,1,1 EMPTY for 1 units
B $5EE5,1,1 TELEGRAPH_POLE for 1 units
B $5EE6,1,1 EMPTY for 3 units
B $5EE7,1,1 TELEGRAPH_POLE for 1 units
B $5EE8,1,1 EMPTY for 1 units
B $5EE9,1,1 TELEGRAPH_POLE for 1 units
B $5EEA,1,1 EMPTY for 7 units
B $5EEB,1,1 TOWER_BLOCK for 1 units
B $5EEC,1,1 EMPTY for 3 units
B $5EED,1,1 TOWER_BLOCK for 1 units
B $5EEE,1,1 EMPTY for 1 units
B $5EEF,1,1 TOWER_BLOCK for 1 units
B $5EF0,1,1 EMPTY for 3 units
B $5EF1,1,1 TOWER_BLOCK for 1 units
B $5EF2,1,1 EMPTY for 3 units
B $5EF3,1,1 TOWER_BLOCK for 1 units
B $5EF4,1,1 EMPTY for 5 units
B $5EF5,1,1 TOWER_BLOCK for 1 units
B $5EF6,1,1 EMPTY for 3 units
B $5EF7,1,1 SPEED_LIMIT_SIGN for 1 units
B $5EF8,1,1 EMPTY for 5 units
B $5EF9,1,1 SPEED_LIMIT_SIGN for 1 units
B $5EFA,1,1 EMPTY for 9 units
B $5EFB,1,1 SPEED_LIMIT_SIGN for 1 units
B $5EFC,1,1 EMPTY for 5 units
B $5EFD,1,1 SPEED_LIMIT_SIGN for 1 units
B $5EFE,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5EFF,4,4
B $5F03,1,1 <Esc> Split
B $5F04,1,1
W $5F05,2,2 [$48D2] Left target
W $5F07,2,2 [$60B5] Right target
b $5F09 [Stage 3] Map right object data (start section)
@ $5F09 label=stage3_map_start_rightobjs
B $5F09,1,1 TOWER_BLOCK for 1 units
B $5F0A,1,1 EMPTY for 3 units
B $5F0B,1,1 TOWER_BLOCK for 1 units
B $5F0C,1,1 EMPTY for 3 units
B $5F0D,1,1 TOWER_BLOCK for 1 units
B $5F0E,1,1 EMPTY for 3 units
B $5F0F,1,1 TOWER_BLOCK for 1 units
B $5F10,1,1 Alternating (TOWER_BLOCK, EMPTY) for 10 units
B $5F11,10,8,2
B $5F1B,1,1 TOWER_BLOCK for 6 units
B $5F1C,1,1 EMPTY for 3 units
B $5F1D,1,1 TOWER_BLOCK for 1 units
B $5F1E,1,1 EMPTY for 3 units
B $5F1F,1,1 TOWER_BLOCK for 1 units
B $5F20,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 8 units
B $5F21,8,8
B $5F29,1,1 TELEGRAPH_POLE for 6 units
B $5F2A,1,1 EMPTY for 3 units
B $5F2B,1,1 TELEGRAPH_POLE for 1 units
B $5F2C,1,1 EMPTY for 3 units
B $5F2D,1,1 TELEGRAPH_POLE for 1 units
B $5F2E,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 12 units
B $5F2F,12,8,4
B $5F3B,1,1 TELEGRAPH_POLE for 4 units
B $5F3C,1,1 EMPTY for 5 units
B $5F3D,1,1 TELEGRAPH_POLE for 1 units
B $5F3E,1,1 EMPTY for 3 units
B $5F3F,1,1 TELEGRAPH_POLE for 1 units
B $5F40,1,1 EMPTY for 3 units
B $5F41,1,1 TELEGRAPH_POLE for 1 units
B $5F42,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $5F43,6,6
B $5F49,1,1 TELEGRAPH_POLE for 4 units
B $5F4A,1,1 Alternating (TOWER_BLOCK, EMPTY) for 24 units
B $5F4B,24,8
B $5F63,1,1 TOWER_BLOCK for 6 units
B $5F64,1,1 EMPTY for 5 units
B $5F65,1,1 TOWER_BLOCK for 1 units
B $5F66,1,1 EMPTY for 3 units
B $5F67,1,1 TOWER_BLOCK for 1 units
B $5F68,1,1 EMPTY for 1 units
B $5F69,1,1 TOWER_BLOCK for 1 units
B $5F6A,1,1 EMPTY for 3 units
B $5F6B,1,1 TOWER_BLOCK for 1 units
B $5F6C,1,1 EMPTY for 3 units
B $5F6D,1,1 TOWER_BLOCK for 1 units
B $5F6E,1,1 EMPTY for 9 units
B $5F6F,1,1 TOWER_BLOCK for 1 units
B $5F70,1,1 EMPTY for 3 units
B $5F71,1,1 TOWER_BLOCK for 1 units
B $5F72,1,1 EMPTY for 7 units
B $5F73,1,1 SPEED_LIMIT_SIGN for 1 units
B $5F74,1,1 EMPTY for 5 units
B $5F75,1,1 SPEED_LIMIT_SIGN for 1 units
B $5F76,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 20 units
B $5F77,20,8*2,4
B $5F8B,1,1 <Esc> Split
B $5F8C,1,1
W $5F8D,2,2 [$6046] Left target
W $5F8F,2,2 [$60E8] Right target
b $5F91 [Stage 3] Map curvature data (left section)
@ $5F91 label=stage3_map_left_curvature
B $5F91,1,1 Curve Straight for 51 units
B $5F92,3,3
B $5F95,1,1 Curve Right for 49 units
B $5F96,3,3
B $5F99,1,1 Curve Right Hard for 30 units
B $5F9A,1,1
B $5F9B,1,1 Curve Right Very Hard for 11 units
B $5F9C,1,1 Curve Right Hard for 10 units
B $5F9D,1,1 Curve Right for 42 units
B $5F9E,2,2
B $5FA0,1,1 Curve Straight for 17 units
B $5FA1,1,1
B $5FA2,1,1 <Esc> Jump
B $5FA3,1,1
W $5FA4,2,2 [$6127] Target
b $5FA6 [Stage 3] Map height data (left section)
@ $5FA6 label=stage3_map_left_height
B $5FA6,1,1 Level Road for 20 units
B $5FA7,1,1
B $5FA8,1,1 Going Up 3 for 5 units
B $5FA9,1,1 Level Road for 1 units
B $5FAA,1,1 Going Down 3 for 5 units
B $5FAB,1,1 Level Road for 1 units
B $5FAC,1,1 Going Up 3 for 5 units
B $5FAD,1,1 Level Road for 1 units
B $5FAE,1,1 Going Down 3 for 5 units
B $5FAF,1,1 Level Road for 1 units
B $5FB0,1,1 Going Up 3 for 5 units
B $5FB1,1,1 Level Road for 1 units
B $5FB2,1,1 Going Down 3 for 5 units
B $5FB3,1,1 Level Road for 1 units
B $5FB4,1,1 Going Up 3 for 5 units
B $5FB5,1,1 Level Road for 1 units
B $5FB6,1,1 Going Down 3 for 5 units
B $5FB7,1,1 Level Road for 1 units
B $5FB8,1,1 Going Up 3 for 5 units
B $5FB9,1,1 Level Road for 1 units
B $5FBA,1,1 Going Down 3 for 5 units
B $5FBB,1,1 Level Road for 1 units
B $5FBC,1,1 Going Up 3 for 5 units
B $5FBD,1,1 Level Road for 1 units
B $5FBE,1,1 Going Down 3 for 5 units
B $5FBF,1,1 Level Road for 1 units
B $5FC0,1,1 Going Up 3 for 5 units
B $5FC1,1,1 Level Road for 1 units
B $5FC2,1,1 Going Down 3 for 5 units
B $5FC3,1,1 Level Road for 1 units
B $5FC4,1,1 Going Up 3 for 5 units
B $5FC5,1,1 Level Road for 1 units
B $5FC6,1,1 Going Down 3 for 5 units
B $5FC7,1,1 Level Road for 1 units
B $5FC8,1,1 Going Up 3 for 5 units
B $5FC9,1,1 Level Road for 1 units
B $5FCA,1,1 Going Down 3 for 5 units
B $5FCB,1,1 Level Road for 1 units
B $5FCC,1,1 Going Up 3 for 5 units
B $5FCD,1,1 Level Road for 1 units
B $5FCE,1,1 Going Down 3 for 5 units
B $5FCF,1,1 Level Road for 1 units
B $5FD0,1,1 Going Up 3 for 5 units
B $5FD1,1,1 Level Road for 1 units
B $5FD2,1,1 Going Down 3 for 5 units
B $5FD3,1,1 Level Road for 1 units
B $5FD4,1,1 Going Up 3 for 5 units
B $5FD5,1,1 Level Road for 1 units
B $5FD6,1,1 Going Down 3 for 5 units
B $5FD7,1,1 Level Road for 1 units
B $5FD8,1,1 Going Up 3 for 5 units
B $5FD9,1,1 Level Road for 1 units
B $5FDA,1,1 Going Down 3 for 5 units
B $5FDB,1,1 Level Road for 1 units
B $5FDC,1,1 Going Up 3 for 5 units
B $5FDD,1,1 Level Road for 1 units
B $5FDE,1,1 Going Down 3 for 5 units
B $5FDF,1,1 Level Road for 1 units
B $5FE0,1,1 Going Up 3 for 5 units
B $5FE1,1,1 Level Road for 1 units
B $5FE2,1,1 Going Down 3 for 5 units
B $5FE3,1,1 Level Road for 11 units
B $5FE4,1,1 <Esc> Jump
B $5FE5,1,1
W $5FE6,2,2 [$613D] Target
b $5FE8 [Stage 3] Map lanes data (left section)
@ $5FE8 label=stage3_map_left_lanes
B $5FE8,1,1 4 Lanes              [||||] {00} for 20 units
B $5FE9,1,1
B $5FEA,1,1 4 Lanes dirt track   [||||] {C1} for 178 units
B $5FEB,1,1
B $5FEC,1,1 4 Lanes              [||||] {00} for 12 units
B $5FED,1,1
B $5FEE,1,1 <Esc> Jump
B $5FEF,1,1
W $5FF0,2,2 [$4A09] Target
b $5FF2 [Stage 3] Map hazards data (left section)
@ $5FF2 label=stage3_map_left_hazards
B $5FF2,1,1 Wait for 10 units
B $5FF3,1,1 Start Spawning HAZARD_2 Both Sides
B $5FF4,1,1
B $5FF5,1,1 Wait for 1 units
B $5FF6,1,1 Start Spawning HAZARD_1 Both Sides
B $5FF7,1,1
B $5FF8,1,1 Wait for 41 units
B $5FF9,1,1 Start Spawning HAZARD_2 Both Sides
B $5FFA,1,1
B $5FFB,1,1 Wait for 4 units
B $5FFC,1,1 Start Spawning HAZARD_1 Both Sides
B $5FFD,1,1
B $5FFE,1,1 Wait for 42 units
B $5FFF,1,1 Start Spawning HAZARD_2 Both Sides
B $6000,1,1
B $6001,1,1 Wait for 2 units
B $6002,1,1 Stop Spawning Hazards
B $6003,1,1
B $6004,1,1 Wait for 1 units
B $6005,1,1 Enable Car Spawning
B $6006,1,1
B $6007,1,1 Wait for 4 units
B $6008,1,1 <Esc> Jump
B $6009,1,1
W $600A,2,2 [$4A17] Target
b $600C [Stage 3] Map left object data (left section)
@ $600C label=stage3_map_left_leftobjs
B $600C,1,1 EMPTY for 10 units
B $600D,1,1 SHORT_POLE for 1 units
B $600E,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 10 units
B $600F,10,8,2
B $6019,1,1 TELEGRAPH_POLE for 8 units
B $601A,1,1 EMPTY for 5 units
B $601B,1,1 TELEGRAPH_POLE for 1 units
B $601C,1,1 EMPTY for 1 units
B $601D,1,1 TELEGRAPH_POLE for 1 units
B $601E,1,1 EMPTY for 5 units
B $601F,1,1 TELEGRAPH_POLE for 1 units
B $6020,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $6021,6,6
B $6027,1,1 TELEGRAPH_POLE for 4 units
B $6028,1,1 EMPTY for 3 units
B $6029,1,1 TELEGRAPH_POLE for 1 units
B $602A,1,1 EMPTY for 1 units
B $602B,1,1 TELEGRAPH_POLE for 1 units
B $602C,1,1 EMPTY for 3 units
B $602D,1,1 TELEGRAPH_POLE for 1 units
B $602E,1,1 EMPTY for 1 units
B $602F,1,1 TELEGRAPH_POLE for 1 units
B $6030,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $6031,6,6
B $6037,1,1 TELEGRAPH_POLE for 8 units
B $6038,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $6039,4,4
B $603D,1,1 TELEGRAPH_POLE for 14 units
B $603E,1,1 EMPTY for 5 units
B $603F,1,1 TELEGRAPH_POLE for 1 units
B $6040,1,1 EMPTY for 1 units
B $6041,1,1 TELEGRAPH_POLE for 1 units
B $6042,1,1 <Esc> Jump
B $6043,1,1
W $6044,2,2 [$4A1C] Target
b $6046 [Stage 3] Map right object data (left section)
@ $6046 label=stage3_map_left_rightobjs
B $6046,1,1 EMPTY for 2 units
B $6047,1,1 SPEED_LIMIT_SIGN for 1 units
B $6048,1,1 EMPTY for 5 units
B $6049,1,1 SPEED_LIMIT_SIGN for 1 units
B $604A,1,1 EMPTY for 1 units
B $604B,1,1 SHORT_POLE for 1 units
B $604C,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $604D,6,6
B $6053,1,1 TELEGRAPH_POLE for 12 units
B $6054,1,1 EMPTY for 9 units
B $6055,1,1 TELEGRAPH_POLE for 1 units
B $6056,1,1 EMPTY for 1 units
B $6057,1,1 TELEGRAPH_POLE for 1 units
B $6058,1,1 EMPTY for 7 units
B $6059,1,1 TELEGRAPH_POLE for 1 units
B $605A,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 18 units
B $605B,18,8*2,2
B $606D,1,1 TELEGRAPH_POLE for 16 units
B $606E,1,1 EMPTY for 13 units
B $606F,1,1 TELEGRAPH_POLE for 1 units
B $6070,1,1 EMPTY for 8 units
B $6071,1,1 <Esc> Jump
B $6072,1,1
W $6073,2,2 [$61BD] Target
b $6075 [Stage 3] Map curvature data (right section)
@ $6075 label=stage3_map_right_curvature
B $6075,1,1 Curve Straight for 8 units
B $6076,1,1 Curve Left for 7 units
B $6077,1,1 Curve Left Hard for 37 units
B $6078,2,2
B $607A,1,1 Curve Straight for 29 units
B $607B,1,1
B $607C,1,1 Curve Right Hard for 30 units
B $607D,1,1
B $607E,1,1 Curve Right for 9 units
B $607F,1,1 Curve Straight for 11 units
B $6080,1,1 Curve Left for 9 units
B $6081,1,1 Curve Left Hard for 26 units
B $6082,1,1
B $6083,1,1 Curve Left for 5 units
B $6084,1,1 Curve Straight for 23 units
B $6085,1,1
B $6086,1,1 Curve Right for 16 units
B $6087,1,1
B $6088,1,1 <Esc> Jump
B $6089,1,1
W $608A,2,2 [$6127] Target
b $608C [Stage 3] Map height data (right section)
@ $608C label=stage3_map_right_height
B $608C,1,1 Going Up 5 for 42 units
B $608D,2,2
B $608F,1,1 Going Up 3 for 1 units
B $6090,1,1 Going Down 3 for 1 units
B $6091,1,1 Going Down 5 for 41 units
B $6092,2,2
B $6094,1,1 Level Road for 125 units
B $6095,8,8
B $609D,1,1 <Esc> Jump
B $609E,1,1
W $609F,2,2 [$613D] Target
b $60A1 [Stage 3] Map lanes data (right section)
@ $60A1 label=stage3_map_right_lanes
B $60A1,1,1 4 Lanes              [||||] {00} for 56 units
B $60A2,1,1
B $60A3,1,1 4-3 Narrowing R      [/|||] {8E} for 134 units
B $60A4,1,1
B $60A5,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $60A6,1,1
B $60A7,1,1 4 Lanes              [||||] {00} for 18 units
B $60A8,1,1
B $60A9,1,1 <Esc> Jump
B $60AA,1,1
W $60AB,2,2 [$4A09] Target
b $60AD [Stage 3] Map hazards data (right section)
@ $60AD label=stage3_map_right_hazards
B $60AD,1,1 Wait for 10 units
B $60AE,1,1 Enable Car Spawning
B $60AF,1,1
B $60B0,1,1 Wait for 95 units
B $60B1,1,1 <Esc> Jump
B $60B2,1,1
W $60B3,2,2 [$4A17] Target
b $60B5 [Stage 3] Map left object data (right section)
@ $60B5 label=stage3_map_right_leftobjs
B $60B5,1,1 EMPTY for 6 units
B $60B6,1,1 SPEED_LIMIT_SIGN for 1 units
B $60B7,1,1 Alternating (TOWER_BLOCK, EMPTY) for 10 units
B $60B8,10,8,2
B $60C2,1,1 TOWER_BLOCK for 8 units
B $60C3,1,1 EMPTY for 2 units
B $60C4,1,1 SHORT_POLE for 4 units
B $60C5,1,1 EMPTY for 5 units
B $60C6,1,1 TOWER_BLOCK for 1 units
B $60C7,1,1 EMPTY for 3 units
B $60C8,1,1 TOWER_BLOCK for 1 units
B $60C9,1,1 EMPTY for 3 units
B $60CA,1,1 TOWER_BLOCK for 1 units
B $60CB,1,1 Alternating (TOWER_BLOCK, EMPTY) for 6 units
B $60CC,6,6
B $60D2,1,1 TOWER_BLOCK for 4 units
B $60D3,1,1 Alternating (TOWER_BLOCK, EMPTY) for 12 units
B $60D4,12,8,4
B $60E0,1,1 TOWER_BLOCK for 4 units
B $60E1,1,1 EMPTY for 34 units
B $60E2,2,2
B $60E4,1,1 <Esc> Jump
B $60E5,1,1
W $60E6,2,2 [$4A1C] Target
b $60E8 [Stage 3] Map right object data (right section)
@ $60E8 label=stage3_map_right_rightobjs
B $60E8,1,1 EMPTY for 6 units
B $60E9,1,1 SPEED_LIMIT_SIGN for 1 units
B $60EA,1,1 Alternating (TOWER_BLOCK, EMPTY) for 14 units
B $60EB,14,8,6
B $60F9,1,1 TOWER_BLOCK for 8 units
B $60FA,1,1 EMPTY for 3 units
B $60FB,1,1 TOWER_BLOCK for 1 units
B $60FC,1,1 EMPTY for 3 units
B $60FD,1,1 TOWER_BLOCK for 1 units
B $60FE,1,1 EMPTY for 3 units
B $60FF,1,1 TOWER_BLOCK for 1 units
B $6100,1,1 EMPTY for 3 units
B $6101,1,1 TOWER_BLOCK for 1 units
B $6102,1,1 EMPTY for 3 units
B $6103,1,1 TOWER_BLOCK for 1 units
B $6104,1,1 EMPTY for 3 units
B $6105,1,1 TOWER_BLOCK for 1 units
B $6106,1,1 EMPTY for 3 units
B $6107,1,1 TOWER_BLOCK for 1 units
B $6108,1,1 EMPTY for 3 units
B $6109,1,1 TOWER_BLOCK for 1 units
B $610A,1,1 EMPTY for 3 units
B $610B,1,1 TOWER_BLOCK for 1 units
B $610C,1,1 EMPTY for 3 units
B $610D,1,1 TOWER_BLOCK for 1 units
B $610E,1,1 EMPTY for 3 units
B $610F,1,1 TOWER_BLOCK for 1 units
B $6110,1,1 EMPTY for 3 units
B $6111,1,1 TOWER_BLOCK for 1 units
B $6112,1,1 EMPTY for 3 units
B $6113,1,1 TOWER_BLOCK for 1 units
B $6114,1,1 EMPTY for 3 units
B $6115,1,1 TOWER_BLOCK for 1 units
B $6116,1,1 EMPTY for 3 units
B $6117,1,1 TOWER_BLOCK for 1 units
B $6118,1,1 Alternating (TOWER_BLOCK, EMPTY) for 8 units
B $6119,8,8
B $6121,1,1 TOWER_BLOCK for 4 units
B $6122,1,1 EMPTY for 4 units
B $6123,1,1 <Esc> Jump
B $6124,1,1
W $6125,2,2 [$61BD] Target
b $6127 [Stage 3] Map curvature data (merge section)
@ $6127 label=stage3_map_merge_curvature
B $6127,1,1 Curve Straight for 61 units
B $6128,4,4
B $612C,1,1 Curve Left for 31 units
B $612D,2,2
B $612F,1,1 Curve Left Hard for 20 units
B $6130,1,1
B $6131,1,1 Curve Left for 4 units
B $6132,1,1 Curve Right for 29 units
B $6133,1,1
B $6134,1,1 Curve Right Hard for 34 units
B $6135,2,2
B $6137,1,1 Curve Right for 7 units
B $6138,1,1 Curve Straight for 6 units
B $6139,1,1 <Esc> Jump
B $613A,1,1
W $613B,2,2 [$6214] Target
b $613D [Stage 3] Map height data (merge section)
@ $613D label=stage3_map_merge_height
B $613D,1,1 Going Up 3 for 1 units
B $613E,1,1 Going Up 5 for 1 units
B $613F,1,1 Going Up 7 for 6 units
B $6140,1,1 Going Up 5 for 1 units
B $6141,1,1 Going Down 5 for 9 units
B $6142,1,1 Level Road for 9 units
B $6143,1,1 Going Up 5 for 8 units
B $6144,1,1 Going Up 3 for 2 units
B $6145,1,1 Going Up 1 for 1 units
B $6146,1,1 Going Down 1 for 1 units
B $6147,1,1 Going Down 3 for 1 units
B $6148,1,1 Going Down 5 for 6 units
B $6149,1,1 Going Down 3 for 3 units
B $614A,1,1 Going Down 1 for 3 units
B $614B,1,1 Level Road for 55 units
B $614C,3,3
B $614F,1,1 <Esc> Jump
B $6150,1,1
W $6151,2,2 [$623A] Target
b $6153 [Stage 3] Map lanes data (merge section)
@ $6153 label=stage3_map_merge_lanes
B $6153,1,1 4 Lanes              [||||] {00} for 8 units
B $6154,1,1
B $6155,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6156,1,1
B $6157,1,1 3 Lanes L            [|||]  {81} for 178 units
B $6158,1,1
B $6159,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $615A,1,1
B $615B,1,1 4 Lanes              [||||] {00} for 2 units
B $615C,1,1
B $615D,1,1 <Esc> Jump
B $615E,1,1
W $615F,2,2 [$6279] Target
b $6161 [Stage 3] Map hazards data (merge section)
@ $6161 label=stage3_map_merge_hazards
B $6161,1,1 Wait for 96 units
B $6162,1,1 <Esc> Jump
B $6163,1,1
W $6164,2,2 [$6299] Target
b $6166 [Stage 3] Map left object data (merge section)
@ $6166 label=stage3_map_merge_leftobjs
B $6166,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 80 units
B $6167,80,8
B $61B7,1,1 OVERHEAD_BRIDGE for 13 units
B $61B8,1,1 EMPTY for 3 units
B $61B9,1,1 <Esc> Jump
B $61BA,1,1
W $61BB,2,2 [$4BBB] Target
b $61BD [Stage 3] Map right object data (merge section)
@ $61BD label=stage3_map_merge_rightobjs
B $61BD,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 80 units
B $61BE,80,8
B $620E,1,1 OVERHEAD_BRIDGE for 13 units
B $620F,1,1 EMPTY for 3 units
B $6210,1,1 <Esc> Jump
B $6211,1,1
W $6212,2,2 [$634A] Target
b $6214 [Stage 3] Map curvature data (loop section)
@ $6214 label=stage3_map_loop_curvature
B $6214,1,1 Curve Straight for 20 units
B $6215,1,1
B $6216,1,1 Curve Right Hard for 45 units
B $6217,2,2
B $6219,1,1 Curve Right for 9 units
B $621A,1,1 Curve Straight for 39 units
B $621B,2,2
B $621D,1,1 Curve Left for 24 units
B $621E,1,1
B $621F,1,1 Curve Right for 15 units
B $6220,1,1 Curve Straight for 35 units
B $6221,2,2
B $6223,1,1 Curve Left for 25 units
B $6224,1,1
B $6225,1,1 Curve Left Hard for 92 units
B $6226,6,6
B $622C,1,1 Curve Left for 56 units
B $622D,3,3
B $6230,1,1 Curve Straight for 84 units
B $6231,5,5
B $6236,1,1 <Esc> Loop
B $6237,1,1
W $6238,2,2 [$6214] Target
b $623A [Stage 3] Map height data (loop section)
@ $623A label=stage3_map_loop_height
B $623A,1,1 Level Road for 14 units
B $623B,1,1 Going Up 1 for 1 units
B $623C,1,1 Going Up 3 for 40 units
B $623D,2,2
B $623F,1,1 Going Down 5 for 17 units
B $6240,1,1
B $6241,1,1 Going Down 3 for 6 units
B $6242,1,1 Going Down 1 for 5 units
B $6243,1,1 Level Road for 16 units
B $6244,1,1
B $6245,1,1 Going Down 5 for 2 units
B $6246,1,1 Going Down 7 for 5 units
B $6247,1,1 Going Down 5 for 6 units
B $6248,1,1 Going Down 3 for 2 units
B $6249,1,1 Going Down 1 for 2 units
B $624A,1,1 Going Up 1 for 2 units
B $624B,1,1 Going Up 3 for 2 units
B $624C,1,1 Going Up 5 for 4 units
B $624D,1,1 Going Up 7 for 10 units
B $624E,1,1 Going Down 7 for 1 units
B $624F,1,1 Going Down 5 for 1 units
B $6250,1,1 Going Down 3 for 2 units
B $6251,1,1 Going Down 1 for 1 units
B $6252,1,1 Level Road for 77 units
B $6253,5,5
B $6258,1,1 Going Down 7 for 1 units
B $6259,1,1 Level Road for 171 units
B $625A,11,8,3
B $6265,1,1 Going Up 3 for 3 units
B $6266,1,1 Going Up 5 for 2 units
B $6267,1,1 Going Up 7 for 4 units
B $6268,1,1 Going Up 5 for 1 units
B $6269,1,1 Going Down 5 for 1 units
B $626A,1,1 Going Down 7 for 3 units
B $626B,1,1 Going Down 5 for 1 units
B $626C,1,1 Going Down 3 for 1 units
B $626D,1,1 Going Up 3 for 1 units
B $626E,1,1 Going Up 5 for 1 units
B $626F,1,1 Going Up 7 for 3 units
B $6270,1,1 Going Down 5 for 1 units
B $6271,1,1 Going Down 3 for 14 units
B $6272,1,1 Going Down 1 for 4 units
B $6273,1,1 Level Road for 16 units
B $6274,1,1
B $6275,1,1 <Esc> Loop
B $6276,1,1
W $6277,2,2 [$623A] Target
b $6279 [Stage 3] Map lanes data (loop section)
@ $6279 label=stage3_map_loop_lanes
B $6279,1,1 4 Lanes              [||||] {00} for 82 units
B $627A,1,1
B $627B,1,1 4-3 Narrowing R      [/|||] {8E} for 8 units
B $627C,1,1
B $627D,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $627E,1,1
B $627F,1,1 4 Lanes              [||||] {00} for 50 units
B $6280,1,1
B $6281,1,1 4-3 Narrowing R      [/|||] {8E} for 4 units
B $6282,1,1
B $6283,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $6284,1,1
B $6285,1,1 4 Lanes              [||||] {00} for 10 units
B $6286,1,1
B $6287,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6288,1,1
B $6289,1,1 3 Lanes L            [|||]  {81} for 2 units
B $628A,1,1
B $628B,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $628C,1,1
B $628D,1,1 4 Lanes              [||||] {00} for 250 units
B $628E,1,1
B $628F,1,1 3 Lanes L            [|||]  {81} for 26 units
B $6290,1,1
B $6291,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6292,1,1
B $6293,1,1 4 Lanes              [||||] {00} for 2 units
B $6294,1,1
B $6295,1,1 <Esc> Loop
B $6296,1,1
W $6297,2,2 [$6279] Target
b $6299 [Stage 3] Map hazards data (loop section)
@ $6299 label=stage3_map_loop_hazards
B $6299,1,1 Wait for 18 units
B $629A,1,1 Start Spawning HAZARD_2 Left
B $629B,1,1
B $629C,1,1 Wait for 2 units
B $629D,1,1 Stop Spawning Hazards
B $629E,1,1
B $629F,1,1 Wait for 79 units
B $62A0,1,1 Start Spawning HAZARD_2 Right
B $62A1,1,1
B $62A2,1,1 Wait for 2 units
B $62A3,1,1 Stop Spawning Hazards
B $62A4,1,1
B $62A5,1,1 Wait for 19 units
B $62A6,1,1 Start Spawning HAZARD_2 Right
B $62A7,1,1
B $62A8,1,1 Wait for 2 units
B $62A9,1,1 Stop Spawning Hazards
B $62AA,1,1
B $62AB,1,1 Wait for 85 units
B $62AC,1,1 Start Spawning HAZARD_2 Right
B $62AD,1,1
B $62AE,1,1 Wait for 1 units
B $62AF,1,1 Stop Spawning Hazards
B $62B0,1,1
B $62B1,1,1 Wait for 8 units
B $62B2,1,1 Start Spawning HAZARD_1 Left
B $62B3,1,1
B $62B4,1,1 Wait for 3 units
B $62B5,1,1 Stop Spawning Hazards
B $62B6,1,1
B $62B7,1,1 Wait for 3 units
B $62B8,1,1 <Esc> Loop
B $62B9,1,1
W $62BA,2,2 [$6299] Target
b $62BC [Stage 3] Map left object data (loop section)
@ $62BC label=stage3_map_loop_leftobjs
B $62BC,1,1 EMPTY for 4 units
B $62BD,1,1 SPEED_LIMIT_SIGN for 1 units
B $62BE,1,1 Alternating (TOWER_BLOCK, EMPTY) for 24 units
B $62BF,24,8
B $62D7,1,1 TOWER_BLOCK for 6 units
B $62D8,1,1 EMPTY for 3 units
B $62D9,1,1 TOWER_BLOCK for 1 units
B $62DA,1,1 EMPTY for 3 units
B $62DB,1,1 TOWER_BLOCK for 1 units
B $62DC,1,1 EMPTY for 1 units
B $62DD,1,1 TOWER_BLOCK for 1 units
B $62DE,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 10 units
B $62DF,10,8,2
B $62E9,1,1 TELEGRAPH_POLE for 4 units
B $62EA,1,1 EMPTY for 3 units
B $62EB,1,1 TELEGRAPH_POLE for 1 units
B $62EC,1,1 EMPTY for 3 units
B $62ED,1,1 TELEGRAPH_POLE for 1 units
B $62EE,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 8 units
B $62EF,8,8
B $62F7,1,1 TELEGRAPH_POLE for 6 units
B $62F8,1,1 Alternating (TOWER_BLOCK, EMPTY) for 10 units
B $62F9,10,8,2
B $6303,1,1 TOWER_BLOCK for 4 units
B $6304,1,1 EMPTY for 9 units
B $6305,1,1 SPEED_LIMIT_SIGN for 1 units
B $6306,1,1 EMPTY for 21 units
B $6307,1,1
B $6308,1,1 SPEED_LIMIT_SIGN for 1 units
B $6309,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 14 units
B $630A,14,8,6
B $6318,1,1 TELEGRAPH_POLE for 12 units
B $6319,1,1 Alternating (TOWER_BLOCK, EMPTY) for 30 units
B $631A,30,8*3,6
B $6338,1,1 TOWER_BLOCK for 8 units
B $6339,1,1 EMPTY for 5 units
B $633A,1,1 SPEED_LIMIT_SIGN for 1 units
B $633B,1,1 EMPTY for 5 units
B $633C,1,1 SPEED_LIMIT_SIGN for 1 units
B $633D,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 6 units
B $633E,6,6
B $6344,1,1 TELEGRAPH_POLE for 10 units
B $6345,1,1 EMPTY for 3 units
B $6346,1,1 <Esc> Loop
B $6347,1,1
W $6348,2,2 [$4BBB] Target
b $634A [Stage 3] Map right object data (loop section)
@ $634A label=stage3_map_loop_rightobjs
B $634A,1,1 EMPTY for 4 units
B $634B,1,1 SPEED_LIMIT_SIGN for 1 units
B $634C,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 24 units
B $634D,25,8*3,1
B $6366,1,1 TELEGRAPH_POLE for 26 units
B $6367,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 12 units
B $6368,12,8,4
B $6374,1,1 TELEGRAPH_POLE for 10 units
B $6375,1,1 EMPTY for 3 units
B $6376,1,1 TELEGRAPH_POLE for 1 units
B $6377,1,1 EMPTY for 3 units
B $6378,1,1 TELEGRAPH_POLE for 1 units
B $6379,1,1 Alternating (TOWER_BLOCK, EMPTY) for 30 units
B $637A,31,8*3,7
B $6399,1,1 TOWER_BLOCK for 18 units
B $639A,1,1 EMPTY for 5 units
B $639B,1,1 TOWER_BLOCK for 1 units
B $639C,1,1 EMPTY for 1 units
B $639D,1,1 TOWER_BLOCK for 1 units
B $639E,1,1 Alternating (TOWER_BLOCK, EMPTY) for 8 units
B $639F,8,8
B $63A7,1,1 TOWER_BLOCK for 4 units
B $63A8,1,1 Alternating (TOWER_BLOCK, EMPTY) for 14 units
B $63A9,14,8,6
B $63B7,1,1 TOWER_BLOCK for 8 units
B $63B8,1,1 EMPTY for 5 units
B $63B9,1,1 TOWER_BLOCK for 1 units
B $63BA,1,1 Alternating (TOWER_BLOCK, EMPTY) for 4 units
B $63BB,4,4
B $63BF,1,1 TOWER_BLOCK for 10 units
B $63C0,1,1 EMPTY for 7 units
B $63C1,1,1 SPEED_LIMIT_SIGN for 1 units
B $63C2,1,1 EMPTY for 13 units
B $63C3,1,1 SPEED_LIMIT_SIGN for 1 units
B $63C4,1,1 EMPTY for 5 units
B $63C5,1,1 <Esc> Loop
B $63C6,1,1
W $63C7,2,2 [$634A] Target
b $63C9 [Stage 3] Graphics definitions and bitmaps
D $63C9 Five byte definitions (width, flags, height, bitmap), the depth sets that choose between them and the bitmaps themselves. The bitmaps are unmasked.
@ $63C9 label=perp_s_car_lods
N $63C9 Perp's car LOD 1
B $63C9,1,1 Width (bytes)
B $63CA,1,1 Flags
B $63CB,1,1 Height (pixels)
W $63CC,2,2 Bitmap
N $63CE Perp's car LOD 2
B $63CE,1,1 Width (bytes)
B $63CF,1,1 Flags
B $63D0,1,1 Height (pixels)
W $63D1,2,2 Bitmap
N $63D3 Perp's car LOD 3
B $63D3,1,1 Width (bytes)
B $63D4,1,1 Flags
B $63D5,1,1 Height (pixels)
W $63D6,2,2 Bitmap
N $63D8 Perp's car LOD 4
B $63D8,1,1 Width (bytes)
B $63D9,1,1 Flags
B $63DA,1,1 Height (pixels)
W $63DB,2,2 Bitmap
N $63DD Perp's car LOD 5
B $63DD,1,1 Width (bytes)
B $63DE,1,1 Flags
B $63DF,1,1 Height (pixels)
W $63E0,2,2 Bitmap
N $63E2 Perp's car LOD 6
B $63E2,1,1 Width (bytes)
B $63E3,1,1 Flags
B $63E4,1,1 Height (pixels)
W $63E5,2,2 Bitmap
@ $63E7 label=traffic_vehicle_2_lods
N $63E7 Traffic vehicle 2 LOD 1
B $63E7,1,1 Width (bytes)
B $63E8,1,1 Flags
B $63E9,1,1 Height (pixels)
W $63EA,2,2 Bitmap
N $63EC Traffic vehicle 2 LOD 2
B $63EC,1,1 Width (bytes)
B $63ED,1,1 Flags
B $63EE,1,1 Height (pixels)
W $63EF,2,2 Bitmap
N $63F1 Traffic vehicle 2 LOD 3
B $63F1,1,1 Width (bytes)
B $63F2,1,1 Flags
B $63F3,1,1 Height (pixels)
W $63F4,2,2 Bitmap
N $63F6 Traffic vehicle 2 LOD 4
B $63F6,1,1 Width (bytes)
B $63F7,1,1 Flags
B $63F8,1,1 Height (pixels)
W $63F9,2,2 Bitmap
N $63FB Traffic vehicle 2 LOD 5
B $63FB,1,1 Width (bytes)
B $63FC,1,1 Flags
B $63FD,1,1 Height (pixels)
W $63FE,2,2 Bitmap
N $6400 Traffic vehicle 2 LOD 6
B $6400,1,1 Width (bytes)
B $6401,1,1 Flags
B $6402,1,1 Height (pixels)
W $6403,2,2 Bitmap
@ $6405 label=traffic_vehicle_1_lods
N $6405 Traffic vehicle 1 LOD 1
B $6405,1,1 Width (bytes)
B $6406,1,1 Flags
B $6407,1,1 Height (pixels)
W $6408,2,2 Bitmap
N $640A Traffic vehicle 1 LOD 2
B $640A,1,1 Width (bytes)
B $640B,1,1 Flags
B $640C,1,1 Height (pixels)
W $640D,2,2 Bitmap
N $640F Traffic vehicle 1 LOD 3
B $640F,1,1 Width (bytes)
B $6410,1,1 Flags
B $6411,1,1 Height (pixels)
W $6412,2,2 Bitmap
N $6414 Traffic vehicle 1 LOD 4
B $6414,1,1 Width (bytes)
B $6415,1,1 Flags
B $6416,1,1 Height (pixels)
W $6417,2,2 Bitmap
N $6419 Traffic vehicle 1 LOD 5
B $6419,1,1 Width (bytes)
B $641A,1,1 Flags
B $641B,1,1 Height (pixels)
W $641C,2,2 Bitmap
N $641E Traffic vehicle 1 LOD 6
B $641E,1,1 Width (bytes)
B $641F,1,1 Flags
B $6420,1,1 Height (pixels)
W $6421,2,2 Bitmap
N $6423 Bitmap: Perp's car LOD 1 (24x29)
B $6423,348,12 Bitmap data
N $657F Bitmap: Perp's car LOD 2 (16x19)
B $657F,152,8 Bitmap data
N $6617 Bitmaps: Perp's car LOD 3 (12x14); Perp's car LOD 4 (12x14)
B $6617,84,6 Bitmap data
N $666B Bitmaps: Perp's car LOD 5 (6x8); Perp's car LOD 6 (6x8)
B $666B,24,3 Bitmap data
N $6683 Bitmap: Traffic vehicle 2 LOD 1 (24x29)
B $6683,348,12 Bitmap data
N $67DF Bitmap: Traffic vehicle 2 LOD 2 (16x21)
B $67DF,168,8 Bitmap data
N $6887 Bitmaps: Traffic vehicle 2 LOD 3 (12x15); Traffic vehicle 2 LOD 4 (12x15)
B $6887,90,6 Bitmap data
N $68E1 Bitmaps: Traffic vehicle 2 LOD 5 (6x8); Traffic vehicle 2 LOD 6 (6x8)
B $68E1,24,3 Bitmap data
N $68F9 Bitmap: Traffic vehicle 1 LOD 1 (24x29)
B $68F9,348,12 Bitmap data
N $6A55 Bitmap: Traffic vehicle 1 LOD 2 (16x20)
B $6A55,160,8 Bitmap data
N $6AF5 Bitmaps: Traffic vehicle 1 LOD 3 (12x13); Traffic vehicle 1 LOD 4 (12x13)
B $6AF5,78,6 Bitmap data
N $6B43 Bitmaps: Traffic vehicle 1 LOD 5 (6x7); Traffic vehicle 1 LOD 6 (6x7)
B $6B43,21,3 Bitmap data
@ $6B58 label=tower_block
N $6B58 Tower block: repeated byte counts and depth sets, ended by a count of one
B $6B58,1,1 Count
W $6B59,2,2 Address of a depth set
B $6B5B,1,1 Count
W $6B5C,2,2 Address of a depth set
B $6B5E,1,1 Count
W $6B5F,2,2 Address of a depth set
B $6B61,1,1 End
@ $6B62 label=tower_block_depths
W $6B62,2,2 Address of the level of detail table
B $6B64,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6B78 label=tower_block_depths_2
W $6B78,2,2 Address of the level of detail table
B $6B7A,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6B8E label=tower_block_depths_3
W $6B8E,2,2 Address of the level of detail table
B $6B90,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6BA4 label=tower_block_lods
N $6BA4 Tower block LOD 1
B $6BA4,1,1 Width (bytes)
B $6BA5,1,1 Flags
B $6BA6,1,1 Height (pixels)
W $6BA7,2,2 Bitmap
N $6BA9 Tower block LOD 2
B $6BA9,1,1 Width (bytes)
B $6BAA,1,1 Flags
B $6BAB,1,1 Height (pixels)
W $6BAC,2,2 Bitmap
N $6BAE Tower block LOD 3
B $6BAE,1,1 Width (bytes)
B $6BAF,1,1 Flags
B $6BB0,1,1 Height (pixels)
W $6BB1,2,2 Bitmap
N $6BB3 Tower block LOD 4
B $6BB3,1,1 Width (bytes)
B $6BB4,1,1 Flags
B $6BB5,1,1 Height (pixels)
W $6BB6,2,2 Bitmap
N $6BB8 Tower block LOD 5
B $6BB8,1,1 Width (bytes)
B $6BB9,1,1 Flags
B $6BBA,1,1 Height (pixels)
W $6BBB,2,2 Bitmap
N $6BBD Tower block LOD 6
B $6BBD,1,1 Width (bytes)
B $6BBE,1,1 Flags
B $6BBF,1,1 Height (pixels)
W $6BC0,2,2 Bitmap
N $6BC2 Tower block LOD 7
B $6BC2,1,1 Width (bytes)
B $6BC3,1,1 Flags
B $6BC4,1,1 Height (pixels)
W $6BC5,2,2 Bitmap
N $6BC7 Tower block LOD 8
B $6BC7,1,1 Width (bytes)
B $6BC8,1,1 Flags
B $6BC9,1,1 Height (pixels)
W $6BCA,2,2 Bitmap
N $6BCC Tower block LOD 9
B $6BCC,1,1 Width (bytes)
B $6BCD,1,1 Flags
B $6BCE,1,1 Height (pixels)
W $6BCF,2,2 Bitmap
N $6BD1 Tower block LOD 10
B $6BD1,1,1 Width (bytes)
B $6BD2,1,1 Flags
B $6BD3,1,1 Height (pixels)
W $6BD4,2,2 Bitmap
N $6BD6 Tower block LOD 11. Its 32x5 bitmap would occupy $6B9F to $6BEE, which is the end of the depth set at #R$6B8E and all of this table. No separate bitmap data exists for it.
B $6BD6,1,1 Width (bytes)
B $6BD7,1,1 Flags
B $6BD8,1,1 Height (pixels)
W $6BD9,2,2 Bitmap
N $6BDB Tower block LOD 12
B $6BDB,1,1 Width (bytes)
B $6BDC,1,1 Flags
B $6BDD,1,1 Height (pixels)
W $6BDE,2,2 Bitmap
N $6BE0 Tower block LOD 13
B $6BE0,1,1 Width (bytes)
B $6BE1,1,1 Flags
B $6BE2,1,1 Height (pixels)
W $6BE3,2,2 Bitmap
N $6BE5 Tower block LOD 14
B $6BE5,1,1 Width (bytes)
B $6BE6,1,1 Flags
B $6BE7,1,1 Height (pixels)
W $6BE8,2,2 Bitmap
N $6BEA Tower block LOD 15
B $6BEA,1,1 Width (bytes)
B $6BEB,1,1 Flags
B $6BEC,1,1 Height (pixels)
W $6BED,2,2 Bitmap
N $6BEF Bitmap: Tower block LOD 6 (32x8)
B $6BEF,128,16 Bitmap data
N $6C6F Bitmap: Tower block LOD 1 (32x32)
B $6C6F,512,16 Bitmap data
N $6E6F Bitmap: Tower block LOD 12 (24x4)
B $6E6F,48,12 Bitmap data
N $6E9F Bitmap: Tower block LOD 7 (24x6)
B $6E9F,72,12 Bitmap data
N $6EE7 Bitmap: Tower block LOD 2 (24x25)
B $6EE7,300,12 Bitmap data
N $7013 Bitmap: Tower block LOD 13 (20x4)
B $7013,40,10 Bitmap data
N $703B Bitmap: Tower block LOD 8 (20x5)
B $703B,50,10 Bitmap data
N $706D Bitmap: Tower block LOD 3 (20x20)
B $706D,200,10 Bitmap data
N $7135 Bitmap: Tower block LOD 14 (16x3)
B $7135,24,8 Bitmap data
N $714D Bitmap: Tower block LOD 9 (16x4)
B $714D,32,8 Bitmap data
N $716D Bitmap: Tower block LOD 4 (16x14)
B $716D,112,8 Bitmap data
N $71DD Bitmap: Tower block LOD 15 (12x2)
B $71DD,12,6 Bitmap data
N $71E9 Bitmap: Tower block LOD 10 (12x4)
B $71E9,24,6 Bitmap data
N $7201 Bitmap: Tower block LOD 5 (12x11)
B $7201,66,6 Bitmap data
@ $7243 label=overhead_bridge
N $7243 Overhead bridge: repeated byte counts and depth sets, ended by a count of one
B $7243,1,1 Count
W $7244,2,2 Address of a depth set
B $7246,1,1 Count
W $7247,2,2 Address of a depth set
B $7249,1,1 End
@ $724A label=overhead_bridge_depths
W $724A,2,2 Address of the level of detail table
B $724C,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7260 label=overhead_bridge_depths_2
W $7260,2,2 Address of the level of detail table
B $7262,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7276 label=overhead_bridge_lods
N $7276 Overhead bridge LOD 1
B $7276,1,1 Width (bytes)
B $7277,1,1 Flags
B $7278,1,1 Height (pixels)
W $7279,2,2 Bitmap
N $727B Overhead bridge LOD 2
B $727B,1,1 Width (bytes)
B $727C,1,1 Flags
B $727D,1,1 Height (pixels)
W $727E,2,2 Bitmap
N $7280 Overhead bridge LOD 3
B $7280,1,1 Width (bytes)
B $7281,1,1 Flags
B $7282,1,1 Height (pixels)
W $7283,2,2 Bitmap
N $7285 Overhead bridge LOD 4
B $7285,1,1 Width (bytes)
B $7286,1,1 Flags
B $7287,1,1 Height (pixels)
W $7288,2,2 Bitmap
N $728A Overhead bridge LOD 5
B $728A,1,1 Width (bytes)
B $728B,1,1 Flags
B $728C,1,1 Height (pixels)
W $728D,2,2 Bitmap
N $728F Overhead bridge LOD 6
B $728F,1,1 Width (bytes)
B $7290,1,1 Flags
B $7291,1,1 Height (pixels)
W $7292,2,2 Bitmap
N $7294 Overhead bridge LOD 7
B $7294,1,1 Width (bytes)
B $7295,1,1 Flags
B $7296,1,1 Height (pixels)
W $7297,2,2 Bitmap
N $7299 Overhead bridge LOD 8
B $7299,1,1 Width (bytes)
B $729A,1,1 Flags
B $729B,1,1 Height (pixels)
W $729C,2,2 Bitmap
@ $729E label=overhead_bridge_2
N $729E Overhead bridge: repeated byte counts and depth sets, ended by a count of one
B $729E,1,1 Count
W $729F,2,2 Address of a depth set
B $72A1,1,1 Count
W $72A2,2,2 Address of a depth set
B $72A4,1,1 End
@ $72A5 label=overhead_bridge_2_depths
W $72A5,2,2 Address of the level of detail table
B $72A7,20,2 Ten (depth, offset) pairs, nearest to furthest
N $72BB Supports: height in pixels and bitmap for each of ten distances
B $72BB,1,1 Height (pixels)
W $72BC,2,2 Bitmap
B $72BE,1,1 Height (pixels)
W $72BF,2,2 Bitmap
B $72C1,1,1 Height (pixels)
W $72C2,2,2 Bitmap
B $72C4,1,1 Height (pixels)
W $72C5,2,2 Bitmap
B $72C7,1,1 Height (pixels)
W $72C8,2,2 Bitmap
B $72CA,1,1 Height (pixels)
W $72CB,2,2 Bitmap
B $72CD,1,1 Height (pixels)
W $72CE,2,2 Bitmap
B $72D0,1,1 Height (pixels)
W $72D1,2,2 Bitmap
B $72D3,1,1 Height (pixels)
W $72D4,2,2 Bitmap
B $72D6,1,1 Height (pixels)
W $72D7,2,2 Bitmap
@ $72D9 label=overhead_bridge_2_depths_2
W $72D9,2,2 Address of the level of detail table
B $72DB,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $72EF label=overhead_bridge_lods_2
N $72EF Overhead bridge LOD 1
B $72EF,1,1 Width (bytes)
B $72F0,1,1 Flags
B $72F1,1,1 Height (pixels)
W $72F2,2,2 Bitmap
N $72F4 Overhead bridge LOD 2
B $72F4,1,1 Width (bytes)
B $72F5,1,1 Flags
B $72F6,1,1 Height (pixels)
W $72F7,2,2 Bitmap
N $72F9 Overhead bridge LOD 3
B $72F9,1,1 Width (bytes)
B $72FA,1,1 Flags
B $72FB,1,1 Height (pixels)
W $72FC,2,2 Bitmap
N $72FE Overhead bridge LOD 4
B $72FE,1,1 Width (bytes)
B $72FF,1,1 Flags
B $7300,1,1 Height (pixels)
W $7301,2,2 Bitmap
N $7303 Overhead bridge LOD 5
B $7303,1,1 Width (bytes)
B $7304,1,1 Flags
B $7305,1,1 Height (pixels)
W $7306,2,2 Bitmap
N $7308 Overhead bridge LOD 6
B $7308,1,1 Width (bytes)
B $7309,1,1 Flags
B $730A,1,1 Height (pixels)
W $730B,2,2 Bitmap
N $730D Overhead bridge LOD 7
B $730D,1,1 Width (bytes)
B $730E,1,1 Flags
B $730F,1,1 Height (pixels)
W $7310,2,2 Bitmap
N $7312 Overhead bridge LOD 8
B $7312,1,1 Width (bytes)
B $7313,1,1 Flags
B $7314,1,1 Height (pixels)
W $7315,2,2 Bitmap
N $7317 Bitmap: Overhead bridge LOD 1 (16x15)
B $7317,120,8 Bitmap data
N $738F Bitmap: Overhead bridge LOD 2 (16x24)
B $738F,192,8 Bitmap data
N $744F Bitmap: Overhead bridge LOD 1 (16x15)
B $744F,120,8 Bitmap data
N $74C7 Bitmap: Overhead bridge LOD 3 (12x10)
B $74C7,60,6 Bitmap data
N $7503 Bitmap: Overhead bridge LOD 4 (12x18)
B $7503,108,6 Bitmap data
N $756F Bitmap: Overhead bridge LOD 3 (12x10)
B $756F,60,6 Bitmap data
N $75AB Bitmap: Overhead bridge LOD 5 (8x7)
B $75AB,28,4 Bitmap data
N $75C7 Bitmap: Overhead bridge LOD 6 (8x11)
B $75C7,44,4 Bitmap data
N $75F3 Bitmap: Overhead bridge LOD 5 (8x7)
B $75F3,28,4 Bitmap data
N $760F Bitmap: Overhead bridge LOD 7 (4x4)
B $760F,8,2 Bitmap data
N $7617 Bitmap: Overhead bridge LOD 8 (4x7)
B $7617,14,2 Bitmap data
N $7625 Bitmap: Overhead bridge LOD 7 (4x4)
B $7625,8,2 Bitmap data
N $762D Bitmap: Overhead bridge support (2x24)
B $762D,24,1 Bitmap data
N $7645 Bitmap: Overhead bridge support (2x17)
B $7645,17,1 Bitmap data
N $7656 Bitmap: Overhead bridge support (2x10)
B $7656,10,1 Bitmap data
N $7660 Bitmap: Overhead bridge support (2x6)
B $7660,6,1 Bitmap data
@ $7666 label=hittable_hazard_lods
N $7666 Hittable hazard LOD 1
B $7666,1,1 Width (bytes)
B $7667,1,1 Flags
B $7668,1,1 Height (pixels)
W $7669,2,2 Bitmap
N $766B Hittable hazard LOD 2
B $766B,1,1 Width (bytes)
B $766C,1,1 Flags
B $766D,1,1 Height (pixels)
W $766E,2,2 Bitmap
N $7670 Hittable hazard LOD 3
B $7670,1,1 Width (bytes)
B $7671,1,1 Flags
B $7672,1,1 Height (pixels)
W $7673,2,2 Bitmap
N $7675 Hittable hazard LOD 4
B $7675,1,1 Width (bytes)
B $7676,1,1 Flags
B $7677,1,1 Height (pixels)
W $7678,2,2 Bitmap
N $767A Hittable hazard LOD 5
B $767A,1,1 Width (bytes)
B $767B,1,1 Flags
B $767C,1,1 Height (pixels)
W $767D,2,2 Bitmap
N $767F Hittable hazard LOD 6
B $767F,1,1 Width (bytes)
B $7680,1,1 Flags
B $7681,1,1 Height (pixels)
W $7682,2,2 Bitmap
N $7684 Bitmap: Hittable hazard LOD 1 (8x15)
B $7684,60,4 Bitmap data
N $76C0 Bitmap: Hittable hazard LOD 2 (6x12)
B $76C0,36,3 Bitmap data
N $76E4 Bitmaps: Hittable hazard LOD 3 (4x8); Hittable hazard LOD 4 (4x8)
B $76E4,16,2 Bitmap data
N $76F4 Bitmaps: Hittable hazard LOD 5 (2x6); Hittable hazard LOD 6 (2x4)
B $76F4,6,1 Bitmap data
@ $76FA label=speed_limit_sign
N $76FA Speed limit sign: repeated byte counts and depth sets, ended by a count of one
B $76FA,1,1 Count
W $76FB,2,2 Address of a depth set
B $76FD,1,1 Count
W $76FE,2,2 Address of a depth set
B $7700,1,1 Count
W $7701,2,2 Address of a depth set
B $7703,1,1 End
@ $7704 label=speed_limit_sign_2
N $7704 Speed limit sign: repeated byte counts and depth sets, ended by a count of one
B $7704,1,1 Count
W $7705,2,2 Address of a depth set
B $7707,1,1 Count
W $7708,2,2 Address of a depth set
B $770A,1,1 Count
W $770B,2,2 Address of a depth set
B $770D,1,1 End
@ $770E label=speed_limit_sign_2_depths
W $770E,2,2 Address of the level of detail table
B $7710,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7724 label=speed_limit_sign_depths
W $7724,2,2 Address of the level of detail table
B $7726,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $773A label=speed_limit_sign_lods
N $773A Speed limit sign LOD 1
B $773A,1,1 Width (bytes)
B $773B,1,1 Flags
B $773C,1,1 Height (pixels)
W $773D,2,2 Bitmap
N $773F Speed limit sign LOD 2
B $773F,1,1 Width (bytes)
B $7740,1,1 Flags
B $7741,1,1 Height (pixels)
W $7742,2,2 Bitmap
N $7744 Speed limit sign LOD 3
B $7744,1,1 Width (bytes)
B $7745,1,1 Flags
B $7746,1,1 Height (pixels)
W $7747,2,2 Bitmap
N $7749 Speed limit sign LOD 4
B $7749,1,1 Width (bytes)
B $774A,1,1 Flags
B $774B,1,1 Height (pixels)
W $774C,2,2 Bitmap
N $774E Speed limit sign LOD 5
B $774E,1,1 Width (bytes)
B $774F,1,1 Flags
B $7750,1,1 Height (pixels)
W $7751,2,2 Bitmap
N $7753 Speed limit sign LOD 6
B $7753,1,1 Width (bytes)
B $7754,1,1 Flags
B $7755,1,1 Height (pixels)
W $7756,2,2 Bitmap
N $7758 Bitmap: Speed limit sign LOD 1 (12x16)
B $7758,96,6 Bitmap data
N $77B8 Bitmap: Speed limit sign LOD 2 (10x12)
B $77B8,60,5 Bitmap data
N $77F4 Bitmap: Speed limit sign LOD 3 (6x8)
B $77F4,24,3 Bitmap data
N $780C Bitmap: Speed limit sign LOD 4 (4x5)
B $780C,10,2 Bitmap data
N $7816 Bitmap: Speed limit sign LOD 5 (4x3)
B $7816,6,2 Bitmap data
N $781C Not yet identified
N $7820 Bitmap: Speed limit sign LOD 6 (4x3)
B $7820,6,2 Bitmap data
N $7826 Not yet identified
s $7967 [Stage 3] Unused
