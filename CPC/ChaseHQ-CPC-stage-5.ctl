> $59AB ; ChaseHQ-CPC-stage-5.ctl
> $59AB ; This is a SkoolKit control file that disassembles the data for stage 5 of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $59AB ;
> $59AB ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $59AB ;
b $59AB [Stage 5] Horizon graphic
D $59AB Twenty-four rows of 22 bytes.
@ $59AB label=bitmap_horizon
@ $59AB start
@ $59AB org
@ $59AB remote=main:$25D4,$25D9
@ $59AB remote=main:$26B5,$26BA
B $59AB,528,22
b $5BBB [Stage 5] Road and scenery colours
D $5BBB Copied into the road drawing code by #R$4895@main.
@ $5BBB label=road_colours
B $5BBB,6,6 Normal
B $5BC1,6,6 Dirt track
B $5BC7,3,3 Alternate
b $5BCA [Stage 5] Per-stage data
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
b $5BF0 [Stage 5] Per-stage difficulty settings
@ $5BF0 label=car_spawn_delay
B $5BF0,1,1 Delay between spawning cars
@ $5BF1 label=perp_lane_change_base
B $5BF1,1,1 Base value for how often the perp changes lane
@ $5BF2 label=perp_approach_base
B $5BF2,1,1 Base value for the perp's approach
b $5BF3 [Stage 5] Per-stage setup data
D $5BF3 The map pointers all point a byte earlier than the real data's start.
@ $5BF3 label=stage_set_up_data
W $5BF3,2,2 Road position
W $5BF5,2,2 Curvature
W $5BF7,2,2 Height
W $5BF9,2,2 Lanes
W $5BFB,2,2 Right objects
W $5BFD,2,2 Left objects
W $5BFF,2,2 Hazards
b $5C01 [Stage 5] Per-stage attract mode data
D $5C01 The map pointers all point a byte earlier than the real data's start.
@ $5C01 label=attract_data
W $5C01,2,2 Road position
W $5C03,2,2 Curvature
W $5C05,2,2 Height
W $5C07,2,2 Lanes
W $5C09,2,2 Right objects
W $5C0B,2,2 Left objects
W $5C0D,2,2 Hazards
b $5C0F [Stage 5] Nancy's perp description
@ $5C0F label=perp_description
B $5C0F,1,1 Nancy ($01)
W $5C10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5C12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5C14,2,2 -> English "WE'VE GOT AN EMERGENCY HERE."
W $5C16,2,2 -> French "NOUS AVONS UNE URGENCE POUR TOI"
W $5C18,2,2 -> English "THE EASTERN BLOC SPY FROM"
W $5C1A,2,2 -> French "L'ESPION DE L'EST REPERE"
W $5C1C,2,2 -> English "WASHINGTON IS FLEEING TOWARDS"
W $5C1E,2,2 -> French "A WASHINGTON S'ENFUIT VERS"
W $5C20,2,2 -> English "THE SUBURBS. THE TARGET VEHICLE"
W $5C22,2,2 -> French "LA BANLIEUE. LE VEHICULE,"
W $5C24,2,2 -> English "IS UNKNOWN... OVER"
W $5C26,2,2 -> French "EST INCONNU... TERMINE."
B $5C28,1,1 Pause then run the block named by the next word
W $5C29,2,2 -> Three-way random choice
T $5C2B,28,27:n1 "WE'VE GOT AN EMERGENCY HERE."
T $5C47,25,24:n1 "THE EASTERN BLOC SPY FROM"
T $5C60,29,28:n1 "WASHINGTON IS FLEEING TOWARDS"
T $5C7D,31,30:n1 "THE SUBURBS. THE TARGET VEHICLE"
T $5C9C,18,17:n1 "IS UNKNOWN... OVER"
b $5CAE [Stage 5] Arrest messages (English)
@ $5CAE label=arrest_messages
B $5CAE,1,1 Frame delay before the first message
B $5CAF,1,1 Frame delay before the next message
B $5CB0,1,1 Style (single height)
W $5CB1,2,2 Screen position (offset into either screen buffer)
T $5CB3,27,26:n1 "OK! YOU ARE UNDER ARREST ON"
B $5CCE,1,1 Frame delay before the next message
B $5CCF,1,1 Style (single height)
W $5CD0,2,2 Screen position (offset into either screen buffer)
T $5CD2,26,25:n1 "SUSPICION OF ESPIONAGE AND"
B $5CEC,1,1 Frame delay before the next message
B $5CED,1,1 Style (single height)
W $5CEE,2,2 Screen position (offset into either screen buffer)
T $5CF0,6,5:n1 "MURDER"
B $5CF6,1,1 Frame delay before the next message
B $5CF7,1,1 End of messages
b $5CF8 [Stage 5] Nancy's perp description (French)
@ $5CF8 label=perp_description_french
T $5CF8,31,30:n1 "NOUS AVONS UNE URGENCE POUR TOI"
T $5D17,24,23:n1 "L'ESPION DE L'EST REPERE"
T $5D2F,26,25:n1 "A WASHINGTON S'ENFUIT VERS"
T $5D49,25,24:n1 "LA BANLIEUE. LE VEHICULE,"
T $5D62,23,22:n1 "EST INCONNU... TERMINE."
b $5D79 [Stage 5] Arrest messages (French)
@ $5D79 label=arrest_messages_french
B $5D79,1,1 Frame delay before the first message
B $5D7A,1,1 Frame delay before the next message
B $5D7B,1,1 Style (single height)
W $5D7C,2,2 Screen position (offset into either screen buffer)
T $5D7E,31,30:n1 "VOUS ETES EN ETAT D'ARRESTATION"
B $5D9D,1,1 Frame delay before the next message
B $5D9E,1,1 Style (single height)
W $5D9F,2,2 Screen position (offset into either screen buffer)
T $5DA1,23,22:n1 "SUSPICION DE MEURTRE ET"
B $5DB8,1,1 Frame delay before the next message
B $5DB9,1,1 Style (single height)
W $5DBA,2,2 Screen position (offset into either screen buffer)
T $5DBC,12,11:n1 "D'ESPIONNAGE"
B $5DC8,1,1 Frame delay before the next message
B $5DC9,1,1 End of messages
b $5DCA [Stage 5] Hittable hazards
@ $5DCA label=hittable_objects_defs
B $5DCA,1,1 Collision width
W $5DCB,2,2 Address of level of detail table
B $5DCD,1,1 Collision width
W $5DCE,2,2 Address of level of detail table
b $5DD0 [Stage 5] Object graphic definitions (right)
@ $5DD0 label=right_hand_object_defs
N $5DD0 Entry 1 (tunnel light)
B $5DD0,3,3 Hit coord max, hit coord min, impact speed cap
@ $5DD3 label=right_hand_handlers
W $5DD3,2,2 Argument for routine passed in DE
W $5DD5,2,2 -> Routine at #R$26BA@main
N $5DD7 Entry 2 (overhead bridge)
B $5DD7,3,3 Hit coord max, hit coord min, impact speed cap
W $5DDA,2,2 Argument for routine passed in DE
W $5DDC,2,2 -> Routine at #R$25D9@main
N $5DDE Entry 3 (unused)
B $5DDE,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE1,2,2 Argument for routine passed in DE
W $5DE3,2,2 -> Routine at #R$25D9@main
N $5DE5 Entry 4 (cactus)
B $5DE5,3,3 Hit coord max, hit coord min, impact speed cap
W $5DE8,2,2 Argument for routine passed in DE
W $5DEA,2,2 -> Routine at #R$25D9@main
N $5DEC Entry 5 (double street lamp)
B $5DEC,3,3 Hit coord max, hit coord min, impact speed cap
W $5DEF,2,2 Argument for routine passed in DE
W $5DF1,2,2 -> Routine at #R$25D9@main
N $5DF3 Entry 6 (huge rock)
B $5DF3,3,3 Hit coord max, hit coord min, impact speed cap
W $5DF6,2,2 Argument for routine passed in DE
W $5DF8,2,2 -> Routine at #R$25D9@main
N $5DFA Entry 7 (telegraph pole)
B $5DFA,3,3 Hit coord max, hit coord min, impact speed cap
W $5DFD,2,2 Argument for routine passed in DE
W $5DFF,2,2 -> Routine at #R$25D9@main
b $5E01 [Stage 5] Object graphic definitions (left)
@ $5E01 label=left_hand_object_defs
N $5E01 Entry 8 (tunnel light)
B $5E01,3,3 Hit coord min, hit coord max, impact speed cap
@ $5E04 label=left_hand_handlers
W $5E04,2,2 Argument for routine passed in DE
W $5E06,2,2 -> Routine at #R$26B5@main
N $5E08 Entry 9 (overhead bridge)
B $5E08,3,3 Hit coord min, hit coord max, impact speed cap
W $5E0B,2,2 Argument for routine passed in DE
W $5E0D,2,2 -> Routine at #R$2474@main
N $5E0F Entry 10 (unused)
B $5E0F,3,3 Hit coord min, hit coord max, impact speed cap
W $5E12,2,2 Argument for routine passed in DE
W $5E14,2,2 -> Routine at #R$25D4@main
N $5E16 Entry 11 (cactus)
B $5E16,3,3 Hit coord min, hit coord max, impact speed cap
W $5E19,2,2 Argument for routine passed in DE
W $5E1B,2,2 -> Routine at #R$25D4@main
N $5E1D Entry 12 (double street lamp)
B $5E1D,3,3 Hit coord min, hit coord max, impact speed cap
W $5E20,2,2 Argument for routine passed in DE
W $5E22,2,2 -> Routine at #R$25D4@main
N $5E24 Entry 13 (huge rock)
B $5E24,3,3 Hit coord min, hit coord max, impact speed cap
W $5E27,2,2 Argument for routine passed in DE
W $5E29,2,2 -> Routine at #R$25D4@main
N $5E2B Entry 14 (telegraph pole)
B $5E2B,3,3 Hit coord min, hit coord max, impact speed cap
W $5E2E,2,2 Argument for routine passed in DE
W $5E30,2,2 -> Routine at #R$25D4@main
b $5E32 [Stage 5] Map curvature data (start section)
@ $5E32 label=stage5_map_start_curvature
B $5E32,1,1 Curve Straight for 50 units
B $5E33,3,3
B $5E36,1,1 Curve Left Hard for 21 units
B $5E37,1,1
B $5E38,1,1 Curve Left for 14 units
B $5E39,1,1 Curve Straight for 35 units
B $5E3A,2,2
B $5E3C,1,1 Curve Right Hard for 21 units
B $5E3D,1,1
B $5E3E,1,1 Curve Right Very Hard for 15 units
B $5E3F,1,1 Curve Right Hard for 25 units
B $5E40,1,1
B $5E41,1,1 Curve Right for 10 units
B $5E42,1,1 Curve Straight for 79 units
B $5E43,5,5
B $5E48,1,1 Curve Left Hard for 31 units
B $5E49,2,2
B $5E4B,1,1 Curve Left Very Hard for 20 units
B $5E4C,1,1
B $5E4D,1,1 Curve Left Hard for 33 units
B $5E4E,2,2
B $5E50,1,1 Curve Left for 7 units
B $5E51,1,1 Curve Straight for 39 units
B $5E52,2,2
B $5E54,1,1 <Esc> Split
B $5E55,1,1
W $5E56,2,2 [$60A4] Left target
W $5E58,2,2 [$5FE6] Right target
b $5E5A [Stage 5] Map height data (start section)
@ $5E5A label=stage5_map_start_height
B $5E5A,1,1 Level Road for 40 units
B $5E5B,2,2
B $5E5D,1,1 Going Up 3 for 2 units
B $5E5E,1,1 Going Up 5 for 2 units
B $5E5F,1,1 Going Up 7 for 1 units
B $5E60,1,1 Going Up 5 for 1 units
B $5E61,1,1 Going Up 3 for 5 units
B $5E62,1,1 Level Road for 20 units
B $5E63,1,1
B $5E64,1,1 Going Down 3 for 1 units
B $5E65,1,1 Going Down 5 for 3 units
B $5E66,1,1 Going Down 3 for 4 units
B $5E67,1,1 Going Down 7 for 1 units
B $5E68,1,1 Going Down 5 for 1 units
B $5E69,1,1 Going Down 3 for 1 units
B $5E6A,1,1 Level Road for 19 units
B $5E6B,1,1
B $5E6C,1,1 Going Up 3 for 2 units
B $5E6D,1,1 Going Up 5 for 1 units
B $5E6E,1,1 Going Up 7 for 3 units
B $5E6F,1,1 Going Down 7 for 3 units
B $5E70,1,1 Going Down 5 for 1 units
B $5E71,1,1 Going Down 3 for 1 units
B $5E72,1,1 Level Road for 288 units
B $5E73,19,8*2,3
B $5E86,1,1 <Esc> Split
B $5E87,1,1
W $5E88,2,2 [$60B7] Left target
W $5E8A,2,2 [$5FF9] Right target
b $5E8C [Stage 5] Map lanes data (start section)
@ $5E8C label=stage5_map_start_lanes
B $5E8C,1,1 2 Lanes R              [||] {03} for 36 units
B $5E8D,1,1
B $5E8E,1,1 2-3 Widening R        [\||] {1F} for 2 units
B $5E8F,1,1
B $5E90,1,1 3 Lanes R             [|||] {82} for 52 units
B $5E91,1,1
B $5E92,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $5E93,1,1
B $5E94,1,1 4 Lanes              [||||] {00} for 308 units
B $5E95,3,3
B $5E98,1,1 <Esc> Split
B $5E99,1,1
W $5E9A,2,2 [$60CF] Left target
W $5E9C,2,2 [$48DD] Right target
b $5E9E [Stage 5] Map hazards data (start section)
@ $5E9E label=stage5_map_start_hazards
B $5E9E,1,1 Wait for 20 units
B $5E9F,1,1 Start Spawning HAZARD_2 Right
B $5EA0,1,1
B $5EA1,1,1 Wait for 2 units
B $5EA2,1,1 Stop Spawning Hazards
B $5EA3,1,1
B $5EA4,1,1 Wait for 45 units
B $5EA5,1,1 Start Spawning HAZARD_2 Left
B $5EA6,1,1
B $5EA7,1,1 Wait for 2 units
B $5EA8,1,1 Stop Spawning Hazards
B $5EA9,1,1
B $5EAA,1,1 Wait for 43 units
B $5EAB,1,1 Start Spawning HAZARD_2 Both Sides
B $5EAC,1,1
B $5EAD,1,1 Wait for 4 units
B $5EAE,1,1 Stop Spawning Hazards
B $5EAF,1,1
B $5EB0,1,1 Wait for 76 units
B $5EB1,1,1 Disable Car Spawning
B $5EB2,1,1
B $5EB3,1,1 Wait for 6 units
B $5EB4,1,1 Set Floating Arrow to Right
B $5EB5,1,1
B $5EB6,1,1 Wait for 2 units
B $5EB7,1,1 <Esc> Split
B $5EB8,1,1
W $5EB9,2,2 [$60E3] Left target
W $5EBB,2,2 [$6023] Right target
b $5EBD [Stage 5] Map left object data (start section)
@ $5EBD label=stage5_map_start_leftobjs
B $5EBD,1,1 Alternating (CACTUS, EMPTY) for 16 units
B $5EBE,15,8,7
B $5ECD,1,1 CACTUS for 1 units
B $5ECE,1,1 Alternating (CACTUS, TELEGRAPH_POLE) for 6 units
B $5ECF,6,6
B $5ED5,1,1 CACTUS for 4 units
B $5ED6,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 18 units
B $5ED7,18,8*2,2
B $5EE9,1,1 Alternating (CACTUS, EMPTY) for 6 units
B $5EEA,5,5
B $5EEF,1,1 CACTUS for 4 units
B $5EF0,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 38 units
B $5EF1,38,8*4,6
B $5F17,1,1 DOUBLE_STREET_LAMP for 4 units
B $5F18,1,1 EMPTY for 3 units
B $5F19,1,1 OVERHEAD_BRIDGE for 1 units
B $5F1A,1,1 EMPTY for 1 units
B $5F1B,1,1 OVERHEAD_BRIDGE for 1 units
B $5F1C,1,1 EMPTY for 5 units
B $5F1D,1,1 OVERHEAD_BRIDGE for 1 units
B $5F1E,1,1 EMPTY for 1 units
B $5F1F,1,1 OVERHEAD_BRIDGE for 1 units
B $5F20,1,1 EMPTY for 5 units
B $5F21,1,1 OVERHEAD_BRIDGE for 1 units
B $5F22,1,1 EMPTY for 1 units
B $5F23,1,1 OVERHEAD_BRIDGE for 1 units
B $5F24,1,1 EMPTY for 5 units
B $5F25,1,1 OVERHEAD_BRIDGE for 1 units
B $5F26,1,1 EMPTY for 1 units
B $5F27,1,1 OVERHEAD_BRIDGE for 1 units
B $5F28,1,1 Alternating (CACTUS, EMPTY) for 20 units
B $5F29,20,8*2,4
B $5F3D,1,1 CACTUS for 10 units
B $5F3E,1,1 EMPTY for 3 units
B $5F3F,1,1 CACTUS for 1 units
B $5F40,1,1 EMPTY for 3 units
B $5F41,1,1 CACTUS for 1 units
B $5F42,1,1 EMPTY for 1 units
B $5F43,1,1 CACTUS for 1 units
B $5F44,1,1 EMPTY for 3 units
B $5F45,1,1 CACTUS for 1 units
B $5F46,1,1 EMPTY for 3 units
B $5F47,1,1 CACTUS for 1 units
B $5F48,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 14 units
B $5F49,14,8,6
B $5F57,1,1 TELEGRAPH_POLE for 4 units
B $5F58,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5F59,4,4
B $5F5D,1,1 <Esc> Split
B $5F5E,1,1
W $5F5F,2,2 [$60F1] Left target
W $5F61,2,2 [$602B] Right target
b $5F63 [Stage 5] Map right object data (start section)
@ $5F63 label=stage5_map_start_rightobjs
B $5F63,1,1 EMPTY for 1 units
B $5F64,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F65,1,1 EMPTY for 3 units
B $5F66,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F67,1,1 EMPTY for 1 units
B $5F68,1,1 DOUBLE_STREET_LAMP for 1 units
B $5F69,1,1 Alternating (CACTUS, EMPTY) for 6 units
B $5F6A,6,6
B $5F70,1,1 CACTUS for 5 units
B $5F71,1,1 Alternating (CACTUS, EMPTY) for 4 units
B $5F72,4,4
B $5F76,1,1 CACTUS for 14 units
B $5F77,1,1 EMPTY for 3 units
B $5F78,1,1 CACTUS for 1 units
B $5F79,1,1 Alternating (CACTUS, EMPTY) for 4 units
B $5F7A,4,4
B $5F7E,1,1 CACTUS for 4 units
B $5F7F,1,1 EMPTY for 3 units
B $5F80,1,1 CACTUS for 1 units
B $5F81,1,1 EMPTY for 3 units
B $5F82,1,1 TELEGRAPH_POLE for 1 units
B $5F83,1,1 EMPTY for 1 units
B $5F84,1,1 TELEGRAPH_POLE for 1 units
B $5F85,1,1 EMPTY for 3 units
B $5F86,1,1 TELEGRAPH_POLE for 1 units
B $5F87,1,1 EMPTY for 3 units
B $5F88,1,1 TELEGRAPH_POLE for 1 units
B $5F89,1,1 EMPTY for 3 units
B $5F8A,1,1 TELEGRAPH_POLE for 1 units
B $5F8B,1,1 EMPTY for 3 units
B $5F8C,1,1 TELEGRAPH_POLE for 1 units
B $5F8D,1,1 EMPTY for 3 units
B $5F8E,1,1 TELEGRAPH_POLE for 1 units
B $5F8F,1,1 EMPTY for 3 units
B $5F90,1,1 TELEGRAPH_POLE for 1 units
B $5F91,1,1 EMPTY for 3 units
B $5F92,1,1 TELEGRAPH_POLE for 1 units
B $5F93,1,1 EMPTY for 1 units
B $5F94,1,1 TELEGRAPH_POLE for 1 units
B $5F95,1,1 EMPTY for 11 units
B $5F96,1,1 OVERHEAD_BRIDGE for 1 units
B $5F97,1,1 EMPTY for 1 units
B $5F98,1,1 OVERHEAD_BRIDGE for 1 units
B $5F99,1,1 EMPTY for 5 units
B $5F9A,1,1 OVERHEAD_BRIDGE for 1 units
B $5F9B,1,1 EMPTY for 1 units
B $5F9C,1,1 OVERHEAD_BRIDGE for 1 units
B $5F9D,1,1 EMPTY for 5 units
B $5F9E,1,1 OVERHEAD_BRIDGE for 1 units
B $5F9F,1,1 EMPTY for 1 units
B $5FA0,1,1 OVERHEAD_BRIDGE for 1 units
B $5FA1,1,1 EMPTY for 5 units
B $5FA2,1,1 OVERHEAD_BRIDGE for 1 units
B $5FA3,1,1 EMPTY for 1 units
B $5FA4,1,1 OVERHEAD_BRIDGE for 1 units
B $5FA5,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5FA6,4,4
B $5FAA,1,1 TELEGRAPH_POLE for 6 units
B $5FAB,1,1 EMPTY for 3 units
B $5FAC,1,1 TELEGRAPH_POLE for 1 units
B $5FAD,1,1 EMPTY for 1 units
B $5FAE,1,1 TELEGRAPH_POLE for 1 units
B $5FAF,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 14 units
B $5FB0,14,8,6
B $5FBE,1,1 Alternating (CACTUS, EMPTY) for 14 units
B $5FBF,13,8,5
B $5FCC,1,1 CACTUS for 4 units
B $5FCD,1,1 Alternating (TELEGRAPH_POLE, CACTUS) for 4 units
B $5FCE,4,4
B $5FD2,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 4 units
B $5FD3,3,3
B $5FD6,1,1 Alternating (CACTUS, EMPTY) for 4 units
B $5FD7,3,3
B $5FDA,1,1 CACTUS for 4 units
B $5FDB,1,1 EMPTY for 3 units
B $5FDC,1,1 CACTUS for 1 units
B $5FDD,1,1 EMPTY for 1 units
B $5FDE,1,1 CACTUS for 1 units
B $5FDF,1,1 EMPTY for 3 units
B $5FE0,1,1 <Esc> Split
B $5FE1,1,1
W $5FE2,2,2 [$6134] Left target
W $5FE4,2,2 [$606E] Right target
b $5FE6 [Stage 5] Map curvature data (right section)
@ $5FE6 label=stage5_map_right_curvature
B $5FE6,1,1 Curve Straight for 40 units
B $5FE7,2,2
B $5FE9,1,1 Curve Left Hard for 41 units
B $5FEA,2,2
B $5FEC,1,1 Curve Right Hard for 40 units
B $5FED,2,2
B $5FEF,1,1 Curve Left Hard for 60 units
B $5FF0,3,3
B $5FF3,1,1 Curve Straight for 17 units
B $5FF4,1,1
B $5FF5,1,1 <Esc> Jump
B $5FF6,1,1
W $5FF7,2,2 [$6174] Target
b $5FF9 [Stage 5] Map height data (right section)
@ $5FF9 label=stage5_map_right_height
B $5FF9,1,1 Level Road for 198 units
B $5FFA,13,8,5
B $6007,1,1 <Esc> Jump
B $6008,1,1
W $6009,2,2 [$6189] Target
b $600B [Stage 5] Map lanes data (right section)
@ $600B label=stage5_map_right_lanes
B $600B,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $600C,1,1
B $600D,1,1 Tunnel start                {45} for 20 units
B $600E,1,1
B $600F,1,1 Tunnel exit                 {59} for 2 units
B $6010,1,1
B $6011,1,1 3 Lanes L            [|||]  {81} for 4 units
B $6012,1,1
B $6013,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $6014,1,1
B $6015,1,1 4 Lanes              [||||] {00} for 6 units
B $6016,1,1
B $6017,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6018,1,1
B $6019,1,1 3 Lanes L            [|||]  {81} for 74 units
B $601A,1,1
B $601B,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $601C,1,1
B $601D,1,1 4 Lanes              [||||] {00} for 84 units
B $601E,1,1
B $601F,1,1 <Esc> Jump
B $6020,1,1
W $6021,2,2 [$4A84] Target
b $6023 [Stage 5] Map hazards data (right section)
@ $6023 label=stage5_map_right_hazards
B $6023,1,1 Wait for 10 units
B $6024,1,1 Enable Car Spawning
B $6025,1,1
B $6026,1,1 Wait for 89 units
B $6027,1,1 <Esc> Jump
B $6028,1,1
W $6029,2,2 [$61B9] Target
b $602B [Stage 5] Map left object data (right section)
@ $602B label=stage5_map_right_leftobjs
B $602B,1,1 EMPTY for 2 units
B $602C,1,1 TUNNEL_LIGHT for 10 units
B $602D,1,1 Alternating (CACTUS, EMPTY) for 14 units
B $602E,14,8,6
B $603C,1,1 CACTUS for 3 units
B $603D,1,1 EMPTY for 3 units
B $603E,1,1 CACTUS for 1 units
B $603F,1,1 EMPTY for 3 units
B $6040,1,1 CACTUS for 1 units
B $6041,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 20 units
B $6042,20,8*2,4
B $6056,1,1 TELEGRAPH_POLE for 4 units
B $6057,1,1 Alternating (CACTUS, EMPTY) for 6 units
B $6058,6,6
B $605E,1,1 CACTUS for 10 units
B $605F,1,1 EMPTY for 5 units
B $6060,1,1 CACTUS for 1 units
B $6061,1,1 EMPTY for 1 units
B $6062,1,1 CACTUS for 1 units
B $6063,1,1 EMPTY for 5 units
B $6064,1,1 CACTUS for 1 units
B $6065,1,1 EMPTY for 1 units
B $6066,1,1 CACTUS for 1 units
B $6067,1,1 EMPTY for 3 units
B $6068,1,1 CACTUS for 1 units
B $6069,1,1 EMPTY for 2 units
B $606A,1,1 <Esc> Jump
B $606B,1,1
W $606C,2,2 [$61BE] Target
b $606E [Stage 5] Map right object data (right section)
@ $606E label=stage5_map_right_rightobjs
B $606E,1,1 EMPTY for 2 units
B $606F,1,1 TUNNEL_LIGHT for 10 units
B $6070,1,1 Alternating (CACTUS, EMPTY) for 8 units
B $6071,9,8,1
B $607A,1,1 CACTUS for 19 units
B $607B,1,1 EMPTY for 7 units
B $607C,1,1 CACTUS for 1 units
B $607D,1,1 EMPTY for 3 units
B $607E,1,1 CACTUS for 1 units
B $607F,1,1 EMPTY for 1 units
B $6080,1,1 CACTUS for 1 units
B $6081,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 24 units
B $6082,24,8
B $609A,1,1 TELEGRAPH_POLE for 12 units
B $609B,1,1 EMPTY for 3 units
B $609C,1,1 CACTUS for 1 units
B $609D,1,1 EMPTY for 3 units
B $609E,1,1 CACTUS for 1 units
B $609F,1,1 EMPTY for 2 units
B $60A0,1,1 <Esc> Jump
B $60A1,1,1
W $60A2,2,2 [$61E2] Target
b $60A4 [Stage 5] Map curvature data (left section)
@ $60A4 label=stage5_map_left_curvature
B $60A4,1,1 Curve Straight for 12 units
B $60A5,1,1 Curve Left Hard for 43 units
B $60A6,2,2
B $60A8,1,1 Curve Straight for 25 units
B $60A9,1,1
B $60AA,1,1 Curve Right Hard for 68 units
B $60AB,4,4
B $60AF,1,1 Curve Straight for 50 units
B $60B0,3,3
B $60B3,1,1 <Esc> Jump
B $60B4,1,1
W $60B5,2,2 [$6174] Target
b $60B7 [Stage 5] Map height data (left section)
@ $60B7 label=stage5_map_left_height
B $60B7,1,1 Level Road for 168 units
B $60B8,11,8,3
B $60C3,1,1 Going Up 3 for 1 units
B $60C4,1,1 Going Up 5 for 3 units
B $60C5,1,1 Going Up 3 for 1 units
B $60C6,1,1 Going Down 3 for 1 units
B $60C7,1,1 Going Down 5 for 3 units
B $60C8,1,1 Going Down 3 for 1 units
B $60C9,1,1 Level Road for 20 units
B $60CA,1,1
B $60CB,1,1 <Esc> Jump
B $60CC,1,1
W $60CD,2,2 [$6189] Target
b $60CF [Stage 5] Map lanes data (left section)
@ $60CF label=stage5_map_left_lanes
B $60CF,1,1 4 Lanes              [||||] {00} for 40 units
B $60D0,1,1
B $60D1,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $60D2,1,1
B $60D3,1,1 3 Lanes L            [|||]  {81} for 124 units
B $60D4,1,1
B $60D5,1,1 Tunnel start                {45} for 20 units
B $60D6,1,1
B $60D7,1,1 Tunnel exit                 {59} for 2 units
B $60D8,1,1
B $60D9,1,1 3 Lanes L            [|||]  {81} for 2 units
B $60DA,1,1
B $60DB,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $60DC,1,1
B $60DD,1,1 4 Lanes              [||||] {00} for 6 units
B $60DE,1,1
B $60DF,1,1 <Esc> Jump
B $60E0,1,1
W $60E1,2,2 [$4A84] Target
b $60E3 [Stage 5] Map hazards data (left section)
@ $60E3 label=stage5_map_left_hazards
B $60E3,1,1 Wait for 10 units
B $60E4,1,1 Enable Car Spawning
B $60E5,1,1
B $60E6,1,1 Wait for 8 units
B $60E7,1,1 Start Spawning HAZARD_2 Right
B $60E8,1,1
B $60E9,1,1 Wait for 2 units
B $60EA,1,1 Stop Spawning Hazards
B $60EB,1,1
B $60EC,1,1 Wait for 79 units
B $60ED,1,1 <Esc> Jump
B $60EE,1,1
W $60EF,2,2 [$61B9] Target
b $60F1 [Stage 5] Map left object data (left section)
@ $60F1 label=stage5_map_left_leftobjs
B $60F1,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 22 units
B $60F2,22,8*2,6
B $6108,1,1 OVERHEAD_BRIDGE for 3 units
B $6109,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 30 units
B $610A,31,8*3,7
B $6129,1,1 OVERHEAD_BRIDGE for 22 units
B $612A,1,1 EMPTY for 7 units
B $612B,1,1 TUNNEL_LIGHT for 10 units
B $612C,1,1 EMPTY for 2 units
B $612D,1,1 DOUBLE_STREET_LAMP for 1 units
B $612E,1,1 EMPTY for 1 units
B $612F,1,1 DOUBLE_STREET_LAMP for 1 units
B $6130,1,1 <Esc> Jump
B $6131,1,1
W $6132,2,2 [$61BE] Target
b $6134 [Stage 5] Map right object data (left section)
@ $6134 label=stage5_map_left_rightobjs
B $6134,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 22 units
B $6135,22,8*2,6
B $614B,1,1 OVERHEAD_BRIDGE for 3 units
B $614C,1,1 Alternating (OVERHEAD_BRIDGE, EMPTY) for 30 units
B $614D,31,8*3,7
B $616C,1,1 OVERHEAD_BRIDGE for 22 units
B $616D,1,1 EMPTY for 7 units
B $616E,1,1 TUNNEL_LIGHT for 10 units
B $616F,1,1 EMPTY for 5 units
B $6170,1,1 <Esc> Jump
B $6171,1,1
W $6172,2,2 [$61E2] Target
b $6174 [Stage 5] Map curvature data (merge section)
@ $6174 label=stage5_map_merge_curvature
B $6174,1,1 Curve Straight for 35 units
B $6175,2,2
B $6177,1,1 Curve Left Hard for 12 units
B $6178,1,1 Curve Right for 1 units
B $6179,1,1 Curve Right Hard for 10 units
B $617A,1,1 Curve Right for 6 units
B $617B,1,1 Curve Right Hard for 64 units
B $617C,4,4
B $6180,1,1 Curve Right for 26 units
B $6181,1,1
B $6182,1,1 Curve Straight for 32 units
B $6183,2,2
B $6185,1,1 <Esc> Jump
B $6186,1,1
W $6187,2,2 [$4B03] Target
b $6189 [Stage 5] Map height data (merge section)
@ $6189 label=stage5_map_merge_height
B $6189,1,1 Going Down 5 for 15 units
B $618A,1,1 Going Down 3 for 3 units
B $618B,1,1 Level Road for 4 units
B $618C,1,1 Going Up 7 for 15 units
B $618D,1,1 Going Up 5 for 1 units
B $618E,1,1 Level Road for 28 units
B $618F,1,1
B $6190,1,1 Going Up 3 for 20 units
B $6191,1,1
B $6192,1,1 Going Up 5 for 6 units
B $6193,1,1 Going Up 7 for 8 units
B $6194,1,1 Going Up 5 for 2 units
B $6195,1,1 Going Up 3 for 2 units
B $6196,1,1 Level Road for 1 units
B $6197,1,1 Going Down 1 for 2 units
B $6198,1,1 Going Down 3 for 4 units
B $6199,1,1 Going Down 5 for 4 units
B $619A,1,1 Going Down 7 for 11 units
B $619B,1,1 Going Down 5 for 10 units
B $619C,1,1 Going Down 3 for 11 units
B $619D,1,1 Going Down 1 for 2 units
B $619E,1,1 Level Road for 37 units
B $619F,2,2
B $61A1,1,1 <Esc> Jump
B $61A2,1,1
W $61A3,2,2 [$6215] Target
b $61A5 [Stage 5] Map lanes data (merge section)
@ $61A5 label=stage5_map_merge_lanes
B $61A5,1,1 4 Lanes              [||||] {00} for 44 units
B $61A6,1,1
B $61A7,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $61A8,1,1
B $61A9,1,1 3 Lanes L            [|||]  {81} for 12 units
B $61AA,1,1
B $61AB,1,1 Tunnel start                {45} for 102 units
B $61AC,1,1
B $61AD,1,1 Tunnel exit                 {59} for 2 units
B $61AE,1,1
B $61AF,1,1 3 Lanes L            [|||]  {81} for 18 units
B $61B0,1,1
B $61B1,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $61B2,1,1
B $61B3,1,1 4 Lanes              [||||] {00} for 4 units
B $61B4,1,1
B $61B5,1,1 <Esc> Jump
B $61B6,1,1
W $61B7,2,2 [$624C] Target
b $61B9 [Stage 5] Map hazards data (merge section)
@ $61B9 label=stage5_map_merge_hazards
B $61B9,1,1 Wait for 93 units
B $61BA,1,1 <Esc> Jump
B $61BB,1,1
W $61BC,2,2 [$6262] Target
b $61BE [Stage 5] Map left object data (merge section)
@ $61BE label=stage5_map_merge_leftobjs
B $61BE,1,1 Alternating (TELEGRAPH_POLE, EMPTY) for 24 units
B $61BF,24,8
B $61D7,1,1 TELEGRAPH_POLE for 3 units
B $61D8,1,1 EMPTY for 3 units
B $61D9,1,1 TUNNEL_LIGHT for 51 units
B $61DA,3,3
B $61DD,1,1 EMPTY for 12 units
B $61DE,1,1 <Esc> Jump
B $61DF,1,1
W $61E0,2,2 [$627F] Target
b $61E2 [Stage 5] Map right object data (merge section)
@ $61E2 label=stage5_map_merge_rightobjs
B $61E2,1,1 EMPTY for 93 units
B $61E3,6,6
B $61E9,1,1 <Esc> Jump
B $61EA,1,1
W $61EB,2,2 [$6336] Target
b $61ED [Stage 5] Map curvature data (loop section)
@ $61ED label=stage5_map_loop_curvature
B $61ED,1,1 Curve Straight for 40 units
B $61EE,2,2
B $61F0,1,1 Curve Left Hard for 41 units
B $61F1,2,2
B $61F3,1,1 Curve Straight for 19 units
B $61F4,1,1
B $61F5,1,1 Curve Right Hard for 41 units
B $61F6,2,2
B $61F8,1,1 Curve Straight for 39 units
B $61F9,2,2
B $61FB,1,1 Curve Left Hard for 21 units
B $61FC,1,1
B $61FD,1,1 Curve Right Hard for 25 units
B $61FE,1,1
B $61FF,1,1 Curve Straight for 54 units
B $6200,3,3
B $6203,1,1 Curve Right Hard for 24 units
B $6204,1,1
B $6205,1,1 Curve Right Very Hard for 17 units
B $6206,1,1
B $6207,1,1 Curve Right Hard for 62 units
B $6208,4,4
B $620C,1,1 Curve Straight for 61 units
B $620D,4,4
B $6211,1,1 <Esc> Loop
B $6212,1,1
W $6213,2,2 [$4B03] Target
b $6215 [Stage 5] Map height data (loop section)
@ $6215 label=stage5_map_loop_height
B $6215,1,1 Level Road for 132 units
B $6216,8,8
B $621E,1,1 Going Down 3 for 2 units
B $621F,1,1 Going Down 5 for 4 units
B $6220,1,1 Going Down 7 for 2 units
B $6221,1,1 Going Down 5 for 1 units
B $6222,1,1 Going Down 3 for 2 units
B $6223,1,1 Level Road for 2 units
B $6224,1,1 Going Up 3 for 1 units
B $6225,1,1 Going Up 5 for 2 units
B $6226,1,1 Going Up 7 for 8 units
B $6227,1,1 Going Down 7 for 4 units
B $6228,1,1 Going Down 5 for 1 units
B $6229,1,1 Going Up 5 for 1 units
B $622A,1,1 Going Up 7 for 6 units
B $622B,1,1 Going Down 7 for 4 units
B $622C,1,1 Going Down 5 for 1 units
B $622D,1,1 Going Down 3 for 1 units
B $622E,1,1 Going Down 1 for 3 units
B $622F,1,1 Level Road for 111 units
B $6230,7,7
B $6237,1,1 Going Up 3 for 1 units
B $6238,1,1 Going Up 5 for 1 units
B $6239,1,1 Going Up 7 for 1 units
B $623A,1,1 Going Up 5 for 1 units
B $623B,1,1 Going Up 3 for 1 units
B $623C,1,1 Going Down 3 for 1 units
B $623D,1,1 Going Down 5 for 1 units
B $623E,1,1 Going Down 7 for 1 units
B $623F,1,1 Going Down 5 for 1 units
B $6240,1,1 Going Down 3 for 1 units
B $6241,1,1 Level Road for 6 units
B $6242,1,1 Going Up 5 for 1 units
B $6243,1,1 Going Up 7 for 2 units
B $6244,1,1 Going Down 3 for 8 units
B $6245,1,1 Level Road for 43 units
B $6246,2,2
B $6248,1,1 <Esc> Loop
B $6249,1,1
W $624A,2,2 [$6215] Target
b $624C [Stage 5] Map lanes data (loop section)
@ $624C label=stage5_map_loop_lanes
B $624C,1,1 4 Lanes              [||||] {00} for 368 units
B $624D,3,3
B $6250,1,1 4-3 Narrowing R      [/|||] {8E} for 36 units
B $6251,1,1
B $6252,1,1 3-4 Widening R       [\|||] {9E} for 2 units
B $6253,1,1
B $6254,1,1 4 Lanes              [||||] {00} for 4 units
B $6255,1,1
B $6256,1,1 4-3 Narrowing L      [|||\] {BD} for 2 units
B $6257,1,1
B $6258,1,1 3 Lanes L            [|||]  {81} for 8 units
B $6259,1,1
B $625A,1,1 3-4 Widening L       [|||/] {AD} for 2 units
B $625B,1,1
B $625C,1,1 4 Lanes              [||||] {00} for 22 units
B $625D,1,1
B $625E,1,1 <Esc> Loop
B $625F,1,1
W $6260,2,2 [$624C] Target
b $6262 [Stage 5] Map hazards data (loop section)
@ $6262 label=stage5_map_loop_hazards
B $6262,1,1 Wait for 13 units
B $6263,1,1 Start Spawning HAZARD_2 Both Sides
B $6264,1,1
B $6265,1,1 Wait for 4 units
B $6266,1,1 Stop Spawning Hazards
B $6267,1,1
B $6268,1,1 Wait for 40 units
B $6269,1,1 Start Spawning HAZARD_2 Left
B $626A,1,1
B $626B,1,1 Wait for 2 units
B $626C,1,1 Stop Spawning Hazards
B $626D,1,1
B $626E,1,1 Wait for 91 units
B $626F,1,1 Start Spawning HAZARD_2 Left
B $6270,1,1
B $6271,1,1 Wait for 2 units
B $6272,1,1 Stop Spawning Hazards
B $6273,1,1
B $6274,1,1 Wait for 28 units
B $6275,1,1 Start Spawning HAZARD_2 Left
B $6276,1,1
B $6277,1,1 Wait for 2 units
B $6278,1,1 Stop Spawning Hazards
B $6279,1,1
B $627A,1,1 Wait for 40 units
B $627B,1,1 <Esc> Loop
B $627C,1,1
W $627D,2,2 [$6262] Target
b $627F [Stage 5] Map left object data (loop section)
@ $627F label=stage5_map_loop_leftobjs
B $627F,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 12 units
B $6280,11,8,3
B $628B,1,1 DOUBLE_STREET_LAMP for 1 units
B $628C,1,1 Alternating (CACTUS, EMPTY) for 4 units
B $628D,4,4
B $6291,1,1 CACTUS for 6 units
B $6292,1,1 EMPTY for 3 units
B $6293,1,1 CACTUS for 1 units
B $6294,1,1 EMPTY for 1 units
B $6295,1,1 CACTUS for 1 units
B $6296,1,1 EMPTY for 3 units
B $6297,1,1 CACTUS for 1 units
B $6298,1,1 EMPTY for 3 units
B $6299,1,1 CACTUS for 1 units
B $629A,1,1 Alternating (HUGE_ROCK, EMPTY) for 34 units
B $629B,34,8*4,2
B $62BD,1,1 HUGE_ROCK for 4 units
B $62BE,1,1 EMPTY for 3 units
B $62BF,1,1 HUGE_ROCK for 1 units
B $62C0,1,1 EMPTY for 3 units
B $62C1,1,1 HUGE_ROCK for 1 units
B $62C2,1,1 Alternating (HUGE_ROCK, EMPTY) for 30 units
B $62C3,31,8*3,7
B $62E2,1,1 HUGE_ROCK for 18 units
B $62E3,1,1 Alternating (HUGE_ROCK, EMPTY) for 60 units
B $62E4,60,8*7,4
B $6320,1,1 HUGE_ROCK for 10 units
B $6321,1,1 Alternating (CACTUS, EMPTY) for 8 units
B $6322,8,8
B $632A,1,1 Alternating (DOUBLE_STREET_LAMP, EMPTY) for 8 units
B $632B,7,7
B $6332,1,1 <Esc> Loop
B $6333,1,1
W $6334,2,2 [$627F] Target
b $6336 [Stage 5] Map right object data (loop section)
@ $6336 label=stage5_map_loop_rightobjs
B $6336,1,1 Alternating (CACTUS, EMPTY) for 6 units
B $6337,6,6
B $633D,1,1 CACTUS for 7 units
B $633E,1,1 Alternating (HUGE_ROCK, EMPTY) for 32 units
B $633F,32,8
B $635F,1,1 HUGE_ROCK for 6 units
B $6360,1,1 Alternating (HUGE_ROCK, EMPTY) for 50 units
B $6361,51,8*6,3
B $6394,1,1 HUGE_ROCK for 28 units
B $6395,1,1 EMPTY for 47 units
B $6396,3,3
B $6399,1,1 CACTUS for 1 units
B $639A,1,1 EMPTY for 1 units
B $639B,1,1 CACTUS for 1 units
B $639C,1,1 EMPTY for 3 units
B $639D,1,1 CACTUS for 1 units
B $639E,1,1 Alternating (HUGE_ROCK, EMPTY) for 20 units
B $639F,20,8*2,4
B $63B3,1,1 HUGE_ROCK for 6 units
B $63B4,1,1 EMPTY for 5 units
B $63B5,1,1 CACTUS for 1 units
B $63B6,1,1 EMPTY for 1 units
B $63B7,1,1 CACTUS for 1 units
B $63B8,1,1 EMPTY for 3 units
B $63B9,1,1 CACTUS for 1 units
B $63BA,1,1 EMPTY for 1 units
B $63BB,1,1 <Esc> Loop
B $63BC,1,1
W $63BD,2,2 [$6336] Target
b $63BF [Stage 5] Graphics definitions and bitmaps
D $63BF Five byte definitions (width, flags, height, bitmap), the depth sets that choose between them and the bitmaps themselves. The bitmaps are unmasked.
@ $63BF label=perp_s_car_lods
N $63BF Perp's car LOD 1
B $63BF,1,1 Width (bytes)
B $63C0,1,1 Flags
B $63C1,1,1 Height (pixels)
W $63C2,2,2 Bitmap
N $63C4 Perp's car LOD 2
B $63C4,1,1 Width (bytes)
B $63C5,1,1 Flags
B $63C6,1,1 Height (pixels)
W $63C7,2,2 Bitmap
N $63C9 Perp's car LOD 3
B $63C9,1,1 Width (bytes)
B $63CA,1,1 Flags
B $63CB,1,1 Height (pixels)
W $63CC,2,2 Bitmap
N $63CE Perp's car LOD 4
B $63CE,1,1 Width (bytes)
B $63CF,1,1 Flags
B $63D0,1,1 Height (pixels)
W $63D1,2,2 Bitmap
N $63D3 Perp's car LOD 5
B $63D3,1,1 Width (bytes)
B $63D4,1,1 Flags
B $63D5,1,1 Height (pixels)
W $63D6,2,2 Bitmap
N $63D8 Perp's car LOD 6
B $63D8,1,1 Width (bytes)
B $63D9,1,1 Flags
B $63DA,1,1 Height (pixels)
W $63DB,2,2 Bitmap
@ $63DD label=traffic_vehicle_2_lods
N $63DD Traffic vehicle 2 LOD 1
B $63DD,1,1 Width (bytes)
B $63DE,1,1 Flags
B $63DF,1,1 Height (pixels)
W $63E0,2,2 Bitmap
N $63E2 Traffic vehicle 2 LOD 2
B $63E2,1,1 Width (bytes)
B $63E3,1,1 Flags
B $63E4,1,1 Height (pixels)
W $63E5,2,2 Bitmap
N $63E7 Traffic vehicle 2 LOD 3
B $63E7,1,1 Width (bytes)
B $63E8,1,1 Flags
B $63E9,1,1 Height (pixels)
W $63EA,2,2 Bitmap
N $63EC Traffic vehicle 2 LOD 4
B $63EC,1,1 Width (bytes)
B $63ED,1,1 Flags
B $63EE,1,1 Height (pixels)
W $63EF,2,2 Bitmap
N $63F1 Traffic vehicle 2 LOD 5
B $63F1,1,1 Width (bytes)
B $63F2,1,1 Flags
B $63F3,1,1 Height (pixels)
W $63F4,2,2 Bitmap
N $63F6 Traffic vehicle 2 LOD 6
B $63F6,1,1 Width (bytes)
B $63F7,1,1 Flags
B $63F8,1,1 Height (pixels)
W $63F9,2,2 Bitmap
@ $63FB label=traffic_vehicle_1_lods
N $63FB Traffic vehicle 1 LOD 1
B $63FB,1,1 Width (bytes)
B $63FC,1,1 Flags
B $63FD,1,1 Height (pixels)
W $63FE,2,2 Bitmap
N $6400 Traffic vehicle 1 LOD 2
B $6400,1,1 Width (bytes)
B $6401,1,1 Flags
B $6402,1,1 Height (pixels)
W $6403,2,2 Bitmap
N $6405 Traffic vehicle 1 LOD 3
B $6405,1,1 Width (bytes)
B $6406,1,1 Flags
B $6407,1,1 Height (pixels)
W $6408,2,2 Bitmap
N $640A Traffic vehicle 1 LOD 4
B $640A,1,1 Width (bytes)
B $640B,1,1 Flags
B $640C,1,1 Height (pixels)
W $640D,2,2 Bitmap
N $640F Traffic vehicle 1 LOD 5
B $640F,1,1 Width (bytes)
B $6410,1,1 Flags
B $6411,1,1 Height (pixels)
W $6412,2,2 Bitmap
N $6414 Traffic vehicle 1 LOD 6
B $6414,1,1 Width (bytes)
B $6415,1,1 Flags
B $6416,1,1 Height (pixels)
W $6417,2,2 Bitmap
N $6419 Bitmap: Perp's car LOD 1 (24x29)
B $6419,348,12 Bitmap data
N $6575 Bitmap: Perp's car LOD 2 (16x22)
B $6575,176,8 Bitmap data
N $6625 Bitmaps: Perp's car LOD 3 (8x10); Perp's car LOD 4 (8x10)
B $6625,40,4 Bitmap data
N $664D Bitmaps: Perp's car LOD 5 (6x6); Perp's car LOD 6 (6x6)
B $664D,18,3 Bitmap data
N $665F Bitmap: Traffic vehicle 2 LOD 1 (22x38)
B $665F,418,11 Bitmap data
N $6801 Bitmap: Traffic vehicle 2 LOD 2 (16x28)
B $6801,224,8 Bitmap data
N $68E1 Bitmaps: Traffic vehicle 2 LOD 3 (8x15); Traffic vehicle 2 LOD 4 (8x15)
B $68E1,60,4 Bitmap data
N $691D Bitmaps: Traffic vehicle 2 LOD 5 (6x9); Traffic vehicle 2 LOD 6 (6x9)
B $691D,27,3 Bitmap data
N $6938 Bitmap: Traffic vehicle 1 LOD 1 (24x29)
B $6938,348,12 Bitmap data
N $6A94 Bitmap: Traffic vehicle 1 LOD 2 (16x20)
B $6A94,160,8 Bitmap data
N $6B34 Bitmaps: Traffic vehicle 1 LOD 3 (12x13); Traffic vehicle 1 LOD 4 (12x13)
B $6B34,78,6 Bitmap data
N $6B82 Bitmaps: Traffic vehicle 1 LOD 5 (6x7); Traffic vehicle 1 LOD 6 (6x7)
B $6B82,21,3 Bitmap data
@ $6B97 label=huge_rock
N $6B97 Huge rock: repeated byte counts and depth sets, ended by a count of one
B $6B97,1,1 Count
W $6B98,2,2 Address of a depth set
B $6B9A,1,1 Count
W $6B9B,2,2 Address of a depth set
B $6B9D,1,1 Count
W $6B9E,2,2 Address of a depth set
B $6BA0,1,1 Count
W $6BA1,2,2 Address of a depth set
B $6BA3,1,1 End
@ $6BA4 label=huge_rock_depths
W $6BA4,2,2 Address of the level of detail table
B $6BA6,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6BBA label=huge_rock_depths_2
W $6BBA,2,2 Address of the level of detail table
B $6BBC,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6BD0 label=huge_rock_depths_3
W $6BD0,2,2 Address of the level of detail table
B $6BD2,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6BE6 label=huge_rock_depths_4
W $6BE6,2,2 Address of the level of detail table
B $6BE8,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6BFC label=huge_rock_2
N $6BFC Huge rock: repeated byte counts and depth sets, ended by a count of one
B $6BFC,1,1 Count
W $6BFD,2,2 Address of a depth set
B $6BFF,1,1 Count
W $6C00,2,2 Address of a depth set
B $6C02,1,1 Count
W $6C03,2,2 Address of a depth set
B $6C05,1,1 Count
W $6C06,2,2 Address of a depth set
B $6C08,1,1 End
@ $6C09 label=huge_rock_2_depths
W $6C09,2,2 Address of the level of detail table
B $6C0B,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6C1F label=huge_rock_2_depths_2
W $6C1F,2,2 Address of the level of detail table
B $6C21,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6C35 label=huge_rock_2_depths_3
W $6C35,2,2 Address of the level of detail table
B $6C37,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6C4B label=huge_rock_2_depths_4
W $6C4B,2,2 Address of the level of detail table
B $6C4D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $6C61 label=huge_rock_lods
N $6C61 Huge rock LOD 1
B $6C61,1,1 Width (bytes)
B $6C62,1,1 Flags
B $6C63,1,1 Height (pixels)
W $6C64,2,2 Bitmap
N $6C66 Huge rock LOD 2
B $6C66,1,1 Width (bytes)
B $6C67,1,1 Flags
B $6C68,1,1 Height (pixels)
W $6C69,2,2 Bitmap
N $6C6B Huge rock LOD 3
B $6C6B,1,1 Width (bytes)
B $6C6C,1,1 Flags
B $6C6D,1,1 Height (pixels)
W $6C6E,2,2 Bitmap
N $6C70 Huge rock LOD 4
B $6C70,1,1 Width (bytes)
B $6C71,1,1 Flags
B $6C72,1,1 Height (pixels)
W $6C73,2,2 Bitmap
N $6C75 Huge rock LOD 5
B $6C75,1,1 Width (bytes)
B $6C76,1,1 Flags
B $6C77,1,1 Height (pixels)
W $6C78,2,2 Bitmap
N $6C7A Huge rock LOD 6
B $6C7A,1,1 Width (bytes)
B $6C7B,1,1 Flags
B $6C7C,1,1 Height (pixels)
W $6C7D,2,2 Bitmap
N $6C7F Huge rock LOD 7
B $6C7F,1,1 Width (bytes)
B $6C80,1,1 Flags
B $6C81,1,1 Height (pixels)
W $6C82,2,2 Bitmap
N $6C84 Huge rock LOD 8
B $6C84,1,1 Width (bytes)
B $6C85,1,1 Flags
B $6C86,1,1 Height (pixels)
W $6C87,2,2 Bitmap
N $6C89 Huge rock LOD 9
B $6C89,1,1 Width (bytes)
B $6C8A,1,1 Flags
B $6C8B,1,1 Height (pixels)
W $6C8C,2,2 Bitmap
N $6C8E Huge rock LOD 10
B $6C8E,1,1 Width (bytes)
B $6C8F,1,1 Flags
B $6C90,1,1 Height (pixels)
W $6C91,2,2 Bitmap
N $6C93 Huge rock LOD 11
B $6C93,1,1 Width (bytes)
B $6C94,1,1 Flags
B $6C95,1,1 Height (pixels)
W $6C96,2,2 Bitmap
N $6C98 Huge rock LOD 12
B $6C98,1,1 Width (bytes)
B $6C99,1,1 Flags
B $6C9A,1,1 Height (pixels)
W $6C9B,2,2 Bitmap
N $6C9D Huge rock LOD 13
B $6C9D,1,1 Width (bytes)
B $6C9E,1,1 Flags
B $6C9F,1,1 Height (pixels)
W $6CA0,2,2 Bitmap
N $6CA2 Huge rock LOD 14
B $6CA2,1,1 Width (bytes)
B $6CA3,1,1 Flags
B $6CA4,1,1 Height (pixels)
W $6CA5,2,2 Bitmap
N $6CA7 Huge rock LOD 15
B $6CA7,1,1 Width (bytes)
B $6CA8,1,1 Flags
B $6CA9,1,1 Height (pixels)
W $6CAA,2,2 Bitmap
N $6CAC Huge rock LOD 16
B $6CAC,1,1 Width (bytes)
B $6CAD,1,1 Flags
B $6CAE,1,1 Height (pixels)
W $6CAF,2,2 Bitmap
N $6CB1 Huge rock LOD 17
B $6CB1,1,1 Width (bytes)
B $6CB2,1,1 Flags
B $6CB3,1,1 Height (pixels)
W $6CB4,2,2 Bitmap
N $6CB6 Huge rock LOD 18
B $6CB6,1,1 Width (bytes)
B $6CB7,1,1 Flags
B $6CB8,1,1 Height (pixels)
W $6CB9,2,2 Bitmap
N $6CBB Huge rock LOD 19
B $6CBB,1,1 Width (bytes)
B $6CBC,1,1 Flags
B $6CBD,1,1 Height (pixels)
W $6CBE,2,2 Bitmap
N $6CC0 Huge rock LOD 20
B $6CC0,1,1 Width (bytes)
B $6CC1,1,1 Flags
B $6CC2,1,1 Height (pixels)
W $6CC3,2,2 Bitmap
@ $6CC5 label=huge_rock_lods_2
N $6CC5 Huge rock LOD 1
B $6CC5,1,1 Width (bytes)
B $6CC6,1,1 Flags
B $6CC7,1,1 Height (pixels)
W $6CC8,2,2 Bitmap
N $6CCA Huge rock LOD 2
B $6CCA,1,1 Width (bytes)
B $6CCB,1,1 Flags
B $6CCC,1,1 Height (pixels)
W $6CCD,2,2 Bitmap
N $6CCF Huge rock LOD 3
B $6CCF,1,1 Width (bytes)
B $6CD0,1,1 Flags
B $6CD1,1,1 Height (pixels)
W $6CD2,2,2 Bitmap
N $6CD4 Huge rock LOD 4
B $6CD4,1,1 Width (bytes)
B $6CD5,1,1 Flags
B $6CD6,1,1 Height (pixels)
W $6CD7,2,2 Bitmap
N $6CD9 Huge rock LOD 5
B $6CD9,1,1 Width (bytes)
B $6CDA,1,1 Flags
B $6CDB,1,1 Height (pixels)
W $6CDC,2,2 Bitmap
N $6CDE Huge rock LOD 6
B $6CDE,1,1 Width (bytes)
B $6CDF,1,1 Flags
B $6CE0,1,1 Height (pixels)
W $6CE1,2,2 Bitmap
N $6CE3 Huge rock LOD 7
B $6CE3,1,1 Width (bytes)
B $6CE4,1,1 Flags
B $6CE5,1,1 Height (pixels)
W $6CE6,2,2 Bitmap
N $6CE8 Huge rock LOD 8
B $6CE8,1,1 Width (bytes)
B $6CE9,1,1 Flags
B $6CEA,1,1 Height (pixels)
W $6CEB,2,2 Bitmap
N $6CED Huge rock LOD 9
B $6CED,1,1 Width (bytes)
B $6CEE,1,1 Flags
B $6CEF,1,1 Height (pixels)
W $6CF0,2,2 Bitmap
N $6CF2 Huge rock LOD 10
B $6CF2,1,1 Width (bytes)
B $6CF3,1,1 Flags
B $6CF4,1,1 Height (pixels)
W $6CF5,2,2 Bitmap
N $6CF7 Huge rock LOD 11
B $6CF7,1,1 Width (bytes)
B $6CF8,1,1 Flags
B $6CF9,1,1 Height (pixels)
W $6CFA,2,2 Bitmap
N $6CFC Huge rock LOD 12
B $6CFC,1,1 Width (bytes)
B $6CFD,1,1 Flags
B $6CFE,1,1 Height (pixels)
W $6CFF,2,2 Bitmap
N $6D01 Huge rock LOD 13
B $6D01,1,1 Width (bytes)
B $6D02,1,1 Flags
B $6D03,1,1 Height (pixels)
W $6D04,2,2 Bitmap
N $6D06 Huge rock LOD 14
B $6D06,1,1 Width (bytes)
B $6D07,1,1 Flags
B $6D08,1,1 Height (pixels)
W $6D09,2,2 Bitmap
N $6D0B Huge rock LOD 15
B $6D0B,1,1 Width (bytes)
B $6D0C,1,1 Flags
B $6D0D,1,1 Height (pixels)
W $6D0E,2,2 Bitmap
N $6D10 Huge rock LOD 16
B $6D10,1,1 Width (bytes)
B $6D11,1,1 Flags
B $6D12,1,1 Height (pixels)
W $6D13,2,2 Bitmap
N $6D15 Huge rock LOD 17
B $6D15,1,1 Width (bytes)
B $6D16,1,1 Flags
B $6D17,1,1 Height (pixels)
W $6D18,2,2 Bitmap
N $6D1A Huge rock LOD 18
B $6D1A,1,1 Width (bytes)
B $6D1B,1,1 Flags
B $6D1C,1,1 Height (pixels)
W $6D1D,2,2 Bitmap
N $6D1F Huge rock LOD 19
B $6D1F,1,1 Width (bytes)
B $6D20,1,1 Flags
B $6D21,1,1 Height (pixels)
W $6D22,2,2 Bitmap
N $6D24 Huge rock LOD 20
B $6D24,1,1 Width (bytes)
B $6D25,1,1 Flags
B $6D26,1,1 Height (pixels)
W $6D27,2,2 Bitmap
N $6D29 Bitmap: Huge rock LOD 1 (20x8)
B $6D29,80,10 Bitmap data
N $6D79 Bitmap: Huge rock LOD 2 (28x8)
B $6D79,112,14 Bitmap data
N $6DE9 Bitmap: Huge rock LOD 3 (28x8)
B $6DE9,112,14 Bitmap data
N $6E59 Bitmap: Huge rock LOD 3 (28x8)
B $6E59,112,14 Bitmap data
N $6EC9 Bitmap: Huge rock LOD 4 (32x8)
B $6EC9,128,16 Bitmap data
N $6F49 Bitmap: Huge rock LOD 5 (12x4)
B $6F49,24,6 Bitmap data
N $6F61 Bitmap: Huge rock LOD 6 (18x4)
B $6F61,36,9 Bitmap data
N $6F85 Bitmap: Huge rock LOD 7 (20x6)
B $6F85,60,10 Bitmap data
N $6FC1 Bitmap: Huge rock LOD 7 (20x6)
B $6FC1,60,10 Bitmap data
N $6FFD Bitmap: Huge rock LOD 8 (24x6)
B $6FFD,72,12 Bitmap data
N $7045 Bitmap: Huge rock LOD 9 (8x3)
B $7045,12,4 Bitmap data
N $7051 Bitmap: Huge rock LOD 10 (12x3)
B $7051,18,6 Bitmap data
N $7063 Bitmap: Huge rock LOD 11 (12x4)
B $7063,24,6 Bitmap data
N $707B Bitmap: Huge rock LOD 11 (12x4)
B $707B,24,6 Bitmap data
N $7093 Bitmap: Huge rock LOD 12 (16x4)
B $7093,32,8 Bitmap data
N $70B3 Bitmap: Huge rock LOD 13 (4x2)
B $70B3,4,2 Bitmap data
N $70B7 Bitmap: Huge rock LOD 14 (8x3)
B $70B7,12,4 Bitmap data
N $70C3 Bitmap: Huge rock LOD 15 (8x3)
B $70C3,12,4 Bitmap data
N $70CF Bitmap: Huge rock LOD 15 (8x3)
B $70CF,12,4 Bitmap data
N $70DB Bitmap: Huge rock LOD 16 (10x2)
B $70DB,10,5 Bitmap data
N $70E5 Bitmap: Huge rock LOD 17 (2x1)
B $70E5,1,1 Bitmap data
N $70E6 Bitmap: Huge rock LOD 18 (4x1)
B $70E6,2,2 Bitmap data
N $70E8 Bitmap: Huge rock LOD 19 (6x2)
B $70E8,6,3 Bitmap data
N $70EE Bitmap: Huge rock LOD 19 (6x2)
B $70EE,6,3 Bitmap data
N $70F4 Bitmap: Huge rock LOD 20 (8x2)
B $70F4,8,4 Bitmap data
@ $70FC label=overhead_bridge
N $70FC Overhead bridge: repeated byte counts and depth sets, ended by a count of one
B $70FC,1,1 Count
W $70FD,2,2 Address of a depth set
B $70FF,1,1 Count
W $7100,2,2 Address of a depth set
B $7102,1,1 End
@ $7103 label=overhead_bridge_depths
W $7103,2,2 Address of the level of detail table
B $7105,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7119 label=overhead_bridge_depths_2
W $7119,2,2 Address of the level of detail table
B $711B,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $712F label=overhead_bridge_lods
N $712F Overhead bridge LOD 1
B $712F,1,1 Width (bytes)
B $7130,1,1 Flags
B $7131,1,1 Height (pixels)
W $7132,2,2 Bitmap
N $7134 Overhead bridge LOD 2
B $7134,1,1 Width (bytes)
B $7135,1,1 Flags
B $7136,1,1 Height (pixels)
W $7137,2,2 Bitmap
N $7139 Overhead bridge LOD 3
B $7139,1,1 Width (bytes)
B $713A,1,1 Flags
B $713B,1,1 Height (pixels)
W $713C,2,2 Bitmap
N $713E Overhead bridge LOD 4
B $713E,1,1 Width (bytes)
B $713F,1,1 Flags
B $7140,1,1 Height (pixels)
W $7141,2,2 Bitmap
N $7143 Overhead bridge LOD 5
B $7143,1,1 Width (bytes)
B $7144,1,1 Flags
B $7145,1,1 Height (pixels)
W $7146,2,2 Bitmap
N $7148 Overhead bridge LOD 6
B $7148,1,1 Width (bytes)
B $7149,1,1 Flags
B $714A,1,1 Height (pixels)
W $714B,2,2 Bitmap
N $714D Overhead bridge LOD 7
B $714D,1,1 Width (bytes)
B $714E,1,1 Flags
B $714F,1,1 Height (pixels)
W $7150,2,2 Bitmap
N $7152 Overhead bridge LOD 8
B $7152,1,1 Width (bytes)
B $7153,1,1 Flags
B $7154,1,1 Height (pixels)
W $7155,2,2 Bitmap
@ $7157 label=overhead_bridge_2
N $7157 Overhead bridge: repeated byte counts and depth sets, ended by a count of one
B $7157,1,1 Count
W $7158,2,2 Address of a depth set
B $715A,1,1 Count
W $715B,2,2 Address of a depth set
B $715D,1,1 End
@ $715E label=overhead_bridge_2_depths
W $715E,2,2 Address of the level of detail table
B $7160,20,2 Ten (depth, offset) pairs, nearest to furthest
N $7174 Supports: height in pixels and bitmap for each of ten distances
B $7174,1,1 Height (pixels)
W $7175,2,2 Bitmap
B $7177,1,1 Height (pixels)
W $7178,2,2 Bitmap
B $717A,1,1 Height (pixels)
W $717B,2,2 Bitmap
B $717D,1,1 Height (pixels)
W $717E,2,2 Bitmap
B $7180,1,1 Height (pixels)
W $7181,2,2 Bitmap
B $7183,1,1 Height (pixels)
W $7184,2,2 Bitmap
B $7186,1,1 Height (pixels)
W $7187,2,2 Bitmap
B $7189,1,1 Height (pixels)
W $718A,2,2 Bitmap
B $718C,1,1 Height (pixels)
W $718D,2,2 Bitmap
B $718F,1,1 Height (pixels)
W $7190,2,2 Bitmap
@ $7192 label=overhead_bridge_2_depths_2
W $7192,2,2 Address of the level of detail table
B $7194,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $71A8 label=overhead_bridge_lods_2
N $71A8 Overhead bridge LOD 1
B $71A8,1,1 Width (bytes)
B $71A9,1,1 Flags
B $71AA,1,1 Height (pixels)
W $71AB,2,2 Bitmap
N $71AD Overhead bridge LOD 2
B $71AD,1,1 Width (bytes)
B $71AE,1,1 Flags
B $71AF,1,1 Height (pixels)
W $71B0,2,2 Bitmap
N $71B2 Overhead bridge LOD 3
B $71B2,1,1 Width (bytes)
B $71B3,1,1 Flags
B $71B4,1,1 Height (pixels)
W $71B5,2,2 Bitmap
N $71B7 Overhead bridge LOD 4
B $71B7,1,1 Width (bytes)
B $71B8,1,1 Flags
B $71B9,1,1 Height (pixels)
W $71BA,2,2 Bitmap
N $71BC Overhead bridge LOD 5
B $71BC,1,1 Width (bytes)
B $71BD,1,1 Flags
B $71BE,1,1 Height (pixels)
W $71BF,2,2 Bitmap
N $71C1 Overhead bridge LOD 6
B $71C1,1,1 Width (bytes)
B $71C2,1,1 Flags
B $71C3,1,1 Height (pixels)
W $71C4,2,2 Bitmap
N $71C6 Overhead bridge LOD 7
B $71C6,1,1 Width (bytes)
B $71C7,1,1 Flags
B $71C8,1,1 Height (pixels)
W $71C9,2,2 Bitmap
N $71CB Overhead bridge LOD 8
B $71CB,1,1 Width (bytes)
B $71CC,1,1 Flags
B $71CD,1,1 Height (pixels)
W $71CE,2,2 Bitmap
N $71D0 Bitmap: Overhead bridge LOD 1 (16x15)
B $71D0,120,8 Bitmap data
N $7248 Bitmap: Overhead bridge LOD 2 (16x24)
B $7248,192,8 Bitmap data
N $7308 Bitmap: Overhead bridge LOD 1 (16x15)
B $7308,120,8 Bitmap data
N $7380 Bitmap: Overhead bridge LOD 3 (12x10)
B $7380,60,6 Bitmap data
N $73BC Bitmap: Overhead bridge LOD 4 (12x18)
B $73BC,108,6 Bitmap data
N $7428 Bitmap: Overhead bridge LOD 3 (12x10)
B $7428,60,6 Bitmap data
N $7464 Bitmap: Overhead bridge LOD 5 (8x7)
B $7464,28,4 Bitmap data
N $7480 Bitmap: Overhead bridge LOD 6 (8x11)
B $7480,44,4 Bitmap data
N $74AC Bitmap: Overhead bridge LOD 5 (8x7)
B $74AC,28,4 Bitmap data
N $74C8 Bitmap: Overhead bridge LOD 7 (4x4)
B $74C8,8,2 Bitmap data
N $74D0 Bitmap: Overhead bridge LOD 8 (4x7)
B $74D0,14,2 Bitmap data
N $74DE Bitmap: Overhead bridge LOD 7 (4x4)
B $74DE,8,2 Bitmap data
N $74E6 Bitmap: Overhead bridge support (2x24)
B $74E6,24,1 Bitmap data
N $74FE Bitmap: Overhead bridge support (2x17)
B $74FE,17,1 Bitmap data
N $750F Bitmap: Overhead bridge support (2x10)
B $750F,10,1 Bitmap data
N $7519 Bitmap: Overhead bridge support (2x6)
B $7519,6,1 Bitmap data
@ $751F label=cactus
N $751F Cactus: repeated byte counts and depth sets, ended by a count of one
B $751F,1,1 Count
W $7520,2,2 Address of a depth set
B $7522,1,1 Count
W $7523,2,2 Address of a depth set
B $7525,1,1 Count
W $7526,2,2 Address of a depth set
B $7528,1,1 Count
W $7529,2,2 Address of a depth set
B $752B,1,1 End
@ $752C label=cactus_2
N $752C Cactus: repeated byte counts and depth sets, ended by a count of one
B $752C,1,1 Count
W $752D,2,2 Address of a depth set
B $752F,1,1 Count
W $7530,2,2 Address of a depth set
B $7532,1,1 Count
W $7533,2,2 Address of a depth set
B $7535,1,1 Count
W $7536,2,2 Address of a depth set
B $7538,1,1 End
@ $7539 label=cactus_depths
W $7539,2,2 Address of the level of detail table
B $753B,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $754F label=cactus_depths_2
W $754F,2,2 Address of the level of detail table
B $7551,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7565 label=cactus_depths_3
W $7565,2,2 Address of the level of detail table
B $7567,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $757B label=cactus_depths_4
W $757B,2,2 Address of the level of detail table
B $757D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7591 label=cactus_2_depths
W $7591,2,2 Address of the level of detail table
B $7593,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $75A7 label=cactus_2_depths_2
W $75A7,2,2 Address of the level of detail table
B $75A9,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $75BD label=cactus_2_depths_3
W $75BD,2,2 Address of the level of detail table
B $75BF,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $75D3 label=cactus_lods
N $75D3 Cactus LOD 1
B $75D3,1,1 Width (bytes)
B $75D4,1,1 Flags
B $75D5,1,1 Height (pixels)
W $75D6,2,2 Bitmap
N $75D8 Cactus LOD 2
B $75D8,1,1 Width (bytes)
B $75D9,1,1 Flags
B $75DA,1,1 Height (pixels)
W $75DB,2,2 Bitmap
N $75DD Cactus LOD 3
B $75DD,1,1 Width (bytes)
B $75DE,1,1 Flags
B $75DF,1,1 Height (pixels)
W $75E0,2,2 Bitmap
N $75E2 Cactus LOD 4
B $75E2,1,1 Width (bytes)
B $75E3,1,1 Flags
B $75E4,1,1 Height (pixels)
W $75E5,2,2 Bitmap
N $75E7 Cactus LOD 5
B $75E7,1,1 Width (bytes)
B $75E8,1,1 Flags
B $75E9,1,1 Height (pixels)
W $75EA,2,2 Bitmap
N $75EC Cactus LOD 6
B $75EC,1,1 Width (bytes)
B $75ED,1,1 Flags
B $75EE,1,1 Height (pixels)
W $75EF,2,2 Bitmap
N $75F1 Cactus LOD 7
B $75F1,1,1 Width (bytes)
B $75F2,1,1 Flags
B $75F3,1,1 Height (pixels)
W $75F4,2,2 Bitmap
N $75F6 Cactus LOD 8
B $75F6,1,1 Width (bytes)
B $75F7,1,1 Flags
B $75F8,1,1 Height (pixels)
W $75F9,2,2 Bitmap
N $75FB Cactus LOD 9
B $75FB,1,1 Width (bytes)
B $75FC,1,1 Flags
B $75FD,1,1 Height (pixels)
W $75FE,2,2 Bitmap
N $7600 Cactus LOD 10
B $7600,1,1 Width (bytes)
B $7601,1,1 Flags
B $7602,1,1 Height (pixels)
W $7603,2,2 Bitmap
N $7605 Cactus LOD 11
B $7605,1,1 Width (bytes)
B $7606,1,1 Flags
B $7607,1,1 Height (pixels)
W $7608,2,2 Bitmap
N $760A Cactus LOD 12
B $760A,1,1 Width (bytes)
B $760B,1,1 Flags
B $760C,1,1 Height (pixels)
W $760D,2,2 Bitmap
N $760F Cactus LOD 13
B $760F,1,1 Width (bytes)
B $7610,1,1 Flags
B $7611,1,1 Height (pixels)
W $7612,2,2 Bitmap
N $7614 Cactus LOD 14
B $7614,1,1 Width (bytes)
B $7615,1,1 Flags
B $7616,1,1 Height (pixels)
W $7617,2,2 Bitmap
N $7619 Cactus LOD 15
B $7619,1,1 Width (bytes)
B $761A,1,1 Flags
B $761B,1,1 Height (pixels)
W $761C,2,2 Bitmap
N $761E Cactus LOD 16
B $761E,1,1 Width (bytes)
B $761F,1,1 Flags
B $7620,1,1 Height (pixels)
W $7621,2,2 Bitmap
N $7623 Cactus LOD 17
B $7623,1,1 Width (bytes)
B $7624,1,1 Flags
B $7625,1,1 Height (pixels)
W $7626,2,2 Bitmap
N $7628 Cactus LOD 18
B $7628,1,1 Width (bytes)
B $7629,1,1 Flags
B $762A,1,1 Height (pixels)
W $762B,2,2 Bitmap
N $762D Cactus LOD 19
B $762D,1,1 Width (bytes)
B $762E,1,1 Flags
B $762F,1,1 Height (pixels)
W $7630,2,2 Bitmap
N $7632 Cactus LOD 20
B $7632,1,1 Width (bytes)
B $7633,1,1 Flags
B $7634,1,1 Height (pixels)
W $7635,2,2 Bitmap
N $7637 Bitmap: Cactus LOD 1 (12x5)
B $7637,30,6 Bitmap data
N $7655 Bitmap: Cactus LOD 2 (6x3)
B $7655,9,3 Bitmap data
N $765E Bitmap: Cactus LOD 3 (10x13)
B $765E,65,5 Bitmap data
N $769F Bitmap: Cactus LOD 4 (4x9)
B $769F,18,2 Bitmap data
N $76B1 Bitmap: Cactus LOD 5 (8x3)
B $76B1,12,4 Bitmap data
N $76BD Bitmap: Cactus LOD 6 (4x4)
B $76BD,8,2 Bitmap data
N $76C5 Bitmap: Cactus LOD 7 (8x10)
B $76C5,40,4 Bitmap data
N $76ED Bitmap: Cactus LOD 8 (4x7)
B $76ED,14,2 Bitmap data
N $76FB Bitmap: Cactus LOD 9 (6x2)
B $76FB,6,3 Bitmap data
N $7701 Bitmap: Cactus LOD 10 (4x2)
B $7701,4,2 Bitmap data
N $7705 Bitmap: Cactus LOD 11 (4x8)
B $7705,16,2 Bitmap data
N $7715 Bitmap: Cactus LOD 12 (4x3)
B $7715,6,2 Bitmap data
N $771B Bitmap: Cactus LOD 13 (6x2)
B $771B,6,3 Bitmap data
N $7721 Bitmap: Cactus LOD 14 (2x2)
B $7721,2,1 Bitmap data
N $7723 Bitmap: Cactus LOD 15 (4x6)
B $7723,12,2 Bitmap data
N $772F Bitmap: Cactus LOD 16 (2x3)
B $772F,3,1 Bitmap data
N $7732 Bitmap: Cactus LOD 17 (4x1)
B $7732,2,2 Bitmap data
N $7734 Bitmap: Cactus LOD 18 (2x2)
B $7734,2,1 Bitmap data
N $7736 Bitmap: Cactus LOD 19 (4x5)
B $7736,10,2 Bitmap data
N $7740 Bitmap: Cactus LOD 20 (2x2)
B $7740,2,1 Bitmap data
@ $7742 label=double_street_lamp
N $7742 Double street lamp: repeated byte counts and depth sets, ended by a count of one
B $7742,1,1 Count
W $7743,2,2 Address of a depth set
B $7745,1,1 Count
W $7746,2,2 Address of a depth set
B $7748,1,1 Count
W $7749,2,2 Address of a depth set
B $774B,1,1 End
@ $774C label=double_street_lamp_2
N $774C Double street lamp: repeated byte counts and depth sets, ended by a count of one
B $774C,1,1 Count
W $774D,2,2 Address of a depth set
B $774F,1,1 Count
W $7750,2,2 Address of a depth set
B $7752,1,1 Count
W $7753,2,2 Address of a depth set
B $7755,1,1 End
@ $7756 label=double_street_lamp_depths
W $7756,2,2 Address of the level of detail table
B $7758,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $776C label=double_street_lamp_2_depths
W $776C,2,2 Address of the level of detail table
B $776E,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7782 label=double_street_lamp_lods
N $7782 Double street lamp LOD 1
B $7782,1,1 Width (bytes)
B $7783,1,1 Flags
B $7784,1,1 Height (pixels)
W $7785,2,2 Bitmap
N $7787 Double street lamp LOD 2
B $7787,1,1 Width (bytes)
B $7788,1,1 Flags
B $7789,1,1 Height (pixels)
W $778A,2,2 Bitmap
N $778C Double street lamp LOD 3
B $778C,1,1 Width (bytes)
B $778D,1,1 Flags
B $778E,1,1 Height (pixels)
W $778F,2,2 Bitmap
N $7791 Double street lamp LOD 4
B $7791,1,1 Width (bytes)
B $7792,1,1 Flags
B $7793,1,1 Height (pixels)
W $7794,2,2 Bitmap
N $7796 Double street lamp LOD 5
B $7796,1,1 Width (bytes)
B $7797,1,1 Flags
B $7798,1,1 Height (pixels)
W $7799,2,2 Bitmap
N $779B Double street lamp LOD 6
B $779B,1,1 Width (bytes)
B $779C,1,1 Flags
B $779D,1,1 Height (pixels)
W $779E,2,2 Bitmap
@ $77A0 label=double_street_lamp_lods_2
N $77A0 Double street lamp LOD 1
B $77A0,1,1 Width (bytes)
B $77A1,1,1 Flags
B $77A2,1,1 Height (pixels)
W $77A3,2,2 Bitmap
N $77A5 Double street lamp LOD 2
B $77A5,1,1 Width (bytes)
B $77A6,1,1 Flags
B $77A7,1,1 Height (pixels)
W $77A8,2,2 Bitmap
N $77AA Double street lamp LOD 3
B $77AA,1,1 Width (bytes)
B $77AB,1,1 Flags
B $77AC,1,1 Height (pixels)
W $77AD,2,2 Bitmap
N $77AF Double street lamp LOD 4
B $77AF,1,1 Width (bytes)
B $77B0,1,1 Flags
B $77B1,1,1 Height (pixels)
W $77B2,2,2 Bitmap
N $77B4 Double street lamp LOD 5
B $77B4,1,1 Width (bytes)
B $77B5,1,1 Flags
B $77B6,1,1 Height (pixels)
W $77B7,2,2 Bitmap
N $77B9 Double street lamp LOD 6
B $77B9,1,1 Width (bytes)
B $77BA,1,1 Flags
B $77BB,1,1 Height (pixels)
W $77BC,2,2 Bitmap
N $77BE Bitmap: Double street lamp LOD 1 (16x7)
B $77BE,56,8 Bitmap data
N $77F6 Bitmap: Double street lamp LOD 2 (10x5)
B $77F6,25,5 Bitmap data
N $780F Bitmap: Double street lamp LOD 3 (8x5)
B $780F,20,4 Bitmap data
N $7823 Bitmap: Double street lamp LOD 4 (8x5)
B $7823,20,4 Bitmap data
N $7837 Bitmap: Double street lamp LOD 5 (6x4)
B $7837,12,3 Bitmap data
N $7843 Bitmap: Double street lamp LOD 6 (4x2)
B $7843,4,2 Bitmap data
@ $7847 label=telegraph_pole
N $7847 Telegraph pole: repeated byte counts and depth sets, ended by a count of one
B $7847,1,1 Count
W $7848,2,2 Address of a depth set
B $784A,1,1 Count
W $784B,2,2 Address of a depth set
B $784D,1,1 Count
W $784E,2,2 Address of a depth set
B $7850,1,1 End
@ $7851 label=telegraph_pole_2
N $7851 Telegraph pole: repeated byte counts and depth sets, ended by a count of one
B $7851,1,1 Count
W $7852,2,2 Address of a depth set
B $7854,1,1 Count
W $7855,2,2 Address of a depth set
B $7857,1,1 Count
W $7858,2,2 Address of a depth set
B $785A,1,1 End
@ $785B label=telegraph_pole_2_depths
W $785B,2,2 Address of the level of detail table
B $785D,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7871 label=telegraph_pole_depths
W $7871,2,2 Address of the level of detail table
B $7873,20,2 Ten (depth, offset) pairs, nearest to furthest
@ $7887 label=telegraph_pole_lods
N $7887 Telegraph pole LOD 1
B $7887,1,1 Width (bytes)
B $7888,1,1 Flags
B $7889,1,1 Height (pixels)
W $788A,2,2 Bitmap
N $788C Telegraph pole LOD 2
B $788C,1,1 Width (bytes)
B $788D,1,1 Flags
B $788E,1,1 Height (pixels)
W $788F,2,2 Bitmap
N $7891 Telegraph pole LOD 3
B $7891,1,1 Width (bytes)
B $7892,1,1 Flags
B $7893,1,1 Height (pixels)
W $7894,2,2 Bitmap
N $7896 Telegraph pole LOD 4
B $7896,1,1 Width (bytes)
B $7897,1,1 Flags
B $7898,1,1 Height (pixels)
W $7899,2,2 Bitmap
N $789B Telegraph pole LOD 5
B $789B,1,1 Width (bytes)
B $789C,1,1 Flags
B $789D,1,1 Height (pixels)
W $789E,2,2 Bitmap
N $78A0 Telegraph pole LOD 6
B $78A0,1,1 Width (bytes)
B $78A1,1,1 Flags
B $78A2,1,1 Height (pixels)
W $78A3,2,2 Bitmap
N $78A5 Bitmap: Telegraph pole LOD 1 (12x16)
B $78A5,96,6 Bitmap data
N $7905 Bitmap: Telegraph pole LOD 2 (10x12)
B $7905,60,5 Bitmap data
N $7941 Bitmap: Telegraph pole LOD 3 (6x8)
B $7941,24,3 Bitmap data
N $7959 Bitmap: Telegraph pole LOD 4 (4x5)
B $7959,10,2 Bitmap data
N $7963 Bitmap: Telegraph pole LOD 5 (4x3)
B $7963,6,2 Bitmap data
N $7969 Not yet identified
N $796D Bitmap: Telegraph pole LOD 6 (4x3)
B $796D,6,2 Bitmap data
s $7973 [Stage 5] Unused
