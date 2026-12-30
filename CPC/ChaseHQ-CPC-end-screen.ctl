> $59AB ; ChaseHQ-CPC-end-screen.ctl
> $59AB ; This is a SkoolKit control file that disassembles the end screen of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $59AB ;
> $59AB ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $59AB ;
c $59AB End screen
D $59AB Runs the script at #R$5B11 a frame at a time until gear is pressed. The first press jumps to the end of the script. The second returns.
@ $59AB label=end_screen
@ $59AB start
@ $59AB org
g $5A06 End screen variables
@ $5A06 label=script_ptr
W $5A06,2,2 Script pointer
@ $5A08 label=stop_flag
B $5A08,1,1 Set once the bonus is counted or the player has pressed gear
@ $5A09 label=script_delay
B $5A09,1,1 Frames until the next command
@ $5A0A label=key_delay
B $5A0A,1,1 Frames until the next keyboard scan
@ $5A0B label=image_list_ptr
W $5A0B,2,2 Current image list
@ $5A0D label=message_list_ptr
W $5A0D,2,2 Current message list
b $5A0F End screen chatter
D $5A0F In the same form as #R$1A14@main.
@ $5A0F label=congratulations_chatter
B $5A0F,1,1 Nancy ($01)
W $5A10,2,2 -> English "THIS IS NANCY AT CHASE H.Q."
W $5A12,2,2 -> French "ICI NANCY DU Q.G., CHASE H.Q."
W $5A14,2,2 -> English "I WOULD LIKE TO CONGRATULATE"
W $5A16,2,2 -> French "JE VOUDRAIS VOUS FELICITER"
W $5A18,2,2 -> English "YOU ON YOUR HEROISM AND BRAVERY"
W $5A1A,2,2 -> French "PAUR VOTRE HEROISME ET VOTRE"
W $5A1C,2,2 -> English "YOU WILL BE REMEMBERED"
W $5A1E,2,2 -> French "BRAVAURE. NOUS VAIS"
W $5A20,2,2 -> English "FOR A LONG TIME TO COME."
W $5A22,2,2 -> French "SAUVIENDRONS DO VOUS LONGTEMPS"
B $5A24,1,1 Stop
@ $5A25 label=press_gear_chatter
B $5A25,1,1 Raymond ($02)
W $5A26,2,2 -> English "PRESS GEAR TO CONTINUE"
W $5A28,2,2 -> French "PRESS GEAR TO CONTINUE"
B $5A2A,1,1 Stop
N $5A2B Messages
T $5A2B,28,27:n1 "I WOULD LIKE TO CONGRATULATE"
T $5A47,31,30:n1 "YOU ON YOUR HEROISM AND BRAVERY"
T $5A66,22,21:n1 "YOU WILL BE REMEMBERED"
T $5A7C,24,23:n1 "FOR A LONG TIME TO COME."
T $5A94,22,21:n1 "PRESS GEAR TO CONTINUE"
T $5AAA,26,25:n1 "JE VOUDRAIS VOUS FELICITER"
T $5AC4,28,27:n1 "PAUR VOTRE HEROISME ET VOTRE"
T $5AE0,19,18:n1 "BRAVAURE. NOUS VAIS"
T $5AF3,30,29:n1 "SAUVIENDRONS DO VOUS LONGTEMPS"
b $5B11 End screen script
D $5B11 A command byte then its operands.
@ $5B11 label=end_script
B $5B11,1,1 Start chatter
W $5B12,2,2
B $5B14,2,2 Wait: frames
B $5B16,1,1 Set the image list
W $5B17,2,2
B $5B19,1,1 Set up transition $F0
B $5B1A,2,2 Wait: frames
B $5B1C,1,1 Set up transition $10
B $5B1D,1,1 Set the image list
W $5B1E,2,2
B $5B20,1,1 Set up transition $F0
B $5B21,2,2 Wait: frames
B $5B23,1,1 Set up transition $10
B $5B24,1,1 Set the image list
W $5B25,2,2
B $5B27,1,1 Set up transition $F0
B $5B28,2,2 Wait: frames
B $5B2A,1,1 Set up transition $10
B $5B2B,1,1 Set the image list
W $5B2C,2,2
B $5B2E,1,1 Set up transition $F0
B $5B2F,2,2 Wait: frames
B $5B31,1,1 Set up transition $10
B $5B32,1,1 Set the image list
W $5B33,2,2
B $5B35,1,1 Set up transition $F0
B $5B36,2,2 Wait: frames
B $5B38,1,1 Set the image list
W $5B39,2,2
B $5B3B,1,1 Set up transition $F0
B $5B3C,2,2 Wait: frames
B $5B3E,1,1 Set the image list
W $5B3F,2,2
B $5B41,1,1 Set up transition $F0
B $5B42,2,2 Wait: frames
B $5B44,1,1 Set the image list
W $5B45,2,2
B $5B47,1,1 Set up transition $F0
B $5B48,2,2 Wait: frames
B $5B4A,1,1 Set up transition $10
B $5B4B,1,1 Set the message list
W $5B4C,2,2
B $5B4E,1,1 Set up transition $F0
B $5B4F,2,2 Wait: frames
B $5B51,1,1 Set the message list
W $5B52,2,2
B $5B54,1,1 Set up transition $F0
B $5B55,2,2 Wait: frames
B $5B57,1,1 Set the message list
W $5B58,2,2
B $5B5A,1,1 Set up transition $F0
B $5B5B,2,2 Wait: frames
B $5B5D,1,1 Set up transition $10
B $5B5E,2,2 Wait: frames
B $5B60,1,1 Set the message list
W $5B61,2,2
B $5B63,1,1 Set up transition $F0
B $5B64,2,2 Wait: frames
B $5B66,1,1 Set up transition $10
B $5B67,2,2 Wait: frames
B $5B69,1,1 Set the message list
W $5B6A,2,2
B $5B6C,1,1 Set up transition $F0
B $5B6D,2,2 Wait: frames
B $5B6F,2,2 Wait: frames
B $5B71,1,1 Set up transition $10
B $5B72,2,2 Wait: frames
@ $5B74 label=script_final
B $5B74,1,1 Set the message list
W $5B75,2,2
B $5B77,1,1 Set up transition $F0
B $5B78,2,2 Wait: frames
B $5B7A,1,1 Count up the bonus
B $5B7B,1,1 Set the message list
W $5B7C,2,2
B $5B7E,1,1 Set up transition $F0
@ $5B7F label=script_idle
B $5B7F,1,1 Start chatter
W $5B80,2,2
B $5B82,2,2 Wait: frames
B $5B84,1,1 Restart from #R$5B7F
c $5B85 Run the end screen script
D $5B85 Used by the routine at #R$59AB.
@ $5B85 label=run_script
@ $5B94 label=run_script_next
@ $5BB9 label=rs_count_bonus
N $5BB9 Add to the score 500 times over, redrawing it each time, then write the final score into the message at #R$5CF1.
@ $5C1B label=rs_chatter
@ $5C29 label=rs_wait
@ $5C32 label=rs_images
@ $5C3D label=rs_messages
@ $5C48 label=rs_transition
B $5C52,1,1 Unused
b $5C53 Message lists
@ $5C53 label=message_lists
N $5C53 List 1
B $5C53,1,1 Entries affected by the transition
W $5C54,2,2 -> "CONGRATULATIONS!"
B $5C56,1,1 Entries drawn after the transition
N $5C57 List 2
B $5C57,1,1 Entries affected by the transition
W $5C58,2,2 -> "ALL  CLEAR"
B $5C5A,1,1 Entries drawn after the transition
W $5C5B,2,2 -> "CONGRATULATIONS!"
N $5C5D List 3
B $5C5D,1,1 Entries affected by the transition
W $5C5E,2,2 -> "5,000,000  PTS."
B $5C60,1,1 Entries drawn after the transition
W $5C61,2,2 -> "ALL  CLEAR"
W $5C63,2,2 -> "CONGRATULATIONS!"
N $5C65 List 4
B $5C65,1,1 Entries affected by the transition
W $5C66,2,2 -> "C 1989 OCEAN SOFTWARE"
W $5C68,2,2 -> "C 1988 TAITO CORPORATION"
B $5C6A,1,1 Entries drawn after the transition
N $5C6B List 5
B $5C6B,1,1 Entries affected by the transition
W $5C6C,2,2 -> "THE  END"
B $5C6E,1,1 Entries drawn after the transition
N $5C6F List 6
B $5C6F,1,1 Entries affected by the transition
W $5C70,2,2 -> "FINAL  SCORE"
B $5C72,1,1 Entries drawn after the transition
N $5C73 List 7
B $5C73,1,1 Entries affected by the transition
W $5C74,2,2 -> "        "
B $5C76,1,1 Entries drawn after the transition
W $5C77,2,2 -> "FINAL  SCORE"
b $5C79 End screen messages
@ $5C79 label=end_messages
W $5C79,2,2 Screen position (offset into either screen buffer)
T $5C7B,16,15:n1 "CONGRATULATIONS!"
W $5C8B,2,2 Screen position (offset into either screen buffer)
T $5C8D,10,9:n1 "ALL  CLEAR"
W $5C97,2,2 Screen position (offset into either screen buffer)
T $5C99,15,14:n1 "5,000,000  PTS."
W $5CA8,2,2 Screen position (offset into either screen buffer)
T $5CAA,21,20:n1 "C 1989 OCEAN SOFTWARE"
W $5CBF,2,2 Screen position (offset into either screen buffer)
T $5CC1,24,23:n1 "C 1988 TAITO CORPORATION"
W $5CD9,2,2 Screen position (offset into either screen buffer)
T $5CDB,8,7:n1 "THE  END"
W $5CE3,2,2 Screen position (offset into either screen buffer)
T $5CE5,12,11:n1 "FINAL  SCORE"
W $5CF1,2,2 Screen position (offset into either screen buffer)
T $5CF3,8,7:n1 "        "
c $5CFB Draw the images and messages
D $5CFB Used by the routine at #R$59AB.
@ $5CFB label=draw_end_screen
c $5D0E Print a list of messages
D $5D0E Used by the routine at #R$5CFB.
R $5D0E A Number of messages
R $5D0E HL Address of the message count
@ $5D0E label=print_message_list
b $5D20 Image lists
D $5D20 An empty list followed by the lists the script uses.
@ $5D20 label=image_lists
B $5D20,1,1 Nothing
N $5D21 List 1
B $5D21,1,1 Entries affected by the transition
W $5D22,2,2 Image
W $5D24,2,2 Screen position (offset into either screen buffer)
B $5D26,1,1 Entries drawn after the transition
N $5D27 List 2
B $5D27,1,1 Entries affected by the transition
W $5D28,2,2 Image
W $5D2A,2,2 Screen position (offset into either screen buffer)
B $5D2C,1,1 Entries drawn after the transition
N $5D2D List 3
B $5D2D,1,1 Entries affected by the transition
W $5D2E,2,2 Image
W $5D30,2,2 Screen position (offset into either screen buffer)
B $5D32,1,1 Entries drawn after the transition
N $5D33 List 4
B $5D33,1,1 Entries affected by the transition
W $5D34,2,2 Image
W $5D36,2,2 Screen position (offset into either screen buffer)
B $5D38,1,1 Entries drawn after the transition
N $5D39 List 5
B $5D39,1,1 Entries affected by the transition
W $5D3A,2,2 Image
W $5D3C,2,2 Screen position (offset into either screen buffer)
B $5D3E,1,1 Entries drawn after the transition
N $5D3F List 6
B $5D3F,1,1 Entries affected by the transition
W $5D40,2,2 Image
W $5D42,2,2 Screen position (offset into either screen buffer)
B $5D44,1,1 Entries drawn after the transition
W $5D45,2,2 Image
W $5D47,2,2 Screen position (offset into either screen buffer)
N $5D49 List 7
B $5D49,1,1 Entries affected by the transition
W $5D4A,2,2 Image
W $5D4C,2,2 Screen position (offset into either screen buffer)
B $5D4E,1,1 Entries drawn after the transition
W $5D4F,2,2 Image
W $5D51,2,2 Screen position (offset into either screen buffer)
W $5D53,2,2 Image
W $5D55,2,2 Screen position (offset into either screen buffer)
N $5D57 List 8
B $5D57,1,1 Entries affected by the transition
W $5D58,2,2 Image
W $5D5A,2,2 Screen position (offset into either screen buffer)
B $5D5C,1,1 Entries drawn after the transition
W $5D5D,2,2 Image
W $5D5F,2,2 Screen position (offset into either screen buffer)
W $5D61,2,2 Image
W $5D63,2,2 Screen position (offset into either screen buffer)
W $5D65,2,2 Image
W $5D67,2,2 Screen position (offset into either screen buffer)
c $5D69 Draw a list of images
D $5D69 Used by the routine at #R$5CFB.
@ $5D69 label=draw_images
@ $5D80 label=draw_images_loop
b $5DB5 End screen image 1
D $5DB5 52x64 pixels.
@ $5DB5 label=end_image_1
B $5DB5,1664,26
b $6435 End screen image 2
D $6435 52x64 pixels.
@ $6435 label=end_image_2
B $6435,1664,26
b $6AB5 End screen image 3
D $6AB5 52x64 pixels.
@ $6AB5 label=end_image_3
B $6AB5,1664,26
b $7135 End screen image 4
D $7135 52x64 pixels.
@ $7135 label=end_image_4
B $7135,1664,26
b $77B5 Not yet identified
D $77B5 Nothing in the end screen code refers to this.
s $7973 Unused
