# FX chain prototype

An opt-in Open-XY extension that runs a second effect after the one each FX send holds. It is chosen from stock's own
effect list, so it can be a stock effect or any effect machine in the build. It belongs to
the pattern, as the first effect does.

This is an experimental prototype, built from source with the Open-XY SDK for OS 1.2.1. It needs the SDK branch
`sdk/fx-chain-project-state`, which is not in the SDK yet: it defines the pattern words used (`SendChain.hpp`) and keeps a
machine's number right when a project opens in another build. Firmware without this extension leaves the words alone.

It cannot be an `.xymod` file yet: the loader refuses extensions that patch the base (`docs/loadable.md` in the SDK).
`sdk-request.md` drafts the services the base would need.

## How it works

- `hook.s` replaces stock's effect call at `8d50f6c8` in the send call `8d50f594`.
- `chain.cpp` makes that call, then runs the send's second effect and adds the first one's output back at the
  second one's Dry. The second effect comes from the factory in stock's effect table, as a first one does.
- `send_fx.diff` extends `SendFx.cpp`: a second effect gets the upper 512 KiB of its send's scratch region, it is
  restarted by an engine reset but not by a new first effect, so its tail rings on through the change, and the send idles only after both tails.
  Stock's three scratch requests are 352,800, 237,864 and 2 x 32,768 bytes, so none reaches the upper half.

- `Link.hpp` carries a send's second effect and its eight settings from the controller to the audio processor, as ten
  of stock's global parameter messages with IDs 240 to 249. `hook.s` takes them at `8d5b144e`, before the SDK's own
  hook site. An incomplete group changes nothing and is not sent again. An effect change fades over 12 ms each way.
- `turn.s` takes an encoder turn before any page sees it. Its site, `8d51f204`, is in stock's note of a moved encoder.
  A turn the gesture takes returns to the end of the encoder dispatcher `8c0b5c0c`.
- `synth_controls.diff` lets the FX page show and edit the second effect, with the SDK's own titles, captions and steps.
- `list.s`, with `send_fx.diff`, makes stock's effect list and page work on the second slot while the page shows it. A
  choice from the list goes to the slot with the effect's defaults from the content catalog (`8d4e2092`), the list opens
  at the slot's effect (`8d587824`), and the page (`8d527d64`) and header name (`8d53b83e`) are the slot's.
- `Marks.hpp` draws the send at the top left of the FX page: `I`, one square per position and `O`, joined by dots. The
  square shown is white; an empty position is hollow. It draws into the finished frame, after the display task's page
  loop (`8d5214d8`). On a machine's own screen it shows only while the FX key is held.
- `control.cpp` keeps what the controller knows of both second effects. Edits between two controller updates go out as
  one group of messages. `extension.cpp` reports the FX track keys and project changes. At a change of project tails stop.
- A pattern keeps a send's second effect in words 42 to 47 of the send track's 58: its number and whether it is emptied,
  its eight settings at 15 bits each, and its shift row. Stock never used them (0 in all 119 send patterns of 47 projects
  examined), so it saves, copies and switches them with the pattern. Each update compares the current pattern's words with
  the last ones seen, and takes the effect from them if they differ. Words 49 to 51 and 53 to 56 are free for a third.
- An effect reads its shift row from word 36 of the send track, so word 47 stands in for it while the second effect runs.
- Changing places writes the first effect as stock's list does, with its eight settings and shift row (word 36). Both
  effects start afresh. Step locks and LFOs stay on the first position, as when another effect is loaded there.

## Use

Hold the FX I or FX II track key (7 or 8), then:

- turn encoder 1: which position the page shows, the first (left) or the second (right)
- turn encoder 2: moves the effect shown, right to the second position or left to the first; the two change places with
  their settings, and the page follows. Nothing happens while the second position is empty
- click encoder 1, second position shown: empties it; another click puts its effect back, settings included

The other encoders do nothing while the key is held.

Release the key. While the second position is shown, Shift + FX key loads into it, the four encoders edit it, Shift
turns finely and a click reaches controls 5 to 8, as for any effect.

Limits: a second effect must not use audio snapshots or the `l2_data` capability; nothing stops the list
from offering one that does. A send with no first effect does not run its second one. The second effect has no step
locks or LFOs.

