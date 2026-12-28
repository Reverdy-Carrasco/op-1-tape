# op-1 tape

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): bring the tapes of the first OP-1 to the Field, clips included, and record on a tape type of their own.

| In the tape list | On the tape screen |
|---|---|
| ![The tape list on the type OP-1](docs/images/list.png) | ![The tape screen of an OP-1 tape](docs/images/tape.png) |

*Captured in the op1emu emulator.*

## Import a tape

A tape of the first OP-1 is four files: `track_1.aif` to `track_4.aif`. Keep a copy of them.

1. Put the four files in a folder with the name you want.
2. On the Field: SHIFT + COM, then T4 (MTP).
3. Copy the folder into `tapes`.
4. Eject, then load the tape from the list (SHIFT + TAPE).

You can also copy the files into the folder of an empty tape.

- The sound is not changed, and the clips are where you cut them.
- A tape holds six minutes. What goes past is left out.
- An empty tape takes the type OP-1. A tape that already has clips keeps its type.
- While MTP is open, a track may still show as `.aif`. It is a `.wav` at the next connection.

## The tape type

**OP-1** is the fifth type of the tape list. Create one with T3 (NEW).

- Takes are mono and 16 bits, with no added colour.
- The tape screen shows the first OP-1, with small reels on its screen. They turn red while you record, and the play, wind and loop signs stand between them.
- Above the first OP-1, from left to right: the time, how fast the tape runs, and the speed you set. The needle is blue and the speed stands above the white encoder: the colours of the knobs that move them.
- The loop is green: its sign on the small screen while the tape is stopped, its two ends and its line on the tape.

![Recording on an OP-1 tape](docs/images/recording.png)

The first OP-1's own tape motor is not reproduced: the tape starts, stops and changes speed as on the Field.

## Install

1. Copy [`out/op-1 tape.pack`](<out/op-1 tape.pack>) into `packs/`, in disk mode.
2. Restart the unit.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

Without the pack, an OP-1 tape opens as a studio tape: nothing is lost.

## With other packs

- **8 tracks** draws its own tape screen: OP-1 tapes show that one.
- **tape recall** keeps its place at the top right for its "sounds" note.
- A pack that replaces the tape list's picture hides the OP-1 drawing there: the studio machine shows instead.

## State

**Version 8, 28 December 2026.** Import and the tape type were tried on a real OP-1 Field with version 1. Versions 2 to 8 change the drawings and the texts.

Checked in the [op1emu](https://github.com/atticusmas/op1emu) emulator, with base 88 and a real tape of 105 clips:

- every sample and every clip is the same after the import (this code has not changed since version 5);
- playing, recording and a new tape;
- 16 and 32 bit WAV files still import as stock, and files that are not a track are refused;
- the pack removed: the tape opens as a studio tape;
- 13 other packs running at the same time (version 5; not run again since).

Not checked: tapes from other sources than the unit's own files, and moving a tape back to the first OP-1.

## How it works

- The files are AIFF, mono, 16 bits, 44.1 kHz. The pack hands the unit a WAV head in place of the AIFF one as the file comes in, and reads the cuts from the `regn` chunk at its end.
- In the tape's own document the type stays 0 (studio), with one more key, `op1f_op1_tape`. This is why the tape is safe without the pack.
- The drawings are made on the unit from its own pictures. The pack holds only where the parts go.
- [`profile.json`](examples/op-1-tape/profile.json) lists the 19 places of the firmware that change, and what each one does.

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/op-1-tape/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/op-1-tape/profile.json --all
python3 -I tools/pack_build.py pictures \
    --recipe examples/op-1-tape/recipe.json \
    --out examples/op-1-tape/op1_tape_pictures.s
python3 -I tools/pack_build.py card \
    --recipe examples/op-1-tape/recipe.json \
    --out examples/op-1-tape/op1_tape_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/op-1-tape/recipe.json \
    --profile examples/op-1-tape/profile.json \
    --out "out/op-1 tape.pack"
```

Built with open-field commit `da7af42` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.
