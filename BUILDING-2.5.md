# Build Mutable Dreams 2.5

This source snapshot accompanies released normal build 3C8B3D31. Read Release-Notes-2.5.md and docs/Release-Qualification-2.5.txt for exact hashes, measured scope and outstanding newer-board physical tests.

Use Python 3.11+, Pillow, Clang/Clang++, Node.js and a compatible native C SDK. Use wasi-sdk 34.0 for the browser build. Do not regenerate the frozen factory catalog before checking the supplied IDs and values.

```sh
python3 -B tools/build_local.py host --sanitize
python3 -B tools/test_transfer.py
export WASI_SDK=/absolute/path/to/wasi-sdk-34.0
export MD_APP_VERSION=2.5-dev
python3 -B tools/build_local.py web
python3 -B tools/package_web.py /absolute/path/outside/source/Mutable-Dreams-2.5.html --public-links
node tests/range_controls.mjs /absolute/path/outside/source/Mutable-Dreams-2.5.html
node tests/sel_context25.mjs
python3 -B tests/lcd_newer25_test.py
```

The Studio export must be outside the source repository. It includes local fonts, their license and the existing fern image. `--public-links` resolves absent historical manuals/media to the existing support site, so those references need an internet connection. The supplied release ZIP additionally includes the matching update guide and installer beside the Studio.

For the device SDK and vendored platform see BUILDING.md. The compiled input used the unprofiled normal app/fm1.toml and `python3 -B base/tools/build.py app --release 2.5.0-dev`. Keep the CPU2 shared-FX flag; do not add profiling or experimental source-offload flags. The original generated build used normal 8-channel USB audio, the stock LCD table and the chip-dependent LCD divider. Required optional bootloader assets and original notices remain part of the platform toolchain; the application installer does not install that optional bootloader.

A rebuilt package is a new artifact. Native or browser checks do not qualify its actual hardware timing, panel or power-disconnected save persistence. Never publish personal bank backups, raw live/UI data, MIDI configuration or private integration history.
