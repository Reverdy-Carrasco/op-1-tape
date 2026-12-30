# op-1 tape

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field, OS 1.7.3. It brings the tapes of the original OP-1 to the Field:

- **Import** your old tapes, with their clips.
- **Record** on a new tape type, OP-1: mono, 16 bits.
- **Export** these tapes as `.aif` files, in the original OP-1's format.

| Tape list | Tape screen |
|---|---|
| ![The tape list on the type OP-1](docs/images/list.png) | ![The tape screen of an OP-1 tape, loop on](docs/images/tape.png) |

## Install

1. On the Field, press SHIFT + COM, then T4 (MTP).
2. Copy [`out/op-1 tape.pack`](<out/op-1 tape.pack>) into the `packs` folder.
3. Eject, then restart the Field.

To remove the pack, delete the file and restart. If the Field does not start, hold HELP while it boots: no pack is loaded, and you can delete the file.

## Import a tape

A tape of the original OP-1 is four files: `track_1.aif` to `track_4.aif`. **Keep a copy of them.**

1. On the computer, put the four files in a folder. Its name becomes the tape's name.
2. On the Field, press SHIFT + COM, then T4 (MTP).
3. Copy the folder into `tapes`.
4. Eject, then load the tape from the list (SHIFT + TAPE).

You can also copy the four files into the folder of an empty tape: it becomes an OP-1 tape. A tape that already has clips keeps its type.

The Field's tapes last six minutes. Anything after that is left out.

## Record on an OP-1 tape

1. Press SHIFT + TAPE.
2. Turn the blue encoder to OP-1, the last type.
3. Press T3 (NEW).

Your takes are recorded in mono and 16 bits, with no added colour. The tape motor is the Field's: the start, stop and speed effects of the original OP-1 are not reproduced.

On the tape screen, from left to right above the OP-1:

- the time;
- the tape's movement, with a blue needle;
- the speed you set, above the white encoder.

The small screen shows the reels, which turn red while you record. The loop is green.

![Recording on an OP-1 tape](docs/images/recording.png)

## Export a tape

1. Press SHIFT + COM, then T4 (MTP).
2. Copy the tape's folder from `tapes` to the computer.

An OP-1 tape shows `track_1.aif` to `track_4.aif` instead of `.wav` files. Each one is mono, 16 bits, about 32 MB, and holds the track's clips.

- The files are made while you copy them, from the tape as it is now. After a change, copy the tape again.
- A stereo clip pasted from another tape becomes mono in the file.
- Sound outside the clips may be missing.

> **Not tried on an original OP-1.** The files have the same format as those of a real tape, but we had no original OP-1 to load them on. If you try, back up its tape first, and tell us how it went.

## Good to know

- **Space:** an OP-1 tape takes one of the Field's eight places, like any other tape.
- **Without the pack**, an OP-1 tape opens as a studio tape. Its sound and clips are still there.
- **8 tracks** has its own tape screen, and shows it for OP-1 tapes too.
- **A pack that changes the tape list's picture** hides the OP-1 drawing in the list.

## What was tested

Version 9 (28 December 2026) works on a real OP-1 Field. It was also checked in the [op1emu](https://github.com/atticusmas/op1emu) emulator, with base 88:

- a real OP-1 tape of 105 clips, imported, then exported: the same clips, with the same sound;
- a take made on the Field, exported and imported again;
- 16 other packs running at the same time, among them 8 tracks, vtape, tape recall, tape automation, tape operations, tape tricks and out-in.

Earlier versions were also checked with 16 and 32 bit `.wav` imports, which work as before, and with the pack removed.

What is new in each version: [`changes.json`](changes.json).

## How it works

- **Import:** the Field only reads `.wav` tracks. The pack replaces the AIFF header with a WAV one while the file comes in, and reads the clips from the `regn` chunk at its end.
- **Export:** the pack gives the Field's track files its own size and read functions. The `.aif` is built while it is read; nothing more is stored on the Field.
- **Type:** in `user/tapeNN.json` the type stays 0 (studio), with one more key, `op1f_op1_tape`. This is what keeps the tape safe without the pack.
- **Drawings:** they are put together on the Field, mostly from its own pictures.
- **Firmware:** [`profile.json`](examples/op-1-tape/profile.json) lists the 20 places that change, and what each one does.

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/op-1-tape/` into its `examples/` folder, then run:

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

Built with open-field commit `da7af42` and open-xy commit `f10f6bd`. This repository holds no firmware binary.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
