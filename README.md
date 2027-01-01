# FX chain

FX chain is an opt-in Open-XY extension for OP-XY OS 1.2.1. It runs two effects on each FX send: in series, for
example a delay into a reverb, or in parallel, side by side. The second effect can be a stock effect or an effect machine in the build. Each pattern keeps its own
second effect and mode, as it keeps its first effect.

It is experimental. Keep a backup of your projects.

![Tracks feed the main mix, FX I and FX II. FX I shows series: the first effect feeds the second. FX II shows parallel: both effects receive the send, and their outputs are added. The stock filter, level and pan follow.](docs/signal-flow.svg)

The diagram shows one mode on each send. Each send can use either mode.

- **Series:** the first effect feeds the second effect. The Dry control of the second effect sets how much of the first
  effect passes around it.
- **Parallel:** both effects receive the same signal from the send, and their outputs are added. The Dry control of the
  second effect does nothing. The Dry control of the first effect sets the direct sound of the tracks, as in stock.

The tracks keep their two stock send levels. The stock filter, level and pan act on both effects of a send together.

## Use

Hold the FX I or FX II track key (7 or 8). Then use an encoder:

- **Turn encoder 1** to select the position that the FX page shows. Left is the first position. Right is the second.
- **Turn encoder 2** to move the effect that the page shows. The two effects change places with their settings. If the
  second position is empty, nothing happens.
- **Click encoder 1** while the page shows the second position to empty it. Click again to restore its effect.
- **Click encoder 2** to change between series and parallel. This also works while the second position is empty.

Release the key to edit the effect that the page shows. Shift + the FX key opens the effect list for that position.

A row at the top left of the page shows both positions. The white square is the position shown, and a hollow square is empty.
In series the squares are side by side. In parallel the first position is above the second.

## Limits

- Each send has a maximum of two effects.
- If a send has no first effect, its second effect does not run.
- Step locks and LFOs reach only the first effect.
- The second effect must not use audio snapshots or the `l2_data` capability. The effect list can still offer such an effect.
- In parallel, two outputs can be louder than one.
- A second effect leaves less CPU time for voices. [QA.md](QA.md) has the readings.

## Add to a build

The extension in [`extensions/fx_chain`](extensions/fx_chain) contains only a manifest. The code is the `fx_chain` capability of the Open-XY SDK, which
[pull request #1021](https://github.com/etcetc000/open-xy/pull/1021) adds. Use an SDK checkout that contains it:

    python sdk.py test --extension ../open-xy-fx-chain/extensions/fx_chain
    python sdk.py build --extension ../open-xy-fx-chain/extensions/fx_chain --machine <machine> --stock-os <stock>/os.ldr --out <builds>/fx-chain

FX chain cannot load from a `.xymod` file yet. In a build that loads mods from files, those effects work in both positions.

The SDK documentation describes [the extension](https://github.com/etcetc000/open-xy/blob/staging/docs/extensions.md) and
[its hooks and pattern words](https://github.com/etcetc000/open-xy/blob/staging/docs/abi-1.2.1.md).

The first prototype patched the SDK. It is in this repository's history, at commit
[`62da5d8`](https://github.com/carlosedp/open-xy-fx-chain/tree/62da5d8).

## License

MIT, as the Open-XY SDK ([LICENSE](LICENSE)).
