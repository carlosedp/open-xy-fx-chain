# FX chain device tests

## Tested build

- OP-XY OS 1.2.1, 2026-12-31, one device.
- `os.ldr` SHA-256: `054517a47e634b7e7e2fcaa3f1c87e17f547893d57f224007603c076c30f4003`.
- SDK: the `fx_chain` code of [pull request #1021](https://github.com/etcetc000/open-xy/pull/1021), at commit `b92bd8a23`.
- Also in the build: Ping Pong, Halo, Stratus and the CPU extension.

An earlier build, without the parallel mode, was tested on 2026-12-30. Its `os.ldr` SHA-256 is
`7b7736a4c67dc98be061c6b1c1543af0351eebc08619c450743669c72ea52447`.

## Function

These functions worked in the tested build:

- a change between series and parallel during playback, without a click or a dropout
- a delay and a reverb in parallel: the echoes of the delay do not go into the reverb
- a different mode for each pattern, with pattern switches during playback
- place changes, and an empty and a restored second position, in parallel
- a save and reload of the mode
- two loud effects in parallel, without distortion

These functions worked in the earlier build, and were not all repeated:

- the effect list and pattern copies
- the Shift row of a second effect

## CPU

Two 25-second readings during a busy pattern:

| Share of a block | Earlier build | Tested build |
|---|---|---|
| FX I, average: chorus + delay | 5.5% (series) | 5.7% (parallel) |
| FX II, average: Halo + Stratus | 19.8% (series) | 19.7% (series) |
| Whole block, average | 89.7% | 89.2% |
| Worst block | 101.9% | 102.3% |

In the tested build, 17 blocks were late, and the output slack absorbed all of them. There were no glitches. Overload relief
cut 3 voices, and 11 tails were cut. The earlier build gave 18 late blocks, 3 cut voices and 10 cut tails.

USB disconnected several times before the second reading. After a change of cable, it stayed connected during the reading.

## Not tested on a device

- Halo and Stratus in parallel. The CPU reading had them in series.
- A project that opens in a build with different effect numbers. Host tests cover it.
- FX chain together with Four LFOs. That build completes.
- A build without the `idle` capability. That build completes.

## Repeat the reading

Build with the SDK's `extensions/cpu`, connect USB MIDI and run `python measure.py 25 0 <label>`. The script needs `python-rtmidi` and an
`open-xy` checkout beside this repository.
