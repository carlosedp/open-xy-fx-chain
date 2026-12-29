# FX chain prototype

An opt-in Open-XY extension that runs a second effect after the one each FX send holds:
at start-up FX I's effect into Ping Pong and FX II's into Halo. `platform/fx_chain/Choices.hpp` lists the effects a
build offers. Nothing is stored in projects yet.

## How it works

- `hook.s` replaces stock's effect call at `8d50f6c8` in the send call `8d50f594`.
- `chain.cpp` makes that call, then runs the send's second effect and adds the first one's output back at the
  second one's Dry. The second effect is the object the SDK already generates for any effect machine.
- `send_fx.diff` extends `SendFx.cpp`: a second effect gets the upper 512 KiB of its send's scratch region, it is
  restarted by an engine reset but not by a new first effect, so its tail rings on through the change, and the send idles only after both tails.
  Stock's three scratch requests are 352,800, 237,864 and 2 x 32,768 bytes, so none reaches the upper half.

- `Link.hpp` carries a send's second effect and its eight settings from the controller to the audio processor, as ten
  of stock's global parameter messages with IDs 240 to 249. `hook.s` takes them at `8d5b144e`, before the SDK's own
  hook site. An incomplete group changes nothing and is not sent again. An effect change fades over 12 ms each way.
- `turn.s` takes an encoder turn before any page sees it. Its site, `8d51f204`, is in stock's note of a moved encoder.
  A turn the gesture takes returns to the end of the encoder dispatcher `8c0b5c0c`.
- `synth_controls.diff` lets the FX page show and edit the second effect, with the SDK's own titles, captions and steps.
- `control.cpp` keeps what the controller knows of both second effects. Edits between two controller updates go out as
  one group of messages. `extension.cpp` reports the FX track keys and project changes. A change of project clears
  both tails.

## Controls

On an FX track, hold its key (7 for FX I, 8 for FX II) and turn:

- encoder 1: which position the page shows, `1/2` (stock's effect) or `2/2` (the second one)
- encoder 3: the second effect, from the list in `Choices.hpp`; this also shows `2/2`
- encoders 2 and 4: nothing yet

Release the key. While `2/2` is shown, the four encoders edit the second effect, Shift turns finely and a click reaches
controls 5 to 8, as for any effect.

Limits: second effects must be SDK effects without a shift row, audio snapshots or the `l2_data` capability. A send
with no first effect does not run its second one. The second effect has no step locks or LFOs. A first effect that draws
its own screen keeps drawing itself while `2/2` is shown. The position shows only in the popup, not yet on the page.

## Build and test

From the SDK checkout beside this folder. The output folder must be outside both and end in `-dev`:

    python sdk.py test --extension ../open-xy-fx-chain --allow-local-platform-extensions --stock-os <stock>/os.ldr
    python sdk.py build --extension ../open-xy-fx-chain --machine <pingpong> --machine <halo> --allow-local-platform-extensions --stock-os <stock>/os.ldr --out <builds>/fx-chain-007-dev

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
late blocks or glitches, 4 tail kills, voice budget 21+1. The effects chosen on each send were not noted, so the
per-send figures do not compare directly with `fx-chain-004-dev`.

## Device check for this version

Checks 1 to 4 and 6 passed on `fx-chain-007-dev`. Check 5 was not reported separately.

1. FX track, hold its key, encoder 1 right and left: `2/2` and `1/2` popups, and the page's titles and values follow.
2. `2/2` shown, key released: the encoders change the sound of the second effect, not of the first.
3. Hold the key, encoder 3: the second effect changes. Try both sends, silent and playing.
4. Releasing the key after a turn opens or changes nothing. Holding it without a turn does what stock does.
5. Encoders on instrument tracks, on the other FX tabs and in menus work as before.
6. Change the first effect while echoes ring: they carry on. Load another project while they ring: they stop.
7. The stress pattern, with `measure.py`.
