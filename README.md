# Mutable Dreams 2.5 TEST for the M-VAVE FM-1

An independent six-track instrument by **Kid Bunka**, with Biomes, generative sequencing, hands-on synthesis and a living visual world.

This branch is the source snapshot for **TEST build 7D583A5F**. It is a prerelease for Sarmiento / Funkelectric and other testers. **Public 2.4 remains the stable release.**

- [2.5 TEST download and notes](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.5.0-test.1)
- [Stable 2.4](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.4)
- [Public project and stable Web Studio](https://kidbee85-beep.github.io/mutable-dreams/)
- [Features and qualification](docs/test-2.5/Candidate-Features-EN.txt)
- [Playing/listening checklist](docs/test-2.5/Testplan-EN.txt)
- [Interaction changes](docs/test-2.5/Interaction-Changes-EN.txt)
- [Proposed visualizer collaboration](docs/test-2.5/Visualizer-Handoff-EN.txt) — no third-party visualizer is integrated yet.

## In this test

Tempo down to 0.9375 BPM (displayed as 0.94), revised +6 dB Level Match, a longer room, temporary Room Hold, fifth-up/down-octave Shimmer 2 and Echo Wow/Flutter. Independent Delay Send and Room Send LFO targets join the existing Grain targets. Eight Night Worlds and four Day Worlds bring the factory collection to **312 entries including Blank**; 664 Tone starting points and 24 engines remain available.

The package adds six importable Extra World compositions and four labelled room-motion variants, preset search, import inspection, matching help and MIDI performance recipes. It also improves numeric slider stability, SEL fine tempo, Dream modifier release, WebStudio state handling and off-canvas drawing.

Normal-firmware A-B-A tests on one FM-1 measured **21.07% and 19.88% more completed app display frames** in two fixed 20-second input/load fixtures. These figures do not measure LCD refresh, physical encoder latency, whole-core utilisation or a universal speedup. No new audio/USB/nonfinite/worker errors or ECO reductions occurred in those windows. Historical long-run and physical persistence checks are documented separately with their exact builds and scopes.

The linked image leaves **63,220 bytes of flash** and **22,500 bytes of SRAM**, including the fixed 8,192-byte reserve (14,308 bytes above it). Free memory does not guarantee audio CPU headroom.

## Install, test and return

Use the attached `Mutable-Dreams-2.5-7D583A5F-TEST.zip`. Read `README-FIRST.txt`, `STATUS.txt` and `Notes/Testplan-EN.txt` before installing. Back up saved banks and unsaved live edits separately and retain untouched pre-update 2.4 backups. The package includes the exact firmware, its matching local Web Studio, CLI installation instructions and the public 2.4 return image. Check SHA-256 before use.

Firmware SHA-256: `4c5eb2fd3212a2d1f1fbf4b947df9cd32a07cd7bf685c1ea410ef3a152f1ea2e`.

Use a localhost server for the included Web Studio and a Web-MIDI-capable browser for hardware editing. Browser saves and hardware banks are separate. Public website/manual/installer links still describe stable 2.4. The main branch and public website are not replaced by this test branch.

## Known limits

- Playing feel and subjective listening acceptance remain pending. Measurements cover one physical FM-1; other flash/board variants and external MIDI hardware combinations need their own checks. Dense settings may still require ECO.
- Journey portable factory references cover the first **272 entries including Blank**. Newer factory/imported worlds can be loaded as the home project and used via **This Biome**. References to several separate newer factory worlds or other User Bank slots are not implemented. Web controls now show the actual supported range. A future expansion needs storage/migration and downgrade testing.
- Room Hold is temporary and level dependent, not an indefinite freeze. Granular audio is temporary RAM, not part of saved banks or exported Biomes. Shimmer 2 type is a global preference, not an exported Biome parameter.
- Short ENV+encoder release can invoke Undo; SEL+ALGO may change page before the ordinary SEL release action. These existing interactions remain for compatibility and need playing feedback before a broader modifier redesign.
- Existing animation pacing still adapts to audio load and the MOTION setting. No 60 FPS claim is made.

## Build and provenance

Read [BUILDING-2.5-TEST.txt](BUILDING-2.5-TEST.txt) first; the older BUILDING documents are historical references. External Jieli/AC79 toolchains and the WASI SDK are required for their targets and are not distributed here. A local rebuild requires its own qualification; byte-identical binary output is not promised.

`SOURCE-TEST-2.5.json` lists SHA-256 for every selected source member. The internal firmware-input revision is `665ad0c686aa893a4d0cb1538eda83f2c94e1b7b`; the source/Web revision is `2d7bd9db54ef588d973a76b8f43f7852e53106c6`. Their `app/` and `base/` files are byte-identical. These are private development provenance identifiers, not claims that those commits exist on GitHub. This public commit contains the selected verified source snapshot and documentation, parented onto the existing public history; it excludes private development history, device data and recordings.

## Credits

Created by Kid Bunka. Thank you to **Sarmiento / Funkelectric**, our collaborators and everyone testing and sharing feedback. Selected DSP by Émilie Gillet / Mutable Instruments; platform and component authors retain their original notices. See the included licence files and component notices for the applicable licences.
