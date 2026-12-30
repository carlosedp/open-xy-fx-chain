# SDK request: hooks for a second effect on each send (opt-in extension)

## What should the machine be able to do?

Run two effects in series on each send, FX I and FX II. An example is a delay into a reverb. Tracks keep their two stock send levels. This is an opt-in extension. A build without it does not change.

What the player does:

- Hold the FX I or FX II track key and turn encoder 1 to select the first or second position. A row at the top left of the page shows both positions.
- Select the second effect from the stock list (Shift + the FX button). Edit it on the usual FX page, with its own name, captions, screen and Shift row.
- Hold the key and click encoder 1 to empty the second position. Click again to restore its effect.
- Hold the key and turn encoder 2 to make the two effects change places.

Each pattern keeps its own second effect, as it keeps its first effect.

The closest existing option is in #865. It notes that stock can feed FX I into FX II, but that uses both sends for one chain. #865 also asks for a third send bus. This request adds no bus, track level or Aux track, so you can decide the two requests separately.

## Proposed interface and other users

Today this is a local platform extension, so it must be built into the firmware. **The aim is to supply it as an `.xymod` file.** The loader refuses local platform extensions. The base would need the services below as named hooks. They stay inactive until a file asks for them.

| Service | Local version | Other uses |
|---|---|---|
| Run code after a send effect's `process`, and add to its hold | hook `8d50f6c8`, `SendFx.cpp` | sidechain, metering, send dynamics |
| Rebuild at an engine reset | hook `8d50f28a` | any extension with audio state |
| Controller-to-audio messages (IDs 240 to 249) | hook `8d5b144e` | any extension with audio settings |
| Report an encoder turn or click while the player holds a track key | hook `8d51f204`, `SynthControls.cpp` | other modifier-and-knob gestures |
| Redirect the FX page, header and effect list to another effect | hooks `8d4e2092`, `8d587824`, `8d527d64`, `8d53b83e`, `SynthControls.cpp` | a third send, effect presets |
| Draw over the finished page | hook `8d5214d8` | status marks |

One part belongs in the SDK in any case. A pattern keeps the second effect in words 42 to 47 of the 58 words of the send track. Stock saves, copies and switches these words with the pattern. They were 0 in all 119 send patterns of the 47 stock projects examined.

A project can open in a build with different effect numbers. `ProjectCompanion.cpp` must then translate the number in these words. The branch `sdk/fx-chain-project-state` adds this translation, with tests (`SendChain.hpp`, `tests/test_send_chain.py`).

The audio buffer of the second effect is the upper 512 KiB of the 1 MiB scratch region of the send. Stock scratch calls give out only the lower half.

Questions for the SDK team:

1. Can the base supply these services? If so, do you prefer them together or one at a time?
2. Does anything else use the upper half of the scratch regions, or words 42 to 47 on tracks 15 and 16?
3. In a first version, can LFOs and step locks reach only the first effect?

## Optional local prototype

- **SDK revision:** `staging` at `87bab6004`, plus the branch `sdk/fx-chain-project-state`
- **OS profile:** `opxy-1.2.1`
- **Test command:** `python sdk.py test --extension <folder> --allow-local-platform-extensions --stock-os <stock-1.2.1>/os.ldr`
- **Observed result:** `PASS: extension fx_chain; 2 host tests passed`
- **Source:** https://github.com/carlosedp/open-xy-fx-chain

## Acceptance tests

- A build without the extension does not change.
- With an empty second position, both sends sound as they do now.
- Stock projects open and play as before. Projects saved with the extension open on stock firmware.
- The send idles only after both tails end. It wakes without a click or an old echo.
- A new first effect does not stop the tail of the second effect. A project change stops both tails.
- Two effects that each use a full 512 KiB buffer never use the same memory.
- A pattern switch, copy or clear includes the second effect.

### Measured on one device

These are 25-second readings of the live stage report of stock, during a dense pattern:

| Share of a block | Lofi + Halo / phaser + Ping Pong | Lofi + Ping Pong / Halo + delay |
|---|---|---|
| FX I send, average | 8.3% | 8.5% |
| FX II send, average | 6.6% | 7.2% |
| Whole block, average | 77.6% | 78.6% |
| Worst block | 98.8% | 94.1% |
| Late blocks / glitches | 0 / 0 | 0 / 0 |

A second effect leaves less CPU time for voices, so the limit is two effects for each send. These readings are from builds before the per-pattern storage.

### Not tested on a device yet

- A second effect's Shift row
- Two effects that each use a full 512 KiB buffer
