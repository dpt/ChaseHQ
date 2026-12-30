# Chase H.Q. (Amstrad CPC) disassembly

A [SkoolKit](https://skoolkit.ca/) disassembly of the Amstrad CPC version of
Chase H.Q., laid out like the ZX Spectrum one in `../Speccy`.

`make all` extracts the game from the disc files in `Chase-HQ_Amstrad-CPC_EN`,
builds the skool files, checks that they reassemble to the original bytes, then
builds the HTML and assembly listings in `build`. `make` lists the other
targets. SkoolKit's tools must be on the `PATH`.

The disc files (`CHASEHQ` and `CHASEHQ1.BIN` to `CHASEHQ7.BIN`) are not in the
repository. Put your own copy in that directory or set `DISC` to where it is.

| Control file                   | Covers                              | Address      |
| ------------------------------ | ----------------------------------- | ------------ |
| `ChaseHQ-CPC.ctl`              | Game code, shared data and stage 1  | `$0300`      |
| `ChaseHQ-CPC-stage-{2..5}.ctl` | Data for stages 2 to 5              | `$59AB`      |
| `ChaseHQ-CPC-end-screen.ctl`   | End screen code and data            | `$59AB`      |
| `ChaseHQ-CPC-speech.ctl`       | Sampled speech (RAM bank 4)         | `$4000`      |

The control files are the source. To change the disassembly edit the skool files
then run `make commit` to turn them back into control files.

## Status

- All code and data is split into titled entries. Labels and comments were
  carried over from the Spectrum version where the code matches, so a carried
  comment may still describe a Spectrum detail.
- Under half of the instructions have a comment. The rest need annotating.
- The parts not understood are titled "Not yet identified".
- The HTML shows graphics as bytes, not as images.
- The source is a disc release compacted by Nich Campbell. Its disc loader at
  `$0C52` is not Ocean's code and the start-up code at `$BA00` is never run.
