# FM-1 compatibility and exact 2.5 test scope

Mutable Dreams by Kid Bunka. Released normal build **3C8B3D31**; firmware SHA-256
`732081bd3a85aa4b631b1706f66cb60832e943bfd8c305108fc7dee1d077dab2`.
Released 10 December 2026 with the exact newer-board physical report explicitly outstanding. Earlier-version reports retain their original version scope.

| Version / unit | Evidence | Scope still open |
| --- | --- | --- |
| 2.4, B36014 | [tiagothedim reports saving survives reboot](https://github.com/kidbee85-beep/mutable-dreams/issues/21#issuecomment-7144787704) | This does not qualify 2.5 or prove a fully disconnected cold start. |
| 2.4, newer panel / B36014 | [martins-fresh reports boot with washed-out display](https://github.com/kidbee85-beep/mutable-dreams/issues/23#issuecomment-7277698373) | The 2.5 panel fix still needs this actual board. |
| 2.5.0-test.2 beta, B36014 | [Sarmiento identifies the tested beta; screenshot shows B36014 and M-Flasher 0.12.1](https://github.com/kidbee85-beep/mutable-dreams/issues/21#issuecomment-7571287243) | The screenshot is download mode with no selected firmware file. It is not a candidate installation/save/cold-start report. |
| 3C8B3D31, attached development FM-1 | 71 host/WASM checks; 15 device storage/input cases, 10 Extra World loads, 8 render windows and 3 initial 90-second USB-stereo takes. Owner confirmed physical colors/readability. Supplementary original-song and nine effect-comparison captures passed separately. | These scoped checks do not qualify every patch or a different board. |
| 3C8B3D31, B36014 / newer panel | [Exact package/checklist sent to Sarmiento](https://github.com/kidbee85-beep/mutable-dreams/issues/21#issuecomment-7571165108) and [martins-fresh](https://github.com/kidbee85-beep/mutable-dreams/issues/23#issuecomment-7571165423). Stock panel setup, LCD synchronization and 12 MHz selection passed 24 synthetic cases. | Installation, audio, actual colors, named save/reload, all-power-disconnected cold start and known return/update route await the tester's exact report. |

The final supplementary capture deliberately left candidate 3C8B3D31 installed
with original saved objects, live/UI/preferences and MIDI settings restored.
The device is no longer needed for video and website finishing.

The optional browser visualizer is separate from board support. Its pure renderer
is used with [Sarmiento's explicit adaptation/redistribution permission](https://github.com/kidbee85-beep/mutable-dreams/issues/24#issuecomment-7572476351).
It reacts to browser audio analysis and selected-track note state; it does not
capture the physical FM-1's USB audio. Desktop/mobile browser observations are
not FM-1 CPU measurements. Read `Visualizer-Sarmiento-Permission.txt` for credits.
