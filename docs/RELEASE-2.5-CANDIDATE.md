> Historical candidate qualification. These exact firmware bytes were released as 2.5 on 10 December 2026. See [the current release notes](../Release-Notes-2.5.md) for current release status; newer-board confirmation remains outstanding.

# Mutable Dreams 2.5 candidate

Created by Kid Bunka. Targeted hardware test, normal build **3C8B3D31**. This is not a Stable release. Public 2.4 remains available for return. Kid Bunka approved the three final FM-1 music directions. Final playing acceptance and the exact newer-board report remain separate gates.

## New sound and control

- Twelve additional factory Biomes: eight Night Worlds and four Day Worlds. The factory total is 312 entries including Blank. All six tracks remain freely assignable. The 24 existing sound models, 664 Tone starting points and 25 Itinera Dreams remain available; those are retained totals, not new engine counts.
- Six additional downloadable compositions, accompanied by four clearly labelled space-motion variants. These ten files do not create ten new factory IDs.
- Longer room tails, temporary gentle Room Hold and Shimmer 2: a fifth up or octave down alongside the original octave shimmer. Global AIR must be above Off. Room Hold is not an indefinite freeze and is never saved. Stop + SAVE keeps the Shimmer 2 type globally; a Biome file does not contain that global choice.
- Echo Wow/Flutter: Off, Soft, Tape and Worn depth ranges. Saved with the Biome. Independent Delay Send and Reverb Send LFO destinations are per track. Grain Size/Position routing remains from 2.4.
- Internal tempo down to 0.9375 BPM, displayed as 0.94, via the /32 range. External MIDI clock retains its incoming tempo. Revised Level Match provides the documented +6 dB adjustment with trims and the output knee; compare at the same physical Master setting.
- Second-core shared echo, room and shimmer jobs with ownership, boot parity and fault handling. Lossless kit packing and folded Satin/Spectral tables recover flash. The isolated packing change saved 65,948 linked flash bytes and cost about 96–97 microseconds in scoped wavetable stress windows. It is a space tradeoff, not a universal speedup.

## Playing, saving and display fixes

Held ENV edits survive release; a plain ENV tap still undoes the previous variation. SEL + ALGO changes the voice without an added Mute. Fine Tempo and menu/SELECT detents also work when received in the release poll. New discard/load questions require a fresh SEL press.

On BANKS, an empty physical SAVE stores immediately. An occupied SAVE asks to replace the named saved destination; another physical SAVE asks again. Only a fresh SEL confirms. REC asks to clear the named saved slot. HOME cancels and has priority. Slot/name/type/track/page/clock/transport changes invalidate questions; they expire after 12 seconds. Ambiguous storage chords and trailing held keys are consumed. SEL on BANKS without a question does not mute a track. Explicit confirmed editor/browser bank commands retain their documented API behavior.

The reader announces the question, destination name and fresh-SEL/HOME instructions, including WHERE and reconnect. Long function-button help remains context-specific and releasing help does not add the short action. Decorative easing follows elapsed time; actual numbers and STILL remain immediate. Off-tile label work is skipped with pixel-equivalence checks. The Journey source slider reaches its real endpoint.

The matching WebStudio adds Tone search, non-destructive import inspection, MIDI performance recipes and accurate capability-based labels. The complete browser surface, dialogs and local installer follow the existing navy/forest, cream, sage and muted-gold Night Garden design. Fonts and botanical artwork are included for the offline Studio.

## Newer FM-1 display candidate

The existing stock ST7789V setup table is enabled. LCD DMA completes before clock-divider changes. B36014 selects the stock 12 MHz LCD clock; other chips retain the configured divider. The linked table and actual initialization control flow passed checks over 24 synthetic chip/configuration cases. This is not physical newer-board qualification. The attached FM-1's owner reported correct actual display colors/readability. An earlier community confirmation of 2.4 saving on B36014 does not qualify this 2.5 image.

## Exact artifact and qualification

Firmware SHA-256: `732081bd3a85aa4b631b1706f66cb60832e943bfd8c305108fc7dee1d077dab2`.

Normal image: 520,024 bytes; flash free: 61,540 bytes; SRAM free including the mandatory 8,192-byte reserve: 22,356 bytes (14,164 bytes above reserve). No hidden profiling flag or extra Mellow source offload is enabled.

The final native ASan/UBSan, actual WASM, editor/transfer, help/reader and pixel/input suite passed 71 checks. New gesture coverage includes 5,005 button-pair/context/release-order cases and 117 non-BANKS SAVE chords. Exact shared-poll behavior is native evidence, not measured finger latency.

One actual FM-1 passed 15 storage/input cases, ten Extra World loads, eight rendering windows and three 90-second USB-stereo music takes. During that specific run, observed callback peak was 4,090 of 5,804 microseconds; minimum free stack samples were 16,092 / 2,128 / 2,044 bytes. No new audio/USB/nonfinite/worker faults or ECO reductions occurred in those windows. All 22 saved objects plus live/UI/preferences/MIDI settings were restored under public 2.4. Later supplementary music captures are separate evidence, not an extended scope for this statistic.

The application/platform input is commit `647d6e13a55f69b9f8bd1a7eba99b44bed093931`. Later web/docs changes do not change those compiled files. The supplied source manifest records the complete packaged snapshot. Rebuilding creates a new artifact and requires its own qualification.

## Limits and next steps

- Exact B36014 installation, actual panel colors, named save/reload, fully disconnected cold start and a working return/update route need the targeted tester's report.
- Dense combinations may need ECO. Free SRAM/flash does not measure available audio CPU time.
- Granular audio remains temporary and is not included in a Biome export.
- Portable Journey references cover the first 272 factory entries; newer worlds work as This Biome. A new portable storage format is future work.
- The optional Sarmiento visualizer uses a visual-only browser adapter, with explicit public adaptation/redistribution permission recorded in `Visualizer-Sarmiento-Permission.txt`. Device USB audio analysis is not included. Further visualizer graphics and source offloading remain future work.
- English videos use the three approved actual FM-1 songs and the previously used Noah voice. Dedicated same-phrase effect comparisons retain one fixed comparison gain; portrait deliveries include visible English captions.

Thank you to **Sarmiento / Funkelectric**, Yimiblú, Screen Reader testers and the community. Original component licenses and notices remain in the source. Selected DSP: Émilie Gillet / Mutable Instruments. Platform: fm1-base / felucca-bsp. Jake Handy / h1 and Sven provided newer-panel diagnosis and measurements.

## Supplementary music and final device state

Two 150-second original arrangements, a 170-second 0.9375-BPM string score and nine controlled 24-second stereo-effect takes passed separate supplementary capture checks. Those windows do not extend the scoped callback statistic above. After the final capture, normal candidate 3C8B3D31 was deliberately left installed with the original 22 saved objects, live/UI/preferences and MIDI settings restored. No further FM-1 access is currently required for the video or website work.

The public Sarmiento reply in #21 identifies 2.5.0-test.2 beta. Its screenshot confirms chip B36014 and M-Flasher 0.12.1 in download mode, not installation or cold-start qualification of 3C8B3D31. The exact candidate checklist remains open.
