# Mutable Dreams 2.5 TEST.2 for the M-VAVE FM-1

An independent six-track instrument by **Kid Bunka**, with Biomes, generative sequencing and a living visual world.

**TEST build D06042DC** refines controls and display motion. Listening and playing acceptance are pending. **Public 2.4 remains stable.**

- [TEST.2 download and notes](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.5.0-test.2)
- [Stable 2.4](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.4)
- [Public project / stable Web Studio](https://kidbee85-beep.github.io/mutable-dreams/)
- [All 2.5 features and qualification](docs/test-2.5/Candidate-Features-EN.txt)
- [New interaction changes](docs/test-2.5/Interaction-Changes-EN.txt)
- [Playing/listening checklist](docs/test-2.5/Testplan-EN.txt)
- [Proposed visualizer collaboration](docs/test-2.5/Visualizer-Handoff-EN.txt)

## Changes since TEST.1

- Hold ENV while editing: release keeps the edit. Plain ENV still undoes; a long hold opens help.
- SEL + ALGO changes a voice without an added Mute on release.
- Fine Tempo and menu + SELECT also handle a detent received with the button release. A fresh following tap works normally. Ordinary SEL + other Harmony knobs retains KEEP SETTING.
- A new unsaved Biome-load question requires a **fresh SEL press**; an already held SEL cannot discard edits on release. Display and screen-reader instructions explain this.
- Decorative easing follows fixed 16 ms steps with a fractional carry. Shape motion and phase handle different update cadences, clock rollover and bounded gaps. Actual numbers and STILL mode remain immediate.
- Off-tile label work is skipped with exact pixel parity; the native Journey source bar reaches its endpoint at entry 272.

![Fresh SEL confirmation on the actual FM-1](docs/test-2.5/Images/Candidate-Fresh-SEL-Prompt.png)
![Journey endpoint on the actual FM-1](docs/test-2.5/Images/Candidate-Journey-End-272.png)

## Sound features in 2.5

Tempo down to 0.94 BPM, revised +6 dB Level Match, a longer room, temporary Room Hold, fifth-up/down-octave Shimmer 2, Echo Wow/Flutter and independent Delay/Room Send LFO targets. Eight Night Worlds and four Day Worlds bring the factory collection to 312 entries including Blank. Six Extra World compositions and four labelled variants are importable files. The existing 24 engines and 664 Tone starting points remain available. See the enclosed notes for all details.

## Measured scope

On one FM-1, a normal-firmware **7D–D060–7D A-B-A** passed six 20-second input/load windows. App-frame differences were +0.39% and -0.57% in the two fixtures: reference-level throughput. No extra frame-rate, LCD-refresh, whole-core or physical encoder-latency gain is claimed. Candidate peak audio callback was 3647 us of 5804; no new audio/USB/nonfinite/worker errors or ECO reductions occurred in those windows.

Native input/help/reader, actual WASM/editor/transfer, packaged browser and 2,784,000 old/new text-tile pixel comparisons passed. Exact shared-poll inputs are native simulator evidence. Actual device ENV/SEL-ALGO/fresh-confirmation gestures also passed. Original 22 saved objects plus live/UI/preferences/MIDI returned exactly under public 2.4.

Linked cost versus TEST.1: **464 flash bytes and 48 static SRAM bytes**. Free: **62,756 flash bytes**, **22,452 SRAM bytes including the fixed 8,192-byte reserve** (14,260 above it). Free memory does not guarantee CPU headroom.

## Install and known limits

Download `Mutable-Dreams-2.5-D06042DC-TEST.zip`, check `SHA256SUMS.txt`, and read `README-FIRST.txt` and `Notes/Testplan-EN.txt` before installing. Back up saved banks and unsaved live edits separately; retain untouched pre-update 2.4 backups. The bundle includes the exact firmware, matching local Web Studio/help, Extra Worlds, source, CLI instructions and the public 2.4 return image. Serve the included Web Studio from localhost. Browser banks and hardware banks are separate.

Firmware SHA-256: `6ef8e91d76cd35af44876a5ea00db137200219fc243a0455932e17c5948d0d27`.

- Measurements cover one physical FM-1. Other board/flash variants, external MIDI combinations and subjective listening/feel require their own checks. Dense settings may need ECO.
- Journey portable references cover the first **272 factory entries including Blank**. Load a newer factory/imported world as home and use **This Biome**. Several separate newer references and references to other User Bank slots are not implemented.
- Hold is temporary and level dependent. Granular audio is temporary RAM. Shimmer 2 type is a global preference, not an exported Biome parameter.
- Historical long-run and real-SEL/full-power-disconnected storage checks belong to their documented earlier builds; no new power-disconnected D060 test is claimed.
- No third-party visualizer is integrated yet. The checklist prepares an optional collaboration.

Public main, stable website and latest stable 2.4 are not replaced by this branch.

## Build and provenance

Read [BUILDING-2.5-TEST.txt](BUILDING-2.5-TEST.txt) first; older BUILDING documents are historical. External toolchains/SDKs are separate dependencies. Rebuilds require their own qualification; byte-identical binary output is not promised.

`SOURCE-TEST-2.5.json` hashes each selected source member. Private firmware-input revision: `b6a44d4fa9f881ac4d65f20b6d87efa34532081a`; source/test revision: `e5c959454089aa6197a73d106854d40911bb63d4`. App/base files are byte-identical. Those IDs describe internal provenance and are not claims that those private commits exist on GitHub. This public commit contains only the verified snapshot and documentation, parented onto the prior public TEST history. Private history, device banks and recordings are excluded.

Created by **Kid Bunka**. Thank you to **Sarmiento / Funkelectric** and everyone testing and sharing feedback. Selected DSP by Émilie Gillet / Mutable Instruments; platform/component authors retain their original notices. See included licences and component notices.
