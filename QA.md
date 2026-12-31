# FX chain device tests

## Tested build

- OP-XY OS 1.2.1, 2026-12-30, one device.
- `os.ldr` SHA-256: `7b7736a4c67dc98be061c6b1c1543af0351eebc08619c450743669c72ea52447`.
- SDK: the `fx_chain` code of [pull request #1021](https://github.com/etcetc000/open-xy/pull/1021), at commit `9caf183b7`.
  Commit `2b1fd45ce` builds the same image.
- Also in the build: Ping Pong, Halo, Stratus and the CPU extension.

The pull request was merged with a newer `staging` after this test. That merge builds, but it was not tried on a device.

## Function

These functions worked:

- selection of a position, the empty position, place changes and the effect list
- pattern switches during playback, and pattern copies
- a save and reload
- the Shift row of a second effect

## CPU

One 25-second reading during a busy pattern with 23 voices:

| | Share of a block |
|---|---|
| FX I, average: chorus + delay | 5.5% |
| FX II, average: Halo + Stratus | 19.8% |
| Whole block, average | 89.7% |
| Worst block | 101.9% |

18 blocks were late, and the output slack absorbed all of them. There were no glitches. Overload relief cut 3 voices, and 10
tails were cut.

## Not tested on a device

- A project that opens in a build with different effect numbers. Host tests cover it.
- FX chain together with Four LFOs. That build completes.
- A build without the `idle` capability. That build completes.

## Repeat the reading

Build with `--profiling on`, connect USB MIDI and run `python measure.py 25 0 <label>`. The script needs `python-rtmidi` and an
`open-xy` checkout beside this repository.
