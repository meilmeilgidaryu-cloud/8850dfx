# FxSound DfxDsp integration

- Upstream: https://github.com/fxsound2/fxsound-app
- Pinned source revision: `7d854a228120aaa425f40215816bd79309d27cf9`
- DSP upstream directory: `dsp/`
- Utility dependencies included from the same pinned upstream revision: `audiopassthru/src/SLOUT/Slout.cpp` and `audiopassthru/src/pstr/pstr.cpp`. The embedded build has a minimal `fileOpen`/`fileOpen_Wide` adapter in `ptutil/FILE/FileOpen.cpp`; it avoids importing the desktop file-management and virtual audio driver modules.
- License: GNU Affero General Public License v3.0 (see [LICENSE](LICENSE)).
- Copyright and contributor notices in upstream source files are retained.

Only the DfxDsp processing engine is included. The FxSound desktop application, UI assets, AudioPassthru virtual-device driver, device enumeration and system-wide routing are not included. The enhancer is instantiated per plug-in instance and processes only the plug-in's rendered stereo output.

## Local embedding adaptations

1. The product/registry identifier is changed to `8850dfx`.
2. The unused `AudioPassthru.h` dependency is removed; the separate Windows audio driver is not required.
3. The audio callback does not call the original registry/timer polling function.
4. EQ state updates use in-memory storage.
5. Embedded session integer and real values are stored in per-instance RAM, not in the desktop application's registry preferences.
6. Modal error dialogs and debugger breaks are disabled in the embedded build.
7. The wrapper exposes an initialization status and safely bypasses processing when initialization fails.

These changes apply only to this embedded plug-in integration. Review them again when updating the pinned upstream revision. Distribution of the combined application must comply with the applicable upstream AGPL-3.0 terms.
