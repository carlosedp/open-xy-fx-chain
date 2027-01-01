# FX chain device tests

## Tested build

- OP-XY OS 1.2.1, 2027-01-01, one device.
- `os.ldr` SHA-256: `2464221fa5873e858f678a91cad2efeadc6923a92efcc585babb3c1269456711`.
- SDK: the `fx_chain` code of [pull request #1021](https://github.com/etcetc000/open-xy/pull/1021), at commit `8f85e88dc`.
- A loader base (`--loader-base --profiling off`) with the CPU extension. The mods came from `.xymod` files.

Two earlier builds had their effects compiled in:

- 2026-12-31, with the parallel mode: `054517a47e634b7e7e2fcaa3f1c87e17f547893d57f224007603c076c30f4003`
- 2026-12-30, in series only: `7b7736a4c67dc98be061c6b1c1543af0351eebc08619c450743669c72ea52447`

## Function

These functions worked in the tested build:

- a change to parallel while the second position is empty, and an effect that then starts in parallel
- a save, a restart and a reload of the parallel mode with an empty second position
- an effect from a `.xymod` file in the second position for more than 10 seconds, and a change to another one
- FX chain together with Four LFOs

These functions worked in the build of 2026-12-31:

- a change between series and parallel during playback, without a click or a dropout
- a delay and a reverb in parallel: the echoes of the delay do not go into the reverb
- a different mode for each pattern, with pattern switches during playback
- place changes, and an empty and a restored second position, in parallel
- a save and reload of the mode
- two loud effects in parallel, without distortion

These functions worked in the build of 2026-12-30, and were not all repeated:

- the effect list and pattern copies
- the Shift row of a second effect

## CPU

Two 25-second readings of the earlier builds, during a busy pattern. The tested build has no reading.

| Share of a block | 2026-12-30 | 2026-12-31 |
|---|---|---|
| FX I, average: chorus + delay | 5.5% (series) | 5.7% (parallel) |
| FX II, average: Halo + Stratus | 19.8% (series) | 19.7% (series) |
| Whole block, average | 89.7% | 89.2% |
| Worst block | 101.9% | 102.3% |

In the build of 2026-12-31, 17 blocks were late, and the output slack absorbed all of them. There were no glitches. Overload relief
cut 3 voices, and 11 tails were cut. The build of 2026-12-30 gave 18 late blocks, 3 cut voices and 10 cut tails.

USB disconnected several times before the second reading. After a change of cable, it stayed connected during the reading.

## Not tested on a device

- Halo and Stratus in parallel. The CPU reading had them in series.
- A project that opens in a build with different effect numbers. Host tests cover it.
- A build without the `idle` capability. That build completes.

## Repeat the reading

Build with the SDK's `extensions/cpu`, connect USB MIDI and run `python measure.py 25 0 <label>`. The script needs `python-rtmidi` and an
`open-xy` checkout beside this repository.
