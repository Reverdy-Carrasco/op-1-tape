# op-1 tape

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): bring the tapes of the first OP-1 to the Field, clips included, record on a tape type of their own, and copy them out in the first OP-1's format.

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
- Into a tape of another type, the track shows as `.aif` until you close MTP, then as `.wav`.

## Export a tape

In MTP, a tape of the type OP-1 shows `track_1.aif` to `track_4.aif` in place of the `.wav` files. Copy them to the computer.

- They are in the first OP-1's format: mono, 16 bits, clips included. About 32 MB a track, against 127 MB for a full `.wav`.
- They are made from the tape as it is when you copy them: new takes, splits and moved clips are in. A copy made earlier does not change.
- Sound outside the clips is not kept.
- The other tape types keep their `.wav` files.

**Not tried on a first OP-1:** the files match those of a real tape, but none has been loaded back on that machine. Keep your original files.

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

**Version 9, 28 December 2026.** Tried on a real OP-1 Field. Version 9 adds the export. It also corrects a fault: reading a track back in the same MTP session as its import could replace its clips by those of the last track imported.

Checked in the [op1emu](https://github.com/atticusmas/op1emu) emulator, with base 88 and a real tape of 105 clips:

- every sample and every clip is the same after the import (version 5);
- the same tape exported after a restart: same sizes and heads, the same 105 clips in the order of the tape, the same sound inside them;
- a take recorded on the Field, exported and imported again;
- playing, recording and a new tape;
- 16 and 32 bit WAV files still import as stock, and files that are not a track are refused;
- the pack removed: the tape opens as a studio tape;
- 16 other packs running at the same time, 8 tracks, tape recall, tape automation, tape operations, tape tricks, out-in, vtape and others.

Not checked: tapes from other sources than the unit's own files, loading an exported tape on a first OP-1, and how many clips it takes.

## How it works

- The files are AIFF, mono, 16 bits, 44.1 kHz. The pack hands the unit a WAV head in place of the AIFF one as the file comes in, and reads the cuts from the `regn` chunk at its end.
- For the export, the unit's own track file gets a size and a read of ours: the AIFF is made while it is read, and nothing is stored.
- In the tape's own document the type stays 0 (studio), with one more key, `op1f_op1_tape`. This is why the tape is safe without the pack.
- The drawings are made on the unit from its own pictures. The pack holds only where the parts go.
- [`profile.json`](examples/op-1-tape/profile.json) lists the 20 places of the firmware that change, and what each one does.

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
