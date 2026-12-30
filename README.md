# FX chain prototype

> **FX chain is moving into the Open-XY SDK.** [Pull request #1021](https://github.com/etcetc000/open-xy/pull/1021) adds it
> as the opt-in `fx_chain` capability, and it is in review. To try that version, follow the steps in the pull request. This
> repository holds the earlier prototype, which patches the SDK.

FX chain is an opt-in Open-XY extension. It runs two effects in series on each FX send. The player selects the second
effect from the stock effect list. It can be a stock effect or an effect machine in the build. Each pattern keeps its own
second effect, as it keeps its first effect.

This is an experimental prototype for OS 1.2.1. You build it from source with the Open-XY SDK, at commit
[`362050d57`](https://github.com/carlosedp/open-xy/commit/362050d57) of the branch `sdk/fx-chain-project-state`. Later commits
of that branch contain FX chain itself, so the prototype does not build with them.

That commit does two things that the prototype needs:

- It defines the pattern words that hold the second effect (`SendChain.hpp`).
- It corrects the effect number when a project opens in a build that numbers its machines differently.

Firmware without this extension does not change these words.

The extension cannot be an `.xymod` file yet. The loader refuses extensions that patch the base firmware
(`docs/loadable.md` in the SDK). `sdk-request.md` lists the services that the base would need.

## Signal flow

![Tracks feed the main mix, FX I and FX II. On each send the first effect feeds the second effect, then the stock filter, level and pan.](docs/signal-flow.svg)

The extension adds only the second effect and its Dry path. Everything else is stock. The Dry control of the second effect
sets how much of the first effect passes around it.

## Use

Hold the FX I or FX II track key (7 or 8). Then use an encoder:

- **Turn encoder 1** to select the position that the page shows. Left is the first position. Right is the second position.
- **Turn encoder 2** to move the effect that the page shows. Right moves it to the second position. Left moves it to the
  first position. The two effects change places with their settings, and the page follows the effect that you moved. If the
  second position is empty, nothing happens.
- **Click encoder 1** while the page shows the second position to empty that position. Click again to restore its effect
  and settings.

The other encoders do nothing while you hold the key.

Release the key to edit the effect. While the page shows the second position:

- Shift + the FX key loads an effect into the second position.
- The four encoders edit the second effect.
- Shift gives fine turns, and a click reaches controls 5 to 8, as for any effect.

The row at the top left of the page shows the send: `I`, one square for each position, and `O`. The white square is the
position that the page shows. A hollow square is an empty position. On a machine's own screen, the row is visible only
while you hold the key.

## Limits

- Each send has a maximum of two effects.
- The second effect must not use audio snapshots or the `l2_data` capability. The effect list can still offer such an
  effect.
- If a send has no first effect, its second effect does not run.
- Step locks and LFOs reach only the first effect.
- There is no choice between pre-fader and post-fader.

## Build and test

Run these commands from an SDK checkout beside this folder, at commit `362050d57`. The output folder
must be outside both folders, and its name must end in `-dev`.

    python sdk.py test --extension ../open-xy-fx-chain --allow-local-platform-extensions --stock-os <stock>/os.ldr
    python sdk.py build --extension ../open-xy-fx-chain --machine <pingpong> --machine <halo> --allow-local-platform-extensions --stock-os <stock>/os.ldr --out <builds>/fx-chain-015-dev

`python measure.py 25 0 <label>` reads live CPU use through USB MIDI. Metric 7 is FX I, metric 8 is FX II, and metric 14 is
the whole block.

## How it works

### Audio

- `hook.s` replaces the stock effect call at `8d50f6c8`, in the send call `8d50f594`.
- `chain.cpp` makes that call and then runs the second effect. It adds the output of the first effect back at the Dry
  level of the second effect. The second effect comes from the factory in the stock effect table, as a first effect does.
- `send_fx.diff` extends `SendFx.cpp`. A second effect gets the upper 512 KiB of the scratch region of its send. The three
  stock scratch requests are 352,800, 237,864 and 2 x 32,768 bytes, so none of them reaches the upper half.
- An engine reset restarts the second effect. A new first effect does not, so the tail of the second effect continues.
- A send idles only after both tails end.
- An effect reads its Shift row from word 36 of the send track. While the second effect runs, word 47 replaces word 36.

### Messages to the audio processor

- `Link.hpp` sends the second effect and its eight settings to the audio processor. It uses ten stock global parameter
  messages, with IDs 240 to 249.
- `hook.s` receives them at `8d5b144e`, before the hook site of the SDK.
- An incomplete group of messages changes nothing, and the controller does not send it again.
- When the effect changes, the old effect fades out for 12 ms and the new effect fades in for 12 ms.

### Controls and display

- `turn.s` receives an encoder turn before any page does. Its site, `8d51f204`, is where stock records a moved encoder. If
  the gesture uses the turn, the code returns to the end of the encoder dispatcher `8c0b5c0c`.
- `synth_controls.diff` lets the FX page show and edit the second effect. It uses the titles, captions and steps of the SDK.
- `list.s` and `send_fx.diff` connect the stock effect list and page to the second position:
  - A selection from the list loads the effect with its defaults from the content catalog (`8d4e2092`).
  - The list opens at the second effect (`8d587824`).
  - The page (`8d527d64`) and the header name (`8d53b83e`) are those of the second effect.
- `Marks.hpp` draws the row into the finished frame, after the page loop of the display task (`8d5214d8`).
- `control.cpp` keeps the controller's copy of both second effects. It sends all edits between two controller updates as one
  group of messages.
- `extension.cpp` reports the FX track keys and the project changes. When the project changes, the tails stop.

### Storage

- A pattern keeps the second effect in words 42 to 47 of the 58 words of the send track. They hold the effect number, the
  empty state, eight settings at 15 bits each, and the Shift row.
- These words were 0 in all 119 send patterns of the 47 projects examined. Stock saves, copies and switches them with the
  pattern.
- Each update compares the words of the current pattern with the last words read. If they differ, the extension takes the
  effect from the pattern.
- Words 49 to 51 and 53 to 56 are free for a third effect.
- When the effects change places, the extension writes the first effect as the stock list does. It writes the eight settings
  and the Shift row (word 36) too. Both effects restart. Step locks and LFOs stay on the first position, as they do when you
  load a different effect there.

## Device results

All CPU readings are 25-second runs on one device, on 2026-12-29.

### CPU: first prototype

This version ran Ping Pong on FX I only. All four runs used the same 24-voice pattern.

| | First version | Loops and idling | Empty position | No chaining code |
|---|---|---|---|---|
| FX I average | 7.2% | 7.0% | 2.9% | 2.8% |
| Worst block | 100.4% | 96.9% | 92.0% | 93.1% |
| Late blocks / glitches | 2 / 6 | 0 / 0 | 0 / 0 | 0 / 0 |

### CPU: two effects on both sends

| | `004` | `007` | `011` |
|---|---|---|---|
| FX I effects | not recorded + Ping Pong | lofi + Halo | lofi + Ping Pong |
| FX II effects | not recorded + Halo | phaser + Ping Pong | Halo + delay |
| FX I average | 7.0% | 8.3% | 8.5% |
| FX II average | 6.9% | 6.6% | 7.2% |
| Whole block, average | 77.5% | 77.6% | 78.6% |
| Worst block | 96.8% | 98.8% | 94.1% |
| Late blocks / glitches | 0 / 0 | 0 / 0 | 0 / 0 |
| Voice budget | 21+1 | 21+1 | 18+1 |

Run `004` used the pattern of the first prototype. The voice budget was 24+3 in the prototype runs. In run `004` it was 21+1
before the reading began, because stock had already cut voices. The lower voice count is part of the reason for that clean
result. Run `007` had four tail kills. Run `011` had 18 voices, with no voice cuts or tail kills.

### Function

| Build | Result |
|---|---|
| `003` | The OP-XY froze during a scroll of the effect list. The second effect used the same memory as the first effect. |
| `004` | The same scroll did not freeze it. Both sends woke cleanly, and stock delay and chorus were clean. |
| `006` | A change of the second effect, and of its first control, worked on both sends. |
| `007` | The encoder 1 gesture worked on both sends. Tails continued through a new first effect and stopped at a project load. |
| `010` | The effect list loaded into the second position. The page and the row followed it. |
| `011` | The click emptied the second position and restored it. |
| `012` | Second effects and their settings came back after a project change and after a restart. |
| `015` | Pattern switches during playback, pattern copies and place changes worked. An empty position stayed empty after a save. |

Not tested on the device:

- The Shift row of a second effect. No effect in the build has one.
- The CPU use of build `015`.

Build `012` saved one second effect for each send in the companion file. Later builds do not read that format. Such a project
opens with empty second positions.

## License

MIT, as the Open-XY SDK ([LICENSE](LICENSE)). The two `.diff` files contain lines from the SDK sources.
