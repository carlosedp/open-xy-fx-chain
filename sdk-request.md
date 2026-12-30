# SDK request: hooks for a second effect on each send (opt-in extension)

## What should the machine be able to do?

Let each send, FX I and FX II, run two effects in series, for example a delay into a reverb. Tracks keep their two stock send levels. It is an opt-in extension; a build without it does not change.

What the player does:

- Hold the FX I or FX II track key and turn encoder 1 to choose the first or second position. A row at the top left of the page shows both.
- Choose the second effect from stock's list (Shift + the FX button) and edit it on the usual FX page, with its own name, captions, screen and Shift row.
- Hold the key and click encoder 1 to empty the second position, and again to put its effect back.
- Hold the key and turn encoder 2 to change the two effects' places.

The second effect belongs to the pattern, as the first one does.

The closest existing options:

- #865 notes that stock can feed FX I into FX II, but that uses both sends for one chain. It asks for a third send bus. This request adds no bus, track level or Aux track, so the two can be decided separately.

## Proposed interface and other users

It works today as a local platform extension, which has to be built into the firmware. **The aim is to ship it as an `.xymod`**, and the loader refuses local platform extensions. For that the base would need these as named hooks or services, inactive until a file asks for them:

| Service | Local version | Other uses |
|---|---|---|
| Run code after a send effect's `process`, and add to its hold | hook `8d50f6c8`, `SendFx.cpp` | sidechain, metering, send dynamics |
| Rebuild at an engine reset | hook `8d50f28a` | any extension with audio state |
| Controller-to-audio messages (IDs 240 to 249) | hook `8d5b144e` | any extension with audio settings |
| An encoder turned or clicked while a track key is held | hook `8d51f204`, `SynthControls.cpp` | other modifier-and-knob gestures |
| Redirect the FX page, header and effect list to another effect | hooks `8d4e2092`, `8d587824`, `8d527d64`, `8d53b83e`, `SynthControls.cpp` | a third send, effect presets |
| Draw over the finished page | hook `8d5214d8` | status marks |

One part belongs in the SDK in any case. The second effect is kept in words 42 to 47 of the send track's 58 pattern words, so stock saves, copies and switches it. Those words were 0 in all 119 send patterns of 47 stock projects examined. When a project opens in a build with other effect numbers, `ProjectCompanion.cpp` has to translate the number stored there. The branch adds that, with tests (`SendChain.hpp`, `tests/test_send_chain.py`).

The buffer is the upper 512 KiB of the send's 1 MiB scratch region; stock's scratch calls give out only the lower half.

Questions for the SDK team:

1. Would you take these as services, all together or one at a time?
2. Does anything else use the upper half of the scratch regions, or words 42 to 47 on tracks 15 and 16?
3. Is it acceptable that LFOs and step locks reach only the first effect in a first version?

## Optional local prototype

- **SDK revision:** `staging` at `87bab6004`, plus the branch above
- **OS profile:** `opxy-1.2.1`
- **Test command:** `python sdk.py test --extension <folder> --allow-local-platform-extensions --stock-os <stock-1.2.1>/os.ldr`
- **Observed result:** `PASS: extension fx_chain; 2 host tests passed`
- **Source:** [link to be added]

## Acceptance tests

- A build without the extension is unchanged, and with the second position empty both sends sound as they do now.
- Stock projects open and play as before, and projects saved with the extension open on stock firmware.
- The send idles only after both tails have ended, and wakes without a click or an old echo.
- A new first effect leaves the second one's tail ringing. A project change stops both.
- Two effects that both use a full 512 KiB buffer never touch each other's memory.
- Switching, copying and clearing a pattern takes its second effect along.

### Measured on one device

25-second readings of stock's live stage report during a dense pattern:

| Share of a block | Lofi + Halo / phaser + Ping Pong | Lofi + Ping Pong / Halo + delay |
|---|---|---|
| FX I send, average | 8.3% | 8.5% |
| FX II send, average | 6.6% | 7.2% |
| Whole block, average | 77.6% | 78.6% |
| Worst block | 98.8% | 94.1% |
| Late blocks / glitches | 0 / 0 | 0 / 0 |

A second effect takes room from voices, so the limit is two effects a send. These readings are from before second effects were kept per pattern.

### Not tested on a device yet

- A second effect's Shift row
- Two effects that each use a full 512 KiB buffer