## Build and test

From the SDK checkout beside this folder. The output folder must be outside both and end in `-dev`:

    python sdk.py test --extension ../open-xy-fx-chain --allow-local-platform-extensions --stock-os <stock>/os.ldr
    python sdk.py build --extension ../open-xy-fx-chain --machine <pingpong> --machine <halo> --allow-local-platform-extensions --stock-os <stock>/os.ldr --out <builds>/fx-chain-015-dev

`python measure.py 25 0 <label>` reads live CPU use over USB MIDI: metric 7 is FX I, 8 is FX II, 14 the whole block.

## Measured on the device (2026-12-29)

One 25 s run each of the same 24-voice pattern, with the first prototype (Ping Pong on FX I only):

| | First version | Loops and idling | Empty slot | No chaining code |
|---|---|---|---|---|
| FX I average | 7.2% | 7.0% | 2.9% | 2.8% |
| Worst block | 100.4% | 96.9% | 92.0% | 93.1% |
| Late blocks / glitches | 2 / 6 | 0 / 0 | 0 / 0 | 0 / 0 |

`fx-chain-004-dev`, both chains, same pattern, one 25 s run: FX I 7.0%, FX II 6.9%, whole
block 77.5% average and 96.8% worst, no late blocks or glitches. The voice budget was already down to 21+1 (24+3 in the
other runs) when the reading began, so stock had cut voices earlier: the clean result was partly paid for in polyphony.

`fx-chain-003-dev` froze the OP-XY while its effect list was scrolled (no error in the OS log). It gave each second
effect the same memory as the first: stock keeps FX II's scratch region first, then FX I's. `fx-chain-004-dev` fixes
that, and the same scrolling on both sends no longer freezes it. By ear, with lofi first: Ping Pong follows it on
FX I and Halo on FX II. Stock delay and chorus are clean and both sends wake cleanly. A new first effect restarted the
second one there; `fx-chain-005-dev` lets it ring on instead. Open: whether a project load clears old echoes.

`fx-chain-006-dev` on the device: switching the second effect and stepping its first control worked on both sends, with
no freeze.

`fx-chain-007-dev` on the device: the gesture worked on both sends, and the page's names and values followed it. One 25 s
run with a loop playing and both chains on: FX I 8.3%, FX II 6.6%, whole block 77.6% on average and 98.8% at worst, no
late blocks or glitches, 4 tail kills, voice budget 21+1. FX I held lofi and Halo, FX II
phaser and Ping Pong, so the per-send figures do not compare directly with `fx-chain-004-dev`. Echoes ring on through a
new first effect and stop on a project load.

`fx-chain-008-dev` on the device: a first version of the row, with a `1/2` mark at the top left, worked on both sends.
The mark is gone because the squares already say it.

`fx-chain-009-dev` on the device: the row at the bottom centre was fine. It moved because a machine's screen may use that area.

`fx-chain-010-dev` on the device: loading from stock's list into the second position, the page following the position
shown, and the row at the top left all worked. Emptying was a turn of encoder 3 then.

`fx-chain-011-dev` on the device: the held click empties the second position and brings its effect back. One 25 s run with
a pattern playing, lofi and Ping Pong on FX I, Halo and stock's delay on FX II: FX I 8.5%, FX II 7.2%, whole block 78.6%
on average and 94.1% at worst, no late blocks, glitches, voice cuts or tail kills, 18 voices, voice budget 18+1.

`fx-chain-012-dev` on the device: both second effects came back after saving and opening another project, and with their
settings after a restart.

Projects saved with `fx-chain-012-dev` kept one second effect a send, in the companion file. That format is gone: such a
project opens with the second positions empty.

`fx-chain-015-dev` on the device: a second effect per pattern, encoder 2 changes the two effects' places, and a
second effect has its own shift row, shown and edited with Shift as the first one's. Switching patterns while playing,
copying a pattern, changing places both ways, and an emptied position after a save all worked. Not tested there: the
shift row, as no effect in the build has one, and CPU use of this build.

## License

MIT, as the Open-XY SDK ([LICENSE](LICENSE)). The two `.diff` files contain lines of the SDK's sources.
