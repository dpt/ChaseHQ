> $4000 ; ChaseHQ-CPC-speech.ctl
> $4000 ; This is a SkoolKit control file that disassembles the sampled speech of the Amstrad CPC version of "Chase H.Q." by Ocean Software. A home computer version of the arcade game by Taito Corporation.
> $4000 ;
> $4000 ; Reverse engineering by David Thomas <dave@davespace.co.uk>, 2026. Sources live at <https://github.com/dpt/ChaseHQ>.
> $4000 ;
b $4000 Speech sample 1
D $4000 Two 4-bit samples per byte. Played by #R$0B75@main.
@ $4000 label=speech_1
@ $4000 start
@ $4000 org
b $4A8C Speech sample 2
D $4A8C Two 4-bit samples per byte. Played by #R$0B75@main.
@ $4A8C label=speech_2
b $5F72 Speech sample 3
D $5F72 Two 4-bit samples per byte. Played by #R$0B75@main.
@ $5F72 label=speech_3
b $69CC Speech sample 4
D $69CC Two 4-bit samples per byte. Played by #R$0B75@main.
@ $69CC label=speech_4
b $748A Speech sample 5
D $748A Two 4-bit samples per byte. Played by #R$0B75@main.
@ $748A label=speech_5
b $7F66 Not yet identified
