# Mutable Dreams 2.5

A musical garden for the M-VAVE FM-1, created by **Kid Bunka**. Six freely assignable tracks, 24 sound models, 664 Tones, 312 factory Biome entries including Blank and 25 Dreams.

**2.5 released 10 December 2026.** Normal build **3C8B3D31**, USB identity **FM-1_710020500**. The release uses the exact tested firmware bytes.

[Play, edit and install](https://kidbee85-beep.github.io/mutable-dreams/) · [Download 2.5](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.5) · [English update guide](https://kidbee85-beep.github.io/mutable-dreams/Mutable-Dreams-2.5-Update-Guide-EN.pdf) · [Changes](https://github.com/kidbee85-beep/mutable-dreams/blob/main/Release-Notes-2.5.md) · [Build](https://github.com/kidbee85-beep/mutable-dreams/blob/main/BUILDING-2.5.md)

## New in 2.5

- Twelve new factory Biomes: eight Night Worlds and four Day Worlds, plus six downloadable compositions with four labelled variants.
- Longer room tails, temporary Room Hold, Shimmer 2 (fifth up / octave down), Echo Wow/Flutter and independent Delay Send / Reverb Send LFO targets.
- Internal tempo to 0.9375 BPM (displayed 0.94), fine adjustment and revised +6 dB Level Match.
- Held edits that survive release, clearer navigation and motion, contextual help and named Save/Replace/Clear questions requiring fresh SEL confirmation.
- Refined shared-effects work on the second core and lossless data packing, with measured limits rather than a universal speed claim.
- Matching WebStudio with Tone search/import inspection, MIDI recipes and Sarmiento's optional Living Visualizer, adapted with express permission and full credits.

## Update and compatibility

Back up saved User Banks as `.mddb`, export edited live Biomes separately and note Favorites/Tone stars before updating. Keep your known-working recovery route. The optional bootloader is separate and is not installed by this application update.

**Newer B36014 boards:** community feedback exists for earlier beta builds; installation, physical display, named save/reload and fully disconnected cold-start confirmation for final **3C8B3D31** will follow. Do not treat an older beta report as proof for this image. Read [compatibility evidence](https://github.com/kidbee85-beep/mutable-dreams/blob/main/docs/COMPATIBILITY-2.5.md) and [qualification / known limits](https://github.com/kidbee85-beep/mutable-dreams/blob/main/docs/Release-Qualification-2.5.txt). Previous [2.4 files](https://github.com/kidbee85-beep/mutable-dreams/releases/tag/v2.4) remain available.

Firmware SHA-256: `732081bd3a85aa4b631b1706f66cb60832e943bfd8c305108fc7dee1d077dab2`.

See [current download aliases and retained archives](https://github.com/kidbee85-beep/mutable-dreams/blob/main/docs/CURRENT-DOWNLOADS.md) if you followed an older link.

## Guides, feedback and credits

The [2.4 full manual](https://kidbee85-beep.github.io/mutable-dreams/Mutable-Dreams-2.4-Manual.pdf) remains the core reference for retained functions. The 2.5 update guide explains the additions. Report reproducible problems with build, hardware, Biome/settings and exact steps in [Issues](https://github.com/kidbee85-beep/mutable-dreams/issues).

Special thanks to **Sarmiento / Funkelectric** for testing, analysis, feedback and the Living Visualizer; Yimiblú, Screen Reader users/testers, Jake Handy/h1, Sven and everyone sharing music and feedback. [Sarmiento on Instagram](https://www.instagram.com/sarmiento_ofc/) · [GitHub](https://github.com/Funkelectric) · [Visualizer permission and notices](https://github.com/kidbee85-beep/mutable-dreams/blob/main/docs/Visualizer-Sarmiento-Permission.txt).

[Mutable Dreams FM](https://kidbee85-beep.github.io/mutable-dreams/radio.html) · [YouTube](https://www.youtube.com/@kidbunka) · [Instagram](https://www.instagram.com/mutabledreams/)

The combined application is GPL-3.0; selected original DSP by Émilie Gillet / Mutable Instruments retains MIT notices, and fm1-base / felucca-bsp retains MPL-2.0 and other component notices. See `LICENSE`, `LICENSE-MIT.txt`, `LICENSING-GPL.txt` and the supplied source. Mutable Dreams is independent of M-VAVE, Mutable Instruments and Hügelton.

The firmware GPL statement does not relicense the separately supplied Sarmiento browser renderer (`assets/visualizer/glyph-renderer.js`, `glyph-atlas.js`) or supplied logo. Those retain their project-specific permission, creator rights and notices; see `assets/visualizer/NOTICE.txt` and `docs/Visualizer-Sarmiento-Permission.txt`.

The `gh-pages` branch deploys the website and retains historical assets. Use [main](https://github.com/kidbee85-beep/mutable-dreams/tree/main) or the exact 2.5 Source.zip for the current firmware source; see [publication scope](https://kidbee85-beep.github.io/mutable-dreams/SOURCE-PUBLICATION.md).
