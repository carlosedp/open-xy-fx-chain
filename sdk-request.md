# SDK request: an optional second effect on each send (opt-in extension)

## What should the machine be able to do?

Let each send, FX I and FX II, run two effects in series, for example a delay into a reverb. Tracks keep their two stock send levels. It would ship as an opt-in extension, like `multi_lfo`. A build without it would not change.

What the player does:

- Hold the FX I or FX II track key and turn encoder 1 to choose position 1 or 2. The top left of the page shows `1/2` or `2/2`.
- Choose an effect for position 2 and edit it on the usual FX page.
- Save the project and get both effects back when it loads.

The closest existing options:

- Each send holds one effect. #865 notes that stock can feed FX I into FX II, but that uses both sends for one chain.
- #865 asks for a third send bus. This request adds no bus, no track level and no Aux track, so the two could be decided separately.
- Extensions can claim key chords, but I found no event for an encoder turned while a key is held.
- Extension callbacks run on the controller side and effects run on the audio processor. I found no documented way for an extension to send it a chosen effect and its parameters.

## Proposed interface and other users

Three services, useful separately. The names are placeholders.

**1. A second slot on a send.** The SDK runs it straight after the first effect's `process`, on the same 64-frame buffers and before stock's filter, level and pan.

```cpp
// Audio processor, once per block and send. No second effect: one test, then return.
struct SecondEffect {
    void (*process)(void* state, opxy::Buffer buffer, const opxy::Transport& transport,
                    opxy::Channel left, opxy::Channel right, opxy::Parameters parameters);
    opxy::u32 hold_blocks;  // its tail, added to the first effect's before the send idles
};
```

- **Mix:** effects return wet audio only, so the SDK adds the first effect's output back, scaled by the second effect's Dry control.
- **State:** owned by the slot, and initialized when the effect or project changes.
- **Buffer:** the upper 512 KiB of the send's 1 MiB scratch region. Stock's scratch calls and `bufferBytes` stay within the lower 512 KiB. Please confirm that nothing else uses the upper half.
- **Limit:** two effects per send. The measurements below don't support more.

**2. A held-key encoder event.** An extension claims "FX I or FX II track key + encoder 1" and receives the turn in detents. Stock ignores that turn, and a plain press of the key still works as it does now. Other extensions that need a modifier and a knob could use it.

**3. Effect choice and parameters for the second slot.** The controller sends the effect ID and its parameter words to the audio processor, and a project companion saves them. Stock firmware would ignore the companion and play the first effect only.

Questions for the SDK team:

1. Would you accept this as a build capability that only links when an extension requests it?
2. Should position 2 reuse the stock FX page with redirected parameters, or have a page of its own?
3. Is it acceptable for LFOs and step locks to reach only the first effect in a first version?

## Optional local prototype

It covers service 1 only, on FX I, with Ping Pong fixed as the second effect. It has no UI, parameters or saving.

- **SDK revision:** `staging` at `d1ddedb3`
- **OS profile:** `opxy-1.2.1`
- **Capability:** `idle`
- **Hook:** one local address hook at `8d50f6c8`, the effect call inside the send function `8d50f594`
- **SDK patch:** `audio/SendFx.cpp`, for the combined hold, the buffer and the transport
- **Test command:**

```
python sdk.py test --extension fx-chain --allow-local-platform-extensions --stock-os <stock-1.2.1>/os.ldr
```

- **Observed result:** `PASS: extension fx_chain; 1 host test passed`
- **Source:** [link to be added]

## Acceptance tests

### Must stay equivalent

- A build without the extension is unchanged.
- With position 2 empty, both sends sound as they do now.
- Stock projects open and play as before, and projects saved with the extension open on stock firmware.

### Should change

- With an effect in position 2, its output is added to the first effect's.
- The send idles only after both tails have ended, and wakes without a click or an old echo.
- Changing either effect, or loading a project, while echoes ring leaves no noise or old audio.
- Two effects that both use a full 512 KiB buffer never touch each other's memory.

### Host results so far

- The first effect's output passes through bit-exact until the first echo.
- The second effect stays inside its buffer, and a missing buffer leaves the first effect unchanged.
- The widest gap between Ping Pong's echoes is 689 blocks. Its hold is 2,821, so idling cannot cut off a repeat.

### Measured on one device

I read stock's live stage report during a dense pattern with 22 to 24 active voices. Each column is one 25-second run, so small differences are within normal variation.

| Share of a block | Second effect: Ping Pong | Position 2 empty | No chaining code |
|---|---|---|---|
| FX I send, average | 7.0% | 2.9% | 2.8% |
| Whole block, average | 77.9% | 73.8% | 74.8% |
| Worst block | 96.9% | 92.0% | 93.1% |
| Late blocks / glitches | 0 / 0 | 0 / 0 | 0 / 0 |
| Releasing notes cut | 11 | 0 | 0 |

- Ping Pong as a second effect costs about 4 points, against 3.3% in its catalog measurement.
- An earlier, less optimized version of the prototype went over the limit on this pattern: 2 late blocks, 6 glitches and 49 blocks with a reduced voice budget. A second effect takes room from voices, so the player should choose it knowingly.
- In silence the send idles at 0.4%. The first note afterwards started cleanly by ear.
- Stock delay as the first effect sounded clean, with no corrupted repeats.

### Not tested yet

- Changing FX I's effect, or loading a project, while echoes ring
- Lofi and chorus as the first effect
- A second effect on FX II, or on both sends
- Two effects that each use a full 512 KiB buffer
